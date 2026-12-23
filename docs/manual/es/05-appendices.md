# Apéndices

## A. Constantes

Todas las constantes están disponibles en BGDScript una vez importado su módulo. Las páginas por temas de la [parte 2](README.md) explican qué significa cada grupo.

En C las constantes del motor son los mismos nombres con `BGC_` delante (`B_CLEAR` es `BGC_B_CLEAR`), salvo estas:

| BGDScript | C |
|---|---|
| Códigos de tecla `_ESC`, `_A`, `_1`... | `BGC_KEY_ESC`, `BGC_KEY_A`, `BGC_KEY_1`... |
| `STAT_*` | `BGC_KSTAT_*` |
| `S_*` | `BGC_SIGNAL_*`; `S_TREE` y `S_FORCE` se suman a la señal (`BGC_SIGNAL_KILL + BGC_SIGNAL_TREE`) |
| `ALL_PROCESS` | `BGC_ALL_INSTANCES` |
| `STATUS_PAUSED`, `STATUS_WAITING` | `BGC_STATUS_PAUSED_MASK`, `BGC_STATUS_WAITING_MASK` |
| `_P_WAIT`, `_P_NOWAIT` | `BGC_P_WAIT`, `BGC_P_NOWAIT` |
| `MODE_MONO`, `MODE_STEREO`..., `SOUND_MODE_*` | `BGC_AUDIO_MODE_*` |
| `WAITVSYNC`, `MODE_MODAL` | `BGC_MODE_WAITVSYNC`, `BGC_MODE_GRAB_INPUT` |
| `GRAPH_SIZE`, `GRAPH_WIDTH`... | `BGC_BITMAP_CB_CIRCLE_GRAPH_SIZE`, `..._WIDTH`... |
| `G_WIDE` | `BGC_G_WIDTH` |
| `MUSIC_TYPE_OPU` | `BGC_MUSIC_TYPE_OPUS` |
| `MAX_SENSORS_VALUES` | `BGC_MAX_SENSOR_VALUES` |
| `C_0` a `C_63` | No hay: `1ULL << n` |
| `NULL`, `TRUE`, `FALSE` | `NULL`, `true`, `false` de C |
| `MIN_INT`, `MAX_BYTE` y los demás límites | Los de `<stdint.h>`: `INT64_MIN`, `UINT8_MAX`... |
| `O_*` | No hay: el modo es una *string* (ver [archivos](02-files.md#fopen-fclose)) |
| `SEEK_SET`, `SEEK_CUR`, `SEEK_END` | Los de `<stdio.h>` |
| `OS_*` | No hay: usa los macros del compilador, como `_WIN32`, `__linux__`, `__APPLE__`, `__ANDROID__`, `__SWITCH__` |
| `BENNUGD_VERSION` | No hay |

### Sin import

```
STATUS_DEAD STATUS_KILLED STATUS_RUNNING STATUS_SLEEPING STATUS_FROZEN STATUS_PAUSED STATUS_WAITING NULL FALSE
TRUE OS_WIN32 OS_LINUX OS_BEOS OS_MACOS OS_GP32 OS_DC OS_BSD OS_GP2X OS_GP2X_WIZ OS_CAANOO OS_DINGUX_A320
OS_WII OS_ANDROID OS_IOS OS_SWITCH OS_PS3 OS_PS4 MIN_INT64 MAX_INT64 MIN_INT32 MAX_INT32 MIN_INT16 MAX_INT16
MIN_INT8 MAX_INT8 MIN_UINT64 MAX_UINT64 MIN_UINT32 MAX_UINT32 MIN_UINT16 MAX_UINT16 MIN_UINT8 MAX_UINT8
MIN_BYTE MAX_BYTE MIN_WORD MAX_WORD MIN_DWORD MAX_DWORD MIN_QWORD MAX_QWORD MIN_SBYTE MAX_SBYTE MIN_SHORT
MAX_SHORT MIN_INT MAX_INT MIN_LONG MAX_LONG MIN_CHAR MAX_CHAR MIN_ULONG MAX_ULONG BENNUGD_VERSION
```

### `libmod_misc`

```
CRYPT_NONE CRYPT_DES CRYPT_3DES O_READ O_READWRITE O_RDWR O_WRITE O_ZREAD O_ZWRITE SEEK_SET SEEK_CUR SEEK_END
PI S_KILL S_WAKEUP S_SLEEP S_FREEZE S_FORCE S_TREE S_KILL_TREE S_WAKEUP_TREE S_SLEEP_TREE S_FREEZE_TREE
S_KILL_FORCE S_WAKEUP_FORCE S_SLEEP_FORCE S_FREEZE_FORCE S_KILL_TREE_FORCE S_WAKEUP_TREE_FORCE
S_SLEEP_TREE_FORCE S_FREEZE_TREE_FORCE S_DFL S_IGN ALL_PROCESS _P_WAIT _P_NOWAIT ERR_NONE ERR_DIV_ZERO
ERR_NO_PROCESS ERR_UNKNOWN ERR_STACK ERR_OTHER
```

### `libmod_input`

```
_ESC _1 _2 _3 _4 _5 _6 _7 _8 _9 _0 _MINUS _PLUS _BACKSPACE _TAB _Q _W _E _R _T _Y _U _I _O _P _L_BRACKET
_R_BRACKET _ENTER _C_ENTER _CONTROL _A _S _D _F _G _H _J _K _L _SEMICOLON _APOSTROPHE _WAVE _L_SHIFT
_BACKSLASH _Z _X _C _V _B _N _M _COMMA _POINT _SLASH _C_BACKSLASH _R_SHIFT _C_ASTERISK _PRN_SCR _ALT _SPACE
_CAPS_LOCK _F1 _F2 _F3 _F4 _F5 _F6 _F7 _F8 _F9 _F10 _NUM_LOCK _SCROLL_LOCK _HOME _C_HOME _UP _C_UP _PGUP
_C_PGUP _C_MINUS _LEFT _C_LEFT _C_CENTER _RIGHT _C_RIGHT _C_PLUS _END _C_END _DOWN _C_DOWN _PGDN _C_PGDN _INS
_C_INS _DEL _C_DEL _F11 _F12 _LESS _EQUALS _GREATER _ASTERISK _R_ALT _R_CONTROL _L_ALT _L_CONTROL _MENU
_L_WINDOWS _R_WINDOWS STAT_RSHIFT STAT_LSHIFT STAT_CTRL STAT_ALT STAT_RCTRL STAT_LCTRL STAT_RALT STAT_LALT
STAT_NUM STAT_CAPS STAT_SHIFT JOY_HAT_CENTERED JOY_HAT_UP JOY_HAT_RIGHT JOY_HAT_DOWN JOY_HAT_LEFT
JOY_HAT_RIGHTUP JOY_HAT_RIGHTDOWN JOY_HAT_LEFTUP JOY_HAT_LEFTDOWN JOY_TYPE_UNKNOWN JOY_TYPE_GAMECONTROLLER
JOY_TYPE_WHEEL JOY_TYPE_ARCADE_STICK JOY_TYPE_FLIGHT_STICK JOY_TYPE_DANCE_PAD JOY_TYPE_GUITAR
JOY_TYPE_DRUM_KIT JOY_TYPE_ARCADE_PAD JOY_TYPE_THROTTLE JOY_POWER_UNKNOWN JOY_POWER_EMPTY JOY_POWER_LOW
JOY_POWER_MEDIUM JOY_POWER_FULL JOY_POWER_WIRED JOY_BUTTON_A JOY_BUTTON_B JOY_BUTTON_X JOY_BUTTON_Y
JOY_BUTTON_BACK JOY_BUTTON_GUIDE JOY_BUTTON_START JOY_BUTTON_LEFTSTICK JOY_BUTTON_RIGHTSTICK
JOY_BUTTON_LEFTSHOULDER JOY_BUTTON_RIGHTSHOULDER JOY_BUTTON_DPAD_UP JOY_BUTTON_DPAD_DOWN JOY_BUTTON_DPAD_LEFT
JOY_BUTTON_DPAD_RIGHT JOY_BUTTON_MISC1 JOY_BUTTON_PADDLE1 JOY_BUTTON_PADDLE2 JOY_BUTTON_PADDLE3
JOY_BUTTON_PADDLE4 JOY_BUTTON_TOUCHPAD JOY_AXIS_LEFTX JOY_AXIS_LEFTY JOY_AXIS_RIGHTX JOY_AXIS_RIGHTY
JOY_AXIS_TRIGGERLEFT JOY_AXIS_TRIGGERRIGHT JOY_QUERY_FIRST_ATTACHED JOY_QUERY_ATTACHED JOY_QUERY_HAS_LED
JOY_QUERY_HAS_RUMBLE JOY_QUERY_HAS_RUMBLE_TRIGGERS JOY_QUERY_NAME JOY_QUERY_TYPE JOY_QUERY_POWERLEVEL
JOY_QUERY_HAS JOY_QUERY_HAS_BUTTON JOY_QUERY_HAS_AXIS JOY_SET_RUMBLE JOY_SET_RUMBLE_TRIGGERS JOY_SET_LED
JOY_SET_SEND_EFFECT MAX_SENSORS MAX_SENSORS_VALUES SENSOR_INVALID SENSOR_UNKNOWN SENSOR_ACCEL SENSOR_GYRO
SENSOR_ACCEL_L SENSOR_GYRO_L SENSOR_ACCEL_R SENSOR_GYRO_R
```

### `libmod_gfx`

```
MODE_WINDOW MODE_FULLSCREEN MODE_WAITVSYNC WAITVSYNC MODE_GRAB_INPUT MODE_MODAL MODE_OPENGL MODE_VULKAN
MODE_FRAMELESS SRA_PRESERVE SRA_OVERSCAN SRA_FIT C_SCREEN B_HMIRROR B_VMIRROR B_TRANSLUCENT B_ABLEND B_SBLEND
B_NOCOLORKEY CPOINT_UNDEFINED POINT_UNDEFINED BLEND_CUSTOM BLEND_DISABLED BLEND_NONE BLEND_NORMAL
BLEND_PREMULTIPLIED_ALPHA BLEND_MULTIPLY BLEND_ADD BLEND_SUBTRACT BLEND_MOD_ALPHA BLEND_SET_ALPHA BLEND_SET
BLEND_NORMAL_KEEP_ALPHA BLEND_NORMAL_ADD_ALPHA BLEND_NORMAL_FACTOR_ALPHA BLEND_ALPHA_MASK GL_ZERO GL_ONE
GL_SRC_COLOR GL_ONE_MINUS_SRC_COLOR GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA GL_DST_ALPHA GL_ONE_MINUS_DST_ALPHA
GL_DST_COLOR GL_ONE_MINUS_DST_COLOR GL_SRC_ALPHA_SATURATE GL_CONSTANT_COLOR GL_ONE_MINUS_CONSTANT_COLOR
GL_CONSTANT_ALPHA GL_ONE_MINUS_CONSTANT_ALPHA GL_FUNC_ADD GL_MIN GL_MAX GL_FUNC_SUBTRACT
GL_FUNC_REVERSE_SUBTRACT GL_ZERO GL_ONE GL_SRC_COLOR GL_ONE_MINUS_SRC_COLOR GL_SRC_ALPHA
GL_ONE_MINUS_SRC_ALPHA GL_DST_ALPHA GL_ONE_MINUS_DST_ALPHA GL_DST_COLOR GL_ONE_MINUS_DST_COLOR
GL_SRC_ALPHA_SATURATE GL_CONSTANT_COLOR GL_ONE_MINUS_CONSTANT_COLOR GL_CONSTANT_ALPHA
GL_ONE_MINUS_CONSTANT_ALPHA GL_FUNC_ADD GL_MIN GL_MAX GL_FUNC_SUBTRACT GL_FUNC_REVERSE_SUBTRACT
SHADER_LANGUAGE_NONE SHADER_LANGUAGE_ARB_ASSEMBLY SHADER_LANGUAGE_GLSL SHADER_LANGUAGE_GLSLES
SHADER_LANGUAGE_HLSL SHADER_LANGUAGE_CG C_SCROLL C_0 C_1 C_2 C_3 C_4 C_5 C_6 C_7 C_8 C_9 C_10 C_11 C_12 C_13
C_14 C_15 C_16 C_17 C_18 C_19 C_20 C_21 C_22 C_23 C_24 C_25 C_26 C_27 C_28 C_29 C_30 C_31 C_32 C_33 C_34 C_35
C_36 C_37 C_38 C_39 C_40 C_41 C_42 C_43 C_44 C_45 C_46 C_47 C_48 C_49 C_50 C_51 C_52 C_53 C_54 C_55 C_56 C_57
C_58 C_59 C_60 C_61 C_62 C_63 G_WIDE G_WIDTH G_HEIGHT G_CENTER_X G_X_CENTER G_CENTER_Y G_Y_CENTER
G_DEPTH B_CLEAR Q_NEAREST Q_LINEAR Q_BEST Q_MIPMAP Q_MIPMAP CHARSET_ISO8859 CHARSET_CP850 NFB_VARIABLEWIDTH
NFB_FIXEDWIDTH NFB_FIXEDWIDTHCENTER ALL_TEXT ALIGN_TOP_LEFT ALIGN_TOP ALIGN_TOP_RIGHT ALIGN_CENTER_LEFT
ALIGN_CENTER ALIGN_CENTER_RIGHT ALIGN_BOTTOM_LEFT ALIGN_BOTTOM ALIGN_BOTTOM_RIGHT PF_DIAG PF_MANHATTAN
PF_EUCLIDEAN PF_OCTILE PF_CHEBYSHEV TEXT_TEXT TEXT_STRING TEXT_INT TEXT_QWORD TEXT_INT32 TEXT_DWORD TEXT_SHORT
TEXT_WORD TEXT_SBYTE TEXT_BYTE TEXT_CHAR TEXT_DOUBLE TEXT_FLOAT TEXT_POINTER TEXT_CHARARRAY SHAPE_BOX
SHAPE_CIRCLE GRAPH_SIZE GRAPH_WIDTH GRAPH_HEIGHT GRAPH_MIN_SIZE GRAPH_MAX_SIZE GRAPH_AVERAGE_SIZE
MEDIA_STATUS_ERROR MEDIA_STATUS_PLAYING MEDIA_STATUS_PAUSED MEDIA_STATUS_STOPPED MEDIA_STATUS_ENDED
SHADER_IMAGE 
UNIFORM_INT UNIFORM_INT_ARRAY UNIFORM_INT2_ARRAY UNIFORM_INT3_ARRAY UNIFORM_INT4_ARRAY
UNIFORM_UINT UNIFORM_UINT_ARRAY UNIFORM_UINT2_ARRAY UNIFORM_UINT3_ARRAY UNIFORM_UINT4_ARRAY UNIFORM_FLOAT
UNIFORM_FLOAT_ARRAY UNIFORM_FLOAT2_ARRAY UNIFORM_FLOAT3_ARRAY UNIFORM_FLOAT4_ARRAY UNIFORM_MATRIX
ORIENTATION_UNKNOWN ORIENTATION_LANDSCAPE ORIENTATION_LANDSCAPE_FLIPPED ORIENTATION_PORTRAIT
ORIENTATION_PORTRAIT_FLIPPED
```

### `libmod_sound`

```
MODE_MONO MODE_STEREO MODE_STEREO_2_1 MODE_SURROUND_4_1 MODE_SURROUND_5_1 MODE_SURROUND_7_1 SOUND_MODE_MONO
SOUND_MODE_STEREO SOUND_MODE_STEREO_2_1 SOUND_MODE_SURROUND_4_1 SOUND_MODE_SURROUND_5_1
SOUND_MODE_SURROUND_7_1 MUSIC_TYPE_NONE MUSIC_TYPE_CMD MUSIC_TYPE_WAV MUSIC_TYPE_MOD MUSIC_TYPE_MID
MUSIC_TYPE_OGG MUSIC_TYPE_MP3 MUSIC_TYPE_MP3_MAD_UNUSED MUSIC_TYPE_FLAC MUSIC_TYPE_MODPLUG_UNUSED
MUSIC_TYPE_OPU ALL_SOUND MIX_NO_FADING MIX_FADING_OUT MIX_FADING_IN
```

### `libmod_net`

```
NET_MODE_SERVER NET_MODE_CLIENT NET_PROTO_UDP NET_PROTO_TCP NET_ERROR NET_TIMEOUT NET_DISCONNECTED
```

### `libmod_steam`

```
STEAM_EVENT_NONE STEAM_EVENT_PURCHASE_OK STEAM_EVENT_PURCHASE_CANCEL STEAM_EVENT_PURCHASE_FAIL
STEAM_EVENT_INVENTORY_OK STEAM_EVENT_INVENTORY_FAIL STEAM_EVENT_CONSUME_OK STEAM_EVENT_CONSUME_FAIL
STEAM_EVENT_PRICES_OK STEAM_EVENT_PRICES_FAIL
```

### `libmod_ads`

```
ADS_BANNER_POS_TOP ADS_BANNER_POS_BOTTOM ADS_EVENT_NONE ADS_EVENT_INTERSTITIAL_CLOSED
ADS_EVENT_REWARDED_LOADED ADS_EVENT_REWARDED_SHOW_FAILED ADS_EVENT_REWARDED_CLOSED ADS_EVENT_REWARDED_EARNED
ADS_EVENT_CONSENT_READY ADS_EVENT_CONSENT_ERROR ADS_EVENT_CONSENT_FORM_DISMISSED ADS_EVENT_CONSENT_FORM_ERROR
```

### `libmod_iap`

```
IAP_EVENT_NONE IAP_EVENT_SETUP_OK IAP_EVENT_SETUP_FAIL IAP_EVENT_PURCHASE_OK IAP_EVENT_PURCHASE_CANCEL
IAP_EVENT_PURCHASE_FAIL IAP_EVENT_CONSUME_OK IAP_EVENT_CONSUME_FAIL
```

## B. Variables predefinidas

### Locales: todos los procesos

| Variables | Módulo | Uso |
|---|---|---|
| `id` `father` `son` `smallbro` `bigbro` | — | Identificadores del proceso y su familia (solo lectura) |
| `priority` | — | Orden de ejecución |
| `reserved.process_type` `.frame_percent` `.status` `.saved_status` `.saved_priority` | — | Estado del proceso |
| `x` `y` `z` | gráficos | Posición y orden de dibujo |
| `file` `graph` `xgraph` | gráficos | Qué dibujar |
| `size` `size_x` `size_y` `angle` `flags` `center` | gráficos | Escala en porcentaje, ángulo en milésimas de grado, espejado y más, centro |
| `alpha` `color_r` `color_g` `color_b` | gráficos | Transparencia y tinte, de 0 a 255 |
| `blendmode` `custom_blendmode` `shader` `shader_params` | gráficos | Cómo se mezcla |
| `ctype` `cnumber` `csubtype` `region` `clip` `resolution` | gráficos | Dónde se dibuja |
| `render_file` `render_graph` | gráficos | Dibujar en un gráfico en vez de en la pantalla |
| `cshape` `cbox` `collision_info` | gráficos | Forma de colisión y resultado de la última colisión |

Ver [procesos](02-processes.md), [gráficos](02-graphics.md) y [colisiones](02-collision.md).

### Globales

| Variable | Módulo | Campos o uso |
|---|---|---|
| `argc` `argv[]` | — | Argumentos del programa |
| `os_id` | — | Plataforma: compárala con `OS_*` |
| `screen` | gfx | `fullscreen` `scale_resolution` `scale_resolution_aspectratio` |
| `frame_info` | gfx | `fps` `speed_gauge` `frame_time` `frames_count` |
| `fade_info` | gfx | `fading` |
| `wm_info` | gfx | `exit_status` `window_status` `focus_status` `mouse_status` |
| `text` | gfx | Valores de los textos nuevos: `region` `z` `flags` `alpha` `color_r/g/b` `blendmode` `shader` |
| `background` | gfx | `file` `graph` `color_r/g/b` `flags` `angle` `size` `size_x` `size_y` `blendmode` `shader` |
| `scroll[0..63]` | gfx | `x0` `y0` `x1` `y1` `z` `camera` `ratio` `speed` `follow` `region1` `region2` `flags1` `flags2`, y color, alfa, modo de mezcla y *shader* de cada capa |
| `mouse` | gfx | `x` `y` `z` `left` `middle` `right` `x1` `x2` `wheelup` `wheeldown` `wheelleft` `wheelright` `file` `graph` `angle` `size` `flags` `region` `clip` `center` `alpha` |
| `keyboard` | input | `shift_status` `ascii` `scan_code` |
| `touches[]` | input | `active` `touchId` `fingerId` `x` `y` `pressure` |
| `sensors[]` | input | `active` `type` `instance_id` `name` `values[]` |
| `sound` | sound | `freq` `mode` `channels` |
| `fileinfo` | misc | Resultado de `dir`: `path` `name` `directory` `hidden` `readonly` `size` `created` `modified` `accessed` `statechg` |
| `regex_reg[0..15]` | misc | Grupos del último `regex` |

## C. Diferencias con BGD2

| Asunto | BGD3 |
|---|---|
| Herramientas | `bgd3c`, `bgd3i`, `bgd3`; bibliotecas `libbgd3*`, módulos `libmod3_*`. Pueden instalarse junto a BGD2 |
| Archivos compilados | `.dcb3`. `bgd3i` también ejecuta un `.dcb` de BGD2, sin recompilar |
| Fuentes | `import` no cambia |
| Código nativo | Un programa se traduce a C (`bgd3c -t c`), y una sola orden crea su paquete para cada plataforma |
| Biblioteca C | Todo el motor puede usarse desde C ([parte 3](03-c.md)) |
| *Renderer* | Vulkan donde la plataforma lo tiene; `get_renderer` indica cuál se usa |
| Módulos binarios | Los módulos compilados para BGD2 no se cargan: hay que recompilarlos |
| Funciones nuevas | `error_code`, `error_message`, `get_renderer`, `map_shader`, `shader_get_message`, `joy_getgyro`, `mouse_set_relative`, `mouse_get_motion`, `utf8_to_latin1`, `latin1_to_utf8`, `utf8_len`, `utf8_substr`, `utf8_find`, `utf8_rfind`, `utf8_asc`, `utf8_chr`, `utf8_ucase`, `utf8_lcase`, `utf8_lpad`, `utf8_rpad`, `utf8_strrev`, `utf8_strtok` |
| Módulos nuevos | `libmod_steam` |
| Eliminado | `string_dump` |
| `net_open` | Un servidor que no responde no imprime nada; el programa recibe `NULL` |
| Paletas | Un gráfico nulo o un rango erróneo devuelven -1 en vez de fallar |
| Conversiones | Como en C, `.`, `[]`, `++`, `--` tienen más prioridad que `(tipo)`; el compilador avisa donde BGD2 lo hacía al revés |
| `fileinfo` | `modified` es la fecha de modificación; `created` se rellena donde el sistema la tiene |
