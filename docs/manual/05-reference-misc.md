# Appendix: constants and variables of `libmod_misc`

## Signals

Used by [`signal`](02-processes.md) and [`signal_action`](02-processes.md#signal_action).

| BGDScript | C | Value | Effect |
|---|---|---|---|
| `S_KILL` | `BGC_SIGNAL_KILL` | 0 | Ends the process; its `onexit` runs |
| `S_WAKEUP` | `BGC_SIGNAL_WAKEUP` | 1 | It runs again |
| `S_SLEEP` | `BGC_SIGNAL_SLEEP` | 2 | It does not run and is not drawn |
| `S_FREEZE` | `BGC_SIGNAL_FREEZE` | 3 | It does not run, but is drawn and collides |
| `S_FORCE` | `BGC_SIGNAL_FORCE` | 50 | Added to a signal: it cannot be ignored |
| `S_TREE` | `BGC_SIGNAL_TREE` | 100 | Added to a signal: also sent to the children, and theirs |
| `S_KILL_TREE`, `S_WAKEUP_TREE`, `S_SLEEP_TREE`, `S_FREEZE_TREE` | `BGC_SIGNAL_KILL + BGC_SIGNAL_TREE`, `BGC_SIGNAL_WAKEUP + BGC_SIGNAL_TREE`, `BGC_SIGNAL_SLEEP + BGC_SIGNAL_TREE`, `BGC_SIGNAL_FREEZE + BGC_SIGNAL_TREE` | 100 to 103 | Signal plus `S_TREE` (BGDScript) / `BGC_SIGNAL_TREE` (C) |
| `S_KILL_FORCE`, `S_WAKEUP_FORCE`, `S_SLEEP_FORCE`, `S_FREEZE_FORCE` | `BGC_SIGNAL_KILL + BGC_SIGNAL_FORCE`, `BGC_SIGNAL_WAKEUP + BGC_SIGNAL_FORCE`, `BGC_SIGNAL_SLEEP + BGC_SIGNAL_FORCE`, `BGC_SIGNAL_FREEZE + BGC_SIGNAL_FORCE` | 50 to 53 | Signal plus `S_FORCE` (BGDScript) / `BGC_SIGNAL_FORCE` (C) |
| `S_KILL_TREE_FORCE`, `S_WAKEUP_TREE_FORCE`, `S_SLEEP_TREE_FORCE`, `S_FREEZE_TREE_FORCE` | `BGC_SIGNAL_KILL + BGC_SIGNAL_TREE + BGC_SIGNAL_FORCE`, `BGC_SIGNAL_WAKEUP + BGC_SIGNAL_TREE + BGC_SIGNAL_FORCE`, `BGC_SIGNAL_SLEEP + BGC_SIGNAL_TREE + BGC_SIGNAL_FORCE`, `BGC_SIGNAL_FREEZE + BGC_SIGNAL_TREE + BGC_SIGNAL_FORCE` | 150 to 153 | Signal plus both |
| `S_DFL`, `S_IGN` | `BGC_SIGNAL_DFL`, `BGC_SIGNAL_IGN` | 0, 1 | Second argument of `signal_action`: obey the signal, or ignore it |
| `ALL_PROCESS` | `BGC_ALL_INSTANCES` | 0 | Target of `signal`: every process except the caller |

## Files

| BGDScript | C | Value | Meaning | Used with |
|---|---|---|---|---|
| `O_READ` | `"rb0"` | 0 | Read | `fopen` |
| `O_READWRITE`, `O_RDWR` | `"r+b0"` | 1 | Read and write an existing file | `fopen` |
| `O_WRITE` | `"wb0"` | 2 | Write; the file is created or emptied | `fopen` |
| `O_ZREAD` | `"rb"` | 3 | Read a compressed (gzip) file | `fopen` |
| `O_ZWRITE` | `"wb6"` | 4 | Write a compressed file | `fopen` |
| `SEEK_SET`, `SEEK_CUR`, `SEEK_END` | `SEEK_SET` (`<stdio.h>`), `SEEK_CUR` (`<stdio.h>`), `SEEK_END` (`<stdio.h>`) | 0, 1, 2 | Count from the start, the current position or the end | `fseek` |

## Runtime errors

Returned by [`error_code`](02-system.md#error_code-error_message).

| BGDScript | C | Value | Meaning |
|---|---|---|---|
| `ERR_NONE` | `BGC_ERR_NONE` | 0 | No error |
| `ERR_DIV_ZERO` | `BGC_ERR_DIV_ZERO` | 1 | Division by zero |
| `ERR_NO_PROCESS` | `BGC_ERR_NO_PROCESS` | 2 | The process does not exist |
| `ERR_UNKNOWN` | `BGC_ERR_UNKNOWN` | 3 | Unknown function or process, invalid type |
| `ERR_STACK` | `BGC_ERR_STACK` | 4 | Execution stack overflow |
| `ERR_OTHER` | `BGC_ERR_OTHER` | 5 | Any other |
| `ERR_NULL_POINTER` | `BGC_ERR_NULL_POINTER` | 6 | Null pointer access |

## Others

| BGDScript | C | Value | Meaning | Used with |
|---|---|---|---|---|
| `_P_WAIT` | `BGC_P_WAIT` | 0 | Wait for the program and return its exit code | `exec` |
| `_P_NOWAIT` | `BGC_P_NOWAIT` | 1 | Do not wait | `exec` |
| `CRYPT_DES` | `BGC_CRYPT_DES` | 1 | DES, 8-byte key | `crypt_new`, `crypt_encrypt`, `crypt_decrypt` |
| `CRYPT_3DES` | `BGC_CRYPT_3DES` | 2 | Triple DES, 24-byte key | same |
| `CRYPT_NONE` | `BGC_CRYPT_NONE` | 0 | No method: the functions reject it | |
| `LOAD_WAITING` | `BGC_LOAD_WAITING` | -2 | A load with a `result` variable has not finished | [loading in the background](02-files.md) |
| `PI` | `180000` | 180000 | 180 degrees, in thousandths of a degree | angle functions |

## Global variables

| BGDScript | C | Contents |
|---|---|---|
| `timer[0..9]` | `bgc_timers[n]` | 10 counters in hundredths of a second. They advance once per frame, stop during `pause` and can be written ([timer](02-system.md)) |
| `regex_reg[0..15]` | `bgc_regex_groups.start[n]`, `bgc_regex_groups.end[n]` (`bgc_regex_search`) | Last match of [`regex`](02-strings.md): element 0 is the matched text, the rest are the groups |
| `fileinfo.path`, `.name` | `bgc_dir_info.path`, `bgc_dir_info.filename` | Folder and name of the file found by the [directory functions](02-files.md) |
| `fileinfo.directory`, `.hidden`, `.readonly` | `bgc_dir_info.attributes & BGC_DIR_ATTR_DIRECTORY`, `bgc_dir_info.attributes & BGC_DIR_ATTR_HIDDEN`, `bgc_dir_info.attributes & BGC_DIR_ATTR_READONLY` | 1 if it is one |
| `fileinfo.size` | `bgc_dir_info.size` | Size in bytes |
| `fileinfo.created`, `.modified`, `.accessed`, `.statechg` | `bgc_dir_info.crtime`, `bgc_dir_info.mtime`, `bgc_dir_info.atime`, `bgc_dir_info.ctime` | Dates as text: creation, last change, last read, last change of attributes |

## Local variables

`__proccess_reserved` (`type_scan`, `id_scan`, `context`, `signal_action`) is internal: it keeps where [`get_id`](02-processes.md) is and which signals the process ignores. Do not use it.
