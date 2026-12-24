/*
 * libbgdcore - gfx: estado global, componente de render y vida del modulo.
 * Sustituye a libbggfx/libbggfx.c de BGD2 (module_initialize/finalize, handler_hooks e instance_create/destroy_hook) y a
 * las tablas globals_fixup/locals_fixup: el estado vive en estructuras del core.
 */
#include <stdlib.h>
#include <string.h>
#include <bgdcore/gfx.h>
#include <SDL_image.h>
#include "gfx_priv.h"
#include "cursor_priv.h"
#include "../internal.h"

static bgc_gfx_state_s own_state;
bgc_gfx_state_s    *bgc_gfx_state_ptr = &own_state;

void bgc_gfx_state_bind(void *external) { bgc_gfx_state_ptr = external ? (bgc_gfx_state_s *)external : &own_state; }
const char        *bgc__gfx_app_title = "BennuGD";
bgc_gfx_string_fn  bgc__gfx_string_resolver = NULL;
bgc_gfx_hold_fn    bgc__gfx_hold_cb = NULL;
int                bgc__gfx_verbose = 0;
int                bgc__gfx_software = 0;

static int g_initialized = 0;

void bgc_gfx_set_string_resolver(bgc_gfx_string_fn fn) { bgc__gfx_string_resolver = fn; }
void bgc_gfx_set_hold_callback(bgc_gfx_hold_fn fn)     { bgc__gfx_hold_cb = fn; }
void bgc_gfx_set_app_title(const char *title) {
    const char *before = bgc__gfx_app_title;
    bgc__gfx_app_title = title ? title : "BennuGD";
    if (bgc_gfx_apptitle == before) {              /* ya inicializado y sin titulo propio (bgc_gfx_set_caption): aplicarlo */
        bgc_gfx_apptitle = (char *)bgc__gfx_app_title;
        if (bgc_gfx_gWindow) SDL_SetWindowTitle(bgc_gfx_gWindow, bgc_gfx_apptitle);
    }
}
void bgc_gfx_set_verbose(int on)                       { bgc__gfx_verbose = on; }
void bgc_gfx_set_software(int on)                      { bgc__gfx_software = on; }

/* ---- valores por defecto: los que declaraba el DCB (libbggfx_exports.h) ---- */

static void custom_blend_reset(bgc_custom_blendmode *c) { memset(c, 0, sizeof *c); }

void bgc_gfx_state_reset(void) {
    int i;
    memset(&bgc_gfx_state, 0, sizeof bgc_gfx_state);
    bgc_gfx_state.screen.scale_resolution = -1;
    bgc_gfx_state.wm_info.window_status = 1;
    bgc_gfx_state.wm_info.focus_status = 1;
    bgc_gfx_state.wm_info.mouse_status = 1;

    bgc_gfx_state.text.region = -1;
    bgc_gfx_state.text.z = -512;
    bgc_gfx_state.text.alpha = bgc_gfx_state.text.color_r = bgc_gfx_state.text.color_g = bgc_gfx_state.text.color_b = 255;
    bgc_gfx_state.text.blendmode = BGC_BLEND_DISABLED;
    custom_blend_reset(&bgc_gfx_state.text.custom_blendmode);

    bgc_gfx_state.background.color_r = bgc_gfx_state.background.color_g = bgc_gfx_state.background.color_b = 255;
    bgc_gfx_state.background.size = bgc_gfx_state.background.size_x = bgc_gfx_state.background.size_y = 100.0;
    bgc_gfx_state.background.blendmode = BGC_BLEND_DISABLED;
    custom_blend_reset(&bgc_gfx_state.background.custom_blendmode);

    for (i = 0; i < BGC_MAX_SCROLLS; i++) {
        bgc_scroll_extra_data *s = &bgc_gfx_state.scroll_extra[i];
        s->z = 512;
        s->region1 = s->region2 = -1;
        s->follows = -1;
        s->alpha = s->color_r = s->color_g = s->color_b = 255;
        s->alpha2 = s->color_r2 = s->color_g2 = s->color_b2 = 255;
        s->blend_mode1 = s->blend_mode2 = BGC_BLEND_DISABLED;
    }
}

/* ---- componente de render ---- */

void bgc_render_init(bgc_render *r) {
    memset(r, 0, sizeof *r);
    r->size = r->size_x = r->size_y = 100.0;
    r->center.x = r->center.y = BGC_POINT_UNDEFINED;
    r->alpha = r->color_r = r->color_g = r->color_b = 255;
    r->blendmode = BGC_BLEND_DISABLED;
}

void bgc_collider_init(bgc_collider *c) {
    memset(c, 0, sizeof *c);                           /* shape = SHAPE_BOX */
    c->cbox_x = c->cbox_y = BGC_POINT_UNDEFINED;
    c->mode = -1;
}

void bgc_instance_attach_collider(bgc_instance *o, bgc_collider *c) {
    if (o) o->collider = c;
}

int bgc_instance_attach_render(bgc_instance *o, bgc_render *r) {
    if (!o || !r) return -1;
    if (o->render) bgc_instance_detach_render(o);
    o->render = r;
    /* igual que instance_create_hook de BGD2: COORDZ vale 0 al crear; draw_instance_info actualiza la z cada frame */
    r->reserved.object_id = bgc_gfx_new_object(0, bgc_gfx_draw_instance_info, bgc_gfx_draw_instance, o);
    if (!r->reserved.object_id) { o->render = NULL; return -1; }
    return 0;
}

void bgc_instance_detach_render(bgc_instance *o) {
    bgc_render *r;
    if (!o || !o->render) return;
    r = (bgc_render *)o->render;
    if (r->reserved.object_id) bgc_gfx_destroy_object(r->reserved.object_id);
    r->reserved.object_id = 0;
    o->render = NULL;
}

typedef struct { bgc_render r; bgc_collider c; } owned_graph;

bgc_instance *bgc_gfx_instance_create(const bgc_instance_desc *desc, int64_t file, int64_t graph, double x, double y) {
    owned_graph *w;
    bgc_instance *o;
    if (!bgc_gfx_is_initialized()) { bgc__set_error("bgc_gfx_instance_create: graficos sin iniciar"); return NULL; }
    if (!(w = (owned_graph *)calloc(1, sizeof *w))) { bgc__set_error("bgc_gfx_instance_create: sin memoria"); return NULL; }
    if (!(o = bgc_instance_create(desc))) { free(w); return NULL; }
    o->_owned = w;                          /* la libera bgc_instance_destroy */
    bgc_render_init(&w->r);
    w->r.file = file; w->r.graph = graph; w->r.x = x; w->r.y = y;
    if (bgc_instance_attach_render(o, &w->r) != 0) {
        bgc_instance_destroy(o);
        bgc__set_error("bgc_gfx_instance_create: sin memoria");
        return NULL;
    }
    bgc_collider_init(&w->c);
    bgc_instance_attach_collider(o, &w->c);
    return o;
}

bgc_render *bgc_gfx_instance_render(const bgc_instance *o) { return o ? (bgc_render *)o->render : NULL; }

void bgc_gfx_fade_screen_on(int ms, int region)  { bgc_gfx_fade_init(0, 0, 0, 0, ms, region); }
void bgc_gfx_fade_screen_off(int ms, int region) { bgc_gfx_fade_init(0, 0, 0, 255, ms, region); }

static void detach_on_destroy(bgc_instance *o) { bgc_instance_detach_render(o); }

/* ---- vida ---- */

static void hk_wait_frame(void *u) { (void)u; bgc_gfx_wait_frame(); }
static void hk_draw_frame(void *u) { (void)u; bgc_gfx_draw_frame(); }
/* El raton y el tactil se entregan en coordenadas del juego, no de la ventana (en BGD2 lo hacia libbginput).
 * Si es SDL_Renderer quien escala (sin textura logica), video.c deja la transformacion en identidad. */
static void input_view_follows_window(void) {
    if (bgc_gfx_scr_initialized)
        bgc_input_set_view(bgc_gfx_renderer_width, bgc_gfx_renderer_height, bgc_gfx_renderer_offset_x, bgc_gfx_renderer_offset_y,
                           bgc_gfx_renderer_scale_factor_width, bgc_gfx_renderer_scale_factor_height);
}

static void hk_input_view(void *u) { (void)u; input_view_follows_window(); }
static void hk_wm_events(void *u)  { (void)u; bgc_gfx_wm_events(); }

int bgc_gfx_init(void) {
    if (g_initialized) return 0;
    if (!bgc_platform_is_initialized() && bgc_platform_init() != 0) return -1;

    if (bgc_gfx_state_ptr == &own_state) bgc_gfx_state_reset();     /* uno enlazado ya trae sus valores */
    IMG_Init( IMG_INIT_PNG | IMG_INIT_JPG | IMG_INIT_TIF );   /* como BGD2 (m_map_initialize.h): tambien para los programas nativos */
    bgc_gfx_grlib_init();
    bgc_gfx_video_init();
    bgc_gfx_font_init();
    bgc_gfx_frame_init();
    bgc_gfx_fade_initalize();
    if (bgc__auto_hooks) bgc__gfx_cursor_init();     /* incrustado (BGD), el cursor lo dibuja la capa superior */
#ifdef BGC_WITH_VIDEO
    bgc_gfx_media_init();                      /* audio de SDL, como libbggfx */
#endif
    bgc_platform_enable_event(SDL_WINDOWEVENT);
    bgc_platform_enable_event(SDL_QUIT);          /* close button, SIGINT, SIGTERM: wm_info.exit_status */

    bgc__render_detach_hook = detach_on_destroy;
    bgc__render_pre_exec_hook = bgc_gfx_collision_reset;     /* el recorrido de colision empieza de cero en cada ejecucion */
    /* Mismas prioridades que los handler_hooks de libbggfx en BGD2 */
    if (bgc__auto_hooks) {
        bgc_frame_hook_add(9500, hk_wait_frame, NULL);
        bgc_frame_hook_add(9000, hk_draw_frame, NULL);
        bgc_frame_hook_add(4999, hk_input_view, NULL);   /* tras el bombeo (5000), antes de leer el raton */
        bgc_frame_hook_add(4700, hk_wm_events, NULL);
    }
    g_initialized = 1;
    return 0;
}

void bgc_gfx_shutdown(void) {
    if (!g_initialized) return;
    bgc_frame_hook_remove(hk_wait_frame, NULL);
    bgc_frame_hook_remove(hk_draw_frame, NULL);
    bgc_frame_hook_remove(hk_wm_events, NULL);
    bgc_frame_hook_remove(hk_input_view, NULL);
    bgc__render_detach_hook = NULL;
    bgc__render_pre_exec_hook = NULL;
#ifdef BGC_WITH_VIDEO
    bgc_gfx_media_exit();
#endif
    if (bgc__auto_hooks) bgc__gfx_cursor_exit();
    bgc_gfx_drawing_destroy_all();
    bgc_gfx_drawing_z = 0;
    bgc_gfx_frame_exit();
    bgc_gfx_video_exit();
    g_initialized = 0;
}

int bgc_gfx_is_initialized(void) { return g_initialized; }

/* bgc_shutdown: libera lo que el programa dejo creado (textos, scrolls, fuentes, librerias de graficos). No lo hace
 * bgc_gfx_shutdown porque es lo que llama libbggfx al cerrar bgdi, y alli se conserva el cierre de BGD2. */
void bgc__gfx_release_resources(void) {
    int64_t i;
    if (!g_initialized) return;
    bgc_gfx_text_destroy(0);
    for (i = 0; i < BGC_MAX_SCROLLS; i++) bgc_gfx_scroll_stop(i);
    bgc_gfx_drawing_destroy_all();
    for (i = 0; i < BGC_MAX_FONTS; i++)
        if (bgc_gfx_fonts[i] && bgc_gfx_fonts[i] != (bgc_font *)-1) bgc_gfx_font_destroy(i);
    for (i = 0; i < BGC_MAXLIBS; i++) bgc_gfx_grlib_destroy(i);
    if (bgc_gfx_syslib) {
        for (i = 0; i < bgc_gfx_syslib->map_reserved; i++)
            if (bgc_gfx_syslib->maps[i]) bgc_gfx_grlib_unload_map(0, bgc_gfx_syslib->maps[i]->code);
        free(bgc_gfx_syslib->maps);
        free(bgc_gfx_syslib);
        bgc_gfx_syslib = NULL;
    }
}
