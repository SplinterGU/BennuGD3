/*
 * Funciones para tocar el estado global de gfx (scroll, textos nuevos, fondo, ventana) sin escribir en `bgc_gfx_state.*` a mano.
 * Son OPCIONALES: bgc_gfx_state (state.h) sigue siendo publico y se puede escribir directamente; estas funciones solo lo hacen
 * con los nombres y las comprobaciones de rango ya resueltos. Un indice o valor fuera de rango se ignora (los `set`) o devuelve -1 (los `get`).
 */
#ifndef BGDCORE_GFX_STATE_ACCESS_H
#define BGDCORE_GFX_STATE_ACCESS_H

#include <stdint.h>
#include <bgdcore/export.h>

BGC_BEGIN_DECLS

/* ---- scroll[n] (n = 0 .. BGC_MAX_SCROLLS-1); el scroll en si se crea con bgc_gfx_scroll_start ---- */
BGC_API void bgc_gfx_scroll_set_pos(int64_t n, double x0, double y0);               /* scroll[n].x0, y0 */
BGC_API int  bgc_gfx_scroll_get_pos(int64_t n, double *x0, double *y0);             /* -1 si n no es valido */
BGC_API void bgc_gfx_scroll_set_camera(int64_t n, int64_t instance_id);             /* proceso que sigue (0 = ninguno) */
BGC_API void bgc_gfx_scroll_set_ratio(int64_t n, double ratio);                     /* velocidad relativa del fondo (0 = igual que el primer plano) */
BGC_API void bgc_gfx_scroll_set_speed(int64_t n, double speed);                     /* tope de velocidad de la camara (0 = sin tope) */
BGC_API void bgc_gfx_scroll_set_z(int64_t n, int64_t z);
BGC_API void bgc_gfx_scroll_set_follow(int64_t n, int64_t other);                   /* este scroll copia la posicion de `other` (-1 = ninguno) */
BGC_API void bgc_gfx_scroll_set_camera_regions(int64_t n, int64_t region1, int64_t region2);  /* zonas de la camara (-1 = ninguna) */

/* ---- valores por defecto de los textos nuevos (text.*) ---- */
BGC_API void bgc_gfx_text_set_default_color(uint8_t r, uint8_t g, uint8_t b);
BGC_API void bgc_gfx_text_set_default_alpha(uint8_t alpha);
BGC_API void bgc_gfx_text_set_default_z(int64_t z);
BGC_API void bgc_gfx_text_set_default_region(int64_t region);                       /* -1 = toda la pantalla */

/* ---- fondo (background.*) ---- */
BGC_API void bgc_gfx_background_set_graph(int64_t file, int64_t graph);             /* graph 0 = sin fondo */
BGC_API void bgc_gfx_background_set_color(uint8_t r, uint8_t g, uint8_t b);
BGC_API void bgc_gfx_background_set_flags(int64_t flags);

/* ---- ventana (wm_info.*) ---- */
BGC_API int  bgc_gfx_wm_exit_requested(void);        /* 1 si se cerro la ventana (BGC_EVENT_QUIT) */
BGC_API void bgc_gfx_wm_request_exit(void);          /* como cerrar la ventana: el programa lo ve en wm_info.exit_status */
BGC_API void bgc_gfx_wm_clear_exit(void);            /* anula una peticion de salida */
BGC_API int  bgc_gfx_wm_is_focused(void);
BGC_API int  bgc_gfx_wm_is_visible(void);            /* 0 si esta minimizada */

BGC_END_DECLS

#endif
