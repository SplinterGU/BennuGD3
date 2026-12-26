# Appendix: constants and variables of the core

What exists without any `import`.

## Constants

| BGDScript | C | Value | Meaning | Used with |
|---|---|---|---|---|
| `STATUS_DEAD` | `BGC_STATUS_DEAD` | 1 | Finished, running its `onexit` | `reserved.status`, `get_status` |
| `STATUS_KILLED` | `BGC_STATUS_KILLED` | 2 | Killed, not removed yet | same |
| `STATUS_RUNNING` | `BGC_STATUS_RUNNING` | 4 | Running | same |
| `STATUS_SLEEPING` | `BGC_STATUS_SLEEPING` | 8 | Sleeping: it does not run and is not drawn | same |
| `STATUS_FROZEN` | `BGC_STATUS_FROZEN` | 16 | Frozen: it does not run, but is drawn | same |
| `STATUS_PAUSED` | `BGC_STATUS_PAUSED_MASK` | 16384 | **Added** to the status after `pause()` | same |
| `STATUS_WAITING` | `BGC_STATUS_WAITING_MASK` | 32768 | **Added** while it waits for a function that uses `frame` | same |
| `NULL` | `NULL` | 0 | Pointer to nothing | pointers |
| `TRUE`, `FALSE` | `true`, `false` | 1, 0 | Logic values (also `MIN_BOOL` (BGDScript) / `false` (C), `MAX_BOOL` (BGDScript) / `true` (C), `BOOL_MIN` (BGDScript) / `false` (C), `BOOL_MAX` (BGDScript) / `true` (C)) | conditions |
| `OS_WIN32`, `OS_LINUX`, `OS_MACOS` | `_WIN32`, `__linux__`, `__APPLE__` | 0, 1, 3 | Platform | `os_id` |
| `OS_ANDROID`, `OS_SWITCH`, `OS_PS3`, `OS_PS4`, `OS_WEB` | `__ANDROID__`, `__SWITCH__`, `__PPU__`, `__ORBIS__`, `__EMSCRIPTEN__` | 1003 to 1007 | Platform | `os_id` |
| `OS_BEOS`, `OS_GP32`, `OS_DC`, `OS_BSD`, `OS_GP2X`, `OS_GP2X_WIZ`, `OS_CAANOO`, `OS_DINGUX_A320`, `OS_WII`, `OS_IOS` | none | | Inherited; BGD3 has no build for them | compatibility |
| `BENNUGD_VERSION` | none | 255 | Inherited fixed value; it does **not** tell the version | |

### Limits of each type

Each limit has two spellings, `MIN_x` and `x_MIN` (the same for `MAX`). In C, use those of `<stdint.h>`.

| BGDScript | C | Type |
|---|---|---|
| `MIN_INT`, `INT_MIN`, `MIN_LONG`, `LONG_MIN`, `MIN_INT64`, `INT64_MIN` | `INT64_MIN` | 64 bit signed |
| `MAX_INT`, `INT_MAX`, `MAX_LONG`, `LONG_MAX`, `MAX_INT64`, `INT64_MAX` | `INT64_MAX` | 64 bit signed |
| `MIN_QWORD`, `QWORD_MIN`, `MIN_ULONG`, `ULONG_MIN`, `MIN_UINT64`, `UINT64_MIN` | `0` | 64 bit unsigned |
| `MAX_QWORD`, `QWORD_MAX`, `MAX_ULONG`, `ULONG_MAX`, `MAX_UINT64`, `UINT64_MAX` | `UINT64_MAX` | 64 bit unsigned |
| `MIN_INT32`, `INT32_MIN` | `INT32_MIN` | 32 bit signed |
| `MAX_INT32`, `INT32_MAX` | `INT32_MAX` | 32 bit signed |
| `MIN_DWORD`, `DWORD_MIN`, `MIN_UINT32`, `UINT32_MIN` | `0` | 32 bit unsigned |
| `MAX_DWORD`, `DWORD_MAX`, `MAX_UINT32`, `UINT32_MAX` | `UINT32_MAX` | 32 bit unsigned |
| `MIN_SHORT`, `SHORT_MIN`, `MIN_INT16`, `INT16_MIN` | `INT16_MIN` | 16 bit signed |
| `MAX_SHORT`, `SHORT_MAX`, `MAX_INT16`, `INT16_MAX` | `INT16_MAX` | 16 bit signed |
| `MIN_WORD`, `WORD_MIN`, `MIN_UINT16`, `UINT16_MIN` | `0` | 16 bit unsigned |
| `MAX_WORD`, `WORD_MAX`, `MAX_UINT16`, `UINT16_MAX` | `UINT16_MAX` | 16 bit unsigned |
| `MIN_SBYTE`, `SBYTE_MIN`, `MIN_INT8`, `INT8_MIN` | `INT8_MIN` | 8 bit signed |
| `MAX_SBYTE`, `SBYTE_MAX`, `MAX_INT8`, `INT8_MAX` | `INT8_MAX` | 8 bit signed |
| `MIN_BYTE`, `BYTE_MIN`, `MIN_CHAR`, `CHAR_MIN`, `MIN_UINT8`, `UINT8_MIN` | `0` | 8 bit unsigned |
| `MAX_BYTE`, `BYTE_MAX`, `MAX_CHAR`, `CHAR_MAX`, `MAX_UINT8`, `UINT8_MAX` | `UINT8_MAX` | 8 bit unsigned |

## Local variables

Every process has its own.

| BGDScript | C | Contents | Write it? |
|---|---|---|---|
| `id` | `me->h->id` | Identifier of the process | No |
| `father` | `me->h->father` | The process that created it | No |
| `son` | `me->h->son` | Its most recently created living child | No |
| `bigbro` | `me->h->bigbro` | The sibling created just before | No |
| `smallbro` | `me->h->smallbro` | The sibling created just after | No |
| `priority` | `me->h->priority` | Order of execution, highest first; -32768 to 32767, starts at 0 | **Yes**; applies from the next frame |
| `reserved.status` | `me->h->status` | State (`STATUS_DEAD` (BGDScript) / `BGC_STATUS_DEAD` (C), `STATUS_KILLED` (BGDScript) / `BGC_STATUS_KILLED` (C), `STATUS_RUNNING` (BGDScript) / `BGC_STATUS_RUNNING` (C), `STATUS_SLEEPING` (BGDScript) / `BGC_STATUS_SLEEPING` (C), `STATUS_FROZEN` (BGDScript) / `BGC_STATUS_FROZEN` (C), `STATUS_PAUSED` (BGDScript) / `BGC_STATUS_PAUSED_MASK` (C), `STATUS_WAITING` (BGDScript) / `BGC_STATUS_WAITING_MASK` (C)) | No |
| `reserved.process_type` | `me->h->type` | Number of the process type, the same in all its instances | No |
| `reserved.frame_percent` | `me->h->frame_percent` | What `frame(n)` adds up. From 100 on, the process does not run again in the current frame; 100 is taken off each frame | No |
| `reserved.saved_status` | `me->h->saved_status` | State when the last frame ended (internal) | No |
| `reserved.saved_priority` | `me->h->saved_priority` | Priority the process is currently ordered by (internal) | No |

## Global variables

| BGDScript | C | Contents |
|---|---|---|
| `argc` | `argc (main)` | Number of arguments of the program |
| `argv[]` | `argv (main)` | The arguments: `argv[0]` is the program. At most 32 are filled |
| `os_id` | `#ifdef _WIN32, __linux__...` | Platform the program runs on (`OS_WIN32`, `OS_LINUX`, `OS_MACOS`, `OS_ANDROID`, `OS_SWITCH`, `OS_PS3`, `OS_PS4`, `OS_WEB`, `OS_BEOS`, `OS_GP32`, `OS_DC`, `OS_BSD`, `OS_GP2X`, `OS_GP2X_WIZ`, `OS_CAANOO`, `OS_DINGUX_A320`, `OS_WII`, `OS_IOS`) |
