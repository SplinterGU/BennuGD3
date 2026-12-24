# 2. Reference: processes

Functions that find, signal, pause and end processes. In BGDScript they come from `libmod_misc`; in C, from `<bgdcore/bgdcore.h>`.

| Function | What it does |
|---|---|
| [`exists`](#exists) | Is it alive? |
| [`get_id`](#get_id) | Walk the live processes |
| [`get_type`](#get_type) | Type of a process |
| [`get_status`](#get_status) | State of a process |
| [`signal`](#signal) | Kill, sleep, freeze or wake up |
| [`signal_action`](#signal_action) | Ignore a signal |
| [`let_me_alone`](#let_me_alone) | Kill all the others |
| [`pause`, `resume`](#pause-resume) | Stop all the others and continue |
| [`exit`](#exit) | End the program |

How processes are created and run is explained in [1.6](01-language.md#16-processes-and-functions).

## Common concepts

**Target.** A function that acts on processes takes an identifier (one instance), a type (`type name`: every instance of it) or, for signals, `ALL_PROCESS` (BGDScript) / `BGC_ALL_INSTANCES` (C).

**Alive.** A process is alive while it is running, sleeping or frozen. A killed process, and one running its `onexit`, is not alive.

**Order.** In each frame the processes run from the highest `priority` to the lowest. `priority` goes from -32768 to 32767, starts at 0, and a change applies from the next frame.

**In C.** A process is a `bgc_instance`, and its identifier is `obj->h->id`. The type is the number given in `bgc_instance_desc.type`, from 1 to 65535. `me` and `caller` are the instance whose callback is making the call. `bgc_instance_spawn` creates a process, runs it up to its first `FRAME` and returns its identifier, as a call to a process does in BGDScript.

The C examples of each function are lines from a callback that receives `me`, where `TYPE_ENEMY` is a type defined by the program and `id`, `boss` are identifiers. The [last example](#example) is a whole program.

## exists

```
BGDScript   int exists(int target)
C           int bgc_exists(int64_t target);
```

Returns 1 if `target`, an identifier or a type, has a live process; 0 otherwise. `exists(0)` is 0.

```bgd
if (exists(type enemy)) ... end
```

```c
if (bgc_exists(TYPE_ENEMY)) { /* ... */ }
```

## get_id

```
BGDScript   int get_id(int type)
C           int64_t bgc_get_id(bgc_instance *me, int64_t type);
```

Each call returns the identifier of the next live process of `type`, from the newest to the oldest, and 0 when there are no more.

- With a type, the caller is not included. After the 0, the next call starts again.
- With `type` 0, every live process is returned, including the caller. After the 0, it keeps returning 0 during that frame.
- The walk belongs to the caller and starts again every frame, so finish it before `frame`.

```bgd
while ((i = get_id(type enemy)))
    signal(i, s_kill);
end
```

```c
while ((id = bgc_get_id(me, TYPE_ENEMY)))
    bgc_signal(id, BGC_SIGNAL_KILL, me);
```

## get_type

```
BGDScript   int get_type(int id)
C           bgc_instance_get(id)->h->type
```

Returns the type of the process, comparable with `type name`, or 0 if `id` is 0 or no longer exists. In C, `bgc_instance_get` returns `NULL` in that case.

```bgd
if (get_type(father) == type enemy) ... end
```

```c
bgc_instance *f = bgc_instance_get(me->h->father);
if (f && f->h->type == TYPE_ENEMY) { /* ... */ }
```

## get_status

```
BGDScript   qword get_status(int id)
C           bgc_instance_get(id)->h->status
```

Returns the state of the process, or 0 if it no longer exists.

| Value | BGDScript | C | State |
|---|---|---|---|
| 1 | `STATUS_DEAD` | `BGC_STATUS_DEAD` | running its `onexit` |
| 2 | `STATUS_KILLED` | `BGC_STATUS_KILLED` | killed, not removed yet |
| 4 | `STATUS_RUNNING` | `BGC_STATUS_RUNNING` | running |
| 8 | `STATUS_SLEEPING` | `BGC_STATUS_SLEEPING` | sleeping |
| 16 | `STATUS_FROZEN` | `BGC_STATUS_FROZEN` | frozen |

While the process is paused, 16384 (`STATUS_PAUSED` in BGDScript, `BGC_STATUS_PAUSED_MASK` in C) is added. While it waits for a function that is using `frame`, 32768 (`STATUS_WAITING` in BGDScript, `BGC_STATUS_WAITING_MASK` in C) is added.

```bgd
if (get_status(boss) == 8) ... end       // sleeping
```

```c
bgc_instance *o = bgc_instance_get(boss);
if (o && o->h->status == BGC_STATUS_SLEEPING) { /* ... */ }
```

## signal

```
BGDScript   int signal(int target, int sig)
C           int64_t bgc_signal(int64_t target, int64_t sig, const bgc_instance *caller);
```

Sends a signal to the live processes of `target`: an identifier, a type or `ALL_PROCESS` (BGDScript) / `BGC_ALL_INSTANCES` (C) (every process except the caller). Returns 1 for an identifier, even if it does not exist, and 0 for a type or `ALL_PROCESS` (BGDScript) / `BGC_ALL_INSTANCES` (C).

| BGDScript | C | Effect on the process |
|---|---|---|
| `S_KILL` | `BGC_SIGNAL_KILL` | ends it; its `onexit` runs |
| `S_SLEEP` | `BGC_SIGNAL_SLEEP` | it does not run and is not drawn |
| `S_FREEZE` | `BGC_SIGNAL_FREEZE` | it does not run, but is still drawn and collides |
| `S_WAKEUP` | `BGC_SIGNAL_WAKEUP` | it runs again |

A signal can be modified:

| BGDScript | C | Effect |
|---|---|---|
| `S_KILL_TREE` | `BGC_SIGNAL_KILL + BGC_SIGNAL_TREE` | also sent to the children, and theirs |
| `S_WAKEUP_TREE` | `BGC_SIGNAL_WAKEUP + BGC_SIGNAL_TREE` | also sent to the children, and theirs |
| `S_SLEEP_TREE` | `BGC_SIGNAL_SLEEP + BGC_SIGNAL_TREE` | also sent to the children, and theirs |
| `S_FREEZE_TREE` | `BGC_SIGNAL_FREEZE + BGC_SIGNAL_TREE` | also sent to the children, and theirs |
| `S_KILL_FORCE` | `BGC_SIGNAL_KILL + BGC_SIGNAL_FORCE` | cannot be ignored |
| `S_WAKEUP_FORCE` | `BGC_SIGNAL_WAKEUP + BGC_SIGNAL_FORCE` | cannot be ignored |
| `S_SLEEP_FORCE` | `BGC_SIGNAL_SLEEP + BGC_SIGNAL_FORCE` | cannot be ignored |
| `S_FREEZE_FORCE` | `BGC_SIGNAL_FREEZE + BGC_SIGNAL_FORCE` | cannot be ignored |
| `S_KILL_TREE_FORCE` | `BGC_SIGNAL_KILL + BGC_SIGNAL_TREE + BGC_SIGNAL_FORCE` | both |
| `S_WAKEUP_TREE_FORCE` | `BGC_SIGNAL_WAKEUP + BGC_SIGNAL_TREE + BGC_SIGNAL_FORCE` | both |
| `S_SLEEP_TREE_FORCE` | `BGC_SIGNAL_SLEEP + BGC_SIGNAL_TREE + BGC_SIGNAL_FORCE` | both |
| `S_FREEZE_TREE_FORCE` | `BGC_SIGNAL_FREEZE + BGC_SIGNAL_TREE + BGC_SIGNAL_FORCE` | both |

`ALL_PROCESS` (BGDScript) is `BGC_ALL_INSTANCES` (C).

- A process that kills itself stops at that statement; its `onexit` runs right away. In C, the callback continues until it returns.
- A process that puts itself to sleep or freezes itself continues until its next `frame`.
- Another process that is killed runs its `onexit` at its next turn.

```bgd
signal(type enemy, s_freeze);
signal(boss, s_kill_tree);       // the boss and everything it created
```

```c
bgc_signal(TYPE_ENEMY, BGC_SIGNAL_FREEZE, me);
bgc_signal(boss, BGC_SIGNAL_KILL + BGC_SIGNAL_TREE, me);   /* the boss and everything it created */
```

In C, a process is a child of the instance given in `bgc_instance_desc.father`; without it, `TREE` signals do not reach it.

## signal_action

```
BGDScript   int signal_action(int sig, int action)
C           int64_t bgc_signal_action(bgc_instance *obj, int64_t sig, int64_t action);

BGDScript   int signal_action(int target, int sig, int action)
C           int64_t bgc_signal_action_target(int64_t target, int64_t sig, int64_t action);
```

Sets what a process does when it receives `sig`: `S_IGN` ignores it and `S_DFL` obeys it again (`BGC_SIGNAL_IGN` and `BGC_SIGNAL_DFL` in C). The first form applies to the caller, the second to `target`.

- A signal with `FORCE` cannot be ignored.
- A signal and its `TREE` variant are set separately. A process that ignores a `TREE` signal still passes it to its children.
- Returns 1 for an identifier and for the first form, and 0 for a type or `ALL_PROCESS` (BGDScript) / `BGC_ALL_INSTANCES` (C).
- Applied to a type or `ALL_PROCESS` (BGDScript) / `BGC_ALL_INSTANCES` (C), it changes the processes that exist at that moment, not the ones created later.

```bgd
signal_action(s_kill, s_ign);    // signal(x, s_kill) no longer ends this process
```

```c
bgc_signal_action(me, BGC_SIGNAL_KILL, BGC_SIGNAL_IGN);
bgc_signal_action_target(TYPE_ENEMY, BGC_SIGNAL_SLEEP, BGC_SIGNAL_IGN);
```

## let_me_alone

```
BGDScript   int let_me_alone()
C           void bgc_let_me_alone(bgc_instance *me);
```

Kills every process except the caller. It cannot be ignored. Each one runs its `onexit` at its next turn. Returns 1.

```bgd
let_me_alone();                  // for example, before going back to the menu
```

```c
bgc_let_me_alone(me);
```

## pause, resume

```
BGDScript   int pause()
C           void bgc_pause_all(const bgc_instance *except);

BGDScript   int resume()
C           void bgc_resume_all(void);
```

`pause` stops every process except the caller. Paused processes are still drawn. `resume` lets them all continue and keeps the state each one had. Both return 0.

Processes created during the pause run normally. In C, `bgc_system_paused()` tells whether the pause is on.

```bgd
pause();
// ... the menu runs here, the game stands still
resume();
```

```c
bgc_pause_all(me);
/* ... the menu runs here, the game stands still */
bgc_resume_all();
```

## exit

```
BGDScript   int exit()
            int exit(string message)
            int exit(string message, int code)
C           void bgc_quit(int64_t exit_code);
```

Ends the program. `message` is printed to standard output, and `code` is the exit code of the program (0 by default). No `onexit` runs.

In BGDScript nothing after `exit` is executed. In C, the callback continues until it returns. If that callback calls `bgc_quit` and returns `BGC_END`, the `on_exit` of its process does run.

```bgd
exit("Cannot load the level", 1);
```

```c
fprintf(stdout, "Cannot load the level\n");
bgc_quit(1);
return BGC_END;                  /* leave the callback */
```

## Example

```bgd
import "libmod_misc";

process enemy(int n)
begin
    loop frame; end
onexit
    say("enemy " + n + " ends");
end

private
    int i, first;
end

begin
    first = enemy(1);
    enemy(2);

    while ((i = get_id(type enemy)))
        say(get_status(i));                       // 4, 4
    end

    signal(first, s_sleep);
    say(get_status(first) + " " + exists(first)); // 8 1

    pause();
    say(get_status(first));                       // 16392
    resume();

    signal(type enemy, s_kill);
    say(exists(type enemy));                      // 0
    frame;                                        // enemy 2 ends, enemy 1 ends
end
```

The same program in C:

```c
#include <stdint.h>
#include <stdio.h>
#include <bgdcore/bgdcore.h>
#include <bgdcore/process.h>

enum { TYPE_MAIN = 1, TYPE_ENEMY };

static int enemy_exec(bgc_instance *me) {
    BEGIN(me);
    for (;;) FRAME(100);
    END;
}

static int enemy_exit(bgc_instance *me) {
    printf("enemy %d ends\n", (int)(intptr_t)me->user);
    return BGC_END;
}

static int64_t enemy(bgc_instance *father, int n) {
    bgc_instance_desc d = {0};
    d.type = TYPE_ENEMY;
    d.father = father;
    d.exec = enemy_exec;
    d.on_exit = enemy_exit;
    d.user = (void *)(intptr_t)n;
    return bgc_instance_spawn(&d);
}

static int main_exec(bgc_instance *me) {
    int64_t id, first;

    BEGIN(me);
    first = enemy(me, 1);
    enemy(me, 2);

    while ((id = bgc_get_id(me, TYPE_ENEMY)))
        printf("%d\n", (int)bgc_instance_get(id)->h->status);      /* 4, 4 */

    bgc_signal(first, BGC_SIGNAL_SLEEP, me);
    printf("%d %d\n", (int)bgc_instance_get(first)->h->status,
                      bgc_exists(first));                          /* 8 1 */

    bgc_pause_all(me);
    printf("%d\n", (int)bgc_instance_get(first)->h->status);       /* 16392 */
    bgc_resume_all();

    bgc_signal(TYPE_ENEMY, BGC_SIGNAL_KILL, me);
    printf("%d\n", bgc_exists(TYPE_ENEMY));                        /* 0 */
    FRAME(100);                                  /* enemy 2 ends, enemy 1 ends */
    END;
}

int main(void) {
    bgc_instance_desc d = {0};
    if (bgc_init(NULL) != 0) {
        fprintf(stderr, "%s\n", bgc_last_error());
        return 1;
    }
    d.type = TYPE_MAIN;
    d.exec = main_exec;
    bgc_instance_create(&d);
    bgc_run();
    bgc_shutdown();
    return 0;
}
```
