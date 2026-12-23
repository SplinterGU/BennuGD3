# 2. Reference: input

Keyboard, mouse, joysticks, touch screens and sensors. In BGDScript they come from `libmod_input`; the `mouse` structure comes from `libmod_gfx`. In C they are in `<bgdcore/input.h>`.

| Name | What it is |
|---|---|
| [`key`, `key_down`, `key_up`](#key-key_down-key_up) | State of a key |
| [`keyboard`](#keyboard) | Last key and modifiers |
| [`mouse`](#mouse) | Pointer, buttons and wheel |
| [`mouse_set_relative`, `mouse_get_motion`](#mouse_set_relative-mouse_get_motion) | Mouse movement without limits |
| [`joy_numjoysticks`, `joy_select`, ...](#joysticks) | Which joysticks there are |
| [`joy_getbutton`, `joy_getaxis`, ...](#joy_getbutton-joy_getaxis-joy_gethat-joy_getball) | Buttons, sticks and triggers |
| [`joy_query`](#joy_query) | What a joystick can do |
| [`joy_set`](#joy_set) | Rumble and light |
| [`joy_getaccel`, `joy_getgyro`](#joy_getaccel-joy_getgyro) | Motion sensors of a joystick |
| [`touches`](#touches) | Fingers on the screen |
| [`sensors`](#sensors) | Sensors of the device |

## Common concepts

Input is read once per frame: what these functions and structures say changes only at a `frame`.

The keyboard and the mouse belong to the window: without `set_mode` nothing arrives.

**In C**, start with `BGC_INIT_INPUT` and either use the dispatcher, which reads input by itself, or call `bgc_input_update()` once per frame. The state is in `bgc_input_get_state()`.

## Example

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

BGDScript   int key_down(int code)          also: keydown
C           int bgc_key_down(int code);

BGDScript   int key_up(int code)            also: keyup
C           int bgc_key_up(int code);
```

`key` is non-zero while the key is held. `key_down` and `key_up` are 1 only during the frame in which it was pressed or released.

```bgd
say(key(_A) + " " + key_down(_A) + " " + key_up(_A));     // 0 0 0
```

```c
printf("%d %d %d\n", bgc_key_pressed(BGC_KEY_A), bgc_key_down(BGC_KEY_A), bgc_key_up(BGC_KEY_A));    // 0 0 0
```

**Codes.** A code names a position of the keyboard (US layout), not the character printed on the key. In C the constants of `<bgdcore/keys.h>` begin with `BGC_KEY_`.

| Keys | Constants |
|---|---|
| Letters and digits | `_A` ... `_Z`, `_0` ... `_9` (the digits of the number pad too) |
| Function keys | `_F1` ... `_F12` |
| Arrows and editing | `_UP`, `_DOWN`, `_LEFT`, `_RIGHT`, `_HOME`, `_END`, `_PGUP`, `_PGDN`, `_INS`, `_DEL`, `_BACKSPACE`, `_TAB`, `_ENTER`, `_ESC`, `_SPACE` |
| Modifiers | `_CONTROL`, `_ALT` (either side), `_L_CONTROL`, `_R_CONTROL`, `_L_ALT`, `_R_ALT`, `_L_SHIFT`, `_R_SHIFT`, `_CAPS_LOCK`, `_NUM_LOCK`, `_SCROLL_LOCK`, `_L_WINDOWS`, `_R_WINDOWS`, `_MENU` |
| Punctuation | `_MINUS`, `_PLUS`, `_L_BRACKET`, `_R_BRACKET`, `_SEMICOLON`, `_APOSTROPHE`, `_WAVE`, `_BACKSLASH`, `_COMMA`, `_POINT`, `_SLASH`, `_LESS`, `_GREATER`, `_PRN_SCR` |
| Number pad | `_C_INS`, `_C_END`, `_C_DOWN`, `_C_PGDN`, `_C_LEFT`, `_C_CENTER`, `_C_RIGHT`, `_C_HOME`, `_C_UP`, `_C_PGUP` (0 to 9, in that order); `_C_DEL` (point), `_C_ENTER`, `_C_BACKSLASH` (divide), `_C_ASTERISK`, `_C_MINUS`, `_C_PLUS` |

The number pad has its own codes: `_1`, `_UP`, `_ENTER`... do not answer to it, whatever Num Lock says. `_EQUALS` is **not** the `=` key: it answers to the `+` of the number pad, the same as `_C_PLUS`. Keys are physical positions, named after the US layout: `_PLUS` is the second key to the right of `0` (`=` there, another character on other layouts). `_ASTERISK` is never pressed.

On Android the back button is `_ESC`.

## keyboard

```
BGDScript   keyboard.scan_code, keyboard.ascii, keyboard.shift_status
C           bgc_input_get_state()->keyboard.scancode, .ascii, .shift_status
```

| Field | Contents |
|---|---|
| `scan_code` | Code of the key just pressed, while it is held; 0 if none |
| `ascii` | Character of that key, following the keyboard layout and shift |
| `shift_status` | Modifiers now: `STAT_SHIFT`, `STAT_CTRL`, `STAT_ALT`, `STAT_LSHIFT`, `STAT_RSHIFT`, `STAT_LCTRL`, `STAT_RCTRL`, `STAT_LALT`, `STAT_RALT`, `STAT_NUM`, `STAT_CAPS` (in C, `BGC_KSTAT_...`) |

Keys pressed in the same frame are given one per frame, so typing is not lost. `ascii` covers the characters from 32 to 126; other letters give 0, and keys without a character give the SDL key code (Enter 13, Escape 27, arrows above 1073741824).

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

| Field | Contents |
|---|---|
| `x`, `y` | Position, in screen coordinates. 99999 until the mouse moves over the window |
| `left`, `middle`, `right`, `x1`, `x2` | 0 if released; if held, the number of clicks (2 for a double click) |
| `wheelup`, `wheeldown`, `wheelleft`, `wheelright` | Steps of the wheel in this frame |

In BGDScript the program can write `mouse.x` and `mouse.y`; they stay until the mouse moves again.

**Pointer.** In BGDScript, `mouse.file` and `mouse.graph` give the pointer a graphic, drawn at the mouse position. It takes the fields of a process: `z` (-512), `angle`, `size`, `size_x`, `size_y`, `flags`, `region`, `clip`, `center`, `alpha`, `color_r`, `color_g`, `color_b`, `blendmode`, `custom_blendmode`, `shader`, `shader_params`.

```bgd
mouse.graph = map_new(8, 8, B_CLEAR);
say(mouse.left + " " + mouse.z);                          // 0 -512
```

In C the pointer graphic is set in `bgc_gfx_cursor` (`<bgdcore/gfx/cursor.h>`).

## mouse_set_relative, mouse_get_motion

```
BGDScript   int mouse_set_relative(int on)
C           int bgc_input_mouse_set_relative(int on);

BGDScript   int mouse_get_motion(int pointer dx, int pointer dy)
C           void bgc_input_mouse_get_motion(int64_t *dx, int64_t *dy);
```

In relative mode the pointer is hidden and kept inside the window, for games that turn or aim. `mouse_set_relative` returns 0, or -1 if the platform cannot. `mouse_get_motion` gives how much the mouse moved in this frame, in screen coordinates, in either mode.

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

## Joysticks

```
BGDScript   int joy_numjoysticks()           also: joy_number, number_joy
C           int64_t bgc_joy_num(void);

BGDScript   int joy_select(int joy)          also: select_joy
C           int64_t bgc_joy_select(int64_t joy);

BGDScript   int joy_is_attached()            int joy_is_attached(int joy)
C           int64_t bgc_joy_is_attached(void);      bgc_joy_is_attached_specific(int64_t joy);

BGDScript   string joy_name()                string joy_name(int joy)
C           char *bgc_joy_name(void);        bgc_joy_name_specific(int64_t joy);

BGDScript   int joy_numbuttons()             int joy_numbuttons(int joy)      also: joy_buttons
C           int64_t bgc_joy_buttons(void);   bgc_joy_buttons_specific(int64_t joy);

BGDScript   int joy_numaxes()                int joy_numaxes(int joy)         also: joy_axes
C           int64_t bgc_joy_axes(void);      bgc_joy_axes_specific(int64_t joy);

BGDScript   int joy_numhats()                int joy_numhats(int joy)
C           int64_t bgc_joy_hats(void);      bgc_joy_hats_specific(int64_t joy);

BGDScript   int joy_numballs()               int joy_numballs(int joy)
C           int64_t bgc_joy_balls(void);     bgc_joy_balls_specific(int64_t joy);
```

Joysticks are numbered from 0, up to 15. Those connected later take the first free number, and a number is free again when its joystick is unplugged.

Each function has two forms: with the joystick number, or without it, on the one chosen with `joy_select`. **No joystick is selected at the start**: call `joy_select` first. It returns the number chosen, or -1 if it is out of range.

For a number with no joystick the counts are 0 and the name is empty (`NULL` in C).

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

`joy_getaxis` also has the names `joy_getposition` and `get_joy_position`, and `joy_getbutton` the name `get_joy_button`.

A button or axis is given in one of two ways:

- **By number**, from 0, as the device reports it. It differs between models.
- **By name**, the same on every known controller: `JOY_BUTTON_A`, `_B`, `_X`, `_Y`, `_BACK`, `_GUIDE`, `_START`, `_LEFTSTICK`, `_RIGHTSTICK`, `_LEFTSHOULDER`, `_RIGHTSHOULDER`, `_DPAD_UP`, `_DPAD_DOWN`, `_DPAD_LEFT`, `_DPAD_RIGHT`, `_MISC1`, `_PADDLE1` ... `_PADDLE4`, `_TOUCHPAD`; `JOY_AXIS_LEFTX`, `_LEFTY`, `_RIGHTX`, `_RIGHTY`, `_TRIGGERLEFT`, `_TRIGGERRIGHT`. In C the names begin with `BGC_`. The mapping is that of SDL; a joystick SDL does not know has no names.

A button gives 0 or 1. An axis goes from -32768 to 32767 (left and up are negative) and a trigger from 0 to 32767. A hat gives `JOY_HAT_CENTERED` (0) or a combination of `JOY_HAT_UP`, `_RIGHT`, `_DOWN`, `_LEFT`. `joy_getball` gives the movement of a trackball and returns 0, or -1 if there is no such ball.

```bgd
joy_select(15);                                           // no joystick there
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

| `what` (in C, `BGC_...`) | Result |
|---|---|
| `JOY_QUERY_FIRST_ATTACHED` | Number of the first joystick, or -1. The only one for `joy_query(what)` |
| `JOY_QUERY_ATTACHED` | 1 if connected |
| `JOY_QUERY_HAS_RUMBLE`, `_HAS_RUMBLE_TRIGGERS`, `_HAS_LED` | 1 if it has it |
| `JOY_QUERY_TYPE` | `JOY_TYPE_GAMECONTROLLER`, `_WHEEL`, `_ARCADE_STICK`, `_FLIGHT_STICK`, `_DANCE_PAD`, `_GUITAR`, `_DRUM_KIT`, `_ARCADE_PAD`, `_THROTTLE`, `_UNKNOWN` |
| `JOY_QUERY_POWERLEVEL` | `JOY_POWER_EMPTY`, `_LOW`, `_MEDIUM`, `_FULL`, `_WIRED`, `_UNKNOWN` |
| `JOY_QUERY_HAS`, `_HAS_BUTTON`, `_HAS_AXIS` | 1 if it has the button or axis `element` |
| A `JOY_BUTTON_...` or `JOY_AXIS_...` | Its value, as `joy_getbutton` and `joy_getaxis` |
| `JOY_QUERY_NAME` | In C, a `const char *` cast to integer. In BGDScript use `joy_name` |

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

Makes the joystick vibrate, with strengths from 0 to 65535 during `ms` milliseconds, or sets the color of its light, each component from 0 to 255. Returns 0, or -1 if it cannot.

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

BGDScript   int joy_getgyro(...)                        the same forms
C           int64_t bgc_joy_get_gyro(...);              bgc_joy_get_gyro_specific(...);
```

Read the accelerometer (m/s², gravity included) and the gyroscope (radians per second) of a controller, with the axes of SDL. Return 0, or -1 if it has no such sensor.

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
BGDScript   touches[i].active, .touchId, .fingerId, .x, .y, .pressure        i from 0 to 9
C           bgc_touch_point *bgc_input_touches(void);      void bgc_touch_set_mode(int mode);
```

One element per finger. `active` says if it is on the screen; `x` and `y` are in screen coordinates and `pressure` goes from 0 to 1. A finger keeps its element while it touches.

`touches` is filled on Android and Nintendo Switch. On Nintendo Switch the first finger also works as the mouse: it moves it and holds the left button. In C, `bgc_touch_set_mode(BGC_TOUCH_ON)` before `bgc_init` reads it on other systems; in C the fields are `touch_id` and `finger_id`.

```bgd
say(touches[0].active);                                   // 0
```

```c
printf("%d\n", bgc_input_touches()[0].active);            // 0
```

## sensors

```
BGDScript   sensors[i].active, .type, .instance_id, .name, .values[j]        i from 0 to 31, j from 0 to 5
C           bgc_sensor_data *bgc_input_sensors(void);
```

The sensors of the device (a phone, a console), found when the program starts. `type` is `SENSOR_ACCEL`, `SENSOR_GYRO`, `SENSOR_ACCEL_L`, `SENSOR_GYRO_L`, `SENSOR_ACCEL_R`, `SENSOR_GYRO_R` or `SENSOR_UNKNOWN`, and `values` are the last readings. A computer usually has none. The sensors of a controller are read with [`joy_getaccel`](#joy_getaccel-joy_getgyro).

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
