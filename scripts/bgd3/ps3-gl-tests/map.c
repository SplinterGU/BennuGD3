/* Overlapping sprites with transparent borders: in an FBO as one batch, flushed one by one, and straight to the screen */
#include <stdio.h>
#include <unistd.h>
#include <SDL.h>
#include <SDL_gpu.h>
#include <sys/process.h>
SYS_PROCESS_PARAM(1001, 0x100000);
#define STEP(...) do { printf("probe: " __VA_ARGS__); printf("\n"); fflush(stdout); } while (0)

static void row(GPU_Image *s, GPU_Target *t, int y, int flush) {
    int i;
    for (i = 0; i < 3; i++) {
        GPU_Blit(s, NULL, t, 60 + i * 40, y);
        if (flush) GPU_FlushBlitBuffer();
    }
}

int main(void) {
    int i, x, y;
    SDL_SetHint("PS3_VIDEO_OPENGL", "1");
    SDL_Init(SDL_INIT_VIDEO | SDL_INIT_JOYSTICK);
    GPU_Target *screen = GPU_Init(1280, 720, GPU_DEFAULT_INIT_FLAGS);
    STEP("gpu init %d", screen != NULL);
    if (!screen) return 1;
    GPU_Image *m[2];
    int k;
    SDL_Color blue = { 30, 60, 160, 255 }, yellow = { 255, 200, 40, 255 };
    for (k = 0; k < 2; k++) {
        m[k] = GPU_CreateImage(48, 48, GPU_FORMAT_RGBA);
        GPU_SetSnapMode(m[k], GPU_SNAP_NONE);
        GPU_LoadTarget(m[k]);
        if (k == 1) GPU_ClearRGBA(m[k]->target, 0, 0, 0, 0);
        GPU_CircleFilled(m[k]->target, 24, 24, 23, yellow);
        GPU_FlushBlitBuffer();
        SDL_Surface *c = GPU_CopySurfaceFromImage(m[k]);
        if (c) {
            Uint8 *p = (Uint8 *)c->pixels, *q = p + 24 * c->pitch + 24 * 4;
            STEP("map %d bytes: corner %d %d %d %d  centre %d %d %d %d", k, p[0], p[1], p[2], p[3], q[0], q[1], q[2], q[3]);
        }
    }
    for (i = 0; i < 2400; i++) {
        GPU_ClearColor(screen, blue);
        for (k = 0; k < 2; k++) GPU_BlitScale(m[k], NULL, screen, 200 + k * 400, 200, 4, 4);
        GPU_Flip(screen);
        usleep(16000);
        if (i == 10) STEP("late read 40");
    }
    return 0;
}
