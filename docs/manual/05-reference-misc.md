# Appendix: constants and variables of `libmod_misc`

## Signals

Used by [`signal`](02-processes.md) and [`signal_action`](02-processes.md#signal_action).

| Constant | Value | Effect |
|---|---|---|
| `S_KILL` | 0 | Ends the process; its `onexit` runs |
| `S_WAKEUP` | 1 | It runs again |
| `S_SLEEP` | 2 | It does not run and is not drawn |
| `S_FREEZE` | 3 | It does not run, but is drawn and collides |
| `S_FORCE` | 50 | Added to a signal: it cannot be ignored |
| `S_TREE` | 100 | Added to a signal: also sent to the children, and theirs |
| `S_KILL_TREE`, `S_WAKEUP_TREE`, `S_SLEEP_TREE`, `S_FREEZE_TREE` | 100 to 103 | Signal plus `S_TREE` |
| `S_KILL_FORCE`, `S_WAKEUP_FORCE`, `S_SLEEP_FORCE`, `S_FREEZE_FORCE` | 50 to 53 | Signal plus `S_FORCE` |
| `S_KILL_TREE_FORCE`, `S_WAKEUP_TREE_FORCE`, `S_SLEEP_TREE_FORCE`, `S_FREEZE_TREE_FORCE` | 150 to 153 | Signal plus both |
| `S_DFL`, `S_IGN` | 0, 1 | Second argument of `signal_action`: obey the signal, or ignore it |
| `ALL_PROCESS` | 0 | Target of `signal`: every process except the caller |

## Files

| Constant | Value | Meaning | Used with |
|---|---|---|---|
| `O_READ` | 0 | Read | `fopen` |
| `O_READWRITE`, `O_RDWR` | 1 | Read and write an existing file | `fopen` |
| `O_WRITE` | 2 | Write; the file is created or emptied | `fopen` |
| `O_ZREAD` | 3 | Read a compressed (gzip) file | `fopen` |
| `O_ZWRITE` | 4 | Write a compressed file | `fopen` |
| `SEEK_SET`, `SEEK_CUR`, `SEEK_END` | 0, 1, 2 | Count from the start, the current position or the end | `fseek` |

## Runtime errors

Returned by [`error_code`](02-system.md#error_code-error_message).

| Constant | Value | Meaning |
|---|---|---|
| `ERR_NONE` | 0 | No error |
| `ERR_DIV_ZERO` | 1 | Division by zero |
| `ERR_NO_PROCESS` | 2 | The process does not exist |
| `ERR_UNKNOWN` | 3 | Unknown function or process, invalid type |
| `ERR_STACK` | 4 | Execution stack overflow |
| `ERR_OTHER` | 5 | Any other |

## Others

| Constant | Value | Meaning | Used with |
|---|---|---|---|
| `_P_WAIT` | 0 | Wait for the program and return its exit code | `exec` |
| `_P_NOWAIT` | 1 | Do not wait | `exec` |
| `CRYPT_DES` | 1 | DES, 8-byte key | `crypt_new`, `crypt_encrypt`, `crypt_decrypt` |
| `CRYPT_3DES` | 2 | Triple DES, 24-byte key | same |
| `CRYPT_NONE` | 0 | No method: the functions reject it | |
| `LOAD_WAITING` | -2 | A load with a `result` variable has not finished | [loading in the background](02-files.md) |
| `PI` | 180000 | 180 degrees, in thousandths of a degree | angle functions |

## Global variables

| Variable | Contents |
|---|---|
| `timer[0..9]` | 10 counters in hundredths of a second. They advance once per frame, stop during `pause` and can be written ([timer](02-system.md)) |
| `regex_reg[0..15]` | Last match of [`regex`](02-strings.md): element 0 is the matched text, the rest are the groups |
| `fileinfo.path`, `.name` | Folder and name of the file found by the [directory functions](02-files.md) |
| `fileinfo.directory`, `.hidden`, `.readonly` | 1 if it is one |
| `fileinfo.size` | Size in bytes |
| `fileinfo.created`, `.modified`, `.accessed`, `.statechg` | Dates as text: creation, last change, last read, last change of attributes |

## Local variables

`__proccess_reserved` (`type_scan`, `id_scan`, `context`, `signal_action`) is internal: it keeps where [`get_id`](02-processes.md) is and which signals the process ignores. Do not use it.
