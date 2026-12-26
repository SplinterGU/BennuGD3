/* libbgdcore - declaraciones internas (no instalar). */
#ifndef BGC_INTERNAL_H
#define BGC_INTERNAL_H

#include <stddef.h>
#include <bgdcore/config.h>
#include <bgdcore/instance.h>

void bgc__set_error(const char *msg);

/* gfx lo instala: se llama al destruir un objeto que tiene componente de render */
extern void (*bgc__render_detach_hook)(struct bgc_instance *o);
/* instalado por gfx: se llama antes de ejecutar un objeto RUNNING (process_exec_hook de los modulos de BGD2) */
extern void (*bgc__render_pre_exec_hook)(bgc_instance *o);

int  bgc__instance_init(void);
void bgc__instance_shutdown(void);
void bgc__gfx_release_resources(void);   /* gfx/state.c */

#if defined(__lv2ppu__) || defined(__ORBIS__)
/* Resuelve una ruta relativa contra el directorio de trabajo (file.c). 1 si va bien. */
int bgc__ps3_resolve_path(const char *path, char *buffer, size_t size);
#endif

#ifdef BGC_WITH_SDL2
#include <bgdcore/input.h>

/* estado de input compartido entre los modulos de src/input */
extern bgc_input_state bgc__in;
extern struct bgc__view_s { int width, height; double off_x, off_y, scale_w, scale_h; } bgc__view;
extern bgc_touch_point  *bgc__touches;
extern bgc_sensor_data  *bgc__sensors;
extern int               bgc__touch_mode;

int  bgc__key_init(void);     void bgc__key_exit(void);     void bgc__key_process(void);
void bgc__mouse_init(void);                                 void bgc__mouse_process(void);
void bgc__touch_init(void);                                 void bgc__touch_process(void);
int  bgc__joy_init(void);     void bgc__joy_exit(void);     void bgc__joy_process(void);
void bgc__sensors_init(void); void bgc__sensors_exit(void); void bgc__sensors_process(void);
#endif

/* 0 = platform/input/timers no registran ganchos de frame (bgc_set_auto_hooks) */
extern int bgc__auto_hooks;

#endif
