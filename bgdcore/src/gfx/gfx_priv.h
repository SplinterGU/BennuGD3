/* libbgdcore - gfx: utilidades privadas que en BGD2 venian del runtime (fmath.h, xstrings.h, depurador). No instalar. */
#ifndef BGC_GFX_PRIV_H
#define BGC_GFX_PRIV_H

#include <stdio.h>
#include <stdint.h>
#include <bgdcore/sdl_interop.h>

#ifndef MIN
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#endif
#ifndef MAX
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#endif
#ifndef ABS
#define ABS(x)    (((x) < 0) ? -(x) : (x))
#endif

/* titulo por defecto de la ventana, resolvedor de strings y "congelar" (ver bgdcore/gfx/state.h) */
extern const char *bgc__gfx_app_title;
extern bgc_gfx_string_fn bgc__gfx_string_resolver;
extern bgc_gfx_hold_fn   bgc__gfx_hold_cb;
extern int               bgc__gfx_verbose;
extern int               bgc__gfx_software;

static inline int bgc__gfx_hold(void) { return bgc_system_paused() || (bgc__gfx_hold_cb && bgc__gfx_hold_cb()); }
static inline const char *bgc__gfx_string_get(int64_t id) { return bgc__gfx_string_resolver ? bgc__gfx_string_resolver(id) : ""; }

/* BGD2: _string_ntoa/_string_utoa/_string_ptoa (xstrings.c) */
static inline void bgc__gfx_ntoa(char *p, int64_t n)  { snprintf(p, 24, "%lld", (long long)n); }
static inline void bgc__gfx_utoa(char *p, uint64_t n) { snprintf(p, 24, "%llu", (unsigned long long)n); }
static inline void bgc__gfx_ptoa(char *p, void *ptr)  { snprintf(p, 24, "%016llX", (unsigned long long)(uintptr_t)ptr); }

#ifdef BGC_GFX_SDL_GPU
extern GPU_Target * bgc_gfx_window_target;      /* not NULL while drawing into the logical-size texture */
void bgc_gfx_present( void );
#endif

#ifdef BGC_GFX_SDL_RENDERER
extern SDL_Texture * bgc_gfx_screen_texture;    /* not NULL while drawing into the logical-size texture */
void bgc_gfx_target_screen( void );             /* draw on the screen again, after drawing into a graph */
void bgc_gfx_present( void );
#endif

/* Destroyed drawings and render objects that are kept to be used again, of each kind. None with the address sanitizer, so
   that it can still see an access to a destroyed one */
#ifdef __SANITIZE_ADDRESS__
#define BGC_OBJECTS_KEPT 0
#else
#define BGC_OBJECTS_KEPT 8192
#endif

#endif
