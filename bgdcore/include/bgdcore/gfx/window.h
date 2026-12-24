/*
 * libbgdcore - ventana (WINDOW_*, DESKTOP_GET_SIZE, DISPLAY_GET_ORIENTATION de libmod_gfx). Escrito a mano.
 * Todas devuelven 0 si todavia no hay ventana. Los punteros de salida pueden ser NULL.
 */
#ifndef BGDCORE_GFX_WINDOW_H
#define BGDCORE_GFX_WINDOW_H

#include <stdint.h>
#include <bgdcore/export.h>
#include <SDL_video.h>

BGC_BEGIN_DECLS

BGC_API int bgc_gfx_window_show(void);
BGC_API int bgc_gfx_window_hide(void);
BGC_API int bgc_gfx_window_minimize(void);
BGC_API int bgc_gfx_window_maximize(void);
BGC_API int bgc_gfx_window_restore(void);
BGC_API int bgc_gfx_window_raise(void);
BGC_API int bgc_gfx_window_move(int64_t x, int64_t y);                      /* 0 en pantalla completa */
BGC_API int bgc_gfx_window_get_pos(int64_t *x, int64_t *y);                 /* -1 en pantalla completa */
BGC_API int bgc_gfx_window_get_size(int64_t *w, int64_t *h, int64_t *max_w, int64_t *max_h, int64_t *min_w, int64_t *min_h);
BGC_API int bgc_gfx_desktop_get_size(int64_t *w, int64_t *h);               /* -1 si SDL no lo sabe */
BGC_API int bgc_gfx_display_get_orientation(void);                          /* BGC_ORIENTATION_* */
BGC_API int bgc_gfx_window_set_dpi_aware(void);                             /* solo hace algo en Windows */

/* bgc_gfx_display_get_orientation (BGC_ORIENTATION_*) */
#define BGC_ORIENTATION_UNKNOWN            SDL_ORIENTATION_UNKNOWN
#define BGC_ORIENTATION_LANDSCAPE          SDL_ORIENTATION_LANDSCAPE
#define BGC_ORIENTATION_LANDSCAPE_FLIPPED  SDL_ORIENTATION_LANDSCAPE_FLIPPED
#define BGC_ORIENTATION_PORTRAIT           SDL_ORIENTATION_PORTRAIT
#define BGC_ORIENTATION_PORTRAIT_FLIPPED   SDL_ORIENTATION_PORTRAIT_FLIPPED

BGC_END_DECLS

#endif
