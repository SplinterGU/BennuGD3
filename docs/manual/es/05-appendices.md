# Apéndices

## A. Constantes

Todas las constantes están disponibles en BGDScript una vez importado su módulo. Las páginas por temas de la [parte 2](README.md) explican qué significa cada grupo.

Cada constante aparece con el nombre que se escribe en BGDScript y el que se escribe en C. Los de C salen de los headers de `<bgdcore/...>`, salvo los de la biblioteca de C.

### Sin import

| BGDScript | C |
|---|---|
| `STATUS_DEAD` | `BGC_STATUS_DEAD` |
| `STATUS_KILLED` | `BGC_STATUS_KILLED` |
| `STATUS_RUNNING` | `BGC_STATUS_RUNNING` |
| `STATUS_SLEEPING` | `BGC_STATUS_SLEEPING` |
| `STATUS_FROZEN` | `BGC_STATUS_FROZEN` |
| `STATUS_PAUSED` | `BGC_STATUS_PAUSED_MASK` |
| `STATUS_WAITING` | `BGC_STATUS_WAITING_MASK` |
| `NULL` | `NULL` |
| `FALSE` | `false` |
| `TRUE` | `true` |
| `OS_WIN32` | `_WIN32` |
| `OS_LINUX` | `__linux__` |
| `OS_BEOS` | no hay |
| `OS_MACOS` | `__APPLE__` |
| `OS_GP32` | no hay |
| `OS_DC` | no hay |
| `OS_BSD` | no hay |
| `OS_GP2X` | no hay |
| `OS_GP2X_WIZ` | no hay |
| `OS_CAANOO` | no hay |
| `OS_DINGUX_A320` | no hay |
| `OS_WII` | no hay |
| `OS_ANDROID` | `__ANDROID__` |
| `OS_IOS` | no hay |
| `OS_SWITCH` | `__SWITCH__` |
| `OS_PS3` | `__PPU__` |
| `OS_PS4` | `__ORBIS__` |
| `OS_WEB` | `__EMSCRIPTEN__` |
| `MIN_INT64` | `INT64_MIN` |
| `MAX_INT64` | `INT64_MAX` |
| `MIN_INT32` | `INT32_MIN` |
| `MAX_INT32` | `INT32_MAX` |
| `MIN_INT16` | `INT16_MIN` |
| `MAX_INT16` | `INT16_MAX` |
| `MIN_INT8` | `INT8_MIN` |
| `MAX_INT8` | `INT8_MAX` |
| `MIN_UINT64` | `0` |
| `MAX_UINT64` | `UINT64_MAX` |
| `MIN_UINT32` | `0` |
| `MAX_UINT32` | `UINT32_MAX` |
| `MIN_UINT16` | `0` |
| `MAX_UINT16` | `UINT16_MAX` |
| `MIN_UINT8` | `0` |
| `MAX_UINT8` | `UINT8_MAX` |
| `MIN_BYTE` | `0` |
| `MAX_BYTE` | `UINT8_MAX` |
| `MIN_WORD` | `0` |
| `MAX_WORD` | `UINT16_MAX` |
| `MIN_DWORD` | `0` |
| `MAX_DWORD` | `UINT32_MAX` |
| `MIN_QWORD` | `0` |
| `MAX_QWORD` | `UINT64_MAX` |
| `MIN_SBYTE` | `INT8_MIN` |
| `MAX_SBYTE` | `INT8_MAX` |
| `MIN_SHORT` | `INT16_MIN` |
| `MAX_SHORT` | `INT16_MAX` |
| `MIN_INT` | `INT64_MIN` |
| `MAX_INT` | `INT64_MAX` |
| `MIN_LONG` | `INT64_MIN` |
| `MAX_LONG` | `INT64_MAX` |
| `MIN_CHAR` | `0` |
| `MAX_CHAR` | `UINT8_MAX` |
| `MIN_ULONG` | `0` |
| `MAX_ULONG` | `UINT64_MAX` |
| `BENNUGD_VERSION` | no hay |

### `libmod_misc`

| BGDScript | C |
|---|---|
| `CRYPT_NONE` | `BGC_CRYPT_NONE` |
| `CRYPT_DES` | `BGC_CRYPT_DES` |
| `CRYPT_3DES` | `BGC_CRYPT_3DES` |
| `O_READ` | `"rb0"` |
| `O_READWRITE` | `"r+b0"` |
| `O_RDWR` | `"r+b0"` |
| `O_WRITE` | `"wb0"` |
| `O_ZREAD` | `"rb"` |
| `O_ZWRITE` | `"wb6"` |
| `SEEK_SET` | `SEEK_SET` (`<stdio.h>`) |
| `SEEK_CUR` | `SEEK_CUR` (`<stdio.h>`) |
| `SEEK_END` | `SEEK_END` (`<stdio.h>`) |
| `PI` | `180000` |
| `S_KILL` | `BGC_SIGNAL_KILL` |
| `S_WAKEUP` | `BGC_SIGNAL_WAKEUP` |
| `S_SLEEP` | `BGC_SIGNAL_SLEEP` |
| `S_FREEZE` | `BGC_SIGNAL_FREEZE` |
| `S_FORCE` | `BGC_SIGNAL_FORCE` |
| `S_TREE` | `BGC_SIGNAL_TREE` |
| `S_KILL_TREE` | `BGC_SIGNAL_KILL + BGC_SIGNAL_TREE` |
| `S_WAKEUP_TREE` | `BGC_SIGNAL_WAKEUP + BGC_SIGNAL_TREE` |
| `S_SLEEP_TREE` | `BGC_SIGNAL_SLEEP + BGC_SIGNAL_TREE` |
| `S_FREEZE_TREE` | `BGC_SIGNAL_FREEZE + BGC_SIGNAL_TREE` |
| `S_KILL_FORCE` | `BGC_SIGNAL_KILL + BGC_SIGNAL_FORCE` |
| `S_WAKEUP_FORCE` | `BGC_SIGNAL_WAKEUP + BGC_SIGNAL_FORCE` |
| `S_SLEEP_FORCE` | `BGC_SIGNAL_SLEEP + BGC_SIGNAL_FORCE` |
| `S_FREEZE_FORCE` | `BGC_SIGNAL_FREEZE + BGC_SIGNAL_FORCE` |
| `S_KILL_TREE_FORCE` | `BGC_SIGNAL_KILL + BGC_SIGNAL_TREE + BGC_SIGNAL_FORCE` |
| `S_WAKEUP_TREE_FORCE` | `BGC_SIGNAL_WAKEUP + BGC_SIGNAL_TREE + BGC_SIGNAL_FORCE` |
| `S_SLEEP_TREE_FORCE` | `BGC_SIGNAL_SLEEP + BGC_SIGNAL_TREE + BGC_SIGNAL_FORCE` |
| `S_FREEZE_TREE_FORCE` | `BGC_SIGNAL_FREEZE + BGC_SIGNAL_TREE + BGC_SIGNAL_FORCE` |
| `S_DFL` | `BGC_SIGNAL_DFL` |
| `S_IGN` | `BGC_SIGNAL_IGN` |
| `ALL_PROCESS` | `BGC_ALL_INSTANCES` |
| `_P_WAIT` | `BGC_P_WAIT` |
| `_P_NOWAIT` | `BGC_P_NOWAIT` |
| `ERR_NONE` | `BGC_ERR_NONE` |
| `ERR_DIV_ZERO` | `BGC_ERR_DIV_ZERO` |
| `ERR_NO_PROCESS` | `BGC_ERR_NO_PROCESS` |
| `ERR_UNKNOWN` | `BGC_ERR_UNKNOWN` |
| `ERR_STACK` | `BGC_ERR_STACK` |
| `ERR_OTHER` | `BGC_ERR_OTHER` |
| `ERR_NULL_POINTER` | `BGC_ERR_NULL_POINTER` |

### `libmod_input`

| BGDScript | C |
|---|---|
| `_ESC` | `BGC_KEY_ESC` |
| `_1` | `BGC_KEY_1` |
| `_2` | `BGC_KEY_2` |
| `_3` | `BGC_KEY_3` |
| `_4` | `BGC_KEY_4` |
| `_5` | `BGC_KEY_5` |
| `_6` | `BGC_KEY_6` |
| `_7` | `BGC_KEY_7` |
| `_8` | `BGC_KEY_8` |
| `_9` | `BGC_KEY_9` |
| `_0` | `BGC_KEY_0` |
| `_MINUS` | `BGC_KEY_MINUS` |
| `_PLUS` | `BGC_KEY_PLUS` |
| `_BACKSPACE` | `BGC_KEY_BACKSPACE` |
| `_TAB` | `BGC_KEY_TAB` |
| `_Q` | `BGC_KEY_Q` |
| `_W` | `BGC_KEY_W` |
| `_E` | `BGC_KEY_E` |
| `_R` | `BGC_KEY_R` |
| `_T` | `BGC_KEY_T` |
| `_Y` | `BGC_KEY_Y` |
| `_U` | `BGC_KEY_U` |
| `_I` | `BGC_KEY_I` |
| `_O` | `BGC_KEY_O` |
| `_P` | `BGC_KEY_P` |
| `_L_BRACKET` | `BGC_KEY_L_BRACKET` |
| `_R_BRACKET` | `BGC_KEY_R_BRACKET` |
| `_ENTER` | `BGC_KEY_ENTER` |
| `_C_ENTER` | `BGC_KEY_C_ENTER` |
| `_CONTROL` | `BGC_KEY_CONTROL` |
| `_A` | `BGC_KEY_A` |
| `_S` | `BGC_KEY_S` |
| `_D` | `BGC_KEY_D` |
| `_F` | `BGC_KEY_F` |
| `_G` | `BGC_KEY_G` |
| `_H` | `BGC_KEY_H` |
| `_J` | `BGC_KEY_J` |
| `_K` | `BGC_KEY_K` |
| `_L` | `BGC_KEY_L` |
| `_SEMICOLON` | `BGC_KEY_SEMICOLON` |
| `_APOSTROPHE` | `BGC_KEY_APOSTROPHE` |
| `_WAVE` | `BGC_KEY_WAVE` |
| `_L_SHIFT` | `BGC_KEY_L_SHIFT` |
| `_BACKSLASH` | `BGC_KEY_BACKSLASH` |
| `_Z` | `BGC_KEY_Z` |
| `_X` | `BGC_KEY_X` |
| `_C` | `BGC_KEY_C` |
| `_V` | `BGC_KEY_V` |
| `_B` | `BGC_KEY_B` |
| `_N` | `BGC_KEY_N` |
| `_M` | `BGC_KEY_M` |
| `_COMMA` | `BGC_KEY_COMMA` |
| `_POINT` | `BGC_KEY_POINT` |
| `_SLASH` | `BGC_KEY_SLASH` |
| `_C_BACKSLASH` | `BGC_KEY_C_BACKSLASH` |
| `_R_SHIFT` | `BGC_KEY_R_SHIFT` |
| `_C_ASTERISK` | `BGC_KEY_C_ASTERISK` |
| `_PRN_SCR` | `BGC_KEY_PRN_SCR` |
| `_ALT` | `BGC_KEY_ALT` |
| `_SPACE` | `BGC_KEY_SPACE` |
| `_CAPS_LOCK` | `BGC_KEY_CAPS_LOCK` |
| `_F1` | `BGC_KEY_F1` |
| `_F2` | `BGC_KEY_F2` |
| `_F3` | `BGC_KEY_F3` |
| `_F4` | `BGC_KEY_F4` |
| `_F5` | `BGC_KEY_F5` |
| `_F6` | `BGC_KEY_F6` |
| `_F7` | `BGC_KEY_F7` |
| `_F8` | `BGC_KEY_F8` |
| `_F9` | `BGC_KEY_F9` |
| `_F10` | `BGC_KEY_F10` |
| `_NUM_LOCK` | `BGC_KEY_NUM_LOCK` |
| `_SCROLL_LOCK` | `BGC_KEY_SCROLL_LOCK` |
| `_HOME` | `BGC_KEY_HOME` |
| `_C_HOME` | `BGC_KEY_C_HOME` |
| `_UP` | `BGC_KEY_UP` |
| `_C_UP` | `BGC_KEY_C_UP` |
| `_PGUP` | `BGC_KEY_PGUP` |
| `_C_PGUP` | `BGC_KEY_C_PGUP` |
| `_C_MINUS` | `BGC_KEY_C_MINUS` |
| `_LEFT` | `BGC_KEY_LEFT` |
| `_C_LEFT` | `BGC_KEY_C_LEFT` |
| `_C_CENTER` | `BGC_KEY_C_CENTER` |
| `_RIGHT` | `BGC_KEY_RIGHT` |
| `_C_RIGHT` | `BGC_KEY_C_RIGHT` |
| `_C_PLUS` | `BGC_KEY_C_PLUS` |
| `_END` | `BGC_KEY_END` |
| `_C_END` | `BGC_KEY_C_END` |
| `_DOWN` | `BGC_KEY_DOWN` |
| `_C_DOWN` | `BGC_KEY_C_DOWN` |
| `_PGDN` | `BGC_KEY_PGDN` |
| `_C_PGDN` | `BGC_KEY_C_PGDN` |
| `_INS` | `BGC_KEY_INS` |
| `_C_INS` | `BGC_KEY_C_INS` |
| `_DEL` | `BGC_KEY_DEL` |
| `_C_DEL` | `BGC_KEY_C_DEL` |
| `_F11` | `BGC_KEY_F11` |
| `_F12` | `BGC_KEY_F12` |
| `_LESS` | `BGC_KEY_LESS` |
| `_EQUALS` | `BGC_KEY_EQUALS` |
| `_GREATER` | `BGC_KEY_GREATER` |
| `_ASTERISK` | `BGC_KEY_ASTERISK` |
| `_R_ALT` | `BGC_KEY_R_ALT` |
| `_R_CONTROL` | `BGC_KEY_R_CONTROL` |
| `_L_ALT` | `BGC_KEY_L_ALT` |
| `_L_CONTROL` | `BGC_KEY_L_CONTROL` |
| `_MENU` | `BGC_KEY_MENU` |
| `_L_WINDOWS` | `BGC_KEY_L_WINDOWS` |
| `_R_WINDOWS` | `BGC_KEY_R_WINDOWS` |
| `STAT_RSHIFT` | `BGC_KSTAT_RSHIFT` |
| `STAT_LSHIFT` | `BGC_KSTAT_LSHIFT` |
| `STAT_CTRL` | `BGC_KSTAT_CTRL` |
| `STAT_ALT` | `BGC_KSTAT_ALT` |
| `STAT_RCTRL` | `BGC_KSTAT_RCTRL` |
| `STAT_LCTRL` | `BGC_KSTAT_LCTRL` |
| `STAT_RALT` | `BGC_KSTAT_RALT` |
| `STAT_LALT` | `BGC_KSTAT_LALT` |
| `STAT_NUM` | `BGC_KSTAT_NUM` |
| `STAT_CAPS` | `BGC_KSTAT_CAPS` |
| `STAT_SHIFT` | `BGC_KSTAT_SHIFT` |
| `JOY_HAT_CENTERED` | `BGC_JOY_HAT_CENTERED` |
| `JOY_HAT_UP` | `BGC_JOY_HAT_UP` |
| `JOY_HAT_RIGHT` | `BGC_JOY_HAT_RIGHT` |
| `JOY_HAT_DOWN` | `BGC_JOY_HAT_DOWN` |
| `JOY_HAT_LEFT` | `BGC_JOY_HAT_LEFT` |
| `JOY_HAT_RIGHTUP` | `BGC_JOY_HAT_RIGHTUP` |
| `JOY_HAT_RIGHTDOWN` | `BGC_JOY_HAT_RIGHTDOWN` |
| `JOY_HAT_LEFTUP` | `BGC_JOY_HAT_LEFTUP` |
| `JOY_HAT_LEFTDOWN` | `BGC_JOY_HAT_LEFTDOWN` |
| `JOY_TYPE_UNKNOWN` | `BGC_JOY_TYPE_UNKNOWN` |
| `JOY_TYPE_GAMECONTROLLER` | `BGC_JOY_TYPE_GAMECONTROLLER` |
| `JOY_TYPE_WHEEL` | `BGC_JOY_TYPE_WHEEL` |
| `JOY_TYPE_ARCADE_STICK` | `BGC_JOY_TYPE_ARCADE_STICK` |
| `JOY_TYPE_FLIGHT_STICK` | `BGC_JOY_TYPE_FLIGHT_STICK` |
| `JOY_TYPE_DANCE_PAD` | `BGC_JOY_TYPE_DANCE_PAD` |
| `JOY_TYPE_GUITAR` | `BGC_JOY_TYPE_GUITAR` |
| `JOY_TYPE_DRUM_KIT` | `BGC_JOY_TYPE_DRUM_KIT` |
| `JOY_TYPE_ARCADE_PAD` | `BGC_JOY_TYPE_ARCADE_PAD` |
| `JOY_TYPE_THROTTLE` | `BGC_JOY_TYPE_THROTTLE` |
| `JOY_POWER_UNKNOWN` | `BGC_JOY_POWER_UNKNOWN` |
| `JOY_POWER_EMPTY` | `BGC_JOY_POWER_EMPTY` |
| `JOY_POWER_LOW` | `BGC_JOY_POWER_LOW` |
| `JOY_POWER_MEDIUM` | `BGC_JOY_POWER_MEDIUM` |
| `JOY_POWER_FULL` | `BGC_JOY_POWER_FULL` |
| `JOY_POWER_WIRED` | `BGC_JOY_POWER_WIRED` |
| `JOY_BUTTON_A` | `BGC_JOY_BUTTON_A` |
| `JOY_BUTTON_B` | `BGC_JOY_BUTTON_B` |
| `JOY_BUTTON_X` | `BGC_JOY_BUTTON_X` |
| `JOY_BUTTON_Y` | `BGC_JOY_BUTTON_Y` |
| `JOY_BUTTON_BACK` | `BGC_JOY_BUTTON_BACK` |
| `JOY_BUTTON_GUIDE` | `BGC_JOY_BUTTON_GUIDE` |
| `JOY_BUTTON_START` | `BGC_JOY_BUTTON_START` |
| `JOY_BUTTON_LEFTSTICK` | `BGC_JOY_BUTTON_LEFTSTICK` |
| `JOY_BUTTON_RIGHTSTICK` | `BGC_JOY_BUTTON_RIGHTSTICK` |
| `JOY_BUTTON_LEFTSHOULDER` | `BGC_JOY_BUTTON_LEFTSHOULDER` |
| `JOY_BUTTON_RIGHTSHOULDER` | `BGC_JOY_BUTTON_RIGHTSHOULDER` |
| `JOY_BUTTON_DPAD_UP` | `BGC_JOY_BUTTON_DPAD_UP` |
| `JOY_BUTTON_DPAD_DOWN` | `BGC_JOY_BUTTON_DPAD_DOWN` |
| `JOY_BUTTON_DPAD_LEFT` | `BGC_JOY_BUTTON_DPAD_LEFT` |
| `JOY_BUTTON_DPAD_RIGHT` | `BGC_JOY_BUTTON_DPAD_RIGHT` |
| `JOY_BUTTON_MISC1` | `BGC_JOY_BUTTON_MISC1` |
| `JOY_BUTTON_PADDLE1` | `BGC_JOY_BUTTON_PADDLE1` |
| `JOY_BUTTON_PADDLE2` | `BGC_JOY_BUTTON_PADDLE2` |
| `JOY_BUTTON_PADDLE3` | `BGC_JOY_BUTTON_PADDLE3` |
| `JOY_BUTTON_PADDLE4` | `BGC_JOY_BUTTON_PADDLE4` |
| `JOY_BUTTON_TOUCHPAD` | `BGC_JOY_BUTTON_TOUCHPAD` |
| `JOY_AXIS_LEFTX` | `BGC_JOY_AXIS_LEFTX` |
| `JOY_AXIS_LEFTY` | `BGC_JOY_AXIS_LEFTY` |
| `JOY_AXIS_RIGHTX` | `BGC_JOY_AXIS_RIGHTX` |
| `JOY_AXIS_RIGHTY` | `BGC_JOY_AXIS_RIGHTY` |
| `JOY_AXIS_TRIGGERLEFT` | `BGC_JOY_AXIS_TRIGGERLEFT` |
| `JOY_AXIS_TRIGGERRIGHT` | `BGC_JOY_AXIS_TRIGGERRIGHT` |
| `JOY_QUERY_FIRST_ATTACHED` | `BGC_JOY_QUERY_FIRST_ATTACHED` |
| `JOY_QUERY_ATTACHED` | `BGC_JOY_QUERY_ATTACHED` |
| `JOY_QUERY_HAS_LED` | `BGC_JOY_QUERY_HAS_LED` |
| `JOY_QUERY_HAS_RUMBLE` | `BGC_JOY_QUERY_HAS_RUMBLE` |
| `JOY_QUERY_HAS_RUMBLE_TRIGGERS` | `BGC_JOY_QUERY_HAS_RUMBLE_TRIGGERS` |
| `JOY_QUERY_NAME` | `BGC_JOY_QUERY_NAME` |
| `JOY_QUERY_TYPE` | `BGC_JOY_QUERY_TYPE` |
| `JOY_QUERY_POWERLEVEL` | `BGC_JOY_QUERY_POWERLEVEL` |
| `JOY_QUERY_HAS` | `BGC_JOY_QUERY_HAS` |
| `JOY_QUERY_HAS_BUTTON` | `BGC_JOY_QUERY_HAS_BUTTON` |
| `JOY_QUERY_HAS_AXIS` | `BGC_JOY_QUERY_HAS_AXIS` |
| `JOY_SET_RUMBLE` | `BGC_JOY_SET_RUMBLE` |
| `JOY_SET_RUMBLE_TRIGGERS` | `BGC_JOY_SET_RUMBLE_TRIGGERS` |
| `JOY_SET_LED` | `BGC_JOY_SET_LED` |
| `JOY_SET_SEND_EFFECT` | `BGC_JOY_SET_SEND_EFFECT` |
| `MAX_SENSORS` | `BGC_MAX_SENSORS` |
| `MAX_SENSORS_VALUES` | `BGC_MAX_SENSOR_VALUES` |
| `SENSOR_INVALID` | `BGC_SENSOR_INVALID` |
| `SENSOR_UNKNOWN` | `BGC_SENSOR_UNKNOWN` |
| `SENSOR_ACCEL` | `BGC_SENSOR_ACCEL` |
| `SENSOR_GYRO` | `BGC_SENSOR_GYRO` |
| `SENSOR_ACCEL_L` | `BGC_SENSOR_ACCEL_L` |
| `SENSOR_GYRO_L` | `BGC_SENSOR_GYRO_L` |
| `SENSOR_ACCEL_R` | `BGC_SENSOR_ACCEL_R` |
| `SENSOR_GYRO_R` | `BGC_SENSOR_GYRO_R` |

### `libmod_gfx`

| BGDScript | C |
|---|---|
| `MODE_WINDOW` | `BGC_MODE_WINDOW` |
| `MODE_FULLSCREEN` | `BGC_MODE_FULLSCREEN` |
| `MODE_WAITVSYNC` | `BGC_MODE_WAITVSYNC` |
| `WAITVSYNC` | `BGC_MODE_WAITVSYNC` |
| `MODE_GRAB_INPUT` | `BGC_MODE_GRAB_INPUT` |
| `MODE_MODAL` | `BGC_MODE_GRAB_INPUT` |
| `MODE_OPENGL` | `BGC_MODE_OPENGL` |
| `MODE_VULKAN` | `BGC_MODE_VULKAN` |
| `MODE_FRAMELESS` | `BGC_MODE_FRAMELESS` |
| `SRA_PRESERVE` | `BGC_SRA_PRESERVE` |
| `SRA_OVERSCAN` | `BGC_SRA_OVERSCAN` |
| `SRA_FIT` | `BGC_SRA_FIT` |
| `C_SCREEN` | `BGC_C_SCREEN` |
| `B_HMIRROR` | `BGC_B_HMIRROR` |
| `B_VMIRROR` | `BGC_B_VMIRROR` |
| `B_TRANSLUCENT` | `BGC_B_TRANSLUCENT` |
| `B_ABLEND` | `BGC_B_ABLEND` |
| `B_SBLEND` | `BGC_B_SBLEND` |
| `B_NOCOLORKEY` | `BGC_B_NOCOLORKEY` |
| `CPOINT_UNDEFINED` | `BGC_CPOINT_UNDEFINED` |
| `POINT_UNDEFINED` | `BGC_POINT_UNDEFINED` |
| `BLEND_CUSTOM` | `BGC_BLEND_CUSTOM` |
| `BLEND_DISABLED` | `BGC_BLEND_DISABLED` |
| `BLEND_NONE` | `BGC_BLEND_NONE` |
| `BLEND_NORMAL` | `BGC_BLEND_NORMAL` |
| `BLEND_PREMULTIPLIED_ALPHA` | `BGC_BLEND_PREMULTIPLIED_ALPHA` |
| `BLEND_MULTIPLY` | `BGC_BLEND_MULTIPLY` |
| `BLEND_ADD` | `BGC_BLEND_ADD` |
| `BLEND_SUBTRACT` | `BGC_BLEND_SUBTRACT` |
| `BLEND_MOD_ALPHA` | `BGC_BLEND_MOD_ALPHA` |
| `BLEND_SET_ALPHA` | `BGC_BLEND_SET_ALPHA` |
| `BLEND_SET` | `BGC_BLEND_SET` |
| `BLEND_NORMAL_KEEP_ALPHA` | `BGC_BLEND_NORMAL_KEEP_ALPHA` |
| `BLEND_NORMAL_ADD_ALPHA` | `BGC_BLEND_NORMAL_ADD_ALPHA` |
| `BLEND_NORMAL_FACTOR_ALPHA` | `BGC_BLEND_NORMAL_FACTOR_ALPHA` |
| `BLEND_ALPHA_MASK` | `BGC_BLEND_ALPHA_MASK` |
| `GL_ZERO` | `BGC_GL_ZERO` |
| `GL_ONE` | `BGC_GL_ONE` |
| `GL_SRC_COLOR` | `BGC_GL_SRC_COLOR` |
| `GL_ONE_MINUS_SRC_COLOR` | `BGC_GL_ONE_MINUS_SRC_COLOR` |
| `GL_SRC_ALPHA` | `BGC_GL_SRC_ALPHA` |
| `GL_ONE_MINUS_SRC_ALPHA` | `BGC_GL_ONE_MINUS_SRC_ALPHA` |
| `GL_DST_ALPHA` | `BGC_GL_DST_ALPHA` |
| `GL_ONE_MINUS_DST_ALPHA` | `BGC_GL_ONE_MINUS_DST_ALPHA` |
| `GL_DST_COLOR` | `BGC_GL_DST_COLOR` |
| `GL_ONE_MINUS_DST_COLOR` | `BGC_GL_ONE_MINUS_DST_COLOR` |
| `GL_SRC_ALPHA_SATURATE` | `BGC_GL_SRC_ALPHA_SATURATE` |
| `GL_CONSTANT_COLOR` | `BGC_GL_CONSTANT_COLOR` |
| `GL_ONE_MINUS_CONSTANT_COLOR` | `BGC_GL_ONE_MINUS_CONSTANT_COLOR` |
| `GL_CONSTANT_ALPHA` | `BGC_GL_CONSTANT_ALPHA` |
| `GL_ONE_MINUS_CONSTANT_ALPHA` | `BGC_GL_ONE_MINUS_CONSTANT_ALPHA` |
| `GL_FUNC_ADD` | `BGC_GL_FUNC_ADD` |
| `GL_MIN` | `BGC_GL_MIN` |
| `GL_MAX` | `BGC_GL_MAX` |
| `GL_FUNC_SUBTRACT` | `BGC_GL_FUNC_SUBTRACT` |
| `GL_FUNC_REVERSE_SUBTRACT` | `BGC_GL_FUNC_REVERSE_SUBTRACT` |
| `SHADER_LANGUAGE_NONE` | `BGC_SHADER_LANGUAGE_NONE` |
| `SHADER_LANGUAGE_ARB_ASSEMBLY` | `BGC_SHADER_LANGUAGE_ARB_ASSEMBLY` |
| `SHADER_LANGUAGE_GLSL` | `BGC_SHADER_LANGUAGE_GLSL` |
| `SHADER_LANGUAGE_GLSLES` | `BGC_SHADER_LANGUAGE_GLSLES` |
| `SHADER_LANGUAGE_HLSL` | `BGC_SHADER_LANGUAGE_HLSL` |
| `SHADER_LANGUAGE_CG` | `BGC_SHADER_LANGUAGE_CG` |
| `C_SCROLL` | `BGC_C_SCROLL` |
| `C_0` | `1ULL << 0` |
| `C_1` | `1ULL << 1` |
| `C_2` | `1ULL << 2` |
| `C_3` | `1ULL << 3` |
| `C_4` | `1ULL << 4` |
| `C_5` | `1ULL << 5` |
| `C_6` | `1ULL << 6` |
| `C_7` | `1ULL << 7` |
| `C_8` | `1ULL << 8` |
| `C_9` | `1ULL << 9` |
| `C_10` | `1ULL << 10` |
| `C_11` | `1ULL << 11` |
| `C_12` | `1ULL << 12` |
| `C_13` | `1ULL << 13` |
| `C_14` | `1ULL << 14` |
| `C_15` | `1ULL << 15` |
| `C_16` | `1ULL << 16` |
| `C_17` | `1ULL << 17` |
| `C_18` | `1ULL << 18` |
| `C_19` | `1ULL << 19` |
| `C_20` | `1ULL << 20` |
| `C_21` | `1ULL << 21` |
| `C_22` | `1ULL << 22` |
| `C_23` | `1ULL << 23` |
| `C_24` | `1ULL << 24` |
| `C_25` | `1ULL << 25` |
| `C_26` | `1ULL << 26` |
| `C_27` | `1ULL << 27` |
| `C_28` | `1ULL << 28` |
| `C_29` | `1ULL << 29` |
| `C_30` | `1ULL << 30` |
| `C_31` | `1ULL << 31` |
| `C_32` | `1ULL << 32` |
| `C_33` | `1ULL << 33` |
| `C_34` | `1ULL << 34` |
| `C_35` | `1ULL << 35` |
| `C_36` | `1ULL << 36` |
| `C_37` | `1ULL << 37` |
| `C_38` | `1ULL << 38` |
| `C_39` | `1ULL << 39` |
| `C_40` | `1ULL << 40` |
| `C_41` | `1ULL << 41` |
| `C_42` | `1ULL << 42` |
| `C_43` | `1ULL << 43` |
| `C_44` | `1ULL << 44` |
| `C_45` | `1ULL << 45` |
| `C_46` | `1ULL << 46` |
| `C_47` | `1ULL << 47` |
| `C_48` | `1ULL << 48` |
| `C_49` | `1ULL << 49` |
| `C_50` | `1ULL << 50` |
| `C_51` | `1ULL << 51` |
| `C_52` | `1ULL << 52` |
| `C_53` | `1ULL << 53` |
| `C_54` | `1ULL << 54` |
| `C_55` | `1ULL << 55` |
| `C_56` | `1ULL << 56` |
| `C_57` | `1ULL << 57` |
| `C_58` | `1ULL << 58` |
| `C_59` | `1ULL << 59` |
| `C_60` | `1ULL << 60` |
| `C_61` | `1ULL << 61` |
| `C_62` | `1ULL << 62` |
| `C_63` | `1ULL << 63` |
| `G_WIDE` | `BGC_G_WIDTH` |
| `G_WIDTH` | `BGC_G_WIDTH` |
| `G_HEIGHT` | `BGC_G_HEIGHT` |
| `G_CENTER_X` | `BGC_G_CENTER_X` |
| `G_X_CENTER` | `BGC_G_X_CENTER` |
| `G_CENTER_Y` | `BGC_G_CENTER_Y` |
| `G_Y_CENTER` | `BGC_G_Y_CENTER` |
| `G_DEPTH` | `BGC_G_DEPTH` |
| `B_CLEAR` | `BGC_B_CLEAR` |
| `Q_NEAREST` | `BGC_Q_NEAREST` |
| `Q_LINEAR` | `BGC_Q_LINEAR` |
| `Q_BEST` | `BGC_Q_BEST` |
| `Q_MIPMAP` | `BGC_Q_MIPMAP` |
| `CHARSET_ISO8859` | `BGC_CHARSET_ISO8859` |
| `CHARSET_CP850` | `BGC_CHARSET_CP850` |
| `NFB_VARIABLEWIDTH` | `BGC_NFB_VARIABLEWIDTH` |
| `NFB_FIXEDWIDTH` | `BGC_NFB_FIXEDWIDTH` |
| `NFB_FIXEDWIDTHCENTER` | `BGC_NFB_FIXEDWIDTHCENTER` |
| `ALL_TEXT` | `BGC_ALL_TEXT` |
| `ALIGN_TOP_LEFT` | `BGC_ALIGN_TOP_LEFT` |
| `ALIGN_TOP` | `BGC_ALIGN_TOP` |
| `ALIGN_TOP_RIGHT` | `BGC_ALIGN_TOP_RIGHT` |
| `ALIGN_CENTER_LEFT` | `BGC_ALIGN_CENTER_LEFT` |
| `ALIGN_CENTER` | `BGC_ALIGN_CENTER` |
| `ALIGN_CENTER_RIGHT` | `BGC_ALIGN_CENTER_RIGHT` |
| `ALIGN_BOTTOM_LEFT` | `BGC_ALIGN_BOTTOM_LEFT` |
| `ALIGN_BOTTOM` | `BGC_ALIGN_BOTTOM` |
| `ALIGN_BOTTOM_RIGHT` | `BGC_ALIGN_BOTTOM_RIGHT` |
| `PF_DIAG` | `BGC_PF_DIAG` |
| `PF_MANHATTAN` | `BGC_PF_MANHATTAN` |
| `PF_EUCLIDEAN` | `BGC_PF_EUCLIDEAN` |
| `PF_OCTILE` | `BGC_PF_OCTILE` |
| `PF_CHEBYSHEV` | `BGC_PF_CHEBYSHEV` |
| `TEXT_TEXT` | `BGC_TEXT_TEXT` |
| `TEXT_STRING` | `BGC_TEXT_STRING` |
| `TEXT_INT` | `BGC_TEXT_INT` |
| `TEXT_QWORD` | `BGC_TEXT_QWORD` |
| `TEXT_INT32` | `BGC_TEXT_INT32` |
| `TEXT_DWORD` | `BGC_TEXT_DWORD` |
| `TEXT_SHORT` | `BGC_TEXT_SHORT` |
| `TEXT_WORD` | `BGC_TEXT_WORD` |
| `TEXT_SBYTE` | `BGC_TEXT_SBYTE` |
| `TEXT_BYTE` | `BGC_TEXT_BYTE` |
| `TEXT_CHAR` | `BGC_TEXT_CHAR` |
| `TEXT_DOUBLE` | `BGC_TEXT_DOUBLE` |
| `TEXT_FLOAT` | `BGC_TEXT_FLOAT` |
| `TEXT_POINTER` | `BGC_TEXT_POINTER` |
| `TEXT_CHARARRAY` | `BGC_TEXT_CHARARRAY` |
| `SHAPE_BOX` | `BGC_SHAPE_BOX` |
| `SHAPE_CIRCLE` | `BGC_SHAPE_CIRCLE` |
| `GRAPH_SIZE` | `BGC_BITMAP_CB_CIRCLE_GRAPH_SIZE` |
| `GRAPH_WIDTH` | `BGC_BITMAP_CB_CIRCLE_GRAPH_WIDTH` |
| `GRAPH_HEIGHT` | `BGC_BITMAP_CB_CIRCLE_GRAPH_HEIGHT` |
| `GRAPH_MIN_SIZE` | `BGC_BITMAP_CB_CIRCLE_GRAPH_MIN_SIZE` |
| `GRAPH_MAX_SIZE` | `BGC_BITMAP_CB_CIRCLE_GRAPH_MAX_SIZE` |
| `GRAPH_AVERAGE_SIZE` | `BGC_BITMAP_CB_CIRCLE_GRAPH_AVERAGE_SIZE` |
| `MEDIA_STATUS_ERROR` | `BGC_MEDIA_STATUS_ERROR` |
| `MEDIA_STATUS_PLAYING` | `BGC_MEDIA_STATUS_PLAYING` |
| `MEDIA_STATUS_PAUSED` | `BGC_MEDIA_STATUS_PAUSED` |
| `MEDIA_STATUS_STOPPED` | `BGC_MEDIA_STATUS_STOPPED` |
| `MEDIA_STATUS_ENDED` | `BGC_MEDIA_STATUS_ENDED` |
| `SHADER_IMAGE` | `BGC_SHADER_IMAGE` |
| `UNIFORM_INT` | `BGC_UNIFORM_INT` |
| `UNIFORM_INT_ARRAY` | `BGC_UNIFORM_INT_ARRAY` |
| `UNIFORM_INT2_ARRAY` | `BGC_UNIFORM_INT2_ARRAY` |
| `UNIFORM_INT3_ARRAY` | `BGC_UNIFORM_INT3_ARRAY` |
| `UNIFORM_INT4_ARRAY` | `BGC_UNIFORM_INT4_ARRAY` |
| `UNIFORM_UINT` | `BGC_UNIFORM_UINT` |
| `UNIFORM_UINT_ARRAY` | `BGC_UNIFORM_UINT_ARRAY` |
| `UNIFORM_UINT2_ARRAY` | `BGC_UNIFORM_UINT2_ARRAY` |
| `UNIFORM_UINT3_ARRAY` | `BGC_UNIFORM_UINT3_ARRAY` |
| `UNIFORM_UINT4_ARRAY` | `BGC_UNIFORM_UINT4_ARRAY` |
| `UNIFORM_FLOAT` | `BGC_UNIFORM_FLOAT` |
| `UNIFORM_FLOAT_ARRAY` | `BGC_UNIFORM_FLOAT_ARRAY` |
| `UNIFORM_FLOAT2_ARRAY` | `BGC_UNIFORM_FLOAT2_ARRAY` |
| `UNIFORM_FLOAT3_ARRAY` | `BGC_UNIFORM_FLOAT3_ARRAY` |
| `UNIFORM_FLOAT4_ARRAY` | `BGC_UNIFORM_FLOAT4_ARRAY` |
| `UNIFORM_MATRIX` | `BGC_UNIFORM_MATRIX` |
| `ORIENTATION_UNKNOWN` | `BGC_ORIENTATION_UNKNOWN` |
| `ORIENTATION_LANDSCAPE` | `BGC_ORIENTATION_LANDSCAPE` |
| `ORIENTATION_LANDSCAPE_FLIPPED` | `BGC_ORIENTATION_LANDSCAPE_FLIPPED` |
| `ORIENTATION_PORTRAIT` | `BGC_ORIENTATION_PORTRAIT` |
| `ORIENTATION_PORTRAIT_FLIPPED` | `BGC_ORIENTATION_PORTRAIT_FLIPPED` |

### `libmod_sound`

| BGDScript | C |
|---|---|
| `MODE_MONO` | `BGC_AUDIO_MODE_MONO` |
| `MODE_STEREO` | `BGC_AUDIO_MODE_STEREO` |
| `MODE_STEREO_2_1` | `BGC_AUDIO_MODE_STEREO_2_1` |
| `MODE_SURROUND_4_1` | `BGC_AUDIO_MODE_SURROUND_4_1` |
| `MODE_SURROUND_5_1` | `BGC_AUDIO_MODE_SURROUND_5_1` |
| `MODE_SURROUND_7_1` | `BGC_AUDIO_MODE_SURROUND_7_1` |
| `SOUND_MODE_MONO` | `BGC_AUDIO_MODE_MONO` |
| `SOUND_MODE_STEREO` | `BGC_AUDIO_MODE_STEREO` |
| `SOUND_MODE_STEREO_2_1` | `BGC_AUDIO_MODE_STEREO_2_1` |
| `SOUND_MODE_SURROUND_4_1` | `BGC_AUDIO_MODE_SURROUND_4_1` |
| `SOUND_MODE_SURROUND_5_1` | `BGC_AUDIO_MODE_SURROUND_5_1` |
| `SOUND_MODE_SURROUND_7_1` | `BGC_AUDIO_MODE_SURROUND_7_1` |
| `MUSIC_TYPE_NONE` | `BGC_MUSIC_TYPE_NONE` |
| `MUSIC_TYPE_CMD` | `BGC_MUSIC_TYPE_CMD` |
| `MUSIC_TYPE_WAV` | `BGC_MUSIC_TYPE_WAV` |
| `MUSIC_TYPE_MOD` | `BGC_MUSIC_TYPE_MOD` |
| `MUSIC_TYPE_MID` | `BGC_MUSIC_TYPE_MID` |
| `MUSIC_TYPE_OGG` | `BGC_MUSIC_TYPE_OGG` |
| `MUSIC_TYPE_MP3` | `BGC_MUSIC_TYPE_MP3` |
| `MUSIC_TYPE_MP3_MAD_UNUSED` | `BGC_MUSIC_TYPE_MP3_MAD_UNUSED` |
| `MUSIC_TYPE_FLAC` | `BGC_MUSIC_TYPE_FLAC` |
| `MUSIC_TYPE_MODPLUG_UNUSED` | `BGC_MUSIC_TYPE_MODPLUG_UNUSED` |
| `MUSIC_TYPE_OPU` | `BGC_MUSIC_TYPE_OPUS` |
| `ALL_SOUND` | `BGC_ALL_SOUND` |
| `MIX_NO_FADING` | `BGC_MIX_NO_FADING` |
| `MIX_FADING_OUT` | `BGC_MIX_FADING_OUT` |
| `MIX_FADING_IN` | `BGC_MIX_FADING_IN` |

### `libmod_net`

| BGDScript | C |
|---|---|
| `NET_MODE_SERVER` | `BGC_NET_MODE_SERVER` |
| `NET_MODE_CLIENT` | `BGC_NET_MODE_CLIENT` |
| `NET_PROTO_UDP` | `BGC_NET_PROTO_UDP` |
| `NET_PROTO_TCP` | `BGC_NET_PROTO_TCP` |
| `NET_ERROR` | `BGC_NET_ERROR` |
| `NET_TIMEOUT` | `BGC_NET_TIMEOUT` |
| `NET_DISCONNECTED` | `BGC_NET_DISCONNECTED` |

### `libmod_steam`

| BGDScript | C |
|---|---|
| `STEAM_EVENT_NONE` | `BGC_STEAM_EVENT_NONE` |
| `STEAM_EVENT_PURCHASE_OK` | `BGC_STEAM_EVENT_PURCHASE_OK` |
| `STEAM_EVENT_PURCHASE_CANCEL` | `BGC_STEAM_EVENT_PURCHASE_CANCEL` |
| `STEAM_EVENT_PURCHASE_FAIL` | `BGC_STEAM_EVENT_PURCHASE_FAIL` |
| `STEAM_EVENT_INVENTORY_OK` | `BGC_STEAM_EVENT_INVENTORY_OK` |
| `STEAM_EVENT_INVENTORY_FAIL` | `BGC_STEAM_EVENT_INVENTORY_FAIL` |
| `STEAM_EVENT_CONSUME_OK` | `BGC_STEAM_EVENT_CONSUME_OK` |
| `STEAM_EVENT_CONSUME_FAIL` | `BGC_STEAM_EVENT_CONSUME_FAIL` |
| `STEAM_EVENT_PRICES_OK` | `BGC_STEAM_EVENT_PRICES_OK` |
| `STEAM_EVENT_PRICES_FAIL` | `BGC_STEAM_EVENT_PRICES_FAIL` |

### `libmod_ads`

| BGDScript | C |
|---|---|
| `ADS_BANNER_POS_TOP` | `BGC_ADS_BANNER_POS_TOP` |
| `ADS_BANNER_POS_BOTTOM` | `BGC_ADS_BANNER_POS_BOTTOM` |
| `ADS_EVENT_NONE` | `BGC_ADS_EVENT_NONE` |
| `ADS_EVENT_INTERSTITIAL_CLOSED` | `BGC_ADS_EVENT_INTERSTITIAL_CLOSED` |
| `ADS_EVENT_REWARDED_LOADED` | `BGC_ADS_EVENT_REWARDED_LOADED` |
| `ADS_EVENT_REWARDED_SHOW_FAILED` | `BGC_ADS_EVENT_REWARDED_SHOW_FAILED` |
| `ADS_EVENT_REWARDED_CLOSED` | `BGC_ADS_EVENT_REWARDED_CLOSED` |
| `ADS_EVENT_REWARDED_EARNED` | `BGC_ADS_EVENT_REWARDED_EARNED` |
| `ADS_EVENT_CONSENT_READY` | `BGC_ADS_EVENT_CONSENT_READY` |
| `ADS_EVENT_CONSENT_ERROR` | `BGC_ADS_EVENT_CONSENT_ERROR` |
| `ADS_EVENT_CONSENT_FORM_DISMISSED` | `BGC_ADS_EVENT_CONSENT_FORM_DISMISSED` |
| `ADS_EVENT_CONSENT_FORM_ERROR` | `BGC_ADS_EVENT_CONSENT_FORM_ERROR` |

### `libmod_iap`

| BGDScript | C |
|---|---|
| `IAP_EVENT_NONE` | `BGC_IAP_EVENT_NONE` |
| `IAP_EVENT_SETUP_OK` | `BGC_IAP_EVENT_SETUP_OK` |
| `IAP_EVENT_SETUP_FAIL` | `BGC_IAP_EVENT_SETUP_FAIL` |
| `IAP_EVENT_PURCHASE_OK` | `BGC_IAP_EVENT_PURCHASE_OK` |
| `IAP_EVENT_PURCHASE_CANCEL` | `BGC_IAP_EVENT_PURCHASE_CANCEL` |
| `IAP_EVENT_PURCHASE_FAIL` | `BGC_IAP_EVENT_PURCHASE_FAIL` |
| `IAP_EVENT_CONSUME_OK` | `BGC_IAP_EVENT_CONSUME_OK` |
| `IAP_EVENT_CONSUME_FAIL` | `BGC_IAP_EVENT_CONSUME_FAIL` |

## B. Variables predefinidas

Cómo se escribe cada una en C está en la referencia de cada módulo: [núcleo](05-reference-core.md), [gráficos](05-reference-graphics.md), [entrada](05-reference-input.md), [`misc`](05-reference-misc.md), [sonido](05-reference-sound.md).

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
| `os_id` | — | Plataforma: compárala con `OS_WIN32`, `OS_LINUX`, `OS_MACOS`, `OS_ANDROID`, `OS_SWITCH`, `OS_PS3`, `OS_PS4`, `OS_WEB`, `OS_BEOS`, `OS_GP32`, `OS_DC`, `OS_BSD`, `OS_GP2X`, `OS_GP2X_WIZ`, `OS_CAANOO`, `OS_DINGUX_A320`, `OS_WII`, `OS_IOS` |
| `screen` | gfx | `fullscreen` `scale_resolution` `scale_resolution_aspectratio` |
| `frame_info` | gfx | `fps` `speed_gauge` `frame_time` `frames_count` |
| `fade_info` | gfx | `fading` |
| `wm_info` | gfx | `exit_status` `window_status` `focus_status` `mouse_status` |
| `text` | gfx | Valores de los textos nuevos: `region` `z` `flags` `alpha` `color_r`, `color_g`, `color_b` `blendmode` `shader` |
| `background` | gfx | `file` `graph` `color_r`, `color_g`, `color_b` `flags` `angle` `size` `size_x` `size_y` `blendmode` `shader` |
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
