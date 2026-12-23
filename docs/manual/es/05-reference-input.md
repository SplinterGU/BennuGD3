# Apéndice: constantes y variables de `libmod_input`

Ver [entrada](02-input.md) para las funciones.

## Códigos de tecla

Se usan con `key`, `key_down`, `key_up` y se comparan con `keyboard.scan_code`. Nombran una tecla física, sea cual sea la distribución del teclado.

| Teclas | Constantes y valores |
|---|---|
| Dígitos | `_1` a `_9` = 2 a 10, `_0` = 11 |
| Fila superior de letras | `_Q _W _E _R _T _Y _U _I _O _P` = 16 a 25 |
| Fila central de letras | `_A _S _D _F _G _H _J _K _L` = 30 a 38 |
| Fila inferior de letras | `_Z _X _C _V _B _N _M` = 44 a 50 |
| Teclas de función | `_F1` a `_F10` = 59 a 68, `_F11` = 87, `_F12` = 88 |
| Edición | `_ESC` 1, `_BACKSPACE` 14, `_TAB` 15, `_ENTER` 28, `_SPACE` 57 |
| Símbolos | `_MINUS` 12, `_PLUS` 13, `_L_BRACKET` 26, `_R_BRACKET` 27, `_SEMICOLON` 39, `_APOSTROPHE` 40, `_WAVE` 41, `_BACKSLASH` 43, `_COMMA` 51, `_POINT` 52, `_SLASH` 53 |
| Símbolos adicionales | `_LESS` 89, `_EQUALS` 90, `_GREATER` 91, `_ASTERISK` 92 |
| Flechas y navegación | `_HOME` 71, `_UP` 72, `_PGUP` 73, `_LEFT` 75, `_RIGHT` 77, `_END` 79, `_DOWN` 80, `_PGDN` 81, `_INS` 82, `_DEL` 83 |
| Modificadores, cualquier lado | `_CONTROL` 29, `_ALT` 56 |
| Modificadores, un lado | `_L_SHIFT` 42, `_R_SHIFT` 54, `_R_ALT` 93, `_R_CONTROL` 94, `_L_ALT` 95, `_L_CONTROL` 96 |
| Bloqueos y sistema | `_CAPS_LOCK` 58, `_NUM_LOCK` 69, `_SCROLL_LOCK` 70, `_MENU` 97, `_L_WINDOWS` 98, `_R_WINDOWS` 99, `_PRN_SCR` 112 |
| Teclado numérico | `_C_ASTERISK` 55, `_C_MINUS` 74, `_C_CENTER` 76, `_C_PLUS` 78, `_C_ENTER` 100, `_C_HOME` 101, `_C_UP` 102, `_C_PGUP` 103, `_C_LEFT` 104, `_C_RIGHT` 105, `_C_END` 106, `_C_DOWN` 107, `_C_PGDN` 108, `_C_INS` 109, `_C_DEL` 110, `_C_BACKSLASH` 111 |

Los nombres del teclado numérico siguen a las teclas sin Bloq Num: `_C_END` es la tecla 1, `_C_CENTER` la 5, `_C_INS` la 0, `_C_DEL` el punto y `_C_BACKSLASH` la de dividir.

## Modificadores del teclado

Bits de `keyboard.shift_status`; compruébalos con `&`.

| Constante | Valor | Activo |
|---|---|---|
| `STAT_RSHIFT`, `STAT_LSHIFT` | 1, 2 | Mayús derecha, izquierda |
| `STAT_CTRL`, `STAT_ALT` | 4, 8 | Cualquier Control, cualquier Alt |
| `STAT_RCTRL`, `STAT_LCTRL` | 16, 32 | Control derecho, izquierdo |
| `STAT_RALT`, `STAT_LALT` | 64, 128 | Alt derecho, izquierdo |
| `STAT_NUM`, `STAT_CAPS` | 256, 512 | Bloq Num, Bloq Mayús |
| `STAT_SHIFT` | 1024 | Cualquier Mayús |

## Mandos

| Constantes | Valores | Significado | Se usa con |
|---|---|---|---|
| `JOY_BUTTON_A`, `_B`, `_X`, `_Y`, `_BACK`, `_GUIDE`, `_START`, `_LEFTSTICK`, `_RIGHTSTICK`, `_LEFTSHOULDER`, `_RIGHTSHOULDER` | 256 a 266 | Botones de un mando de juego, por posición | `joy_getbutton`, `joy_query` |
| `JOY_BUTTON_DPAD_UP`, `_DOWN`, `_LEFT`, `_RIGHT` | 267 a 270 | Cruceta | igual |
| `JOY_BUTTON_MISC1`, `_PADDLE1` a `_PADDLE4`, `_TOUCHPAD` | 271 a 276 | Botón de compartir o de micrófono, levas traseras, pulsación del panel táctil | igual |
| `JOY_AXIS_LEFTX`, `_LEFTY`, `_RIGHTX`, `_RIGHTY` | 277 a 280 | *Sticks* | `joy_getaxis`, `joy_query` |
| `JOY_AXIS_TRIGGERLEFT`, `_TRIGGERRIGHT` | 281, 282 | Gatillos | igual |
| `JOY_HAT_CENTERED`, `_UP`, `_RIGHT`, `_DOWN`, `_LEFT` | 0, 1, 2, 4, 8 | Posición de un *hat* | `joy_gethat` |
| `JOY_HAT_RIGHTUP`, `_RIGHTDOWN`, `_LEFTUP`, `_LEFTDOWN` | 3, 6, 9, 12 | Diagonales | igual |

### joy_query y joy_set

| Constantes | Valores | Significado |
|---|---|---|
| `JOY_QUERY_FIRST_ATTACHED`, `_ATTACHED` | 1, 2 | Primer mando conectado; si está conectado |
| `JOY_QUERY_HAS_LED`, `_HAS_RUMBLE`, `_HAS_RUMBLE_TRIGGERS` | 3 a 5 | Si lo tiene |
| `JOY_QUERY_NAME`, `_TYPE`, `_POWERLEVEL` | 6 a 8 | Nombre, `JOY_TYPE_*`, `JOY_POWER_*` |
| `JOY_QUERY_HAS`, `_HAS_BUTTON`, `_HAS_AXIS` | 9 a 11 | Si tiene un botón o un eje |
| `JOY_SET_RUMBLE`, `_RUMBLE_TRIGGERS`, `_LED` | 12 a 14 | Qué cambia `joy_set` |
| `JOY_TYPE_UNKNOWN`, `_GAMECONTROLLER`, `_WHEEL`, `_ARCADE_STICK`, `_FLIGHT_STICK`, `_DANCE_PAD`, `_GUITAR`, `_DRUM_KIT`, `_ARCADE_PAD`, `_THROTTLE` | 0 a 9 | Clase de dispositivo |
| `JOY_POWER_UNKNOWN`, `_EMPTY`, `_LOW`, `_MEDIUM`, `_FULL`, `_WIRED` | -1 a 4 | Batería: hasta 5 %, 20 %, 70 %, 100 %, o por cable |

## Sensores

| Constante | Valor | Significado |
|---|---|---|
| `MAX_SENSORS` | 32 | Elementos de `sensors[]` |
| `MAX_SENSORS_VALUES` | 6 | Elementos de `sensors[].values[]` |
| `SENSOR_INVALID`, `SENSOR_UNKNOWN` | -1, 0 | Sin sensor; un sensor de otra clase |
| `SENSOR_ACCEL`, `SENSOR_GYRO` | 1, 2 | Acelerómetro, giroscopio |
| `SENSOR_ACCEL_L`, `SENSOR_GYRO_L`, `SENSOR_ACCEL_R`, `SENSOR_GYRO_R` | 3 a 6 | Lo mismo, de la mitad izquierda o derecha de un mando partido |

## Variables globales

| Variable | Contenido |
|---|---|
| `keyboard.scan_code` | Código de la tecla recién pulsada, mientras se mantiene; 0 si no hay |
| `keyboard.ascii` | Carácter de esa tecla, según la distribución y Mayús |
| `keyboard.shift_status` | Modificadores mantenidos ahora (`STAT_*`) |
| `touches[0..9].active` | 1 mientras el dedo está en la pantalla |
| `touches[].touchId`, `.fingerId` | Identificadores del dispositivo y del dedo |
| `touches[].x`, `.y` | Posición, en coordenadas de pantalla |
| `touches[].pressure` | De 0 a 1 |
| `sensors[0..31].active`, `.type` | Si el elemento está en uso, y su `SENSOR_*` |
| `sensors[].instance_id`, `.name` | Identificador y nombre del sensor |
| `sensors[].values[0..5]` | Últimas lecturas |

`mouse` la declara `libmod_gfx`: ver [su apéndice](05-reference-graphics.md#mouse). El módulo no tiene variables locales.
