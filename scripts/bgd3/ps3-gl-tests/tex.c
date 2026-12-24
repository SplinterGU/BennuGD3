#define GL3_PROTOTYPES
#include <stdio.h>
#include <unistd.h>
#include <EGL/egl.h>
#include <GL3/gl3.h>
#include <sys/process.h>

SYS_PROCESS_PARAM(1001, 0x100000);

static const char *vs = "#version 130\nin vec2 pos; in vec2 uv; out vec2 t; void main(){ t = uv; gl_Position = vec4(pos,0.0,1.0); }";
static const char *fs = "#version 130\nin vec2 t; uniform sampler2D tex; void main(){ gl_FragColor = texture2D(tex, t); }";

/* quad x0..x1, y0..y1 in clip coordinates, the whole texture */
static void quad(GLuint vbo, float x0, float y0, float x1, float y1) {
    float v[16] = { x0, y0, 0, 0,  x1, y0, 1, 0,  x0, y1, 0, 1,  x1, y1, 1, 1 };
    glBufferData(GL_ARRAY_BUFFER, sizeof(v), v, GL_STREAM_DRAW);
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
}

static GLuint texture(GLenum internal, GLenum format, const unsigned char *data) {
    GLuint t;
    glGenTextures(1, &t);
    glBindTexture(GL_TEXTURE_2D, t);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexImage2D(GL_TEXTURE_2D, 0, internal, 64, 64, 0, format, GL_UNSIGNED_BYTE, data);
    return t;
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

    GLuint p = glCreateProgram(), v = glCreateShader(GL_VERTEX_SHADER), f = glCreateShader(GL_FRAGMENT_SHADER), vao, vbo;
    glShaderSource(v, 1, &vs, 0); glCompileShader(v); glAttachShader(p, v);
    glShaderSource(f, 1, &fs, 0); glCompileShader(f); glAttachShader(p, f);
    glBindAttribLocation(p, 0, "pos"); glBindAttribLocation(p, 1, "uv");
    glLinkProgram(p); glUseProgram(p);
    glUniform1i(glGetUniformLocation(p, "tex"), 0);
    glGenVertexArrays(1, &vao); glBindVertexArray(vao);
    glGenBuffers(1, &vbo); glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, 64, 0, GL_STREAM_DRAW);
    glVertexAttribPointer(0, 2, GL_FLOAT, 0, 16, 0); glVertexAttribPointer(1, 2, GL_FLOAT, 0, 16, (void *)8);
    glEnableVertexAttribArray(0); glEnableVertexAttribArray(1);

    /* gold, its first rows (t = 0) white */
    static unsigned char rgba[64 * 64 * 4], rgb[64 * 64 * 3];
    for (int i = 0; i < 64 * 64; i++) {
        int top = i < 64 * 16;
        rgba[i*4] = rgb[i*3] = top ? 255 : 220;
        rgba[i*4+1] = rgb[i*3+1] = top ? 255 : 180;
        rgba[i*4+2] = rgb[i*3+2] = top ? 255 : 40;
        rgba[i*4+3] = 255;
    }
    GLuint up4 = texture(GL_RGBA8, GL_RGBA, rgba), up3 = texture(GL_RGB8, GL_RGB, rgb);
    GLuint rt[2] = { texture(GL_RGBA8, GL_RGBA, 0), texture(GL_RGB8, GL_RGB, 0) }, fbo[2];
    glGenFramebuffers(2, fbo);
    for (int i = 0; i < 2; i++) {
        glBindFramebuffer(GL_FRAMEBUFFER, fbo[i]);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, rt[i], 0);
    }

    for (int frame = 0; frame < 1200; frame++) {
        /* into the textures: gold background, the upload drawn in the quadrant x<0, y<0 */
        for (int i = 0; i < 2; i++) {
            glBindFramebuffer(GL_FRAMEBUFFER, fbo[i]);
            glViewport(0, 0, 64, 64);
            glClearColor(220 / 255.0f, 180 / 255.0f, 40 / 255.0f, 1.0f);
            glClear(GL_COLOR_BUFFER_BIT);
            glBindTexture(GL_TEXTURE_2D, i ? up3 : up4);
            quad(vbo, -1, -1, 0, 0);
            quad(vbo, 5, 5, 6, 6);   /* off screen: paints nothing */
        }
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        glViewport(0, 0, 1280, 720);
        glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        const GLuint show[4] = { up4, up3, rt[0], rt[1] };
        for (int i = 0; i < 4; i++) {
            glBindTexture(GL_TEXTURE_2D, show[i]);
            quad(vbo, -0.95f + i * 0.5f, -0.3f, -0.55f + i * 0.5f, 0.3f);
        }
        eglSwapBuffers(d, s);
        if (frame == 10 || frame == 25) {
            /* row 2 of the texture: white where the quad was drawn, gold if only the clear arrived */
            unsigned char px[4];
            glBindFramebuffer(GL_FRAMEBUFFER, fbo[0]);
            GLsync fence = glFenceSync(GL_SYNC_GPU_COMMANDS_COMPLETE, 0);
            printf("probe: wait %x\n", glClientWaitSync(fence, GL_SYNC_FLUSH_COMMANDS_BIT, 1000000000ull));
            glReadPixels(10, 2, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, px);
            printf("probe: readback frame %d: %d %d %d %d\n", frame, px[0], px[1], px[2], px[3]);
        }
        usleep(16000);
        if (frame == 30) { printf("probe: ready, error %x\n", glGetError()); fflush(stdout); }
    }
    return 0;
}
