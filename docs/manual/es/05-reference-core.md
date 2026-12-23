# Apéndice: constantes y variables del núcleo

Lo que existe sin ningún `import`.

## Constantes

| Constante | Valor | Significado | Se usa con |
|---|---|---|---|
| `STATUS_DEAD` | 1 | Terminó y está ejecutando su `onexit` | `reserved.status`, `get_status` |
| `STATUS_KILLED` | 2 | Lo mataron y aún no se ha eliminado | igual |
| `STATUS_RUNNING` | 4 | En ejecución | igual |
| `STATUS_SLEEPING` | 8 | Dormido: ni se ejecuta ni se dibuja | igual |
| `STATUS_FROZEN` | 16 | Congelado: no se ejecuta, pero se dibuja | igual |
| `STATUS_PAUSED` | 16384 | Se **suma** al estado tras `pause()` | igual |
| `STATUS_WAITING` | 32768 | Se **suma** mientras espera a una función que usa `frame` | igual |
| `NULL` | 0 | Puntero a nada | punteros |
| `TRUE`, `FALSE` | 1, 0 | Valores lógicos (también `MIN_BOOL`, `MAX_BOOL`, `BOOL_MIN`, `BOOL_MAX`) | condiciones |
| `OS_WIN32`, `OS_LINUX`, `OS_MACOS` | 0, 1, 3 | Plataforma | `os_id` |
| `OS_ANDROID`, `OS_SWITCH`, `OS_PS3`, `OS_PS4` | 1003 a 1006 | Plataforma | `os_id` |
| `OS_BEOS`, `OS_GP32`, `OS_DC`, `OS_BSD`, `OS_GP2X`, `OS_GP2X_WIZ`, `OS_CAANOO`, `OS_DINGUX_A320`, `OS_WII`, `OS_IOS` | | Heredadas; BGD3 no tiene compilación para ellas | compatibilidad |
| `BENNUGD_VERSION` | 255 | Valor fijo heredado; **no** indica la versión | |

### Límites de cada tipo

Cada nombre es `MIN_x` o `MAX_x`, y también puede escribirse `x_MIN` o `x_MAX`.

| `x` | Tipo |
|---|---|
| `INT`, `LONG`, `INT64` | 64 bits con signo |
| `QWORD`, `ULONG`, `UINT64` | 64 bits sin signo |
| `INT32` | 32 bits con signo |
| `DWORD`, `UINT32` | 32 bits sin signo |
| `SHORT`, `INT16` | 16 bits con signo |
| `WORD`, `UINT16` | 16 bits sin signo |
| `SBYTE`, `INT8` | 8 bits con signo |
| `BYTE`, `CHAR`, `UINT8` | 8 bits sin signo |

## Variables locales

Cada proceso tiene las suyas.

| Variable | Contenido | ¿Escribirla? |
|---|---|---|
| `id` | Identificador del proceso | No |
| `father` | El proceso que lo creó | No |
| `son` | Su hijo vivo más reciente | No |
| `bigbro` | El hermano creado justo antes | No |
| `smallbro` | El hermano creado justo después | No |
| `priority` | Orden de ejecución, primero los mayores; de -32768 a 32767, empieza en 0 | **Sí**; vale desde el siguiente *frame* |
| `reserved.status` | Estado (`STATUS_*`) | No |
| `reserved.process_type` | Número del tipo de proceso, igual en todas sus instancias | No |
| `reserved.frame_percent` | Lo que suma `frame(n)`. Con 100 o más el proceso no vuelve a ejecutarse en este *frame*; en cada uno se restan 100 | No |
| `reserved.saved_status` | Estado al cerrar el último *frame* (interno) | No |
| `reserved.saved_priority` | Prioridad con la que está ordenado ahora (interno) | No |

## Variables globales

| Variable | Contenido |
|---|---|
| `argc` | Número de argumentos del programa |
| `argv[]` | Los argumentos: `argv[0]` es el programa. Se rellenan como máximo 32 |
| `os_id` | Plataforma donde se ejecuta el programa (`OS_*`) |
