#include <epoxy/gl.h>
#include <gdk-pixbuf/gdk-pixbuf.h>
#include "cloud.h"

static GLint time_loc;
static GLuint texture;

unsigned cloud_fps(void)
{
    const char *value = g_getenv("NEBULA_FPS");
    guint64 fps;
    if (!value)
        return 30;
    if (g_ascii_string_to_unsigned(value, 10, 1, 240, &fps, NULL))
        return fps;
    g_warning("NEBULA_FPS must be within 1..240, using 30");
    return 30;
}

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

void cloud_init(const char *path)
{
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

void cloud_draw(float seconds)
{
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, texture);
    glUniform1f(time_loc, seconds);
    glDrawArrays(GL_TRIANGLES, 0, 3);
}
