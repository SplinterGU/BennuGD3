# Appendix: constants and variables of `libmod_input`

See [input](02-input.md) for the functions.

## Key codes

Used with `key`, `key_down`, `key_up` and compared with `keyboard.scan_code`. They name a physical key, whatever the keyboard layout.

| Keys | Constants and values |
|---|---|
| Digits | `_1` to `_9` = 2 to 10, `_0` = 11 |
| Top letter row | `_Q _W _E _R _T _Y _U _I _O _P` = 16 to 25 |
| Middle letter row | `_A _S _D _F _G _H _J _K _L` = 30 to 38 |
| Bottom letter row | `_Z _X _C _V _B _N _M` = 44 to 50 |
| Function keys | `_F1` to `_F10` = 59 to 68, `_F11` = 87, `_F12` = 88 |
| Editing | `_ESC` 1, `_BACKSPACE` 14, `_TAB` 15, `_ENTER` 28, `_SPACE` 57 |
| Symbols | `_MINUS` 12, `_PLUS` 13, `_L_BRACKET` 26, `_R_BRACKET` 27, `_SEMICOLON` 39, `_APOSTROPHE` 40, `_WAVE` 41, `_BACKSLASH` 43, `_COMMA` 51, `_POINT` 52, `_SLASH` 53 |
| Extra symbols | `_LESS` 89, `_EQUALS` 90, `_GREATER` 91, `_ASTERISK` 92 |
| Arrows and navigation | `_HOME` 71, `_UP` 72, `_PGUP` 73, `_LEFT` 75, `_RIGHT` 77, `_END` 79, `_DOWN` 80, `_PGDN` 81, `_INS` 82, `_DEL` 83 |
| Modifiers, either side | `_CONTROL` 29, `_ALT` 56 |
| Modifiers, one side | `_L_SHIFT` 42, `_R_SHIFT` 54, `_R_ALT` 93, `_R_CONTROL` 94, `_L_ALT` 95, `_L_CONTROL` 96 |
| Locks and system | `_CAPS_LOCK` 58, `_NUM_LOCK` 69, `_SCROLL_LOCK` 70, `_MENU` 97, `_L_WINDOWS` 98, `_R_WINDOWS` 99, `_PRN_SCR` 112 |
| Number pad | `_C_ASTERISK` 55, `_C_MINUS` 74, `_C_CENTER` 76, `_C_PLUS` 78, `_C_ENTER` 100, `_C_HOME` 101, `_C_UP` 102, `_C_PGUP` 103, `_C_LEFT` 104, `_C_RIGHT` 105, `_C_END` 106, `_C_DOWN` 107, `_C_PGDN` 108, `_C_INS` 109, `_C_DEL` 110, `_C_BACKSLASH` 111 |

The number pad names follow the keys without Num Lock: `_C_END` is the pad key 1, `_C_CENTER` the 5, `_C_INS` the 0, `_C_DEL` the point and `_C_BACKSLASH` the divide key.

## Keyboard modifiers

Bits of `keyboard.shift_status`; test them with `&`.

| Constant | Value | Active |
|---|---|---|
| `STAT_RSHIFT`, `STAT_LSHIFT` | 1, 2 | Right, left shift |
| `STAT_CTRL`, `STAT_ALT` | 4, 8 | Either control, either alt |
| `STAT_RCTRL`, `STAT_LCTRL` | 16, 32 | Right, left control |
| `STAT_RALT`, `STAT_LALT` | 64, 128 | Right, left alt |
| `STAT_NUM`, `STAT_CAPS` | 256, 512 | Num Lock, Caps Lock |
| `STAT_SHIFT` | 1024 | Either shift |

## Joysticks

| Constants | Values | Meaning | Used with |
|---|---|---|---|
| `JOY_BUTTON_A`, `_B`, `_X`, `_Y`, `_BACK`, `_GUIDE`, `_START`, `_LEFTSTICK`, `_RIGHTSTICK`, `_LEFTSHOULDER`, `_RIGHTSHOULDER` | 256 to 266 | Buttons of a game controller, by position | `joy_getbutton`, `joy_query` |
| `JOY_BUTTON_DPAD_UP`, `_DOWN`, `_LEFT`, `_RIGHT` | 267 to 270 | Directional pad | same |
| `JOY_BUTTON_MISC1`, `_PADDLE1` to `_PADDLE4`, `_TOUCHPAD` | 271 to 276 | Share or microphone button, back paddles, touchpad click | same |
| `JOY_AXIS_LEFTX`, `_LEFTY`, `_RIGHTX`, `_RIGHTY` | 277 to 280 | Sticks | `joy_getaxis`, `joy_query` |
| `JOY_AXIS_TRIGGERLEFT`, `_TRIGGERRIGHT` | 281, 282 | Triggers | same |
| `JOY_HAT_CENTERED`, `_UP`, `_RIGHT`, `_DOWN`, `_LEFT` | 0, 1, 2, 4, 8 | Position of a hat | `joy_gethat` |
| `JOY_HAT_RIGHTUP`, `_RIGHTDOWN`, `_LEFTUP`, `_LEFTDOWN` | 3, 6, 9, 12 | Diagonals | same |

### joy_query and joy_set

| Constants | Values | Meaning |
|---|---|---|
| `JOY_QUERY_FIRST_ATTACHED`, `_ATTACHED` | 1, 2 | First joystick connected; whether it is connected |
| `JOY_QUERY_HAS_LED`, `_HAS_RUMBLE`, `_HAS_RUMBLE_TRIGGERS` | 3 to 5 | Whether it has it |
| `JOY_QUERY_NAME`, `_TYPE`, `_POWERLEVEL` | 6 to 8 | Name, `JOY_TYPE_*`, `JOY_POWER_*` |
| `JOY_QUERY_HAS`, `_HAS_BUTTON`, `_HAS_AXIS` | 9 to 11 | Whether it has a button or axis |
| `JOY_SET_RUMBLE`, `_RUMBLE_TRIGGERS`, `_LED` | 12 to 14 | What `joy_set` changes |
| `JOY_TYPE_UNKNOWN`, `_GAMECONTROLLER`, `_WHEEL`, `_ARCADE_STICK`, `_FLIGHT_STICK`, `_DANCE_PAD`, `_GUITAR`, `_DRUM_KIT`, `_ARCADE_PAD`, `_THROTTLE` | 0 to 9 | Kind of device |
| `JOY_POWER_UNKNOWN`, `_EMPTY`, `_LOW`, `_MEDIUM`, `_FULL`, `_WIRED` | -1 to 4 | Battery: up to 5 %, 20 %, 70 %, 100 %, or wired |

## Sensors

| Constant | Value | Meaning |
|---|---|---|
| `MAX_SENSORS` | 32 | Elements of `sensors[]` |
| `MAX_SENSORS_VALUES` | 6 | Elements of `sensors[].values[]` |
| `SENSOR_INVALID`, `SENSOR_UNKNOWN` | -1, 0 | No sensor; a sensor of another kind |
| `SENSOR_ACCEL`, `SENSOR_GYRO` | 1, 2 | Accelerometer, gyroscope |
| `SENSOR_ACCEL_L`, `SENSOR_GYRO_L`, `SENSOR_ACCEL_R`, `SENSOR_GYRO_R` | 3 to 6 | The same, of the left or right half of a split controller |

## Global variables

| Variable | Contents |
|---|---|
| `keyboard.scan_code` | Code of the key just pressed, while it is held; 0 if none |
| `keyboard.ascii` | Character of that key, following the keyboard layout and shift |
| `keyboard.shift_status` | Modifiers held now (`STAT_*`) |
| `touches[0..9].active` | 1 while the finger is on the screen |
| `touches[].touchId`, `.fingerId` | Device and finger identifiers |
| `touches[].x`, `.y` | Position, in screen coordinates |
| `touches[].pressure` | 0 to 1 |
| `sensors[0..31].active`, `.type` | Whether the element is in use, and its `SENSOR_*` |
| `sensors[].instance_id`, `.name` | Identifier and name of the sensor |
| `sensors[].values[0..5]` | Last readings |

`mouse` is declared by `libmod_gfx`: see [its appendix](05-reference-graphics.md#mouse). The module has no local variables.
