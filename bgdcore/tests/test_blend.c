/* SDL_gpu: BLEND_SUBTRACT is destination - source * source alpha, and leaves the destination alpha alone */
#include <stdio.h>
#include <string.h>
#include <SDL.h>
#include <bgdcore/bgdcore.h>
#include <bgdcore/gfx.h>
#include <bgdcore/sdl_interop.h>

static int fails = 0;

/* grays only, so the channel order does not matter. Pixels are 0xRRGGBBAA */
static void check_pixel(bgc_graph * g, int x, int gray, int alpha, const char * what) {
    uint32_t p = ( uint32_t ) bgc_gfx_get_pixel(g, x, 4);
    int c = ( p >> 16 ) & 0xff, a = p & 0xff;
    if (abs(c - gray) > 2 || abs(a - alpha) > 2) {
        printf("FAIL %s: color %d alpha %d, expected %d %d\n", what, c, a, gray, alpha);
        fails++;
    }
}

static bgc_graph * gray_map(int gray, int alpha) {
    bgc_graph * g = bgc_gfx_bitmap_new_syslib(8, 8);
    bgc_gfx_clear_as(g, ( int ) ( ( ( uint32_t ) gray * 0x01010100u ) | ( uint32_t ) alpha ));
    return g;
}

static void put(bgc_graph * dest, bgc_graph * src, int64_t flags, bgc_blendmode mode) {
    bgc_gfx_blit(dest, NULL, 0, 0, flags, 0, 100.0, 100.0, 0, 0, src, NULL, 255, 255, 255, 255, mode, NULL);
}

int main(void) {
    bgc_config cfg;
    memset(&cfg, 0, sizeof cfg);
    cfg.struct_size = sizeof cfg;
    cfg.flags = BGC_INIT_GFX;
    if (bgc_init(&cfg) || bgc_gfx_set_mode(64, 64, 0) < 0) { puts("FAIL no video"); return 1; }
    printf("renderer: %s\n", bgc_gfx_get_renderer());

    bgc_graph * src = gray_map(50, 255);        /* 50, opaque */
    bgc_graph * half = gray_map(100, 128);       /* 100, half transparent */
    bgc_graph * empty = gray_map(255, 0);      /* fully transparent, white underneath */
    bgc_graph * d;

    d = gray_map(200, 255); put(d, src, 0, BGC_BLEND_SUBTRACT);
    check_pixel(d, 4, 150, 255, "opaque source");

    d = gray_map(200, 255); put(d, half, 0, BGC_BLEND_SUBTRACT);
    check_pixel(d, 4, 150, 255, "half transparent source");

    d = gray_map(200, 255); put(d, empty, 0, BGC_BLEND_SUBTRACT);
    check_pixel(d, 4, 200, 255, "transparent source");

    d = gray_map(20, 255); put(d, src, 0, BGC_BLEND_SUBTRACT);
    check_pixel(d, 4, 0, 255, "never below zero");

    d = gray_map(200, 128); put(d, src, 0, BGC_BLEND_SUBTRACT);
    check_pixel(d, 4, 150, 128, "destination alpha kept");

    d = gray_map(200, 255); put(d, src, BGC_B_SBLEND, BGC_BLEND_DISABLED);
    check_pixel(d, 4, 150, 255, "B_SBLEND flag");

    d = gray_map(200, 255);
    bgc_gfx_drawing_blend_mode = BGC_BLEND_SUBTRACT;
    bgc_gfx_drawing_color_r = bgc_gfx_drawing_color_g = bgc_gfx_drawing_color_b = 50;
    bgc_gfx_drawing_color_a = 255;
    bgc_gfx_draw_rectangle_filled(d, NULL, 0, 0, 8, 8);
    check_pixel(d, 4, 150, 255, "filled rectangle");

    d = gray_map(200, 255); put(d, src, 0, BGC_BLEND_ADD);
    check_pixel(d, 4, 250, 255, "ADD unchanged");

    bgc_quit(0);
    printf("%d failures\n", fails);
    return fails ? 1 : 0;
}
