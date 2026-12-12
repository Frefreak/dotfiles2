#include <gtk/gtk.h>
#include <gtk-layer-shell.h>
#include <gdk/gdkwayland.h>
#include <epoxy/gl.h>
#include "idle.h"

static GtkGLArea *area;
static const char *power_path;
static struct ext_idle_notifier_v1 *notifier;
static guint timer;
static unsigned frames;
static GLint time_loc;
static GLuint texture;
static gboolean sleeping;

static const char *vertex =
    "#version 330 core\n"
    "out vec2 uv;"
    "void main(){"
    "  vec2 p = vec2((gl_VertexID << 1) & 2, gl_VertexID & 2);"
    "  uv = vec2(p.x, 1. - p.y);"
    "  gl_Position = vec4(p * 2. - 1., 0., 1.);"
    "}";

static GLuint compile(GLenum type, const char *source)
{
    GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &source, NULL);
    glCompileShader(shader);
    GLint ok;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[2048];
        glGetShaderInfoLog(shader, sizeof log, NULL, log);
        g_error("%s", log);
    }
    return shader;
}

static void setup(GtkGLArea *widget, gpointer path)
{
    gtk_gl_area_make_current(widget);
    if (gtk_gl_area_get_error(widget))
        g_error("%s", gtk_gl_area_get_error(widget)->message);
    g_printerr("Renderer %s\n", glGetString(GL_RENDERER));
    gchar *frag;
    if (!g_file_get_contents("cloud.frag", &frag, NULL, NULL))
        g_error("Missing cloud.frag");
    GLuint program = glCreateProgram();
    glAttachShader(program, compile(GL_VERTEX_SHADER, vertex));
    glAttachShader(program, compile(GL_FRAGMENT_SHADER, frag));
    g_free(frag);
    glLinkProgram(program);
    GLint ok;
    glGetProgramiv(program, GL_LINK_STATUS, &ok);
    if (!ok)
        g_error("Shader link failed");
    glUseProgram(program);
    time_loc = glGetUniformLocation(program, "t");
    GLuint vao;
    glGenVertexArrays(1, &vao);
    glBindVertexArray(vao);
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    GdkPixbuf *img = gdk_pixbuf_new_from_file(path, NULL);
    if (!img)
        g_error("Cannot load wallpaper");
    GLenum format = gdk_pixbuf_get_has_alpha(img) ? GL_RGBA : GL_RGB;
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, gdk_pixbuf_get_width(img),
                 gdk_pixbuf_get_height(img), 0, format, GL_UNSIGNED_BYTE,
                 gdk_pixbuf_get_pixels(img));
    g_object_unref(img);
}

static gboolean powered(void)
{
    if (!*power_path)
        return TRUE;
    char state[16];
    FILE *file = fopen(power_path, "r");
    if (!file)
        return TRUE;
    gboolean on = fgets(state, sizeof state, file) && !strcmp(state, "On\n");
    fclose(file);
    return on;
}

static gboolean draw(GtkGLArea *widget, GdkGLContext *ctx, gpointer data)
{
    if (!timer || sleeping)
        return TRUE;
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, texture);
    glUniform1f(time_loc, frames / 15.f);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    if (++frames == 1 || frames == 151)
        g_printerr("Frame %u GL error %u\n", frames, glGetError());
    return TRUE;
}

static gboolean tick(gpointer data)
{
    gboolean off = !powered();
    if (off != sleeping) {
        sleeping = off;
        g_printerr("Screen %s frame %u\n", off ? "off" : "on", frames);
    }
    if (!off)
        gtk_gl_area_queue_render(area);
    timer = g_timeout_add(off ? 1000 : 67, tick, NULL);
    return G_SOURCE_REMOVE;
}

static void idle(void *data, struct ext_idle_notification_v1 *event)
{
    if (timer)
        g_source_remove(timer);
    timer = 0;
    g_printerr("Idle frame %u\n", frames);
}

static void resume(void *data, struct ext_idle_notification_v1 *event)
{
    g_printerr("Resume frame %u\n", frames);
    if (!timer)
        tick(NULL);
}

static void bind_idle(void *data, struct wl_registry *registry, uint32_t id,
                      const char *name, uint32_t version)
{
    if (!strcmp(name, "ext_idle_notifier_v1"))
        notifier = wl_registry_bind(registry, id,
                                     &ext_idle_notifier_v1_interface,
                                     MIN(version, 2));
}

static void removed(void *data, struct wl_registry *r, uint32_t id) {}

int main(int argc, char **argv)
{
    gtk_init(&argc, &argv);
    if (argc != 3 || !gtk_layer_is_supported())
        return 1;
    power_path = argv[2];
    GdkDisplay *display = gdk_display_get_default();
    struct wl_display *wl = gdk_wayland_display_get_wl_display(display);
    struct wl_registry *reg = wl_display_get_registry(wl);
    static const struct wl_registry_listener globals = {bind_idle, removed};
    wl_registry_add_listener(reg, &globals, NULL);
    wl_display_roundtrip(wl);
    if (!notifier)
        g_error("Idle notifications unavailable");
    struct wl_seat *seat = gdk_wayland_seat_get_wl_seat(
        gdk_display_get_default_seat(display));
    const guint ms = 300000;
    g_printerr("Idle protocol v%u, timeout %u ms\n",
               ext_idle_notifier_v1_get_version(notifier), ms);
    struct ext_idle_notification_v1 *event =
        ext_idle_notifier_v1_get_version(notifier) >= 2
        ? ext_idle_notifier_v1_get_input_idle_notification(notifier, ms, seat)
        : ext_idle_notifier_v1_get_idle_notification(notifier, ms, seat);
    static const struct ext_idle_notification_v1_listener events = {
        idle, resume
    };
    ext_idle_notification_v1_add_listener(event, &events, NULL);
    GtkWindow *win = GTK_WINDOW(gtk_window_new(GTK_WINDOW_TOPLEVEL));
    gtk_layer_init_for_window(win);
    gtk_layer_set_namespace(win, "nebula");
    gtk_layer_set_layer(win, GTK_LAYER_SHELL_LAYER_BACKGROUND);
    gtk_layer_set_exclusive_zone(win, -1);
    for (int i = 0; i < GTK_LAYER_SHELL_EDGE_ENTRY_NUMBER; i++)
        gtk_layer_set_anchor(win, i, TRUE);
    area = GTK_GL_AREA(gtk_gl_area_new());
    gtk_gl_area_set_auto_render(area, FALSE);
    g_signal_connect(area, "realize", G_CALLBACK(setup), argv[1]);
    g_signal_connect(area, "render", G_CALLBACK(draw), NULL);
    gtk_container_add(GTK_CONTAINER(win), GTK_WIDGET(area));
    g_signal_connect(win, "destroy", G_CALLBACK(gtk_main_quit), NULL);
    gtk_widget_realize(GTK_WIDGET(win));
    cairo_region_t *empty = cairo_region_create();
    gtk_widget_input_shape_combine_region(GTK_WIDGET(win), empty);
    cairo_region_destroy(empty);
    tick(NULL);
    gtk_widget_show_all(GTK_WIDGET(win));
    gtk_main();
}
