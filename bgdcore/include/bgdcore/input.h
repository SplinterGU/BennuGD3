/*
 * libbgdcore - input: teclado, raton, mandos, tactil y sensores sobre SDL2.
 * Port de libbginput de BGD2. Necesita SDL2 (BGC_WITH_SDL2).
 *
 * El estado se publica en una estructura del core (bgc_input_get_state) en lugar de en variables globales del
 * interprete; la capa BGD la copia a mouse.*, keyboard.*, etc. Con el dispatcher (bgc_run) el input se actualiza solo,
 * mediante hooks de frame con las mismas prioridades que BGD2 (5000 bombeo, 4900 teclado, 4890 raton, 4880 tactil,
 * 4870 mandos, 4860 sensores). Sin dispatcher, llamar a bgc_input_update() una vez por frame.
 */
#ifndef BGDCORE_INPUT_H
#define BGDCORE_INPUT_H

#include <stdint.h>
#include <bgdcore/export.h>
#include <bgdcore/config.h>

BGC_BEGIN_DECLS

#ifdef BGC_WITH_SDL2

#include <bgdcore/keys.h>
#include <SDL_joystick.h>
#include <SDL_gamecontroller.h>
#include <SDL_sensor.h>
#include <SDL_version.h>

/* ---- teclado ------------------------------------------------------------------------------------------------- */

/* shift_status */
#define BGC_KSTAT_RSHIFT  0x0000001
#define BGC_KSTAT_LSHIFT  0x0000002
#define BGC_KSTAT_CTRL    0x0000004
#define BGC_KSTAT_ALT     0x0000008
#define BGC_KSTAT_RCTRL   0x0000010
#define BGC_KSTAT_LCTRL   0x0000020
#define BGC_KSTAT_RALT    0x0000040
#define BGC_KSTAT_LALT    0x0000080
#define BGC_KSTAT_NUM     0x0000100
#define BGC_KSTAT_CAPS    0x0000200
#define BGC_KSTAT_SHIFT   0x0000400

/* Tecla pulsada, para los hotkeys. `scancode` y `mod` son valores de SDL_Scancode y SDL_Keymod. */
typedef struct bgc_keysym {
    int32_t  scancode;
    int32_t  sym;         /* SDL_Keycode, o el ASCII ya resuelto */
    uint16_t mod;
} bgc_keysym;

/* Devuelve distinto de 0 para que la tecla NO llegue al programa. */
typedef int (*bgc_hotkey_fn)(const bgc_keysym *key);

/* Registra un hotkey: se llama cuando se pulsa la tecla con todos los modificadores de `mod` (SDL_Keymod).
 * OJO (comportamiento de BGD2): el parametro `scancode` se compara con el SDL_Keycode de la tecla (SDLK_*), no con el
 * SDL_Scancode; 0 = cualquier tecla. Si el callback devuelve distinto de 0, la tecla no llega al programa. */
BGC_API int bgc_hotkey_add(int64_t mod, int64_t scancode, bgc_hotkey_fn callback);

/* Codigos de tecla de BGD (1..127, estilo DOS: _ESC = 1). 1 si esta pulsada. */
BGC_API int bgc_key_pressed(int bgd_keycode);
/* 1 solo en el frame en que se pulso / solto. */
BGC_API int bgc_key_down(int bgd_keycode);
BGC_API int bgc_key_up(int bgd_keycode);

/* ---- estado ------------------------------------------------------------------------------------------------- */

typedef struct bgc_input_state {
    struct {
        int64_t shift_status;   /* BGC_KSTAT_* */
        int64_t ascii;          /* ASCII de la ultima tecla (0 si no hay) */
        int64_t scancode;       /* codigo BGD de la tecla actual (0 si no hay) */
    } keyboard;
    struct {
        int64_t x, y;                       /* en coordenadas de la vista (ver bgc_input_set_view) */
        int64_t left, middle, right;        /* 0 = suelto; si no, el numero de clics */
        int64_t x1, x2;
        int64_t wheelup, wheeldown, wheelright, wheelleft;   /* acumulado dentro del frame */
        int64_t dx, dy;                     /* cuanto se ha movido en este frame, en coordenadas de la vista */
    } mouse;
} bgc_input_state;

BGC_API const bgc_input_state *bgc_input_get_state(void);

/* Transformacion de las coordenadas de raton/tactil, normalmente la que fija el render (ventana escalada):
 *   x_vista = (x_ventana - off_x) / scale_w     (tactil: x_norm * width - off_x)
 * Por defecto: identidad (off 0, scale 1). */
BGC_API void bgc_input_set_view(int width, int height, double off_x, double off_y, double scale_w, double scale_h);

/* ---- vida y actualizacion ------------------------------------------------------------------------------- */

/* Los hace bgc_init() con BGC_INIT_INPUT. Registran los hooks de frame. */
BGC_API int  bgc_input_init(void);
BGC_API void bgc_input_shutdown(void);
BGC_API int  bgc_input_is_initialized(void);

/* Bombea eventos y actualiza todo el input (para programas que no usan el dispatcher). */
BGC_API void bgc_input_update(void);

/* Por pasos, para quien procese cada parte en su propio orden (la capa BGD, con bgc_set_auto_hooks(0)). Cada parte se puede
 * usar sin bgc_input_init. */
BGC_API int  bgc_input_keyboard_init(void);     /* 0 / -1 */
BGC_API void bgc_input_keyboard_exit(void);
BGC_API void bgc_input_keyboard_process(void);  /* una vez por frame, despues de bgc_platform_pump */
BGC_API int  bgc_input_joy_init(void);          /* 0 / -1 */
BGC_API void bgc_input_joy_exit(void);
BGC_API void bgc_input_joy_process(void);       /* altas y bajas de mandos */
BGC_API void bgc_input_touch_init(void);        /* segun bgc_touch_set_mode */
BGC_API void bgc_input_touch_process(void);     /* usa la vista de bgc_input_set_view, con su ancho y alto */
BGC_API void bgc_input_sensors_init(void);
BGC_API void bgc_input_sensors_exit(void);
BGC_API void bgc_input_sensors_process(void);
BGC_API void bgc_input_mouse_init(void);
BGC_API void bgc_input_mouse_process(void);     /* usa la vista de bgc_input_set_view */
/* Modo relativo: puntero oculto y atrapado en la ventana; el movimiento se lee con get_motion aunque se llegue al borde.
 * Devuelve 0, o -1 si la plataforma no lo admite. */
BGC_API int  bgc_input_mouse_set_relative(int on);
BGC_API void bgc_input_mouse_get_motion(int64_t *dx, int64_t *dy);
/* El mismo estado de bgc_input_get_state, modificable (p.ej. para reflejar lo que el programa escribe en keyboard.*). */
BGC_API bgc_input_state *bgc_input_mutable_state(void);

/* ---- tactil ------------------------------------------------------------------------------------------------ */

#define BGC_MAX_TOUCHES 10

#pragma pack(push, 1)
typedef struct bgc_touch_point {
    int8_t  active;
    int64_t touch_id;
    int64_t finger_id;
    float   x;            /* en coordenadas de la vista */
    float   y;
    float   pressure;     /* 0..1 */
} bgc_touch_point;
#pragma pack(pop)

#define BGC_TOUCH_AUTO   0   /* solo Android, y solo si hay dispositivos tactiles (como BGD2) */
#define BGC_TOUCH_ON     1
#define BGC_TOUCH_OFF    2
/* Hay que llamarla antes de bgc_input_init para que tenga efecto. */
BGC_API void bgc_touch_set_mode(int mode);
BGC_API bgc_touch_point *bgc_input_touches(void);                /* BGC_MAX_TOUCHES elementos */
/* Redirige el array de toques a memoria del llamador (p.ej. la variable global `touches` de un DCB). NULL = el interno. */
BGC_API void bgc_input_bind_touches(bgc_touch_point *external);

/* ---- sensores ------------------------------------------------------------------------------------------------ */

#define BGC_MAX_SENSORS         32
#define BGC_MAX_SENSOR_VALUES   6

#pragma pack(push, 1)
typedef struct bgc_sensor_data {
    int8_t  active;
    int8_t  type;         /* SDL_SensorType */
    int64_t instance_id;
    char    name[64];
    float   values[BGC_MAX_SENSOR_VALUES];
} bgc_sensor_data;
#pragma pack(pop)

BGC_API bgc_sensor_data *bgc_input_sensors(void);                /* BGC_MAX_SENSORS elementos */
BGC_API void bgc_input_bind_sensors(bgc_sensor_data *external);  /* antes de bgc_input_init */

/* ---- mandos -------------------------------------------------------------------------------------------------- */
/* Valores de SDL_GameControllerButton/Axis (comprobados en compilacion contra SDL). */

#define BGC_JOY_MAPPING_BASE            0x100
#define BGC_JOY_BUTTON_A                (BGC_JOY_MAPPING_BASE + SDL_CONTROLLER_BUTTON_A)
#define BGC_JOY_BUTTON_B                (BGC_JOY_MAPPING_BASE + SDL_CONTROLLER_BUTTON_B)
#define BGC_JOY_BUTTON_X                (BGC_JOY_MAPPING_BASE + SDL_CONTROLLER_BUTTON_X)
#define BGC_JOY_BUTTON_Y                (BGC_JOY_MAPPING_BASE + SDL_CONTROLLER_BUTTON_Y)
#define BGC_JOY_BUTTON_BACK             (BGC_JOY_MAPPING_BASE + SDL_CONTROLLER_BUTTON_BACK)
#define BGC_JOY_BUTTON_GUIDE            (BGC_JOY_MAPPING_BASE + SDL_CONTROLLER_BUTTON_GUIDE)
#define BGC_JOY_BUTTON_START            (BGC_JOY_MAPPING_BASE + SDL_CONTROLLER_BUTTON_START)
#define BGC_JOY_BUTTON_LEFTSTICK        (BGC_JOY_MAPPING_BASE + SDL_CONTROLLER_BUTTON_LEFTSTICK)
#define BGC_JOY_BUTTON_RIGHTSTICK       (BGC_JOY_MAPPING_BASE + SDL_CONTROLLER_BUTTON_RIGHTSTICK)
#define BGC_JOY_BUTTON_LEFTSHOULDER     (BGC_JOY_MAPPING_BASE + SDL_CONTROLLER_BUTTON_LEFTSHOULDER)
#define BGC_JOY_BUTTON_RIGHTSHOULDER    (BGC_JOY_MAPPING_BASE + SDL_CONTROLLER_BUTTON_RIGHTSHOULDER)
#define BGC_JOY_BUTTON_DPAD_UP          (BGC_JOY_MAPPING_BASE + SDL_CONTROLLER_BUTTON_DPAD_UP)
#define BGC_JOY_BUTTON_DPAD_DOWN        (BGC_JOY_MAPPING_BASE + SDL_CONTROLLER_BUTTON_DPAD_DOWN)
#define BGC_JOY_BUTTON_DPAD_LEFT        (BGC_JOY_MAPPING_BASE + SDL_CONTROLLER_BUTTON_DPAD_LEFT)
#define BGC_JOY_BUTTON_DPAD_RIGHT       (BGC_JOY_MAPPING_BASE + SDL_CONTROLLER_BUTTON_DPAD_RIGHT)
#if SDL_VERSION_ATLEAST(2, 0, 14)
#define BGC_JOY_BUTTON_MISC1               (BGC_JOY_MAPPING_BASE + SDL_CONTROLLER_BUTTON_MISC1)
#define BGC_JOY_BUTTON_PADDLE1             (BGC_JOY_MAPPING_BASE + SDL_CONTROLLER_BUTTON_PADDLE1)
#define BGC_JOY_BUTTON_PADDLE2             (BGC_JOY_MAPPING_BASE + SDL_CONTROLLER_BUTTON_PADDLE2)
#define BGC_JOY_BUTTON_PADDLE3             (BGC_JOY_MAPPING_BASE + SDL_CONTROLLER_BUTTON_PADDLE3)
#define BGC_JOY_BUTTON_PADDLE4             (BGC_JOY_MAPPING_BASE + SDL_CONTROLLER_BUTTON_PADDLE4)
#define BGC_JOY_BUTTON_TOUCHPAD            (BGC_JOY_MAPPING_BASE + SDL_CONTROLLER_BUTTON_TOUCHPAD)
#else                                 /* PS3: su SDL aun no tiene estos nombres */
#define BGC_JOY_BUTTON_MISC1               (BGC_JOY_MAPPING_BASE + 15)
#define BGC_JOY_BUTTON_PADDLE1             (BGC_JOY_MAPPING_BASE + 16)
#define BGC_JOY_BUTTON_PADDLE2             (BGC_JOY_MAPPING_BASE + 17)
#define BGC_JOY_BUTTON_PADDLE3             (BGC_JOY_MAPPING_BASE + 18)
#define BGC_JOY_BUTTON_PADDLE4             (BGC_JOY_MAPPING_BASE + 19)
#define BGC_JOY_BUTTON_TOUCHPAD            (BGC_JOY_MAPPING_BASE + 20)
#endif
/* numero fijo: SDL_CONTROLLER_BUTTON_MAX es 15 en PS3 y 21 en el resto, y los codigos de los ejes dependen de el */
#define BGC_JOY_BUTTON_MAX              (BGC_JOY_MAPPING_BASE + 21)
#define BGC_JOY_AXIS_LEFTX              (BGC_JOY_BUTTON_MAX + SDL_CONTROLLER_AXIS_LEFTX)
#define BGC_JOY_AXIS_LEFTY              (BGC_JOY_BUTTON_MAX + SDL_CONTROLLER_AXIS_LEFTY)
#define BGC_JOY_AXIS_RIGHTX             (BGC_JOY_BUTTON_MAX + SDL_CONTROLLER_AXIS_RIGHTX)
#define BGC_JOY_AXIS_RIGHTY             (BGC_JOY_BUTTON_MAX + SDL_CONTROLLER_AXIS_RIGHTY)
#define BGC_JOY_AXIS_TRIGGERLEFT        (BGC_JOY_BUTTON_MAX + SDL_CONTROLLER_AXIS_TRIGGERLEFT)
#define BGC_JOY_AXIS_TRIGGERRIGHT       (BGC_JOY_BUTTON_MAX + SDL_CONTROLLER_AXIS_TRIGGERRIGHT)
#define BGC_JOY_AXIS_MAX                (BGC_JOY_BUTTON_MAX + 6)

enum {
    BGC_JOY_QUERY_FIRST_ATTACHED = 1,
    BGC_JOY_QUERY_ATTACHED,
    BGC_JOY_QUERY_HAS_LED,
    BGC_JOY_QUERY_HAS_RUMBLE,
    BGC_JOY_QUERY_HAS_RUMBLE_TRIGGERS,
    BGC_JOY_QUERY_NAME,
    BGC_JOY_QUERY_TYPE,
    BGC_JOY_QUERY_POWERLEVEL,
    BGC_JOY_QUERY_HAS,
    BGC_JOY_QUERY_HAS_BUTTON,
    BGC_JOY_QUERY_HAS_AXIS,
    BGC_JOY_SET_RUMBLE,
    BGC_JOY_SET_RUMBLE_TRIGGERS,
    BGC_JOY_SET_LED,
    BGC_JOY_SET_SEND_EFFECT
};

#define BGC_MAX_JOYS 16

/* tipo (SDL_JoystickType) y capacidades (SDL_bool) del mando; int para no exigir cabeceras de SDL */
BGC_API int bgc_joy_type_specific(int64_t joy);
BGC_API int bgc_joy_type(void);
BGC_API int bgc_joy_has_led_specific(int64_t joy);
BGC_API int bgc_joy_has_led(void);
BGC_API int bgc_joy_has_rumble_specific(int64_t joy);
BGC_API int bgc_joy_has_rumble(void);
BGC_API int bgc_joy_has_rumble_triggers_specific(int64_t joy);
BGC_API int bgc_joy_has_rumble_triggers(void);
BGC_API int64_t bgc_joy_num(void);                       /* mandos presentes en el sistema (SDL_NumJoysticks) */
BGC_API int64_t bgc_joy_select(int64_t joy);             /* mando "actual" para las funciones sin _specific; lo devuelve, o -1 si no es valido */
BGC_API int64_t bgc_joy_is_attached_specific(int64_t joy);
BGC_API char   *bgc_joy_name_specific(int64_t joy);
BGC_API int64_t bgc_joy_buttons_specific(int64_t joy);
BGC_API int64_t bgc_joy_axes_specific(int64_t joy);
BGC_API int64_t bgc_joy_hats_specific(int64_t joy);
BGC_API int64_t bgc_joy_balls_specific(int64_t joy);
BGC_API int64_t bgc_joy_get_button_specific(int64_t joy, int64_t button);
BGC_API int64_t bgc_joy_get_position_specific(int64_t joy, int64_t axis);
BGC_API int64_t bgc_joy_get_hat_specific(int64_t joy, int64_t hat);
BGC_API int64_t bgc_joy_get_ball_specific(int64_t joy, int64_t ball, int64_t *dx, int64_t *dy);
/* sensores del mando: aceleracion en m/s^2 (con la gravedad) y giro en rad/s, ejes de SDL; 0, o -1 si no tiene el sensor */
BGC_API int64_t bgc_joy_get_accel_specific(int64_t joy, float *x, float *y, float *z);
BGC_API int64_t bgc_joy_get_gyro_specific(int64_t joy, float *x, float *y, float *z);
BGC_API int64_t bgc_joy_powerlevel_specific(int64_t joy);
BGC_API int64_t bgc_joy_query_specific(int64_t joy, int64_t element, int64_t arg1);
BGC_API int64_t bgc_joy_set_specific(int64_t joy, int64_t element, int64_t arg1, int64_t arg2, int64_t arg3);
/* Variantes sobre el mando seleccionado con bgc_joy_select. */
BGC_API char   *bgc_joy_name(void);
BGC_API int64_t bgc_joy_buttons(void);
BGC_API int64_t bgc_joy_axes(void);
BGC_API int64_t bgc_joy_hats(void);
BGC_API int64_t bgc_joy_balls(void);
BGC_API int64_t bgc_joy_get_button(int64_t button);
BGC_API int64_t bgc_joy_get_position(int64_t axis);
BGC_API int64_t bgc_joy_get_hat(int64_t hat);
BGC_API int64_t bgc_joy_get_ball(int64_t ball, int64_t *dx, int64_t *dy);
BGC_API int64_t bgc_joy_get_accel(float *x, float *y, float *z);
BGC_API int64_t bgc_joy_get_gyro(float *x, float *y, float *z);
BGC_API int64_t bgc_joy_powerlevel(void);
BGC_API int64_t bgc_joy_is_attached(void);

#endif /* BGC_WITH_SDL2 */

/* bgc_joy_type (SDL_JoystickType) */
#define BGC_JOY_TYPE_UNKNOWN         SDL_JOYSTICK_TYPE_UNKNOWN
#define BGC_JOY_TYPE_GAMECONTROLLER  SDL_JOYSTICK_TYPE_GAMECONTROLLER
#define BGC_JOY_TYPE_WHEEL           SDL_JOYSTICK_TYPE_WHEEL
#define BGC_JOY_TYPE_ARCADE_STICK    SDL_JOYSTICK_TYPE_ARCADE_STICK
#define BGC_JOY_TYPE_FLIGHT_STICK    SDL_JOYSTICK_TYPE_FLIGHT_STICK
#define BGC_JOY_TYPE_DANCE_PAD       SDL_JOYSTICK_TYPE_DANCE_PAD
#define BGC_JOY_TYPE_GUITAR          SDL_JOYSTICK_TYPE_GUITAR
#define BGC_JOY_TYPE_DRUM_KIT        SDL_JOYSTICK_TYPE_DRUM_KIT
#define BGC_JOY_TYPE_ARCADE_PAD      SDL_JOYSTICK_TYPE_ARCADE_PAD
#define BGC_JOY_TYPE_THROTTLE        SDL_JOYSTICK_TYPE_THROTTLE

/* nivel de batería (SDL_JoystickPowerLevel) */
#define BGC_JOY_POWER_UNKNOWN  SDL_JOYSTICK_POWER_UNKNOWN
#define BGC_JOY_POWER_EMPTY    SDL_JOYSTICK_POWER_EMPTY
#define BGC_JOY_POWER_LOW      SDL_JOYSTICK_POWER_LOW
#define BGC_JOY_POWER_MEDIUM   SDL_JOYSTICK_POWER_MEDIUM
#define BGC_JOY_POWER_FULL     SDL_JOYSTICK_POWER_FULL
#define BGC_JOY_POWER_WIRED    SDL_JOYSTICK_POWER_WIRED

/* tipos de sensor (SDL_SensorType) */
#define BGC_SENSOR_INVALID  SDL_SENSOR_INVALID
#define BGC_SENSOR_UNKNOWN  SDL_SENSOR_UNKNOWN
#define BGC_SENSOR_ACCEL    SDL_SENSOR_ACCEL
#define BGC_SENSOR_GYRO     SDL_SENSOR_GYRO
#if SDL_VERSION_ATLEAST(2, 26, 0)
#define BGC_SENSOR_ACCEL_L  SDL_SENSOR_ACCEL_L
#define BGC_SENSOR_GYRO_L   SDL_SENSOR_GYRO_L
#define BGC_SENSOR_ACCEL_R  SDL_SENSOR_ACCEL_R
#define BGC_SENSOR_GYRO_R   SDL_SENSOR_GYRO_R
#else                                 /* PS3 y Switch: su SDL aun no tiene estos nombres */
#define BGC_SENSOR_ACCEL_L  3
#define BGC_SENSOR_GYRO_L   4
#define BGC_SENSOR_ACCEL_R  5
#define BGC_SENSOR_GYRO_R   6
#endif

BGC_END_DECLS

#endif
