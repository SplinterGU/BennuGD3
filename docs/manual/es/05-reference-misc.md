# Apéndice: constantes y variables de `libmod_misc`

## Señales

Las usan [`signal`](02-processes.md) y [`signal_action`](02-processes.md#signal_action).

| BGDScript | C | Valor | Efecto |
|---|---|---|---|
| `S_KILL` | `BGC_SIGNAL_KILL` | 0 | Termina el proceso; se ejecuta su `onexit` |
| `S_WAKEUP` | `BGC_SIGNAL_WAKEUP` | 1 | Vuelve a ejecutarse |
| `S_SLEEP` | `BGC_SIGNAL_SLEEP` | 2 | Ni se ejecuta ni se dibuja |
| `S_FREEZE` | `BGC_SIGNAL_FREEZE` | 3 | No se ejecuta, pero se dibuja y colisiona |
| `S_FORCE` | `BGC_SIGNAL_FORCE` | 50 | Se suma a una señal: no puede ignorarse |
| `S_TREE` | `BGC_SIGNAL_TREE` | 100 | Se suma a una señal: también se envía a los hijos, y a los de ellos |
| `S_KILL_TREE`, `S_WAKEUP_TREE`, `S_SLEEP_TREE`, `S_FREEZE_TREE` | `BGC_SIGNAL_KILL + BGC_SIGNAL_TREE`, `BGC_SIGNAL_WAKEUP + BGC_SIGNAL_TREE`, `BGC_SIGNAL_SLEEP + BGC_SIGNAL_TREE`, `BGC_SIGNAL_FREEZE + BGC_SIGNAL_TREE` | 100 a 103 | La señal más `S_TREE` (BGDScript) / `BGC_SIGNAL_TREE` (C) |
| `S_KILL_FORCE`, `S_WAKEUP_FORCE`, `S_SLEEP_FORCE`, `S_FREEZE_FORCE` | `BGC_SIGNAL_KILL + BGC_SIGNAL_FORCE`, `BGC_SIGNAL_WAKEUP + BGC_SIGNAL_FORCE`, `BGC_SIGNAL_SLEEP + BGC_SIGNAL_FORCE`, `BGC_SIGNAL_FREEZE + BGC_SIGNAL_FORCE` | 50 a 53 | La señal más `S_FORCE` (BGDScript) / `BGC_SIGNAL_FORCE` (C) |
| `S_KILL_TREE_FORCE`, `S_WAKEUP_TREE_FORCE`, `S_SLEEP_TREE_FORCE`, `S_FREEZE_TREE_FORCE` | `BGC_SIGNAL_KILL + BGC_SIGNAL_TREE + BGC_SIGNAL_FORCE`, `BGC_SIGNAL_WAKEUP + BGC_SIGNAL_TREE + BGC_SIGNAL_FORCE`, `BGC_SIGNAL_SLEEP + BGC_SIGNAL_TREE + BGC_SIGNAL_FORCE`, `BGC_SIGNAL_FREEZE + BGC_SIGNAL_TREE + BGC_SIGNAL_FORCE` | 150 a 153 | La señal más ambas |
| `S_DFL`, `S_IGN` | `BGC_SIGNAL_DFL`, `BGC_SIGNAL_IGN` | 0, 1 | Segundo argumento de `signal_action`: obedecer la señal o ignorarla |
| `ALL_PROCESS` | `BGC_ALL_INSTANCES` | 0 | Destino de `signal`: todos los procesos menos el que llama |

## Archivos

| BGDScript | C | Valor | Significado | Se usa con |
|---|---|---|---|---|
| `O_READ` | `"rb0"` | 0 | Leer | `fopen` |
| `O_READWRITE`, `O_RDWR` | `"r+b0"` | 1 | Leer y escribir un archivo existente | `fopen` |
| `O_WRITE` | `"wb0"` | 2 | Escribir; el archivo se crea o se vacía | `fopen` |
| `O_ZREAD` | `"rb"` | 3 | Leer un archivo comprimido (gzip) | `fopen` |
| `O_ZWRITE` | `"wb6"` | 4 | Escribir un archivo comprimido | `fopen` |
| `SEEK_SET`, `SEEK_CUR`, `SEEK_END` | `SEEK_SET` (`<stdio.h>`), `SEEK_CUR` (`<stdio.h>`), `SEEK_END` (`<stdio.h>`) | 0, 1, 2 | Contar desde el principio, la posición actual o el final | `fseek` |

## Errores de ejecución

Los devuelve [`error_code`](02-system.md#error_code-error_message).

| BGDScript | C | Valor | Significado |
|---|---|---|---|
| `ERR_NONE` | `BGC_ERR_NONE` | 0 | Sin error |
| `ERR_DIV_ZERO` | `BGC_ERR_DIV_ZERO` | 1 | División por cero |
| `ERR_NO_PROCESS` | `BGC_ERR_NO_PROCESS` | 2 | El proceso no existe |
| `ERR_UNKNOWN` | `BGC_ERR_UNKNOWN` | 3 | Función o proceso desconocido, tipo no válido |
| `ERR_STACK` | `BGC_ERR_STACK` | 4 | Desbordamiento de la pila de ejecución |
| `ERR_OTHER` | `BGC_ERR_OTHER` | 5 | Cualquier otro |
| `ERR_NULL_POINTER` | `BGC_ERR_NULL_POINTER` | 6 | Acceso por puntero nulo |

## Otras

| BGDScript | C | Valor | Significado | Se usa con |
|---|---|---|---|---|
| `_P_WAIT` | `BGC_P_WAIT` | 0 | Esperar al programa y devolver su código de salida | `exec` |
| `_P_NOWAIT` | `BGC_P_NOWAIT` | 1 | No esperar | `exec` |
| `CRYPT_DES` | `BGC_CRYPT_DES` | 1 | DES, clave de 8 bytes | `crypt_new`, `crypt_encrypt`, `crypt_decrypt` |
| `CRYPT_3DES` | `BGC_CRYPT_3DES` | 2 | Triple DES, clave de 24 bytes | igual |
| `CRYPT_NONE` | `BGC_CRYPT_NONE` | 0 | Sin método: las funciones lo rechazan | |
| `LOAD_WAITING` | `BGC_LOAD_WAITING` | -2 | Una carga con variable `result` aún no ha terminado | [carga en segundo plano](02-files.md) |
| `PI` | `180000` | 180000 | 180 grados, en milésimas de grado | funciones de ángulos |

## Variables globales

| BGDScript | C | Contenido |
|---|---|---|
| `timer[0..9]` | `bgc_timers[n]` | 10 contadores en centésimas de segundo. Avanzan una vez por *frame*, se detienen durante `pause` y pueden escribirse ([timer](02-system.md)) |
| `regex_reg[0..15]` | `bgc_regex_groups.start[n]`, `bgc_regex_groups.end[n]` (`bgc_regex_search`) | Última coincidencia de [`regex`](02-strings.md): el elemento 0 es el texto encontrado; el resto, los grupos |
| `fileinfo.path`, `.name` | `bgc_dir_info.path`, `bgc_dir_info.filename` | Carpeta y nombre del archivo que encontraron las [funciones de directorios](02-files.md) |
| `fileinfo.directory`, `.hidden`, `.readonly` | `bgc_dir_info.attributes & BGC_DIR_ATTR_DIRECTORY`, `bgc_dir_info.attributes & BGC_DIR_ATTR_HIDDEN`, `bgc_dir_info.attributes & BGC_DIR_ATTR_READONLY` | 1 si lo es |
| `fileinfo.size` | `bgc_dir_info.size` | Tamaño en bytes |
| `fileinfo.created`, `.modified`, `.accessed`, `.statechg` | `bgc_dir_info.crtime`, `bgc_dir_info.mtime`, `bgc_dir_info.atime`, `bgc_dir_info.ctime` | Fechas como texto: creación, último cambio, última lectura, último cambio de atributos |

## Variables locales

`__proccess_reserved` (`type_scan`, `id_scan`, `context`, `signal_action`) es interna: guarda por dónde va [`get_id`](02-processes.md) y qué señales ignora el proceso. No la uses.
