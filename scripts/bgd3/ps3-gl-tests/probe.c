#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <unistd.h>
#include <EGL/egl.h>
#define GL3_PROTOTYPES
#include <GL3/gl3.h>
#include <sys/process.h>

SYS_PROCESS_PARAM(1001, 0x100000);

#define STEP(...) do { printf("probe: " __VA_ARGS__); printf("\n"); fflush(stdout); } while (0)

static const char *vs = "#version 130\nin vec2 pos;\nvoid main() { gl_Position = vec4(pos, 0.0, 1.0); }\n";
static const char *fs = "#version 130\nuniform vec4 color;\nout vec4 frag;\nvoid main() { frag = color; }\n";

int main(void) {
    EGLDisplay dpy;
    EGLConfig config;
    EGLint n = 0, w = 0, h = 0, i;
    STEP("start");
    dpy = eglGetDisplay(EGL_DEFAULT_DISPLAY);
    STEP("display %d", dpy != EGL_NO_DISPLAY);
    STEP("initialize %d", (int)eglInitialize(dpy, NULL, NULL));
    EGLint attribs[] = { EGL_RED_SIZE, 8, EGL_BLUE_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_ALPHA_SIZE, 8, EGL_DEPTH_SIZE, 16, EGL_NONE };
    STEP("config %d", (int)eglChooseConfig(dpy, attribs, &config, 1, &n));
    EGLSurface surface = eglCreateWindowSurface(dpy, config, 0, 0);
    eglQuerySurface(dpy, surface, EGL_WIDTH, &w);
    eglQuerySurface(dpy, surface, EGL_HEIGHT, &h);
    STEP("surface %dx%d", (int)w, (int)h);
    EGLContext ctx = eglCreateContext(dpy, config, 0, 0);
    STEP("context %d", ctx != EGL_NO_CONTEXT);
    STEP("current %d", (int)eglMakeCurrent(dpy, surface, surface, ctx));

    glViewport(0, 0, w, h);
    for (i = 0; i < 60; i++) {
        glClearColor(0.1f, 0.2f, 0.4f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        eglSwapBuffers(dpy, surface);
    }
    STEP("60 clears, error %x", glGetError());

    GLuint v = glCreateShader(GL_VERTEX_SHADER), f = glCreateShader(GL_FRAGMENT_SHADER), p = glCreateProgram();
    GLint ok = 0;
    char log[512] = "";
    STEP("shader objects");
    glShaderSource(v, 1, &vs, NULL);
    glCompileShader(v);
    glGetShaderiv(v, GL_COMPILE_STATUS, &ok);
    glGetShaderInfoLog(v, sizeof log, NULL, log);
    STEP("vertex %d %s", ok, log);
    glShaderSource(f, 1, &fs, NULL);
    glCompileShader(f);
    glGetShaderiv(f, GL_COMPILE_STATUS, &ok);
    STEP("fragment %d", ok);
    glAttachShader(p, v);
    glAttachShader(p, f);
    glBindAttribLocation(p, 0, "pos");
    glLinkProgram(p);
    glGetProgramiv(p, GL_LINK_STATUS, &ok);
    STEP("link %d", ok);
    glUseProgram(p);
    glUniform4f(glGetUniformLocation(p, "color"), 0.9f, 0.7f, 0.2f, 1.0f);

    static const float tri[] = { -0.5f, -0.5f, 0.5f, -0.5f, 0.0f, 0.6f };
    GLuint vao, vbo;
    glGenVertexArrays(1, &vao);
    glBindVertexArray(vao);
    glGenBuffers(1, &vbo);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof tri, tri, GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, 0);
    STEP("buffers, error %x", glGetError());

    for (i = 0; i < 1800; i++) {                     /* about 30 seconds, turning, so it can be seen */
        float c = cosf(i * 0.03f), s = sinf(i * 0.03f), turned[6];
        int k;
        for (k = 0; k < 6; k += 2) {
            turned[k] = tri[k] * c - tri[k + 1] * s;
            turned[k + 1] = tri[k] * s + tri[k + 1] * c;
        }
        glBufferData(GL_ARRAY_BUFFER, sizeof turned, turned, GL_STATIC_DRAW);
        glClear(GL_COLOR_BUFFER_BIT);
        glDrawArrays(GL_TRIANGLES, 0, 3);
        eglSwapBuffers(dpy, surface);
        usleep(16000);
        if (i == 0) STEP("first triangle frame");
    }
    STEP("done, error %x", glGetError());
    return 0;
}
