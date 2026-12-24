#include <stdio.h>
#include <unistd.h>
#include <SDL.h>
#include <SDL_gpu.h>
#include <sys/process.h>

SYS_PROCESS_PARAM(1001, 0x100000);

#define STEP(...) do { printf("probe: " __VA_ARGS__); printf("\n"); fflush(stdout); } while (0)

static void errors(const char *where) {
    GPU_ErrorObject e;
    while ((e = GPU_PopErrorCode()).error != GPU_ERROR_NONE) STEP("error %s: %s %s", where, e.function, e.details);
}

static int white_pixels(SDL_Surface *c) {
    int x, y, n = 0;
    for (y = 0; y < c->h; y++) for (x = 0; x < c->w; x++) { Uint8 *p = (Uint8 *)c->pixels + y * c->pitch + x * 3; n += p[0] == 255 && p[1] == 255 && p[2] == 255; }
    return n;
}

int main(int argc, char **argv) {
    int i;
    SDL_SetHint("PS3_VIDEO_OPENGL", "1");
    STEP("sdl init %d", SDL_Init(SDL_INIT_VIDEO | SDL_INIT_JOYSTICK));
    GPU_Target *screen = GPU_Init(1280, 720, GPU_DEFAULT_INIT_FLAGS);
    STEP("gpu init %d", screen != NULL);
    errors("init");
    if (!screen) return 1;
    STEP("renderer %s %d.%d shaders %d", GPU_GetCurrentRenderer()->id.name, GPU_GetCurrentRenderer()->id.major_version,
         GPU_GetCurrentRenderer()->id.minor_version, GPU_IsFeatureEnabled(GPU_FEATURE_BASIC_SHADERS));

    SDL_Surface *s = SDL_CreateRGBSurfaceWithFormat(0, 64, 64, 32, SDL_PIXELFORMAT_RGBA32);
    SDL_FillRect(s, NULL, SDL_MapRGBA(s->format, 220, 180, 40, 255));
    STEP("surface bytes %d %d %d %d masks %x %x %x %x", ((Uint8*)s->pixels)[0], ((Uint8*)s->pixels)[1], ((Uint8*)s->pixels)[2], ((Uint8*)s->pixels)[3], s->format->Rmask, s->format->Gmask, s->format->Bmask, s->format->Amask);
    GPU_Image *sprite = GPU_CopyImageFromSurface(s);
    STEP("sprite %d", sprite != NULL);

    GPU_Image *logical = GPU_CreateImage(320, 240, GPU_FORMAT_RGB);
    GPU_Target *t = GPU_LoadTarget(logical);
    GPU_SetImageFilter(logical, GPU_FILTER_NEAREST);
    GPU_SetSnapMode(logical, GPU_SNAP_NONE);
    GPU_SetBlending(logical, GPU_FALSE);
    STEP("target %d", t != NULL);
    errors("create");

    for (i = 0; i < 900; i++) {
        SDL_Color back = { 30, 60, 90, 255 }, white = { 255, 255, 255, 255 };
        GPU_ClearColor(t, back);
        GPU_Blit(sprite, NULL, t, 40, 40);
        GPU_Blit(sprite, NULL, t, 200, 180);
        GPU_Circle(t, 160, 120, 40, white);
        if (i == 5) {
            SDL_Surface *c = GPU_CopySurfaceFromImage(logical);
            if (c) {
                Uint8 r, g, b, a;
                int k, at[4][2] = { { 40, 40 }, { 5, 5 }, { 200, 180 }, { 200, 60 } };
                for (k = 0; k < 4; k++) {
                    Uint8 *p = (Uint8 *)c->pixels + at[k][1] * c->pitch + at[k][0] * c->format->BytesPerPixel;
                    SDL_GetRGBA(c->format->BytesPerPixel == 3 ? (Uint32)((p[0] << 16) | (p[1] << 8) | p[2]) : *(Uint32 *)p,
                                c->format, &r, &g, &b, &a);
                    STEP("pixel %d,%d = %d,%d,%d", at[k][0], at[k][1], r, g, b);
                }
                STEP("read %dx%d bpp %d pitch %d", c->w, c->h, c->format->BytesPerPixel, c->pitch);
                FILE *f = fopen("/dev_hdd0/tmp/rsx.raw", "wb");
                if (f) { fwrite(c->pixels, 1, c->pitch * c->h, f); fclose(f); STEP("dumped"); }
            } else STEP("read failed");
            errors("read");
        }
        GPU_Rect dst = GPU_MakeRect(160, 0, 960, 720);
        GPU_Clear(screen);
        GPU_BlitRect(logical, NULL, screen, &dst);
        GPU_Flip(screen);
        usleep(16000);
        if (i == 8 || i == 40) {
            /* late read: the image was drawn to and then shown, several frames ago */
            SDL_Surface *c = GPU_CopySurfaceFromImage(logical);
            Uint8 *a = (Uint8 *)c->pixels + 40 * c->pitch + 40 * 3, *b = (Uint8 *)c->pixels + 180 * c->pitch + 200 * 3;
            STEP("late read %d: (40,40) %d,%d,%d  (200,180) %d,%d,%d  white pixels %d", i, a[0], a[1], a[2], b[0], b[1], b[2], white_pixels(c));
            SDL_FreeSurface(c);
        }
        if (i == 6) errors("frame");
    }
    STEP("done");
    GPU_Quit();
    return 0;
}
