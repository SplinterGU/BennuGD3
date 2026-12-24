# Apéndice: constantes y variables de `libmod_input`

Ver [entrada](02-input.md) para las funciones.

## Códigos de tecla

Se usan con `key`, `key_down`, `key_up` y se comparan con `keyboard.scan_code`. Nombran una tecla física, sea cual sea la distribución del teclado.

| Teclas | Constantes y valores |
|---|---|
| Dígitos | `_1` (BGDScript) / `BGC_KEY_1` (C) 2, `_2` (BGDScript) / `BGC_KEY_2` (C) 3, `_3` (BGDScript) / `BGC_KEY_3` (C) 4, `_4` (BGDScript) / `BGC_KEY_4` (C) 5, `_5` (BGDScript) / `BGC_KEY_5` (C) 6, `_6` (BGDScript) / `BGC_KEY_6` (C) 7, `_7` (BGDScript) / `BGC_KEY_7` (C) 8, `_8` (BGDScript) / `BGC_KEY_8` (C) 9, `_9` (BGDScript) / `BGC_KEY_9` (C) 10, `_0` (BGDScript) / `BGC_KEY_0` (C) 11 |
| Fila superior de letras | `_Q` (BGDScript) / `BGC_KEY_Q` (C) 16, `_W` (BGDScript) / `BGC_KEY_W` (C) 17, `_E` (BGDScript) / `BGC_KEY_E` (C) 18, `_R` (BGDScript) / `BGC_KEY_R` (C) 19, `_T` (BGDScript) / `BGC_KEY_T` (C) 20, `_Y` (BGDScript) / `BGC_KEY_Y` (C) 21, `_U` (BGDScript) / `BGC_KEY_U` (C) 22, `_I` (BGDScript) / `BGC_KEY_I` (C) 23, `_O` (BGDScript) / `BGC_KEY_O` (C) 24, `_P` (BGDScript) / `BGC_KEY_P` (C) 25 |
| Fila central de letras | `_A` (BGDScript) / `BGC_KEY_A` (C) 30, `_S` (BGDScript) / `BGC_KEY_S` (C) 31, `_D` (BGDScript) / `BGC_KEY_D` (C) 32, `_F` (BGDScript) / `BGC_KEY_F` (C) 33, `_G` (BGDScript) / `BGC_KEY_G` (C) 34, `_H` (BGDScript) / `BGC_KEY_H` (C) 35, `_J` (BGDScript) / `BGC_KEY_J` (C) 36, `_K` (BGDScript) / `BGC_KEY_K` (C) 37, `_L` (BGDScript) / `BGC_KEY_L` (C) 38 |
| Fila inferior de letras | `_Z` (BGDScript) / `BGC_KEY_Z` (C) 44, `_X` (BGDScript) / `BGC_KEY_X` (C) 45, `_C` (BGDScript) / `BGC_KEY_C` (C) 46, `_V` (BGDScript) / `BGC_KEY_V` (C) 47, `_B` (BGDScript) / `BGC_KEY_B` (C) 48, `_N` (BGDScript) / `BGC_KEY_N` (C) 49, `_M` (BGDScript) / `BGC_KEY_M` (C) 50 |
| Teclas de función | `_F1` (BGDScript) / `BGC_KEY_F1` (C) 59, `_F2` (BGDScript) / `BGC_KEY_F2` (C) 60, `_F3` (BGDScript) / `BGC_KEY_F3` (C) 61, `_F4` (BGDScript) / `BGC_KEY_F4` (C) 62, `_F5` (BGDScript) / `BGC_KEY_F5` (C) 63, `_F6` (BGDScript) / `BGC_KEY_F6` (C) 64, `_F7` (BGDScript) / `BGC_KEY_F7` (C) 65, `_F8` (BGDScript) / `BGC_KEY_F8` (C) 66, `_F9` (BGDScript) / `BGC_KEY_F9` (C) 67, `_F10` (BGDScript) / `BGC_KEY_F10` (C) 68, `_F11` (BGDScript) / `BGC_KEY_F11` (C) = 87, `_F12` (BGDScript) / `BGC_KEY_F12` (C) = 88 |
| Edición | `_ESC` (BGDScript) / `BGC_KEY_ESC` (C) 1, `_BACKSPACE` (BGDScript) / `BGC_KEY_BACKSPACE` (C) 14, `_TAB` (BGDScript) / `BGC_KEY_TAB` (C) 15, `_ENTER` (BGDScript) / `BGC_KEY_ENTER` (C) 28, `_SPACE` (BGDScript) / `BGC_KEY_SPACE` (C) 57 |
| Símbolos | `_MINUS` (BGDScript) / `BGC_KEY_MINUS` (C) 12, `_PLUS` (BGDScript) / `BGC_KEY_PLUS` (C) 13, `_L_BRACKET` (BGDScript) / `BGC_KEY_L_BRACKET` (C) 26, `_R_BRACKET` (BGDScript) / `BGC_KEY_R_BRACKET` (C) 27, `_SEMICOLON` (BGDScript) / `BGC_KEY_SEMICOLON` (C) 39, `_APOSTROPHE` (BGDScript) / `BGC_KEY_APOSTROPHE` (C) 40, `_WAVE` (BGDScript) / `BGC_KEY_WAVE` (C) 41, `_BACKSLASH` (BGDScript) / `BGC_KEY_BACKSLASH` (C) 43, `_COMMA` (BGDScript) / `BGC_KEY_COMMA` (C) 51, `_POINT` (BGDScript) / `BGC_KEY_POINT` (C) 52, `_SLASH` (BGDScript) / `BGC_KEY_SLASH` (C) 53 |
| Símbolos adicionales | `_LESS` (BGDScript) / `BGC_KEY_LESS` (C) 89, `_EQUALS` (BGDScript) / `BGC_KEY_EQUALS` (C) 90, `_GREATER` (BGDScript) / `BGC_KEY_GREATER` (C) 91, `_ASTERISK` (BGDScript) / `BGC_KEY_ASTERISK` (C) 92 |
| Flechas y navegación | `_HOME` (BGDScript) / `BGC_KEY_HOME` (C) 71, `_UP` (BGDScript) / `BGC_KEY_UP` (C) 72, `_PGUP` (BGDScript) / `BGC_KEY_PGUP` (C) 73, `_LEFT` (BGDScript) / `BGC_KEY_LEFT` (C) 75, `_RIGHT` (BGDScript) / `BGC_KEY_RIGHT` (C) 77, `_END` (BGDScript) / `BGC_KEY_END` (C) 79, `_DOWN` (BGDScript) / `BGC_KEY_DOWN` (C) 80, `_PGDN` (BGDScript) / `BGC_KEY_PGDN` (C) 81, `_INS` (BGDScript) / `BGC_KEY_INS` (C) 82, `_DEL` (BGDScript) / `BGC_KEY_DEL` (C) 83 |
| Modificadores, cualquier lado | `_CONTROL` (BGDScript) / `BGC_KEY_CONTROL` (C) 29, `_ALT` (BGDScript) / `BGC_KEY_ALT` (C) 56 |
| Modificadores, un lado | `_L_SHIFT` (BGDScript) / `BGC_KEY_L_SHIFT` (C) 42, `_R_SHIFT` (BGDScript) / `BGC_KEY_R_SHIFT` (C) 54, `_R_ALT` (BGDScript) / `BGC_KEY_R_ALT` (C) 93, `_R_CONTROL` (BGDScript) / `BGC_KEY_R_CONTROL` (C) 94, `_L_ALT` (BGDScript) / `BGC_KEY_L_ALT` (C) 95, `_L_CONTROL` (BGDScript) / `BGC_KEY_L_CONTROL` (C) 96 |
| Bloqueos y sistema | `_CAPS_LOCK` (BGDScript) / `BGC_KEY_CAPS_LOCK` (C) 58, `_NUM_LOCK` (BGDScript) / `BGC_KEY_NUM_LOCK` (C) 69, `_SCROLL_LOCK` (BGDScript) / `BGC_KEY_SCROLL_LOCK` (C) 70, `_MENU` (BGDScript) / `BGC_KEY_MENU` (C) 97, `_L_WINDOWS` (BGDScript) / `BGC_KEY_L_WINDOWS` (C) 98, `_R_WINDOWS` (BGDScript) / `BGC_KEY_R_WINDOWS` (C) 99, `_PRN_SCR` (BGDScript) / `BGC_KEY_PRN_SCR` (C) 112 |
| Teclado numérico | `_C_ASTERISK` (BGDScript) / `BGC_KEY_C_ASTERISK` (C) 55, `_C_MINUS` (BGDScript) / `BGC_KEY_C_MINUS` (C) 74, `_C_CENTER` (BGDScript) / `BGC_KEY_C_CENTER` (C) 76, `_C_PLUS` (BGDScript) / `BGC_KEY_C_PLUS` (C) 78, `_C_ENTER` (BGDScript) / `BGC_KEY_C_ENTER` (C) 100, `_C_HOME` (BGDScript) / `BGC_KEY_C_HOME` (C) 101, `_C_UP` (BGDScript) / `BGC_KEY_C_UP` (C) 102, `_C_PGUP` (BGDScript) / `BGC_KEY_C_PGUP` (C) 103, `_C_LEFT` (BGDScript) / `BGC_KEY_C_LEFT` (C) 104, `_C_RIGHT` (BGDScript) / `BGC_KEY_C_RIGHT` (C) 105, `_C_END` (BGDScript) / `BGC_KEY_C_END` (C) 106, `_C_DOWN` (BGDScript) / `BGC_KEY_C_DOWN` (C) 107, `_C_PGDN` (BGDScript) / `BGC_KEY_C_PGDN` (C) 108, `_C_INS` (BGDScript) / `BGC_KEY_C_INS` (C) 109, `_C_DEL` (BGDScript) / `BGC_KEY_C_DEL` (C) 110, `_C_BACKSLASH` (BGDScript) / `BGC_KEY_C_BACKSLASH` (C) 111 |

Los nombres del teclado numérico siguen a las teclas sin Bloq Num: `_C_END` (BGDScript) / `BGC_KEY_C_END` (C) es la tecla 1, `_C_CENTER` (BGDScript) / `BGC_KEY_C_CENTER` (C) la 5, `_C_INS` (BGDScript) / `BGC_KEY_C_INS` (C) la 0, `_C_DEL` (BGDScript) / `BGC_KEY_C_DEL` (C) el punto y `_C_BACKSLASH` (BGDScript) / `BGC_KEY_C_BACKSLASH` (C) la de dividir.

## Modificadores del teclado

Bits de `keyboard.shift_status`; compruébalos con `&`.

| BGDScript | C | Valor | Activo |
|---|---|---|---|
| `STAT_RSHIFT`, `STAT_LSHIFT` | `BGC_KSTAT_RSHIFT`, `BGC_KSTAT_LSHIFT` | 1, 2 | Mayús derecha, izquierda |
| `STAT_CTRL`, `STAT_ALT` | `BGC_KSTAT_CTRL`, `BGC_KSTAT_ALT` | 4, 8 | Cualquier Control, cualquier Alt |
| `STAT_RCTRL`, `STAT_LCTRL` | `BGC_KSTAT_RCTRL`, `BGC_KSTAT_LCTRL` | 16, 32 | Control derecho, izquierdo |
| `STAT_RALT`, `STAT_LALT` | `BGC_KSTAT_RALT`, `BGC_KSTAT_LALT` | 64, 128 | Alt derecho, izquierdo |
| `STAT_NUM`, `STAT_CAPS` | `BGC_KSTAT_NUM`, `BGC_KSTAT_CAPS` | 256, 512 | Bloq Num, Bloq Mayús |
| `STAT_SHIFT` | `BGC_KSTAT_SHIFT` | 1024 | Cualquier Mayús |

## Mandos

| BGDScript | C | Valores | Significado | Se usa con |
|---|---|---|---|---|
| `JOY_BUTTON_A` | `BGC_JOY_BUTTON_A` | 256 | A | `joy_getbutton`, `joy_query` |
| `JOY_BUTTON_B` | `BGC_JOY_BUTTON_B` | 257 | B | `joy_getbutton`, `joy_query` |
| `JOY_BUTTON_X` | `BGC_JOY_BUTTON_X` | 258 | X | `joy_getbutton`, `joy_query` |
| `JOY_BUTTON_Y` | `BGC_JOY_BUTTON_Y` | 259 | Y | `joy_getbutton`, `joy_query` |
| `JOY_BUTTON_BACK` | `BGC_JOY_BUTTON_BACK` | 260 | Atrás / Select | `joy_getbutton`, `joy_query` |
| `JOY_BUTTON_GUIDE` | `BGC_JOY_BUTTON_GUIDE` | 261 | Guía (botón central) | `joy_getbutton`, `joy_query` |
| `JOY_BUTTON_START` | `BGC_JOY_BUTTON_START` | 262 | Start | `joy_getbutton`, `joy_query` |
| `JOY_BUTTON_LEFTSTICK` | `BGC_JOY_BUTTON_LEFTSTICK` | 263 | Pulsar la palanca izquierda | `joy_getbutton`, `joy_query` |
| `JOY_BUTTON_RIGHTSTICK` | `BGC_JOY_BUTTON_RIGHTSTICK` | 264 | Pulsar la palanca derecha | `joy_getbutton`, `joy_query` |
| `JOY_BUTTON_LEFTSHOULDER` | `BGC_JOY_BUTTON_LEFTSHOULDER` | 265 | Botón superior izquierdo (LB, L1) | `joy_getbutton`, `joy_query` |
| `JOY_BUTTON_RIGHTSHOULDER` | `BGC_JOY_BUTTON_RIGHTSHOULDER` | 266 | Botón superior derecho (RB, R1) | `joy_getbutton`, `joy_query` |
| `JOY_BUTTON_DPAD_UP` | `BGC_JOY_BUTTON_DPAD_UP` | 267 | Cruceta arriba | `joy_getbutton`, `joy_query` |
| `JOY_BUTTON_DPAD_DOWN` | `BGC_JOY_BUTTON_DPAD_DOWN` | 268 | Cruceta abajo | `joy_getbutton`, `joy_query` |
| `JOY_BUTTON_DPAD_LEFT` | `BGC_JOY_BUTTON_DPAD_LEFT` | 269 | Cruceta izquierda | `joy_getbutton`, `joy_query` |
| `JOY_BUTTON_DPAD_RIGHT` | `BGC_JOY_BUTTON_DPAD_RIGHT` | 270 | Cruceta derecha | `joy_getbutton`, `joy_query` |
| `JOY_BUTTON_MISC1` | `BGC_JOY_BUTTON_MISC1` | 271 | Botón extra (compartir, micrófono, captura) | `joy_getbutton`, `joy_query` |
| `JOY_BUTTON_PADDLE1` | `BGC_JOY_BUTTON_PADDLE1` | 272 | Leva trasera 1 | `joy_getbutton`, `joy_query` |
| `JOY_BUTTON_PADDLE2` | `BGC_JOY_BUTTON_PADDLE2` | 273 | Leva trasera 2 | `joy_getbutton`, `joy_query` |
| `JOY_BUTTON_PADDLE3` | `BGC_JOY_BUTTON_PADDLE3` | 274 | Leva trasera 3 | `joy_getbutton`, `joy_query` |
| `JOY_BUTTON_PADDLE4` | `BGC_JOY_BUTTON_PADDLE4` | 275 | Leva trasera 4 | `joy_getbutton`, `joy_query` |
| `JOY_BUTTON_TOUCHPAD` | `BGC_JOY_BUTTON_TOUCHPAD` | 276 | Pulsar el panel táctil | `joy_getbutton`, `joy_query` |
| `JOY_AXIS_LEFTX` | `BGC_JOY_AXIS_LEFTX` | 277 | Palanca izquierda, horizontal | `joy_getaxis`, `joy_query` |
| `JOY_AXIS_LEFTY` | `BGC_JOY_AXIS_LEFTY` | 278 | Palanca izquierda, vertical | `joy_getaxis`, `joy_query` |
| `JOY_AXIS_RIGHTX` | `BGC_JOY_AXIS_RIGHTX` | 279 | Palanca derecha, horizontal | `joy_getaxis`, `joy_query` |
| `JOY_AXIS_RIGHTY` | `BGC_JOY_AXIS_RIGHTY` | 280 | Palanca derecha, vertical | `joy_getaxis`, `joy_query` |
| `JOY_AXIS_TRIGGERLEFT` | `BGC_JOY_AXIS_TRIGGERLEFT` | 281 | Gatillo izquierdo | `joy_getaxis`, `joy_query` |
| `JOY_AXIS_TRIGGERRIGHT` | `BGC_JOY_AXIS_TRIGGERRIGHT` | 282 | Gatillo derecho | `joy_getaxis`, `joy_query` |
| `JOY_HAT_CENTERED` | `BGC_JOY_HAT_CENTERED` | 0 | Sin pulsar | `joy_gethat` |
| `JOY_HAT_UP` | `BGC_JOY_HAT_UP` | 1 | Arriba | `joy_gethat` |
| `JOY_HAT_RIGHT` | `BGC_JOY_HAT_RIGHT` | 2 | Derecha | `joy_gethat` |
| `JOY_HAT_DOWN` | `BGC_JOY_HAT_DOWN` | 4 | Abajo | `joy_gethat` |
| `JOY_HAT_LEFT` | `BGC_JOY_HAT_LEFT` | 8 | Izquierda | `joy_gethat` |
| `JOY_HAT_RIGHTUP` | `BGC_JOY_HAT_RIGHTUP` | 3 | Arriba y a la derecha | `joy_gethat` |
| `JOY_HAT_RIGHTDOWN` | `BGC_JOY_HAT_RIGHTDOWN` | 6 | Abajo y a la derecha | `joy_gethat` |
| `JOY_HAT_LEFTUP` | `BGC_JOY_HAT_LEFTUP` | 9 | Arriba y a la izquierda | `joy_gethat` |
| `JOY_HAT_LEFTDOWN` | `BGC_JOY_HAT_LEFTDOWN` | 12 | Abajo y a la izquierda | `joy_gethat` |

### joy_query y joy_set

| BGDScript | C | Valores | Significado |
|---|---|---|---|
| `JOY_QUERY_FIRST_ATTACHED` | `BGC_JOY_QUERY_FIRST_ATTACHED` | 1 | Número del primer mando conectado, o -1 (no usa `joy`) |
| `JOY_QUERY_ATTACHED` | `BGC_JOY_QUERY_ATTACHED` | 2 | 1 si está conectado |
| `JOY_QUERY_HAS_LED` | `BGC_JOY_QUERY_HAS_LED` | 3 | 1 si tiene luz de color |
| `JOY_QUERY_HAS_RUMBLE` | `BGC_JOY_QUERY_HAS_RUMBLE` | 4 | 1 si vibra |
| `JOY_QUERY_HAS_RUMBLE_TRIGGERS` | `BGC_JOY_QUERY_HAS_RUMBLE_TRIGGERS` | 5 | 1 si vibran los gatillos |
| `JOY_QUERY_NAME` | `BGC_JOY_QUERY_NAME` | 6 | El nombre (puntero a texto) |
| `JOY_QUERY_TYPE` | `BGC_JOY_QUERY_TYPE` | 7 | El tipo (`BGC_JOY_TYPE_...`) |
| `JOY_QUERY_POWERLEVEL` | `BGC_JOY_QUERY_POWERLEVEL` | 8 | La batería (`BGC_JOY_POWER_...`) |
| `JOY_QUERY_HAS` | `BGC_JOY_QUERY_HAS` | 9 | 1 si tiene el botón o eje `arg` |
| `JOY_QUERY_HAS_BUTTON` | `BGC_JOY_QUERY_HAS_BUTTON` | 10 | 1 si tiene el botón `arg` |
| `JOY_QUERY_HAS_AXIS` | `BGC_JOY_QUERY_HAS_AXIS` | 11 | 1 si tiene el eje `arg` |
| `JOY_SET_RUMBLE` | `BGC_JOY_SET_RUMBLE` | 12 | Vibrar: fuerza de baja frecuencia, de alta (0 a 65535) y milisegundos |
| `JOY_SET_RUMBLE_TRIGGERS` | `BGC_JOY_SET_RUMBLE_TRIGGERS` | 13 | Vibrar los gatillos: izquierdo, derecho y milisegundos |
| `JOY_SET_LED` | `BGC_JOY_SET_LED` | 14 | Color de la luz: rojo, verde, azul (0 a 255) |
| `JOY_SET_SEND_EFFECT` | `BGC_JOY_SET_SEND_EFFECT` | 15 | Enviar datos propios del mando: puntero y tamaño |
| `JOY_TYPE_UNKNOWN` | `BGC_JOY_TYPE_UNKNOWN` | 0 | Desconocido |
| `JOY_TYPE_GAMECONTROLLER` | `BGC_JOY_TYPE_GAMECONTROLLER` | 1 | Mando de juego |
| `JOY_TYPE_WHEEL` | `BGC_JOY_TYPE_WHEEL` | 2 | Volante |
| `JOY_TYPE_ARCADE_STICK` | `BGC_JOY_TYPE_ARCADE_STICK` | 3 | Palanca de recreativa |
| `JOY_TYPE_FLIGHT_STICK` | `BGC_JOY_TYPE_FLIGHT_STICK` | 4 | Palanca de vuelo |
| `JOY_TYPE_DANCE_PAD` | `BGC_JOY_TYPE_DANCE_PAD` | 5 | Alfombra de baile |
| `JOY_TYPE_GUITAR` | `BGC_JOY_TYPE_GUITAR` | 6 | Guitarra |
| `JOY_TYPE_DRUM_KIT` | `BGC_JOY_TYPE_DRUM_KIT` | 7 | Batería |
| `JOY_TYPE_ARCADE_PAD` | `BGC_JOY_TYPE_ARCADE_PAD` | 8 | Mando de recreativa |
| `JOY_TYPE_THROTTLE` | `BGC_JOY_TYPE_THROTTLE` | 9 | Acelerador |
| `JOY_POWER_UNKNOWN` | `BGC_JOY_POWER_UNKNOWN` | -1 | No se sabe |
| `JOY_POWER_EMPTY` | `BGC_JOY_POWER_EMPTY` | 0 | Vacía (5 % o menos) |
| `JOY_POWER_LOW` | `BGC_JOY_POWER_LOW` | 1 | Baja (20 % o menos) |
| `JOY_POWER_MEDIUM` | `BGC_JOY_POWER_MEDIUM` | 2 | Media (70 % o menos) |
| `JOY_POWER_FULL` | `BGC_JOY_POWER_FULL` | 3 | Llena |
| `JOY_POWER_WIRED` | `BGC_JOY_POWER_WIRED` | 4 | Conectado con cable |

## Sensores

| BGDScript | C | Valor | Significado |
|---|---|---|---|
| `MAX_SENSORS` | `BGC_MAX_SENSORS` | 32 | Elementos de `sensors[]` |
| `MAX_SENSORS_VALUES` | `BGC_MAX_SENSOR_VALUES` | 6 | Elementos de `sensors[].values[]` |
| `SENSOR_INVALID`, `SENSOR_UNKNOWN` | `BGC_SENSOR_INVALID`, `BGC_SENSOR_UNKNOWN` | -1, 0 | Sin sensor; un sensor de otra clase |
| `SENSOR_ACCEL`, `SENSOR_GYRO` | `BGC_SENSOR_ACCEL`, `BGC_SENSOR_GYRO` | 1, 2 | Acelerómetro, giroscopio |
| `SENSOR_ACCEL_L`, `SENSOR_GYRO_L`, `SENSOR_ACCEL_R`, `SENSOR_GYRO_R` | `BGC_SENSOR_ACCEL_L`, `BGC_SENSOR_GYRO_L`, `BGC_SENSOR_ACCEL_R`, `BGC_SENSOR_GYRO_R` | 3 a 6 | Lo mismo, de la mitad izquierda o derecha de un mando partido |

## Variables globales

| BGDScript | C | Contenido |
|---|---|---|
| `keyboard.scan_code` | `bgc_input_get_state()->keyboard.scancode` | Código de la tecla recién pulsada, mientras se mantiene; 0 si no hay |
| `keyboard.ascii` | `bgc_input_get_state()->keyboard.ascii` | Carácter de esa tecla, según la distribución y Mayús |
| `keyboard.shift_status` | `bgc_input_get_state()->keyboard.shift_status` | Modificadores mantenidos ahora (`STAT_RSHIFT` (BGDScript) / `BGC_KSTAT_RSHIFT` (C), `STAT_LSHIFT` (BGDScript) / `BGC_KSTAT_LSHIFT` (C), `STAT_CTRL` (BGDScript) / `BGC_KSTAT_CTRL` (C), `STAT_ALT` (BGDScript) / `BGC_KSTAT_ALT` (C), `STAT_RCTRL` (BGDScript) / `BGC_KSTAT_RCTRL` (C), `STAT_LCTRL` (BGDScript) / `BGC_KSTAT_LCTRL` (C), `STAT_RALT` (BGDScript) / `BGC_KSTAT_RALT` (C), `STAT_LALT` (BGDScript) / `BGC_KSTAT_LALT` (C), `STAT_NUM` (BGDScript) / `BGC_KSTAT_NUM` (C), `STAT_CAPS` (BGDScript) / `BGC_KSTAT_CAPS` (C), `STAT_SHIFT` (BGDScript) / `BGC_KSTAT_SHIFT` (C)) |
| `touches[0..9].active` | `bgc_input_touches()[n].active` | 1 mientras el dedo está en la pantalla |
| `touches[].touchId`, `.fingerId` | `bgc_input_touches()[n].touch_id`, `bgc_input_touches()[n].finger_id` | Identificadores del dispositivo y del dedo |
| `touches[].x`, `.y` | `bgc_input_touches()[n].x`, `bgc_input_touches()[n].y` | Posición, en coordenadas de pantalla |
| `touches[].pressure` | `bgc_input_touches()[n].pressure` | De 0 a 1 |
| `sensors[0..31].active`, `.type` | `bgc_input_sensors()[n].active`, `bgc_input_sensors()[n].type` | Si el elemento está en uso, y su `SENSOR_INVALID` (BGDScript) / `BGC_SENSOR_INVALID` (C), `SENSOR_UNKNOWN` (BGDScript) / `BGC_SENSOR_UNKNOWN` (C), `SENSOR_ACCEL` (BGDScript) / `BGC_SENSOR_ACCEL` (C), `SENSOR_GYRO` (BGDScript) / `BGC_SENSOR_GYRO` (C), `SENSOR_ACCEL_L` (BGDScript) / `BGC_SENSOR_ACCEL_L` (C), `SENSOR_GYRO_L` (BGDScript) / `BGC_SENSOR_GYRO_L` (C), `SENSOR_ACCEL_R` (BGDScript) / `BGC_SENSOR_ACCEL_R` (C), `SENSOR_GYRO_R` (BGDScript) / `BGC_SENSOR_GYRO_R` (C) |
| `sensors[].instance_id`, `.name` | `bgc_input_sensors()[n].instance_id`, `bgc_input_sensors()[n].name` | Identificador y nombre del sensor |
| `sensors[].values[0..5]` | `bgc_input_sensors()[n].values[i]` | Últimas lecturas |

`mouse` la declara `libmod_gfx`: ver [su apéndice](05-reference-graphics.md#mouse). El módulo no tiene variables locales.
