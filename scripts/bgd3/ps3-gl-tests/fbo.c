#define GL3_PROTOTYPES
#include <stdio.h>
#include <string.h>
#include <EGL/egl.h>
#include <GL3/gl3.h>
#include <sys/process.h>

SYS_PROCESS_PARAM(1001, 0x100000);

static unsigned char px[64 * 64 * 4];

static void show(const char *what) {
    memset(px, 0x77, sizeof(px));
    glReadPixels(0, 0, 64, 64, GL_RGBA, GL_UNSIGNED_BYTE, px);
    int a = (10 * 64 + 10) * 4, b = (50 * 64 + 50) * 4;
    printf("probe: %-22s err %x  (10,10) %d %d %d %d  (50,50) %d %d %d %d\n", what, glGetError(),
           px[a], px[a + 1], px[a + 2], px[a + 3], px[b], px[b + 1], px[b + 2], px[b + 3]);
    fflush(stdout);
}

static GLuint target(GLenum internal, GLenum format) {
    GLuint t, f;
    glGenTextures(1, &t);
    glBindTexture(GL_TEXTURE_2D, t);
    glTexImage2D(GL_TEXTURE_2D, 0, internal, 64, 64, 0, format, GL_UNSIGNED_BYTE, 0);
    glGenFramebuffers(1, &f);
    glBindFramebuffer(GL_FRAMEBUFFER, f);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, t, 0);
    printf("probe: texture %u fbo %u\n", t, f);
    printf("probe: status %x\n", glCheckFramebufferStatus(GL_FRAMEBUFFER));
    return f;
}

int main(void) {
    static const EGLint attribs[] = { EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8, EGL_ALPHA_SIZE, 8, EGL_DEPTH_SIZE, 16, EGL_NONE };
    EGLDisplay d = eglGetDisplay(EGL_DEFAULT_DISPLAY);
    EGLConfig c; EGLint n;
    eglInitialize(d, 0, 0);
    eglChooseConfig(d, attribs, &c, 1, &n);
    EGLSurface s = eglCreateWindowSurface(d, c, 0, 0);
    EGLContext x = eglCreateContext(d, c, 0, 0);
    eglMakeCurrent(d, s, s, x);

    glViewport(0, 0, 1280, 720);
    glClearColor(0.2f, 0.4f, 0.6f, 0.8f);      /* 51 102 153 204 */
    glClear(GL_COLOR_BUFFER_BIT);
    show("screen clear");
    glClearColor(1.0f, 0.0f, 0.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    show("screen clear red");
    glClearColor(0.0f, 1.0f, 0.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    show("screen clear green");
    glClearColor(0.2f, 0.4f, 0.6f, 0.8f);

    const GLenum in[2] = { GL_RGBA8, GL_RGB8 }, fm[2] = { GL_RGBA, GL_RGB };
    for (int i = 0; i < 2; i++) {
        printf("probe: --- %s texture\n", i ? "RGB" : "RGBA");
        target(in[i], fm[i]);
        glClear(GL_COLOR_BUFFER_BIT);
        show("clear, no viewport");
        glViewport(0, 0, 64, 64);
        glClear(GL_COLOR_BUFFER_BIT);
        show("clear, viewport");
        glEnable(GL_SCISSOR_TEST);
        glScissor(0, 0, 32, 32);
        glClearColor(1.0f, 0.0f, 0.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        show("red in scissor");
        glDisable(GL_SCISSOR_TEST);
        glClearColor(0.0f, 1.0f, 0.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        show("green, scissor off");
        glClearColor(0.2f, 0.4f, 0.6f, 0.8f);
    }

    /* upload known texels and read them back through a framebuffer */
    static unsigned char texels[64 * 64 * 4];
    for (int i = 0; i < 64 * 64; i++) { texels[i*4] = 10; texels[i*4+1] = 20; texels[i*4+2] = 30; texels[i*4+3] = 40; }
    GLuint f = target(GL_RGBA8, GL_RGBA);
    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 64, 64, GL_RGBA, GL_UNSIGNED_BYTE, texels);
    glBindFramebuffer(GL_FRAMEBUFFER, f);
    show("upload 10 20 30 40");
    GLuint other = target(GL_RGBA8, GL_RGBA);
    const float colors[3][3] = { { 1, 0, 0 }, { 0, 1, 0 }, { 0, 0, 1 } };
    for (int i = 0; i < 3; i++) {
        glBindFramebuffer(GL_FRAMEBUFFER, other);
        glClear(GL_COLOR_BUFFER_BIT);
        glBindFramebuffer(GL_FRAMEBUFFER, f);
        glViewport(0, 0, 64, 64);
        glClearColor(colors[i][0], colors[i][1], colors[i][2], 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        eglSwapBuffers(d, s);
        show("after switch and swap");
    }
    printf("probe: done\n");
    return 0;
}
