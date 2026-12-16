#include <epoxy/egl.h>
#include <epoxy/gl.h>
#include <glib.h>
#include "cloud.h"
#include <wayland-egl.h>
#include "layer.h"

static struct wl_compositor *compositor;
static struct zwlr_layer_shell_v1 *shell;
static struct wl_egl_window *window;
static uint32_t width, height;
static gboolean closed;

static void bind_global(void *data, struct wl_registry *reg, uint32_t id,
                        const char *name, uint32_t version)
{
    if (!strcmp(name, "wl_compositor"))
        compositor = wl_registry_bind(reg, id, &wl_compositor_interface, 1);
    if (!strcmp(name, "zwlr_layer_shell_v1"))
        shell = wl_registry_bind(reg, id, &zwlr_layer_shell_v1_interface, 1);
}

static void removed(void *data, struct wl_registry *reg, uint32_t id) {}

static void configure(void *data, struct zwlr_layer_surface_v1 *layer,
                      uint32_t serial, uint32_t w, uint32_t h)
{
    zwlr_layer_surface_v1_ack_configure(layer, serial);
    width = w;
    height = h;
    if (window)
        wl_egl_window_resize(window, w, h, 0, 0);
}

static void close_layer(void *data, struct zwlr_layer_surface_v1 *layer)
{
    closed = TRUE;
}

int main(int argc, char **argv)
{
    if (argc != 2 || !getenv("WAYLAND_SOCKET"))
        return 1;
    struct wl_display *wl = wl_display_connect(NULL);
    if (!wl)
        return 1;
    struct wl_registry *reg = wl_display_get_registry(wl);
    const struct wl_registry_listener globals = {bind_global, removed};
    wl_registry_add_listener(reg, &globals, NULL);
    if (wl_display_roundtrip(wl) < 0 || !compositor || !shell)
        return 1;
    struct wl_surface *surface = wl_compositor_create_surface(compositor);
    struct zwlr_layer_surface_v1 *layer = zwlr_layer_shell_v1_get_layer_surface(
        shell, surface, NULL, ZWLR_LAYER_SHELL_V1_LAYER_BACKGROUND, "nebula");
    const struct zwlr_layer_surface_v1_listener events = {
        configure, close_layer
    };
    zwlr_layer_surface_v1_add_listener(layer, &events, NULL);
    zwlr_layer_surface_v1_set_anchor(layer, 15); // All four edges.
    zwlr_layer_surface_v1_set_exclusive_zone(layer, -1);
    wl_surface_commit(surface);
    while (!width || !height) {
        if (closed || wl_display_dispatch(wl) < 0)
            return 1;
    }

    EGLDisplay display = eglGetDisplay((EGLNativeDisplayType)wl);
    EGLConfig config;
    EGLint count;
    const EGLint attrs[] = {
        EGL_SURFACE_TYPE, EGL_WINDOW_BIT,
        EGL_RENDERABLE_TYPE, EGL_OPENGL_BIT,
        EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8, EGL_NONE
    };
    if (!eglInitialize(display, NULL, NULL) || !eglBindAPI(EGL_OPENGL_API)
        || !eglChooseConfig(display, attrs, &config, 1, &count) || !count)
        g_error("EGL initialization failed (%x)", eglGetError());

    window = wl_egl_window_create(surface, width, height);
    if (!window)
        g_error("Cannot create Wayland EGL window");
    EGLSurface target = eglCreateWindowSurface(display, config,
        (EGLNativeWindowType)window, NULL);
    if (target == EGL_NO_SURFACE)
        g_error("EGL surface failed (%x)", eglGetError());
    EGLContext ctx = eglCreateContext(display, config, EGL_NO_CONTEXT, NULL);
    if (ctx == EGL_NO_CONTEXT)
        g_error("EGL context creation failed (%x)", eglGetError());
    if (!eglMakeCurrent(display, target, target, ctx))
        g_error("EGL context failed (%x)", eglGetError());
    cloud_init(argv[1]);
    const gint64 interval = G_USEC_PER_SEC / cloud_fps();
    gint64 start = g_get_monotonic_time();
    while (wl_display_roundtrip(wl) >= 0 && !closed) {
        gint64 now = g_get_monotonic_time();
        glViewport(0, 0, width, height);
        cloud_draw((now - start) / 1e6f);
        if (!eglSwapBuffers(display, target))
            return 1;
        gint64 delay = now + interval - g_get_monotonic_time();
        if (delay > 0)
            g_usleep(delay);
    }
    return 0;
}
