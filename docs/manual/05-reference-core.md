# Appendix: constants and variables of the core

What exists without any `import`.

## Constants

| Constant | Value | Meaning | Used with |
|---|---|---|---|
| `STATUS_DEAD` | 1 | Finished, running its `onexit` | `reserved.status`, `get_status` |
| `STATUS_KILLED` | 2 | Killed, not removed yet | same |
| `STATUS_RUNNING` | 4 | Running | same |
| `STATUS_SLEEPING` | 8 | Sleeping: it does not run and is not drawn | same |
| `STATUS_FROZEN` | 16 | Frozen: it does not run, but is drawn | same |
| `STATUS_PAUSED` | 16384 | **Added** to the status after `pause()` | same |
| `STATUS_WAITING` | 32768 | **Added** while it waits for a function that uses `frame` | same |
| `NULL` | 0 | Pointer to nothing | pointers |
| `TRUE`, `FALSE` | 1, 0 | Logic values (also `MIN_BOOL`, `MAX_BOOL`, `BOOL_MIN`, `BOOL_MAX`) | conditions |
| `OS_WIN32`, `OS_LINUX`, `OS_MACOS` | 0, 1, 3 | Platform | `os_id` |
| `OS_ANDROID`, `OS_SWITCH`, `OS_PS3`, `OS_PS4` | 1003 to 1006 | Platform | `os_id` |
| `OS_BEOS`, `OS_GP32`, `OS_DC`, `OS_BSD`, `OS_GP2X`, `OS_GP2X_WIZ`, `OS_CAANOO`, `OS_DINGUX_A320`, `OS_WII`, `OS_IOS` | | Inherited; BGD3 has no build for them | compatibility |
| `BENNUGD_VERSION` | 255 | Inherited fixed value; it does **not** tell the version | |

### Limits of each type

Each name is `MIN_x` or `MAX_x`, and can also be written `x_MIN` or `x_MAX`.

| `x` | Type |
|---|---|
| `INT`, `LONG`, `INT64` | 64-bit signed |
| `QWORD`, `ULONG`, `UINT64` | 64-bit unsigned |
| `INT32` | 32-bit signed |
| `DWORD`, `UINT32` | 32-bit unsigned |
| `SHORT`, `INT16` | 16-bit signed |
| `WORD`, `UINT16` | 16-bit unsigned |
| `SBYTE`, `INT8` | 8-bit signed |
| `BYTE`, `CHAR`, `UINT8` | 8-bit unsigned |

## Local variables

Every process has its own.

| Variable | Contents | Write it? |
|---|---|---|
| `id` | Identifier of the process | No |
| `father` | The process that created it | No |
| `son` | Its most recently created living child | No |
| `bigbro` | The sibling created just before | No |
| `smallbro` | The sibling created just after | No |
| `priority` | Order of execution, highest first; -32768 to 32767, starts at 0 | **Yes**; applies from the next frame |
| `reserved.status` | State (`STATUS_*`) | No |
| `reserved.process_type` | Number of the process type, the same in all its instances | No |
| `reserved.frame_percent` | What `frame(n)` adds up. From 100 on, the process does not run again in the current frame; 100 is taken off each frame | No |
| `reserved.saved_status` | State when the last frame ended (internal) | No |
| `reserved.saved_priority` | Priority the process is currently ordered by (internal) | No |

## Global variables

| Variable | Contents |
|---|---|
| `argc` | Number of arguments of the program |
| `argv[]` | The arguments: `argv[0]` is the program. At most 32 are filled |
| `os_id` | Platform the program runs on (`OS_*`) |
