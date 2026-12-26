# Apéndice: constantes y variables del núcleo

Lo que existe sin ningún `import`.

## Constantes

| BGDScript | C | Valor | Significado | Se usa con |
|---|---|---|---|---|
| `STATUS_DEAD` | `BGC_STATUS_DEAD` | 1 | Terminó y está ejecutando su `onexit` | `reserved.status`, `get_status` |
| `STATUS_KILLED` | `BGC_STATUS_KILLED` | 2 | Lo mataron y aún no se ha eliminado | igual |
| `STATUS_RUNNING` | `BGC_STATUS_RUNNING` | 4 | En ejecución | igual |
| `STATUS_SLEEPING` | `BGC_STATUS_SLEEPING` | 8 | Dormido: ni se ejecuta ni se dibuja | igual |
| `STATUS_FROZEN` | `BGC_STATUS_FROZEN` | 16 | Congelado: no se ejecuta, pero se dibuja | igual |
| `STATUS_PAUSED` | `BGC_STATUS_PAUSED_MASK` | 16384 | Se **suma** al estado tras `pause()` | igual |
| `STATUS_WAITING` | `BGC_STATUS_WAITING_MASK` | 32768 | Se **suma** mientras espera a una función que usa `frame` | igual |
| `NULL` | `NULL` | 0 | Puntero a nada | punteros |
| `TRUE`, `FALSE` | `true`, `false` | 1, 0 | Valores lógicos (también `MIN_BOOL` (BGDScript) / `false` (C), `MAX_BOOL` (BGDScript) / `true` (C), `BOOL_MIN` (BGDScript) / `false` (C), `BOOL_MAX` (BGDScript) / `true` (C)) | condiciones |
| `OS_WIN32`, `OS_LINUX`, `OS_MACOS` | `_WIN32`, `__linux__`, `__APPLE__` | 0, 1, 3 | Plataforma | `os_id` |
| `OS_ANDROID`, `OS_SWITCH`, `OS_PS3`, `OS_PS4`, `OS_WEB` | `__ANDROID__`, `__SWITCH__`, `__PPU__`, `__ORBIS__`, `__EMSCRIPTEN__` | 1003 a 1007 | Plataforma | `os_id` |
| `OS_BEOS`, `OS_GP32`, `OS_DC`, `OS_BSD`, `OS_GP2X`, `OS_GP2X_WIZ`, `OS_CAANOO`, `OS_DINGUX_A320`, `OS_WII`, `OS_IOS` | no hay | | Heredadas; BGD3 no tiene compilación para ellas | compatibilidad |
| `BENNUGD_VERSION` | no hay | 255 | Valor fijo heredado; **no** indica la versión | |

### Límites de cada tipo

Cada límite se puede escribir de dos maneras, `MIN_x` y `x_MIN` (igual con `MAX`). En C se usan los de `<stdint.h>`.

| BGDScript | C | Tipo |
|---|---|---|
| `MIN_INT`, `INT_MIN`, `MIN_LONG`, `LONG_MIN`, `MIN_INT64`, `INT64_MIN` | `INT64_MIN` | 64 bits con signo |
| `MAX_INT`, `INT_MAX`, `MAX_LONG`, `LONG_MAX`, `MAX_INT64`, `INT64_MAX` | `INT64_MAX` | 64 bits con signo |
| `MIN_QWORD`, `QWORD_MIN`, `MIN_ULONG`, `ULONG_MIN`, `MIN_UINT64`, `UINT64_MIN` | `0` | 64 bits sin signo |
| `MAX_QWORD`, `QWORD_MAX`, `MAX_ULONG`, `ULONG_MAX`, `MAX_UINT64`, `UINT64_MAX` | `UINT64_MAX` | 64 bits sin signo |
| `MIN_INT32`, `INT32_MIN` | `INT32_MIN` | 32 bits con signo |
| `MAX_INT32`, `INT32_MAX` | `INT32_MAX` | 32 bits con signo |
| `MIN_DWORD`, `DWORD_MIN`, `MIN_UINT32`, `UINT32_MIN` | `0` | 32 bits sin signo |
| `MAX_DWORD`, `DWORD_MAX`, `MAX_UINT32`, `UINT32_MAX` | `UINT32_MAX` | 32 bits sin signo |
| `MIN_SHORT`, `SHORT_MIN`, `MIN_INT16`, `INT16_MIN` | `INT16_MIN` | 16 bits con signo |
| `MAX_SHORT`, `SHORT_MAX`, `MAX_INT16`, `INT16_MAX` | `INT16_MAX` | 16 bits con signo |
| `MIN_WORD`, `WORD_MIN`, `MIN_UINT16`, `UINT16_MIN` | `0` | 16 bits sin signo |
| `MAX_WORD`, `WORD_MAX`, `MAX_UINT16`, `UINT16_MAX` | `UINT16_MAX` | 16 bits sin signo |
| `MIN_SBYTE`, `SBYTE_MIN`, `MIN_INT8`, `INT8_MIN` | `INT8_MIN` | 8 bits con signo |
| `MAX_SBYTE`, `SBYTE_MAX`, `MAX_INT8`, `INT8_MAX` | `INT8_MAX` | 8 bits con signo |
| `MIN_BYTE`, `BYTE_MIN`, `MIN_CHAR`, `CHAR_MIN`, `MIN_UINT8`, `UINT8_MIN` | `0` | 8 bits sin signo |
| `MAX_BYTE`, `BYTE_MAX`, `MAX_CHAR`, `CHAR_MAX`, `MAX_UINT8`, `UINT8_MAX` | `UINT8_MAX` | 8 bits sin signo |

## Variables locales

Cada proceso tiene las suyas.

| BGDScript | C | Contenido | ¿Escribirla? |
|---|---|---|---|
| `id` | `me->h->id` | Identificador del proceso | No |
| `father` | `me->h->father` | El proceso que lo creó | No |
| `son` | `me->h->son` | Su hijo vivo más reciente | No |
| `bigbro` | `me->h->bigbro` | El hermano creado justo antes | No |
| `smallbro` | `me->h->smallbro` | El hermano creado justo después | No |
| `priority` | `me->h->priority` | Orden de ejecución, primero los mayores; de -32768 a 32767, empieza en 0 | **Sí**; vale desde el siguiente *frame* |
| `reserved.status` | `me->h->status` | Estado (`STATUS_DEAD` (BGDScript) / `BGC_STATUS_DEAD` (C), `STATUS_KILLED` (BGDScript) / `BGC_STATUS_KILLED` (C), `STATUS_RUNNING` (BGDScript) / `BGC_STATUS_RUNNING` (C), `STATUS_SLEEPING` (BGDScript) / `BGC_STATUS_SLEEPING` (C), `STATUS_FROZEN` (BGDScript) / `BGC_STATUS_FROZEN` (C), `STATUS_PAUSED` (BGDScript) / `BGC_STATUS_PAUSED_MASK` (C), `STATUS_WAITING` (BGDScript) / `BGC_STATUS_WAITING_MASK` (C)) | No |
| `reserved.process_type` | `me->h->type` | Número del tipo de proceso, igual en todas sus instancias | No |
| `reserved.frame_percent` | `me->h->frame_percent` | Lo que suma `frame(n)`. Con 100 o más el proceso no vuelve a ejecutarse en este *frame*; en cada uno se restan 100 | No |
| `reserved.saved_status` | `me->h->saved_status` | Estado al cerrar el último *frame* (interno) | No |
| `reserved.saved_priority` | `me->h->saved_priority` | Prioridad con la que está ordenado ahora (interno) | No |

## Variables globales

| BGDScript | C | Contenido |
|---|---|---|
| `argc` | `argc (main)` | Número de argumentos del programa |
| `argv[]` | `argv (main)` | Los argumentos: `argv[0]` es el programa. Se rellenan como máximo 32 |
| `os_id` | `#ifdef _WIN32, __linux__...` | Plataforma donde se ejecuta el programa (`OS_WIN32`, `OS_LINUX`, `OS_MACOS`, `OS_ANDROID`, `OS_SWITCH`, `OS_PS3`, `OS_PS4`, `OS_WEB`, `OS_BEOS`, `OS_GP32`, `OS_DC`, `OS_BSD`, `OS_GP2X`, `OS_GP2X_WIZ`, `OS_CAANOO`, `OS_DINGUX_A320`, `OS_WII`, `OS_IOS`) |
