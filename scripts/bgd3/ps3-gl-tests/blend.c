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
    SDL_Surface *sf = SDL_CreateRGBSurfaceWithFormat(0, 64, 64, 32, SDL_PIXELFORMAT_RGBA32);
    for (y = 0; y < 64; y++) for (x = 0; x < 64; x++)
        ((Uint32 *)((Uint8 *)sf->pixels + y * sf->pitch))[x] = (x - 32) * (x - 32) + (y - 32) * (y - 32) < 900
            ? SDL_MapRGBA(sf->format, 220, 180, x < 32 ? 40 : 200, 255) : SDL_MapRGBA(sf->format, 0, 0, 0, 0);
    GPU_Image *s = GPU_CopyImageFromSurface(sf);
    GPU_Image *logical = GPU_CreateImage(320, 240, GPU_FORMAT_RGB);
    GPU_Target *t = GPU_LoadTarget(logical);
    GPU_SetImageFilter(logical, GPU_FILTER_NEAREST);
    GPU_SetSnapMode(logical, GPU_SNAP_NONE);
    GPU_SetBlending(logical, GPU_FALSE);
    GPU_Image *la = GPU_CreateImage(320, 240, GPU_FORMAT_RGBA);
    GPU_Target *ta = GPU_LoadTarget(la);
    GPU_SetImageFilter(la, GPU_FILTER_NEAREST);
    GPU_SetSnapMode(la, GPU_SNAP_NONE);
    GPU_SetBlending(la, GPU_FALSE);
    for (i = 0; i < 2400; i++) {
        SDL_Color back = { 30, 60, 160, 255 };
        GPU_Rect dst = GPU_MakeRect(0, 0, 640, 480);
        GPU_ClearColor(t, back);
        row(s, t, 60, 0);          /* left half, top: one batch in the FBO */
        row(s, t, 160, 1);         /* left half, bottom: one draw per sprite in the FBO */
        GPU_ClearColor(screen, back);
        GPU_BlitRect(logical, NULL, screen, &dst);
        for (x = 0; x < 3; x++) GPU_BlitScale(s, NULL, screen, 800 + x * 80, 120, 2, 2);   /* right: straight to screen */
        {
            GPU_Rect d2 = GPU_MakeRect(640, 240, 640, 480);
            GPU_ClearColor(ta, back);
            row(s, ta, 60, 0);     /* right half, bottom: one batch in an RGBA FBO */
            GPU_BlitRect(la, NULL, screen, &d2);
        }
        GPU_Flip(screen);
        usleep(16000);
        if (i == 10) STEP("late read 40");
    }
    return 0;
}
