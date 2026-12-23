# 2. Referencia: entrada

Teclado, ratón, mandos, pantallas táctiles y sensores. En BGDScript vienen de `libmod_input`; la estructura `mouse` viene de `libmod_gfx`. En C están en `<bgdcore/input.h>`.

| Nombre | Qué es |
|---|---|
| [`key`, `key_down`, `key_up`](#key-key_down-key_up) | Estado de una tecla |
| [`keyboard`](#keyboard) | Última tecla y modificadores |
| [`mouse`](#mouse) | Puntero, botones y rueda |
| [`mouse_set_relative`, `mouse_get_motion`](#mouse_set_relative-mouse_get_motion) | Movimiento del ratón sin límites |
| [`joy_numjoysticks`, `joy_select`, ...](#mandos) | Qué mandos hay |
| [`joy_getbutton`, `joy_getaxis`, ...](#joy_getbutton-joy_getaxis-joy_gethat-joy_getball) | Botones, *sticks* y gatillos |
| [`joy_query`](#joy_query) | Qué sabe hacer un mando |
| [`joy_set`](#joy_set) | Vibración y luz |
| [`joy_getaccel`, `joy_getgyro`](#joy_getaccel-joy_getgyro) | Sensores de movimiento de un mando |
| [`touches`](#touches) | Dedos en la pantalla |
| [`sensors`](#sensors) | Sensores del dispositivo |

## Conceptos comunes

La entrada se lee una vez por *frame*: lo que dicen estas funciones y estructuras solo cambia en un `frame`.

El teclado y el ratón pertenecen a la ventana: sin `set_mode` no llega nada.

**En C**, arranca con `BGC_INIT_INPUT` y usa el *dispatcher*, que lee la entrada solo, o llama a `bgc_input_update()` una vez por *frame*. El estado está en `bgc_input_get_state()`.

## Ejemplo

```bgd
import "libmod_gfx";
import "libmod_input";
import "libmod_misc";

begin
    set_mode(320, 200);
    set_fps(60, 0);
    repeat
        if (key(_LEFT))  say("left"); end
        if (key_down(_SPACE)) say("fire"); end
        frame;
    until (key(_ESC) || wm_info.exit_status || get_timer() > 100)
    say("bye");                               // bye
end
```

```c
#include <stdio.h>
#include <bgdcore/bgdcore.h>

int main(void) {
    bgc_config cfg = { .struct_size = sizeof(cfg), .flags = BGC_INIT_GFX | BGC_INIT_INPUT };
    if (bgc_init(&cfg) != 0 || bgc_gfx_set_mode(320, 200, 0) < 0) return 1;
    for (int n = 0; n < 6 && !bgc_key_pressed(BGC_KEY_ESC); n++) {
        if (bgc_key_pressed(BGC_KEY_LEFT))  puts("left");
        if (bgc_key_down(BGC_KEY_SPACE))    puts("fire");
        bgc_input_update();
        bgc_gfx_draw_frame();
        bgc_gfx_wait_frame();
    }
    puts("bye");                              // bye
    bgc_shutdown();
    return 0;
}
```

## key, key_down, key_up

```
BGDScript   int key(int code)
C           int bgc_key_pressed(int code);

BGDScript   int key_down(int code)          también: keydown
C           int bgc_key_down(int code);

BGDScript   int key_up(int code)            también: keyup
C           int bgc_key_up(int code);
```

`key` es distinto de cero mientras la tecla está pulsada. `key_down` y `key_up` valen 1 solo en el *frame* en que se pulsó o se soltó.

```bgd
say(key(_A) + " " + key_down(_A) + " " + key_up(_A));     // 0 0 0
```

```c
printf("%d %d %d\n", bgc_key_pressed(BGC_KEY_A), bgc_key_down(BGC_KEY_A), bgc_key_up(BGC_KEY_A));    // 0 0 0
```

**Códigos.** Un código nombra una posición del teclado (distribución de EE. UU.), no el carácter impreso en la tecla. En C las constantes de `<bgdcore/keys.h>` empiezan por `BGC_KEY_`.

| Teclas | Constantes |
|---|---|
| Letras y dígitos | `_A` ... `_Z`, `_0` ... `_9` (también los dígitos del teclado numérico) |
| Teclas de función | `_F1` ... `_F12` |
| Flechas y edición | `_UP`, `_DOWN`, `_LEFT`, `_RIGHT`, `_HOME`, `_END`, `_PGUP`, `_PGDN`, `_INS`, `_DEL`, `_BACKSPACE`, `_TAB`, `_ENTER`, `_ESC`, `_SPACE` |
| Modificadores | `_CONTROL`, `_ALT` (cualquier lado), `_L_CONTROL`, `_R_CONTROL`, `_L_ALT`, `_R_ALT`, `_L_SHIFT`, `_R_SHIFT`, `_CAPS_LOCK`, `_NUM_LOCK`, `_SCROLL_LOCK`, `_L_WINDOWS`, `_R_WINDOWS`, `_MENU` |
| Puntuación | `_MINUS`, `_PLUS`, `_L_BRACKET`, `_R_BRACKET`, `_SEMICOLON`, `_APOSTROPHE`, `_WAVE`, `_BACKSLASH`, `_COMMA`, `_POINT`, `_SLASH`, `_LESS`, `_GREATER`, `_PRN_SCR` |
| Teclado numérico | `_C_INS`, `_C_END`, `_C_DOWN`, `_C_PGDN`, `_C_LEFT`, `_C_CENTER`, `_C_RIGHT`, `_C_HOME`, `_C_UP`, `_C_PGUP` (del 0 al 9, en ese orden); `_C_DEL` (punto), `_C_ENTER`, `_C_BACKSLASH` (dividir), `_C_ASTERISK`, `_C_MINUS`, `_C_PLUS` |

El teclado numérico tiene sus propios códigos: `_1`, `_UP`, `_ENTER`... no responden a él, diga lo que diga Bloq Num. `_EQUALS` **no** es la tecla `=`: responde al `+` del teclado numérico, igual que `_C_PLUS`. Las teclas son posiciones físicas, con el nombre de la distribución de EE. UU.: `_PLUS` es la segunda tecla a la derecha del `0` (allí `=`, otro carácter en otras distribuciones). `_ASTERISK` nunca se pulsa.

En Android el botón de retroceso es `_ESC`.

## keyboard

```
BGDScript   keyboard.scan_code, keyboard.ascii, keyboard.shift_status
C           bgc_input_get_state()->keyboard.scancode, .ascii, .shift_status
```

| Campo | Contenido |
|---|---|
| `scan_code` | Código de la tecla recién pulsada, mientras se mantiene; 0 si no hay |
| `ascii` | Carácter de esa tecla, según la distribución y Mayús |
| `shift_status` | Modificadores ahora: `STAT_SHIFT`, `STAT_CTRL`, `STAT_ALT`, `STAT_LSHIFT`, `STAT_RSHIFT`, `STAT_LCTRL`, `STAT_RCTRL`, `STAT_LALT`, `STAT_RALT`, `STAT_NUM`, `STAT_CAPS` (en C, `BGC_KSTAT_...`) |

Las teclas pulsadas en el mismo *frame* se entregan una por *frame*, así que no se pierde lo tecleado. `ascii` cubre los caracteres del 32 al 126; las demás letras dan 0, y las teclas sin carácter dan el código de tecla de SDL (Enter 13, Escape 27, las flechas por encima de 1073741824).

```bgd
say(keyboard.scan_code + " " + keyboard.ascii);           // 0 0
```

```c
const bgc_input_state *st = bgc_input_get_state();
printf("%d %d\n", (int)st->keyboard.scancode, (int)st->keyboard.ascii);    // 0 0
```

## mouse

```
BGDScript   mouse.x, mouse.y, mouse.left, ...
C           bgc_input_get_state()->mouse.x, .y, .left, ...
```

| Campo | Contenido |
|---|---|
| `x`, `y` | Posición, en coordenadas de pantalla. 99999 hasta que el ratón se mueve sobre la ventana |
| `left`, `middle`, `right`, `x1`, `x2` | 0 si está suelto; si está pulsado, el número de clics (2 en un doble clic) |
| `wheelup`, `wheeldown`, `wheelleft`, `wheelright` | Pasos de la rueda en este *frame* |

En BGDScript el programa puede escribir `mouse.x` y `mouse.y`; se mantienen hasta que el ratón vuelve a moverse.

**Puntero.** En BGDScript, `mouse.file` y `mouse.graph` dan un gráfico al puntero, que se dibuja en la posición del ratón. Recibe los campos de un proceso: `z` (-512), `angle`, `size`, `size_x`, `size_y`, `flags`, `region`, `clip`, `center`, `alpha`, `color_r`, `color_g`, `color_b`, `blendmode`, `custom_blendmode`, `shader`, `shader_params`.

```bgd
mouse.graph = map_new(8, 8, B_CLEAR);
say(mouse.left + " " + mouse.z);                          // 0 -512
```

En C el gráfico del puntero se fija en `bgc_gfx_cursor` (`<bgdcore/gfx/cursor.h>`).

## mouse_set_relative, mouse_get_motion

```
BGDScript   int mouse_set_relative(int on)
C           int bgc_input_mouse_set_relative(int on);

BGDScript   int mouse_get_motion(int pointer dx, int pointer dy)
C           void bgc_input_mouse_get_motion(int64_t *dx, int64_t *dy);
```

En modo relativo el puntero se oculta y se retiene dentro de la ventana, para juegos que giran o apuntan. `mouse_set_relative` devuelve 0, o -1 si la plataforma no puede. `mouse_get_motion` da cuánto se movió el ratón en este *frame*, en coordenadas de pantalla, en cualquiera de los dos modos.

```bgd
int dx, dy;
say(mouse_set_relative(1));                               // 0
mouse_get_motion(&dx, &dy);
say(dx + " " + dy);                                       // 0 0
mouse_set_relative(0);
```

```c
int64_t dx, dy;
printf("%d\n", bgc_input_mouse_set_relative(1));          // 0
bgc_input_mouse_get_motion(&dx, &dy);
printf("%d %d\n", (int)dx, (int)dy);                      // 0 0
bgc_input_mouse_set_relative(0);
```

## Mandos

```
BGDScript   int joy_numjoysticks()           también: joy_number, number_joy
C           int64_t bgc_joy_num(void);

BGDScript   int joy_select(int joy)          también: select_joy
C           int64_t bgc_joy_select(int64_t joy);

BGDScript   int joy_is_attached()            int joy_is_attached(int joy)
C           int64_t bgc_joy_is_attached(void);      bgc_joy_is_attached_specific(int64_t joy);

BGDScript   string joy_name()                string joy_name(int joy)
C           char *bgc_joy_name(void);        bgc_joy_name_specific(int64_t joy);

BGDScript   int joy_numbuttons()             int joy_numbuttons(int joy)      también: joy_buttons
C           int64_t bgc_joy_buttons(void);   bgc_joy_buttons_specific(int64_t joy);

BGDScript   int joy_numaxes()                int joy_numaxes(int joy)         también: joy_axes
C           int64_t bgc_joy_axes(void);      bgc_joy_axes_specific(int64_t joy);

BGDScript   int joy_numhats()                int joy_numhats(int joy)
C           int64_t bgc_joy_hats(void);      bgc_joy_hats_specific(int64_t joy);

BGDScript   int joy_numballs()               int joy_numballs(int joy)
C           int64_t bgc_joy_balls(void);     bgc_joy_balls_specific(int64_t joy);
```

Los mandos se numeran desde 0, hasta 15. Los que se conectan después toman el primer número libre, y un número vuelve a quedar libre al desconectar su mando.

Cada función tiene dos formas: con el número de mando, o sin él, sobre el elegido con `joy_select`. **Al empezar no hay ningún mando seleccionado**: llama antes a `joy_select`. Devuelve el número elegido, o -1 si está fuera de rango.

Para un número sin mando las cantidades son 0 y el nombre está vacío (`NULL` en C).

```bgd
say(joy_select(0));                                       // 0
if (joy_is_attached())
    say(joy_name() + ": " + joy_numbuttons() + " buttons");
end
say(joy_is_attached(15) + " [" + joy_name(15) + "]");     // 0 []
```

```c
printf("%d\n", (int)bgc_joy_select(0));                   // 0
if (bgc_joy_is_attached())
    fprintf(stderr, "%s: %d buttons\n", bgc_joy_name(), (int)bgc_joy_buttons());
printf("%d\n", (int)bgc_joy_is_attached_specific(15));    // 0
```

## joy_getbutton, joy_getaxis, joy_gethat, joy_getball

```
BGDScript   int joy_getbutton(int button)          int joy_getbutton(int joy, int button)
C           int64_t bgc_joy_get_button(int64_t button);    bgc_joy_get_button_specific(joy, button);

BGDScript   int joy_getaxis(int axis)              int joy_getaxis(int joy, int axis)
C           int64_t bgc_joy_get_position(int64_t axis);    bgc_joy_get_position_specific(joy, axis);

BGDScript   int joy_gethat(int hat)                int joy_gethat(int joy, int hat)
C           int64_t bgc_joy_get_hat(int64_t hat);          bgc_joy_get_hat_specific(joy, hat);

BGDScript   int joy_getball(int ball, int pointer dx, int pointer dy)
            int joy_getball(int joy, int ball, int pointer dx, int pointer dy)
C           int64_t bgc_joy_get_ball(int64_t ball, int64_t *dx, int64_t *dy);
            int64_t bgc_joy_get_ball_specific(int64_t joy, int64_t ball, int64_t *dx, int64_t *dy);
```

`joy_getaxis` tiene también los nombres `joy_getposition` y `get_joy_position`, y `joy_getbutton` el nombre `get_joy_button`.

Un botón o un eje se indica de una de dos formas:

- **Por número**, desde 0, según lo informa el dispositivo. Cambia entre modelos.
- **Por nombre**, el mismo en todos los mandos conocidos: `JOY_BUTTON_A`, `_B`, `_X`, `_Y`, `_BACK`, `_GUIDE`, `_START`, `_LEFTSTICK`, `_RIGHTSTICK`, `_LEFTSHOULDER`, `_RIGHTSHOULDER`, `_DPAD_UP`, `_DPAD_DOWN`, `_DPAD_LEFT`, `_DPAD_RIGHT`, `_MISC1`, `_PADDLE1` ... `_PADDLE4`, `_TOUCHPAD`; `JOY_AXIS_LEFTX`, `_LEFTY`, `_RIGHTX`, `_RIGHTY`, `_TRIGGERLEFT`, `_TRIGGERRIGHT`. En C los nombres empiezan por `BGC_`. La correspondencia es la de SDL; un mando que SDL no conoce no tiene nombres.

Un botón da 0 o 1. Un eje va de -32768 a 32767 (izquierda y arriba son negativos) y un gatillo de 0 a 32767. Un *hat* da `JOY_HAT_CENTERED` (0) o una combinación de `JOY_HAT_UP`, `_RIGHT`, `_DOWN`, `_LEFT`. `joy_getball` da el movimiento de un *trackball* y devuelve 0, o -1 si no hay tal bola.

```bgd
joy_select(15);                                           // ahí no hay ningún mando
say(joy_getbutton(JOY_BUTTON_A) + " " + joy_getaxis(JOY_AXIS_LEFTX));    // 0 0
```

```c
bgc_joy_select(15);
printf("%d %d\n", (int)bgc_joy_get_button(BGC_JOY_BUTTON_A), (int)bgc_joy_get_position(BGC_JOY_AXIS_LEFTX));    // 0 0
```

## joy_query

```
BGDScript   int joy_query(int what)
            int joy_query(int joy, int what)
            int joy_query(int joy, int what, int element)
C           int64_t bgc_joy_query_specific(int64_t joy, int64_t what, int64_t element);
```

| `what` (en C, `BGC_...`) | Resultado |
|---|---|
| `JOY_QUERY_FIRST_ATTACHED` | Número del primer mando, o -1. La única para `joy_query(what)` |
| `JOY_QUERY_ATTACHED` | 1 si está conectado |
| `JOY_QUERY_HAS_RUMBLE`, `_HAS_RUMBLE_TRIGGERS`, `_HAS_LED` | 1 si lo tiene |
| `JOY_QUERY_TYPE` | `JOY_TYPE_GAMECONTROLLER`, `_WHEEL`, `_ARCADE_STICK`, `_FLIGHT_STICK`, `_DANCE_PAD`, `_GUITAR`, `_DRUM_KIT`, `_ARCADE_PAD`, `_THROTTLE`, `_UNKNOWN` |
| `JOY_QUERY_POWERLEVEL` | `JOY_POWER_EMPTY`, `_LOW`, `_MEDIUM`, `_FULL`, `_WIRED`, `_UNKNOWN` |
| `JOY_QUERY_HAS`, `_HAS_BUTTON`, `_HAS_AXIS` | 1 si tiene el botón o el eje `element` |
| Un `JOY_BUTTON_...` o `JOY_AXIS_...` | Su valor, como `joy_getbutton` y `joy_getaxis` |
| `JOY_QUERY_NAME` | En C, un `const char *` convertido a entero. En BGDScript usa `joy_name` |

```bgd
say(joy_query(15, JOY_QUERY_HAS_RUMBLE));                 // 0
```

```c
printf("%d\n", (int)bgc_joy_query_specific(15, BGC_JOY_QUERY_HAS_RUMBLE, 0));    // 0
```

## joy_set

```
BGDScript   int joy_set(int joy, JOY_SET_RUMBLE, int low, int high, int ms)
            int joy_set(int joy, JOY_SET_RUMBLE_TRIGGERS, int left, int right, int ms)
            int joy_set(int joy, JOY_SET_LED, int red, int green, int blue)
C           int64_t bgc_joy_set_specific(int64_t joy, int64_t what, int64_t arg1, int64_t arg2, int64_t arg3);
```

Hace vibrar el mando, con intensidades de 0 a 65535 durante `ms` milisegundos, o fija el color de su luz, cada componente de 0 a 255. Devuelve 0, o -1 si no puede.

```bgd
say(joy_set(15, JOY_SET_RUMBLE, 20000, 20000, 200));      // -1
```

```c
printf("%d\n", (int)bgc_joy_set_specific(15, BGC_JOY_SET_RUMBLE, 20000, 20000, 200));    // -1
```

## joy_getaccel, joy_getgyro

```
BGDScript   int joy_getaccel(float pointer x, float pointer y, float pointer z)
            int joy_getaccel(int joy, float pointer x, float pointer y, float pointer z)
C           int64_t bgc_joy_get_accel(float *x, float *y, float *z);
            int64_t bgc_joy_get_accel_specific(int64_t joy, float *x, float *y, float *z);

BGDScript   int joy_getgyro(...)                        las mismas formas
C           int64_t bgc_joy_get_gyro(...);              bgc_joy_get_gyro_specific(...);
```

Leen el acelerómetro (m/s², gravedad incluida) y el giroscopio (radianes por segundo) de un mando, con los ejes de SDL. Devuelven 0, o -1 si no tiene ese sensor.

```bgd
float ax, ay, az;
say(joy_getaccel(15, &ax, &ay, &az));                     // -1
```

```c
float x, y, z;
printf("%d\n", (int)bgc_joy_get_accel_specific(15, &x, &y, &z));    // -1
```

## touches

```
BGDScript   touches[i].active, .touchId, .fingerId, .x, .y, .pressure        i de 0 a 9
C           bgc_touch_point *bgc_input_touches(void);      void bgc_touch_set_mode(int mode);
```

Un elemento por dedo. `active` dice si está en la pantalla; `x` e `y` van en coordenadas de pantalla y `pressure` de 0 a 1. Un dedo conserva su elemento mientras toca.

`touches` se rellena en Android y Nintendo Switch. En Nintendo Switch el primer dedo además funciona como el ratón: lo mueve y mantiene pulsado el botón izquierdo. En C, `bgc_touch_set_mode(BGC_TOUCH_ON)` antes de `bgc_init` lo lee en otros sistemas; en C los campos son `touch_id` y `finger_id`.

```bgd
say(touches[0].active);                                   // 0
```

```c
printf("%d\n", bgc_input_touches()[0].active);            // 0
```

## sensors

```
BGDScript   sensors[i].active, .type, .instance_id, .name, .values[j]        i de 0 a 31, j de 0 a 5
C           bgc_sensor_data *bgc_input_sensors(void);
```

Los sensores del dispositivo (un teléfono, una consola), que se buscan al arrancar el programa. `type` es `SENSOR_ACCEL`, `SENSOR_GYRO`, `SENSOR_ACCEL_L`, `SENSOR_GYRO_L`, `SENSOR_ACCEL_R`, `SENSOR_GYRO_R` o `SENSOR_UNKNOWN`, y `values` son las últimas lecturas. Un ordenador normalmente no tiene ninguno. Los sensores de un mando se leen con [`joy_getaccel`](#joy_getaccel-joy_getgyro).

```bgd
int i, n = 0;
for (i = 0; i < MAX_SENSORS; i++)
    if (sensors[i].active) n++; end
end
say(n >= 0);                                              // 1
```

```c
int n = 0;
for (int i = 0; i < BGC_MAX_SENSORS; i++) n += bgc_input_sensors()[i].active;
printf("%d\n", n >= 0);                                   // 1
```
