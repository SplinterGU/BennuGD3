# Apéndice: constantes y variables de `libmod_misc`

## Señales

Las usan [`signal`](02-processes.md) y [`signal_action`](02-processes.md#signal_action).

| Constante | Valor | Efecto |
|---|---|---|
| `S_KILL` | 0 | Termina el proceso; se ejecuta su `onexit` |
| `S_WAKEUP` | 1 | Vuelve a ejecutarse |
| `S_SLEEP` | 2 | Ni se ejecuta ni se dibuja |
| `S_FREEZE` | 3 | No se ejecuta, pero se dibuja y colisiona |
| `S_FORCE` | 50 | Se suma a una señal: no puede ignorarse |
| `S_TREE` | 100 | Se suma a una señal: también se envía a los hijos, y a los de ellos |
| `S_KILL_TREE`, `S_WAKEUP_TREE`, `S_SLEEP_TREE`, `S_FREEZE_TREE` | 100 a 103 | La señal más `S_TREE` |
| `S_KILL_FORCE`, `S_WAKEUP_FORCE`, `S_SLEEP_FORCE`, `S_FREEZE_FORCE` | 50 a 53 | La señal más `S_FORCE` |
| `S_KILL_TREE_FORCE`, `S_WAKEUP_TREE_FORCE`, `S_SLEEP_TREE_FORCE`, `S_FREEZE_TREE_FORCE` | 150 a 153 | La señal más ambas |
| `S_DFL`, `S_IGN` | 0, 1 | Segundo argumento de `signal_action`: obedecer la señal o ignorarla |
| `ALL_PROCESS` | 0 | Destino de `signal`: todos los procesos menos el que llama |

## Archivos

| Constante | Valor | Significado | Se usa con |
|---|---|---|---|
| `O_READ` | 0 | Leer | `fopen` |
| `O_READWRITE`, `O_RDWR` | 1 | Leer y escribir un archivo existente | `fopen` |
| `O_WRITE` | 2 | Escribir; el archivo se crea o se vacía | `fopen` |
| `O_ZREAD` | 3 | Leer un archivo comprimido (gzip) | `fopen` |
| `O_ZWRITE` | 4 | Escribir un archivo comprimido | `fopen` |
| `SEEK_SET`, `SEEK_CUR`, `SEEK_END` | 0, 1, 2 | Contar desde el principio, la posición actual o el final | `fseek` |

## Errores de ejecución

Los devuelve [`error_code`](02-system.md#error_code-error_message).

| Constante | Valor | Significado |
|---|---|---|
| `ERR_NONE` | 0 | Sin error |
| `ERR_DIV_ZERO` | 1 | División por cero |
| `ERR_NO_PROCESS` | 2 | El proceso no existe |
| `ERR_UNKNOWN` | 3 | Función o proceso desconocido, tipo no válido |
| `ERR_STACK` | 4 | Desbordamiento de la pila de ejecución |
| `ERR_OTHER` | 5 | Cualquier otro |

## Otras

| Constante | Valor | Significado | Se usa con |
|---|---|---|---|
| `_P_WAIT` | 0 | Esperar al programa y devolver su código de salida | `exec` |
| `_P_NOWAIT` | 1 | No esperar | `exec` |
| `CRYPT_DES` | 1 | DES, clave de 8 bytes | `crypt_new`, `crypt_encrypt`, `crypt_decrypt` |
| `CRYPT_3DES` | 2 | Triple DES, clave de 24 bytes | igual |
| `CRYPT_NONE` | 0 | Sin método: las funciones lo rechazan | |
| `LOAD_WAITING` | -2 | Una carga con variable `result` aún no ha terminado | [carga en segundo plano](02-files.md) |
| `PI` | 180000 | 180 grados, en milésimas de grado | funciones de ángulos |

## Variables globales

| Variable | Contenido |
|---|---|
| `timer[0..9]` | 10 contadores en centésimas de segundo. Avanzan una vez por *frame*, se detienen durante `pause` y pueden escribirse ([timer](02-system.md)) |
| `regex_reg[0..15]` | Última coincidencia de [`regex`](02-strings.md): el elemento 0 es el texto encontrado; el resto, los grupos |
| `fileinfo.path`, `.name` | Carpeta y nombre del archivo que encontraron las [funciones de directorios](02-files.md) |
| `fileinfo.directory`, `.hidden`, `.readonly` | 1 si lo es |
| `fileinfo.size` | Tamaño en bytes |
| `fileinfo.created`, `.modified`, `.accessed`, `.statechg` | Fechas como texto: creación, último cambio, última lectura, último cambio de atributos |

## Variables locales

`__proccess_reserved` (`type_scan`, `id_scan`, `context`, `signal_action`) es interna: guarda por dónde va [`get_id`](02-processes.md) y qué señales ignora el proceso. No la uses.
