# C library: the rest of the API

The entries of part 2 give the C signature of every function that has a BGDScript counterpart. This page holds what
`libbgdcore` offers to C programs beyond that: the pieces the interpreter and the native code are built with, and the
ones only a C program needs. The declarations are those of the headers, in `bgdcore/include/bgdcore/`.

**Every name on this page is a C name.**

[Library](#library) · [Instances](#instances) · [Frame hooks and main loop](#frame-hooks-and-main-loop) ·
[Events](#events) · [Errors](#errors) · [Timers](#timers) · [Strings](#strings) ·
[Regular expressions](#regular-expressions) · [Characters](#characters) · [Files](#files) · [Directories](#directories) ·
[Input](#input) · [Sound](#sound) · [Graphics state](#graphics-state) · [Video and window](#video-and-window) ·
[Bitmaps and libraries](#bitmaps-and-libraries) · [Drawing and blending](#drawing-and-blending) · [Text and fonts](#text-and-fonts) ·
[Instances on screen](#instances-on-screen) · [Render list](#render-list) · [Regions, scroll and paths](#regions-scroll-and-paths) ·
[Shaders](#shaders) · [Video playback](#video-playback) · [SDL access](#sdl-access)

## Library

`bgcore.h` gives the version of the headers in `BGC_VERSION_MAJOR`, `BGC_VERSION_MINOR`, `BGC_VERSION_PATCH` and
`BGC_VERSION_STRING`. `bgc_is_initialized` tells whether `bgc_init` has run.

```c
int bgc_is_initialized(void);
```

| Name | What it does |
|---|---|
| `bgc_is_initialized` | Returns 1 if `bgc_init` has been called |

`endian.h` has the byte order values `BGC_LIL_ENDIAN` and `BGC_BIG_ENDIAN` and functions that reverse the bytes of a
16, 32 or 64 bit value in place:

```c
static inline void bgc_swap16(void *p);
static inline void bgc_swap32(void *p);
static inline void bgc_swap64(void *p);
```

| Name | What it does |
|---|---|
| `bgc_swap16` | Reverses the bytes of the 16-bit value it points to |
| `bgc_swap32` | Reverses the bytes of the 32-bit value it points to |
| `bgc_swap64` | Reverses the bytes of the 64-bit value it points to |

`BGC_BYTEORDER` is the order of the platform. The macros `BGC_ARRANGE_WORD`, `BGC_ARRANGE_DWORD` and `BGC_ARRANGE_QWORD`
convert one little-endian value read from a file (they do nothing on a little-endian machine), and `BGC_ARRANGE_WORDS`,
`BGC_ARRANGE_DWORDS` and `BGC_ARRANGE_QWORDS` convert an array of them.

```c
#include <stdio.h>
#include <bgdcore/bgdcore.h>
#include <bgdcore/endian.h>

int main( void ) {
    uint32_t v = 0x11223344;
    bgc_swap32( &v );
    printf( "%s %d %08X\n", BGC_VERSION_STRING, BGC_VERSION_MAJOR, v );    /* ... 3 44332211 */
    return 0;
}
```

## Instances

An instance is what BGDScript calls a process. Its first member, `h`, points to a `bgc_header` with the fields `id`,
`type`, `frame_percent`, `status`, `saved_status`, `saved_priority`, `father`, `son`, `smallbro`, `bigbro` and `priority`,
all of 64 bits. `father`, `son`, `smallbro` and `bigbro` are ids.

| Constant | Meaning |
|---|---|
| `BGC_FIRST_INSTANCE_ID`, `BGC_LAST_INSTANCE_ID` | Range of the ids: 65536 live instances at most |
| `BGC_MIN_PRIORITY`, `BGC_MAX_PRIORITY` | Range of `priority` |
| `BGC_INSTANCE_INHERIT` | `flags` of the description: a copy (fork) of `father`; `header` holds a copy of the father's header |
| `BGC_INSTANCE_OWN_HEADER` | The library releases `header` with `free` when the instance is destroyed |
| `BGC_INSTANCE_MANUAL_EXIT` | The caller handles death: `exec` also runs while the instance is killed or dead, and `on_exit` is not used |
| `BGC_SMASK_KILL`, `BGC_SMASK_WAKEUP`, `BGC_SMASK_SLEEP`, `BGC_SMASK_FREEZE` | Bits of `signal_mask`: signals the instance ignores |
| `BGC_SMASK_KILL_TREE`, `BGC_SMASK_WAKEUP_TREE`, `BGC_SMASK_SLEEP_TREE`, `BGC_SMASK_FREEZE_TREE` | The same for the signals sent to a tree |

The callbacks have these types:

```c
typedef int (*bgc_instance_fn)(bgc_instance *obj);

typedef void (*bgc_instance_cb)(bgc_instance *obj);
```

`bgc_instance_get` returns the instance of an id, or `NULL`. `bgc_instance_exists` tells whether a pointer is a live
instance, `bgc_instance_is_alive` whether it is running, sleeping or frozen, and `bgc_instance_count` how many there are.
The family functions return `NULL` when there is no such relative; `bgc_instance_son` returns the youngest child.

```c
bgc_instance *bgc_instance_get(int64_t id);
int bgc_instance_exists(const bgc_instance *obj);
int bgc_instance_is_alive(const bgc_instance *obj);
size_t bgc_instance_count(void);
bgc_instance *bgc_instance_father(const bgc_instance *obj);
bgc_instance *bgc_instance_son(const bgc_instance *obj);
bgc_instance *bgc_instance_bigbro(const bgc_instance *obj);
bgc_instance *bgc_instance_smallbro(const bgc_instance *obj);
```

| Name | What it does |
|---|---|
| `bgc_instance_get` | The instance with that identifier, or `NULL` |
| `bgc_instance_exists` | Returns 1 if the pointer is a living instance |
| `bgc_instance_is_alive` | Returns 1 if the instance is running, sleeping or frozen |
| `bgc_instance_count` | How many instances there are |
| `bgc_instance_father` | The instance that created this one, or `NULL` |
| `bgc_instance_son` | The youngest child, or `NULL` |
| `bgc_instance_bigbro` | The sibling created just before this one (same father), or `NULL` |
| `bgc_instance_smallbro` | The sibling created just after this one (same father), or `NULL` |

All instances, or those of a type, are walked from the newest to the oldest. To destroy instances while walking, read the
next one first.

```c
bgc_instance *bgc_instance_first(void);
bgc_instance *bgc_instance_next(const bgc_instance *obj);
bgc_instance *bgc_instance_first_by_type(int64_t type);
bgc_instance *bgc_instance_next_by_type(const bgc_instance *obj);
```

| Name | What it does |
|---|---|
| `bgc_instance_first` | The newest instance: start of the walk over all of them; `NULL` if there is none |
| `bgc_instance_next` | The next one of the walk (older), or `NULL` at the end |
| `bgc_instance_first_by_type` | The newest instance of that type, or `NULL` |
| `bgc_instance_next_by_type` | The next one of the same type, or `NULL` at the end |

A change of `h->priority` takes effect when the frame ends; `bgc_instance_reprioritize` applies it at once.

```c
void bgc_instance_reprioritize(bgc_instance *obj);
```

| Name | What it does |
|---|---|
| `bgc_instance_reprioritize` | Applies a change of `h->priority` now |

```c
#include <stdio.h>
#include <bgdcore/bgdcore.h>

static int exec( bgc_instance * me ) { ( void ) me; return 100; }

int main( void ) {
    bgc_init( 0 );
    bgc_instance_desc d = { .type = 7, .exec = exec };
    bgc_instance_create( &d );
    bgc_instance_create( &d );
    for ( bgc_instance * i = bgc_instance_first_by_type( 7 ); i; i = bgc_instance_next_by_type( i ) )
        printf( "%lld alive=%d\n", ( long long ) i->h->id, bgc_instance_is_alive( i ) );
    printf( "count %zu\n", bgc_instance_count() );    /* count 2 */
    bgc_shutdown();
    return 0;
}
```

## Frame hooks and main loop

A frame hook runs every time a frame completes, in descending order of priority. The engine's own systems are hooks:
events at 5000, the wait for the frame at 9500, drawing at 9000 and the window at 4700. `bgc_run_frame_hooks` runs them
on demand. `bgc_quit_requested` is 1 after `bgc_quit`, and `bgc_frame_completed` is 1 while the hooks of a completed
frame run.

```c
typedef void (*bgc_hook_fn)(void *userdata);
```
```c
int bgc_frame_hook_add(int64_t priority, bgc_hook_fn fn, void *userdata);
void bgc_frame_hook_remove(bgc_hook_fn fn, void *userdata);
void bgc_run_frame_hooks(void);
int bgc_quit_requested(void);
int bgc_frame_completed(void);
```

| Name | What it does |
|---|---|
| `bgc_frame_hook_add` | Registers `fn`, which receives `userdata`, with a priority. Returns 0, or -1 |
| `bgc_frame_hook_remove` | Removes the hook registered with that function and `userdata` |
| `bgc_run_frame_hooks` | Runs all the frame hooks now |
| `bgc_quit_requested` | Returns 1 after `bgc_quit` |
| `bgc_frame_completed` | Returns 1 while the hooks of a completed frame run |

`bgc_get_stats` counts the passes of the dispatcher, the calls to `exec` and the completed frames:

```c
typedef struct bgc_stats {
    int64_t passes;
    int64_t execs;
    int64_t frames;
} bgc_stats;
```
```c
void bgc_get_stats(bgc_stats *out);
```

| Name | What it does |
|---|---|
| `bgc_get_stats` | Copies the scheduler counters into `out` |

## Events

An **event** is a notice from the system: a key was pressed, the mouse moved, the window is asked to close. The
platform layer owns the system event queue; `bgc_init` starts it with `BGC_INIT_PLATFORM` or `BGC_INIT_INPUT`. Every
event type that is not enabled is dropped. The `type` parameter of these functions is **one of the `BGC_EVENT_...`
constants of the table below**. All of it is declared in `bgdcore/platform.h`, which `bgdcore.h` already includes.

Each module enables its own ones (column "Enabled by") and consumes their events every frame: their information is read
with the variables and functions of the module, not from the queue. The rest are disabled; to use one, enable it and
take it from the queue with `bgc_event_get`, as in the example.

```c
int bgc_platform_init(void);
void bgc_platform_shutdown(void);
int bgc_platform_is_initialized(void);
void bgc_platform_enable_event(uint32_t type);
void bgc_platform_enable_event_range(uint32_t first, uint32_t last);
int bgc_platform_event_enabled(uint32_t type);
void bgc_platform_pump(void);
```

| Name | What it does |
|---|---|
| `bgc_platform_init` | Starts SDL events, installs the filter and registers the hook that collects them. Returns 0, or -1 |
| `bgc_platform_shutdown` | Removes the filter and the hook |
| `bgc_platform_is_initialized` | Returns 1 if the platform layer is started |
| `bgc_platform_enable_event` | Lets events of that type through |
| `bgc_platform_enable_event_range` | Lets through the types from `first` to `last`, both included |
| `bgc_platform_event_enabled` | Returns 1 if that event type passes the filter |
| `bgc_platform_pump` | Collects the pending system events into the SDL queue |

`bgc_set_auto_hooks( 0 )`, called before the initialization, stops the platform, input and timers from registering frame
hooks, so that the program calls each step itself in its own order.

```c
void bgc_set_auto_hooks(int on);
```

| Name | What it does |
|---|---|
| `bgc_set_auto_hooks` | With 0, the systems started afterwards do not register their frame hooks |

| Type | What happened | Enabled by |
|---|---|---|
| `BGC_EVENT_QUIT` | The program is asked to close (window button, system signal) | graphics |
| `BGC_EVENT_APP_TERMINATING` | The system is about to end the application |  |
| `BGC_EVENT_APP_LOWMEMORY` | The system is low on memory |  |
| `BGC_EVENT_APP_WILLENTERBACKGROUND` | The application is about to go to the background |  |
| `BGC_EVENT_APP_DIDENTERBACKGROUND` | The application is in the background |  |
| `BGC_EVENT_APP_WILLENTERFOREGROUND` | The application is about to come back to the foreground |  |
| `BGC_EVENT_APP_DIDENTERFOREGROUND` | The application is back in the foreground |  |
| `BGC_EVENT_LOCALECHANGED` | The system language or region changed |  |
| `BGC_EVENT_DISPLAY` | A monitor changed (connected, disconnected, rotated) |  |
| `BGC_EVENT_WINDOW` | The window changed: size, focus, minimised... | graphics |
| `BGC_EVENT_SYSWM` | A message of the window system |  |
| `BGC_EVENT_KEYDOWN` | A key was pressed | keyboard |
| `BGC_EVENT_KEYUP` | A key was released | keyboard |
| `BGC_EVENT_TEXTEDITING` | Text being composed in an input method |  |
| `BGC_EVENT_TEXTINPUT` | Typed text, already composed | keyboard |
| `BGC_EVENT_KEYMAPCHANGED` | The keyboard layout changed |  |
| `BGC_EVENT_MOUSEMOTION` | The mouse moved | mouse |
| `BGC_EVENT_MOUSEBUTTONDOWN` | A mouse button was pressed | mouse |
| `BGC_EVENT_MOUSEBUTTONUP` | A mouse button was released | mouse |
| `BGC_EVENT_MOUSEWHEEL` | The wheel turned | mouse |
| `BGC_EVENT_JOYAXISMOTION` | A pad axis moved |  |
| `BGC_EVENT_JOYBALLMOTION` | A pad trackball moved |  |
| `BGC_EVENT_JOYHATMOTION` | A hat moved |  |
| `BGC_EVENT_JOYBUTTONDOWN` | A pad button was pressed |  |
| `BGC_EVENT_JOYBUTTONUP` | A pad button was released |  |
| `BGC_EVENT_JOYDEVICEADDED` | A pad was connected | game pads |
| `BGC_EVENT_JOYDEVICEREMOVED` | A pad was disconnected | game pads |
| `BGC_EVENT_JOYBATTERYUPDATED` | The battery of a pad changed |  |
| `BGC_EVENT_CONTROLLERAXISMOTION` | An axis moved (standard layout) |  |
| `BGC_EVENT_CONTROLLERBUTTONDOWN` | A button was pressed (standard layout) |  |
| `BGC_EVENT_CONTROLLERBUTTONUP` | A button was released (standard layout) |  |
| `BGC_EVENT_CONTROLLERDEVICEADDED` | A standard-layout pad was connected |  |
| `BGC_EVENT_CONTROLLERDEVICEREMOVED` | It was disconnected |  |
| `BGC_EVENT_CONTROLLERDEVICEREMAPPED` | Its button mapping changed |  |
| `BGC_EVENT_CONTROLLERTOUCHPADDOWN` | Finger down on the touchpad of the pad |  |
| `BGC_EVENT_CONTROLLERTOUCHPADMOTION` | Finger moving on the touchpad of the pad |  |
| `BGC_EVENT_CONTROLLERTOUCHPADUP` | Finger lifted from the touchpad of the pad |  |
| `BGC_EVENT_CONTROLLERSENSORUPDATE` | A reading of a pad sensor |  |
| `BGC_EVENT_FINGERDOWN` | A finger touched the screen | touch screen |
| `BGC_EVENT_FINGERUP` | A finger was lifted | touch screen |
| `BGC_EVENT_FINGERMOTION` | A finger moved | touch screen |
| `BGC_EVENT_DOLLARGESTURE` | A drawn gesture was recognised |  |
| `BGC_EVENT_DOLLARRECORD` | A gesture was recorded |  |
| `BGC_EVENT_MULTIGESTURE` | Multi-finger gesture (pinch, rotate) |  |
| `BGC_EVENT_CLIPBOARDUPDATE` | The clipboard changed |  |
| `BGC_EVENT_DROPFILE` | A file was dropped on the window |  |
| `BGC_EVENT_DROPTEXT` | Text was dropped on the window |  |
| `BGC_EVENT_DROPBEGIN` | A group of dropped items begins |  |
| `BGC_EVENT_DROPCOMPLETE` | The group ends |  |
| `BGC_EVENT_AUDIODEVICEADDED` | An audio device was connected |  |
| `BGC_EVENT_AUDIODEVICEREMOVED` | It was disconnected |  |
| `BGC_EVENT_SENSORUPDATE` | A reading of a device sensor | sensors |

The last type that can be enabled is `BGC_EVENT_SENSORUPDATE`: the ones that come after it (those of the renderer and
the user ones) do not pass the filter. `BGC_EVENT_FIRST` and `BGC_EVENT_LAST` are the limits to ask for any type.

An event is a `bgc_event`, and its data is read from the field that matches its type:

```c
int bgc_event_get(bgc_event *events, int max, uint32_t first, uint32_t last);
int bgc_event_push(bgc_event *event);
void bgc_event_free(bgc_event *event);
```

| Name | What it does |
|---|---|
| `bgc_event_get` | Takes out of the queue up to `max` events with a type between `first` and `last` (`BGC_EVENT_FIRST` and `BGC_EVENT_LAST`: any). Returns how many, or negative on error |
| `bgc_event_push` | Adds an event to the queue: 1 if it gets in, 0 if its type is not enabled, negative on error |
| `bgc_event_free` | Releases what an event owns (the text of `BGC_EVENT_DROPFILE` and `BGC_EVENT_DROPTEXT`) |

| Field | Meaning |
|---|---|
| `type` | Type of the event: `BGC_EVENT_...` |
| `key.keysym.sym`, `key.keysym.scancode`, `key.keysym.mod` | Keyboard: key (`BGC_KEYCODE_...`), position (`BGC_SCANCODE_...`) and modifiers (`BGC_MOD_...`) |
| `key.state`, `key.repeat` | `BGC_PRESSED` or `BGC_RELEASED`; non-zero if it is a repeat |
| `text.text` | Typed text, in UTF-8 |
| `motion.x`, `motion.y`, `motion.xrel`, `motion.yrel` | Mouse position and how much it moved |
| `button.button`, `button.state`, `button.x`, `button.y` | Button (`BGC_MOUSE_BUTTON_...`), state and position |
| `wheel.x`, `wheel.y` | Wheel movement |
| `window.event`, `window.data1`, `window.data2` | `BGC_WINDOWEVENT_...` and its data |
| `display.event` | `BGC_DISPLAYEVENT_...` |
| `jaxis.which`, `jaxis.axis`, `jaxis.value` | Pad, axis and value (-32768 to 32767) |
| `jbutton.which`, `jbutton.button`, `jbutton.state` | Pad, button and state |
| `jhat.which`, `jhat.hat`, `jhat.value` | Pad, hat and position (`BGC_JOY_HAT_...`) |
| `jdevice.which` | Pad connected or disconnected |
| `caxis.which`, `caxis.axis`, `caxis.value` | Standard layout: the axis is `BGC_JOY_AXIS_...` minus `BGC_JOY_BUTTON_MAX` |
| `cbutton.which`, `cbutton.button`, `cbutton.state` | Standard layout: the button is `BGC_JOY_BUTTON_...` minus `BGC_JOY_MAPPING_BASE` |
| `tfinger.fingerId`, `tfinger.x`, `tfinger.y`, `tfinger.pressure` | Finger, position (0 to 1) and pressure |
| `drop.file` | Dropped path or text; released with `bgc_event_free` |
| `sensor.data` | Sensor reading |

The values of `window.event`:

| Constant | Meaning |
|---|---|
| `BGC_WINDOWEVENT_NONE` | None |
| `BGC_WINDOWEVENT_SHOWN` | The window has been shown |
| `BGC_WINDOWEVENT_HIDDEN` | It has been hidden |
| `BGC_WINDOWEVENT_EXPOSED` | It has to be redrawn |
| `BGC_WINDOWEVENT_MOVED` | It has moved (`data1`, `data2`: position) |
| `BGC_WINDOWEVENT_RESIZED` | The user or the system resized it (`data1`, `data2`: width and height) |
| `BGC_WINDOWEVENT_SIZE_CHANGED` | Its size changed, for any reason |
| `BGC_WINDOWEVENT_MINIMIZED` | Minimised |
| `BGC_WINDOWEVENT_MAXIMIZED` | Maximised |
| `BGC_WINDOWEVENT_RESTORED` | Restored |
| `BGC_WINDOWEVENT_ENTER` | The mouse entered the window |
| `BGC_WINDOWEVENT_LEAVE` | The mouse left |
| `BGC_WINDOWEVENT_FOCUS_GAINED` | It gained keyboard focus |
| `BGC_WINDOWEVENT_FOCUS_LOST` | It lost it |
| `BGC_WINDOWEVENT_CLOSE` | It is asked to close |
| `BGC_WINDOWEVENT_TAKE_FOCUS` | The system offers it the focus |
| `BGC_WINDOWEVENT_HIT_TEST` | Hit test of a borderless window |
| `BGC_WINDOWEVENT_ICCPROF_CHANGED` | The colour profile of the monitor changed |
| `BGC_WINDOWEVENT_DISPLAY_CHANGED` | It moved to another monitor |

Those of `display.event`:

| Constant | Meaning |
|---|---|
| `BGC_DISPLAYEVENT_NONE` | None |
| `BGC_DISPLAYEVENT_ORIENTATION` | The orientation changed |
| `BGC_DISPLAYEVENT_CONNECTED` | A monitor was connected |
| `BGC_DISPLAYEVENT_DISCONNECTED` | It was disconnected |
| `BGC_DISPLAYEVENT_MOVED` | Its position changed |

Mouse buttons and the state of keys and buttons:

| Constant | Meaning |
|---|---|
| `BGC_MOUSE_BUTTON_LEFT` | Left |
| `BGC_MOUSE_BUTTON_MIDDLE` | Middle |
| `BGC_MOUSE_BUTTON_RIGHT` | Right |
| `BGC_MOUSE_BUTTON_X1` | First side button |
| `BGC_MOUSE_BUTTON_X2` | Second side button |
| `BGC_PRESSED` | State: pressed |
| `BGC_RELEASED` | State: released |

```c
#include <stdio.h>
#include <bgdcore/bgdcore.h>

int main( int argc, char ** argv ) {
    bgc_config cfg = { .struct_size = sizeof cfg, .flags = BGC_INIT_PLATFORM };
    bgc_init( &cfg );
    bgc_platform_enable_event( BGC_EVENT_CLIPBOARDUPDATE );
    bgc_event e = { .type = BGC_EVENT_CLIPBOARDUPDATE };
    bgc_event_push( &e );
    while ( bgc_event_get( &e, 1, BGC_EVENT_CLIPBOARDUPDATE, BGC_EVENT_CLIPBOARDUPDATE ) > 0 ) {
        printf( "%s\n", e.type == BGC_EVENT_CLIPBOARDUPDATE ? "clipboard" : "other" );    /* clipboard */
        bgc_event_free( &e );
    }
    printf( "%d %d\n", bgc_platform_event_enabled( BGC_EVENT_CLIPBOARDUPDATE ),
            bgc_platform_event_enabled( BGC_EVENT_DROPFILE ) );    /* 1 0 */
    bgc_shutdown();
    return 0;
}
```

## Errors

A run time error raised by the library or a module does not end the program: it stays pending until the program that runs
handles it (`ONERROR` in BGDScript). One that is still pending when the frame ends is fatal. The error codes are:

| Constant | Meaning |
|---|---|
| `BGC_ERR_NONE` | No error |
| `BGC_ERR_DIV_ZERO` | Division or modulo by zero |
| `BGC_ERR_NO_PROCESS` | A process that does not exist was used |
| `BGC_ERR_UNKNOWN` | Unknown internal error |
| `BGC_ERR_STACK` | The call stack ran out |
| `BGC_ERR_OTHER` | Any other error of a function |
| `BGC_ERR_NULL_POINTER` | Access through a null pointer (raised by BGDScript programs; the library does not raise it by itself) |


`bgc_rt_error_raise` records an error, leaves it pending and returns 1; the caller abandons the operation.
`bgc_rt_error_set` records the code and message without leaving it pending. `bgc_rt_error_code` and
`bgc_rt_error_message` give the last one. `bgc_rt_error_flush` ends the program if one is pending, with the message on the
error output and exit status 0.

```c
int bgc_rt_error_raise(int64_t code, const char *message);
void bgc_rt_error_set(int64_t code, const char *message);
int64_t bgc_rt_error_code(void);
const char *bgc_rt_error_message(void);
int bgc_rt_error_pending(void);
void bgc_rt_error_clear_pending(void);
void bgc_rt_error_flush(void);
```

| Name | What it does |
|---|---|
| `bgc_rt_error_raise` | Records the error, leaves it pending and returns 1 |
| `bgc_rt_error_set` | Records the code and the message without leaving the error pending |
| `bgc_rt_error_code` | The code of the last error (`BGC_ERR_...` of the table above) |
| `bgc_rt_error_message` | The message of the last error |
| `bgc_rt_error_pending` | Returns 1 if there is an unhandled error |
| `bgc_rt_error_clear_pending` | Marks the error as handled; called by whoever handles it |
| `bgc_rt_error_flush` | If an error is pending, writes its message and ends the program |

`bgc_fatal_message` writes a fatal message to the error output and to the report function of the platform, if there is
one. It does not end the program.

```c
void bgc_fatal_message(const char *message);
void bgc_fatal_set_report(void (*report)(const char *message));
```

| Name | What it does |
|---|---|
| `bgc_fatal_message` | Writes a fatal message; does not end the program |
| `bgc_fatal_set_report` | Function that also receives the fatal messages (`NULL`, none) |

```c
#include <stdio.h>
#include <bgdcore/bgdcore.h>
#include <bgdcore/rterror.h>

int main( void ) {
    bgc_rt_error_raise( BGC_ERR_OTHER, "no such level" );
    if ( bgc_rt_error_pending() ) {
        printf( "%d %s\n", ( int ) bgc_rt_error_code(), bgc_rt_error_message() );    /* 5 no such level */
        bgc_rt_error_clear_pending();
    }
    return 0;
}
```

## Timers

`bgc_timers` are the counters BGDScript sees as `timer[]`. `bgc_timers_advance` brings them up to date; the frame hook
does it. `bgc_timers_reset` sets them to zero. While `bgc_timers_hold` is not zero they stand still. `bgc_timers_bind`
makes the library count in an array of the caller, of `BGC_MAX_TIMERS` values; `NULL` goes back to its own.

```c
extern int bgc_timers_hold;
void bgc_timers_bind(int64_t *array);
void bgc_timers_reset(void);
void bgc_timers_advance(void);
```

| Name | What it does |
|---|---|
| `bgc_timers_hold` | Variable: while it is not 0, the timers are stopped |
| `bgc_timers_bind` | Counts in an array of the caller of `BGC_MAX_TIMERS` values; `NULL` goes back to the library one |
| `bgc_timers_reset` | Sets the timers to zero |
| `bgc_timers_advance` | Brings the timers up to date; the frame hook does it |

## Strings

Ordinary C strings work with every function of the library. `nstring.h` adds strings with a reference count, which the
native code uses for the `string` variables of BGDScript. A new string has count 0; `bgc_nstr_use` adds a reference and
`bgc_nstr_discard` removes one, releasing the string when none is left. The id of a string is its pointer converted to
`int64_t`.

```c
char *bgc_nstr_alloc(size_t len);
char *bgc_nstr_dup(const char *s);
char *bgc_nstr_dupn(const char *s, size_t n);
char *bgc_nstr_cat(const char *a, const char *b);
char *bgc_nstr_adopt(char *malloced);
void bgc_nstr_use(int64_t id);
void bgc_nstr_discard(int64_t id);
```

| Name | What it does |
|---|---|
| `bgc_nstr_alloc` | New string of `len` characters, final 0 already set and contents not initialised. Without memory it ends the program |
| `bgc_nstr_dup` | New string with a copy of `s` (`NULL` is the empty string) |
| `bgc_nstr_dupn` | New string with the first `n` characters of `s` |
| `bgc_nstr_cat` | New string with `a` followed by `b` (`NULL` is the empty string) |
| `bgc_nstr_adopt` | New string with a copy of a `malloc`ed text, which is freed |
| `bgc_nstr_use` | Adds a reference to the string |
| `bgc_nstr_discard` | Removes a reference; with none left, the string is freed |

`bgc_nstr_adopt` copies a text obtained with `malloc`, such as the result of the functions of `text.h`, and frees the
original. `bgc_nstr_pool` registers a block with the literals of a program: any pointer inside it is a permanent string.
`bgc_nstr_valid`, `bgc_nstr_refs` and `bgc_nstr_live` inspect them.

```c
void bgc_nstr_pool(const char *start, size_t size);
int bgc_nstr_valid(const void *p);
uint32_t bgc_nstr_refs(const void *p);
int64_t bgc_nstr_live(void);
```

| Name | What it does |
|---|---|
| `bgc_nstr_pool` | Declares a block of `size` bytes with literals: whatever points into it is never freed |
| `bgc_nstr_valid` | Returns 1 if the pointer is a string of this system |
| `bgc_nstr_refs` | The reference count of the string |
| `bgc_nstr_live` | How many strings are allocated |

Each string carries a `bgc_nstr_hdr` before its characters, with the count and the mark `BGC_NSTR_MAGIC`; the count
`BGC_NSTR_IMMORTAL` is that of a string that is never released.

```c
typedef struct bgc_nstr_hdr { uint32_t rc; uint32_t magic; } bgc_nstr_hdr;
```

`bgc_text_has_utf8` is 1 if the text has at least one UTF-8 sequence of several bytes.

```c
int bgc_text_has_utf8(const char *s);
```

| Name | What it does |
|---|---|
| `bgc_text_has_utf8` | Returns 1 if the text has a multi-byte UTF-8 sequence |

```c
#include <stdio.h>
#include <stdint.h>
#include <bgdcore/bgdcore.h>
#include <bgdcore/nstring.h>
#include <bgdcore/text.h>

int main( void ) {
    char * s = bgc_nstr_cat( "level ", "one" );
    bgc_nstr_use( ( int64_t )( intptr_t ) s );
    printf( "%s %u %d\n", s, bgc_nstr_refs( s ), bgc_text_has_utf8( s ) );    /* level one 1 0 */
    bgc_nstr_discard( ( int64_t )( intptr_t ) s );
    printf( "%lld\n", ( long long ) bgc_nstr_live() );    /* 0 */
    return 0;
}
```

## Regular expressions

`strregex.h` is what BGDScript's `regex` uses; it keeps up to `BGC_REGEX_MAX_GROUPS` groups. Below it, `regex.h` is the
GNU matcher with its two interfaces.

### POSIX interface

`bgc_regcomp` compiles a pattern into a `bgc_regex_t`, `bgc_regexec` matches it, `bgc_regerror` gives the text of an error
and `bgc_regfree` releases it. When `bgc_regcomp` fails there is nothing to release. Each `bgc_regmatch_t` holds the start
(`rm_so`) and end (`rm_eo`) of a group as `bgc_regoff_t` offsets.

```c
int bgc_regcomp(bgc_regex_t *preg, const char *pattern, int cflags);
int bgc_regexec(const bgc_regex_t *preg, const char *string, size_t nmatch, bgc_regmatch_t pmatch[], int eflags);
size_t bgc_regerror(int errcode, const bgc_regex_t *preg, char *errbuf, size_t errbuf_size);
void bgc_regfree(bgc_regex_t *preg);
```

| Name | What it does |
|---|---|
| `bgc_regcomp` | Compiles a pattern with the options of the table below. Returns `BGC_REG_NOERROR` or an error code |
| `bgc_regexec` | Searches the compiled pattern in a text and fills the groups. Returns `BGC_REG_NOERROR` if found, `BGC_REG_NOMATCH` if not |
| `bgc_regerror` | Writes the text of an error code into `errbuf` and returns the size needed |
| `bgc_regfree` | Frees a compiled pattern |
```c
typedef struct
{
  bgc_regoff_t rm_so;
  bgc_regoff_t rm_eo;
} bgc_regmatch_t;
```

| Flag | Meaning |
|---|---|
| `BGC_REG_EXTENDED` | Extended syntax |
| `BGC_REG_ICASE` | Ignore case |
| `BGC_REG_NEWLINE` | Anchors match at line breaks |
| `BGC_REG_NOSUB` | Only report whether it matches |
| `BGC_REG_NOTBOL`, `BGC_REG_NOTEOL` | The start, or the end, of the text is not a start or end of line |

The results are of type `bgc_reg_errcode_t`:

| Constant | Meaning |
|---|---|
| `BGC_REG_NOERROR` | Success |
| `BGC_REG_NOMATCH` | No match |
| `BGC_REG_BADPAT` | Invalid pattern |
| `BGC_REG_ECOLLATE` | Invalid collating element |
| `BGC_REG_ECTYPE` | Invalid character class name |
| `BGC_REG_EESCAPE` | Trailing backslash |
| `BGC_REG_ESUBREG` | Back reference to a missing group |
| `BGC_REG_EBRACK` | Unmatched [ |
| `BGC_REG_EPAREN` | Unmatched ( |
| `BGC_REG_EBRACE` | Unmatched { |
| `BGC_REG_BADBR` | Invalid content of `{}` |
| `BGC_REG_ERANGE` | Invalid range |
| `BGC_REG_ESPACE` | Out of memory |
| `BGC_REG_BADRPT` | Repetition with nothing before it |
| `BGC_REG_EEND` | Premature end of the pattern |
| `BGC_REG_ESIZE` | Compiled pattern too big |
| `BGC_REG_ERPAREN` | Unmatched ) |

```c
#include <stdio.h>
#include <bgdcore/regex.h>

int main( void ) {
    bgc_regex_t re;
    bgc_regmatch_t m[2];
    if ( bgc_regcomp( &re, "level ([0-9]+)", BGC_REG_EXTENDED ) ) return 1;
    const char * s = "go to level 12";
    if ( !bgc_regexec( &re, s, 2, m, 0 ) ) printf( "%.*s\n", ( int )( m[1].rm_eo - m[1].rm_so ), s + m[1].rm_so );    /* 12 */
    bgc_regfree( &re );
    return 0;
}
```

### GNU interface

The syntax is chosen with `bgc_re_set_syntax`, which sets `bgc_re_syntax_options` (of type `bgc_reg_syntax_t`).
`bgc_re_compile_pattern` returns `NULL` or an error message. `bgc_re_search` looks for a match from a position,
`bgc_re_match` only at that position; the `_2` forms work on a text split in two parts. The groups come back in a
`struct bgc_re_registers` with `num_regs`, `start` and `end`.

```c
bgc_reg_syntax_t bgc_re_set_syntax(bgc_reg_syntax_t syntax);
extern bgc_reg_syntax_t bgc_re_syntax_options;
const char *bgc_re_compile_pattern(const char *pattern, int length, struct bgc_re_pattern_buffer *buffer);
int bgc_re_compile_fastmap(struct bgc_re_pattern_buffer *buffer);
int bgc_re_search(struct bgc_re_pattern_buffer *buffer, const char *string, int length, int start, int range, struct bgc_re_registers *regs);
int bgc_re_search_2(struct bgc_re_pattern_buffer *buffer, const char *string1, int length1, const char *string2, int length2, int start, int range, struct bgc_re_registers *regs, int stop);
int bgc_re_match(struct bgc_re_pattern_buffer *buffer, const char *string, int length, int start, struct bgc_re_registers *regs);
int bgc_re_match_2(struct bgc_re_pattern_buffer *buffer, const char *string1, int length1, const char *string2, int length2, int start, struct bgc_re_registers *regs, int stop);
void bgc_re_set_registers(struct bgc_re_pattern_buffer *buffer, struct bgc_re_registers *regs, unsigned num_regs, bgc_regoff_t *starts, bgc_regoff_t *ends);
```

| Name | What it does |
|---|---|
| `bgc_re_set_syntax` | Sets the syntax of the following patterns and returns the previous one |
| `bgc_re_syntax_options` | Variable with the syntax in use |
| `bgc_re_compile_pattern` | Compiles `length` characters of the pattern. Returns `NULL`, or the error message |
| `bgc_re_compile_fastmap` | Builds the table of starting characters that speeds searches up. Returns 0, or -2 |
| `bgc_re_search` | Searches from `start`, trying `range` positions (negative, backwards). Returns the position, -1 if not found, -2 on failure |
| `bgc_re_search_2` | Like `bgc_re_search`, over a text split in two; does not match past `stop` |
| `bgc_re_match` | Tries to match right at `start`. Returns the number of characters matched, -1 if it does not match, -2 on failure |
| `bgc_re_match_2` | Like `bgc_re_match`, over a text split in two |
| `bgc_re_set_registers` | Gives the pattern the arrays `starts` and `ends`, of `num_regs` elements, for the groups |

`bgc_re_max_steps` limits the steps of one match (67108864 by default, 0 for no limit); past it, the search returns -2.

```c
extern long bgc_re_max_steps;
```

| Name | What it does |
|---|---|
| `bgc_re_max_steps` | Variable with the maximum number of steps of a search |

`bgc_re_comp` and `bgc_re_exec` are the old BSD interface, with one global pattern.

```c
char *bgc_re_comp(const char *);
int bgc_re_exec(const char *);
```

| Name | What it does |
|---|---|
| `bgc_re_comp` | BSD interface: compiles the global pattern. Returns `NULL`, or the error message |
| `bgc_re_exec` | BSD interface: returns 1 if the text matches the global pattern |

`BGC_RE_NREGS` is the minimum size of the groups array, `BGC_RE_DUP_MAX` the largest count of an interval, and
`BGC_RE_EXACTN_VALUE` an operation code of the compiled pattern. The values of the `regs_allocated` field are
`BGC_REGS_UNALLOCATED`, `BGC_REGS_REALLOCATE` and `BGC_REGS_FIXED`.

The syntax is a set of bits:

| Bit | Effect when set |
|---|---|
| `BGC_RE_BACKSLASH_ESCAPE_IN_LISTS` | `\` escapes inside `[...]` |
| `BGC_RE_BK_PLUS_QM` | `\+` and `\?` are the operators |
| `BGC_RE_CHAR_CLASSES` | `[:alpha:]` and the other classes |
| `BGC_RE_CONTEXT_INDEP_ANCHORS` | `^` and `$` are always anchors |
| `BGC_RE_CONTEXT_INDEP_OPS` | `*`, `+`, `?` are always operators |
| `BGC_RE_CONTEXT_INVALID_OPS` | They are an error at the start of an expression |
| `BGC_RE_DOT_NEWLINE` | `.` matches a line break |
| `BGC_RE_DOT_NOT_NULL` | `.` does not match NUL |
| `BGC_RE_HAT_LISTS_NOT_NEWLINE` | `[^...]` does not match a line break |
| `BGC_RE_INTERVALS` | Intervals `{m,n}` |
| `BGC_RE_LIMITED_OPS` | No `+`, `?` nor `\|` |
| `BGC_RE_NEWLINE_ALT` | A line break separates alternatives |
| `BGC_RE_NO_BK_BRACES` | `{...}` is an interval without backslashes |
| `BGC_RE_NO_BK_PARENS` | `(...)` is a group |
| `BGC_RE_NO_BK_REFS` | `\1` is not a back reference |
| `BGC_RE_NO_BK_VBAR` | The vertical bar is the alternative operator |
| `BGC_RE_NO_EMPTY_RANGES` | A range such as `[z-a]` is an error |
| `BGC_RE_UNMATCHED_RIGHT_PAREN_ORD` | A lone `)` is text |
| `BGC_RE_NO_POSIX_BACKTRACKING` | Stop at the first match |
| `BGC_RE_NO_GNU_OPS` | No GNU operators |
| `BGC_RE_DEBUG` | Debugging |
| `BGC_RE_INVALID_INTERVAL_ORD` | A malformed interval is text |

The usual combinations, passed to `bgc_re_set_syntax`:

| Constant | Meaning |
|---|---|
| `BGC_RE_SYNTAX_EMACS` | As the Emacs editor |
| `BGC_RE_SYNTAX_AWK` | As `awk` |
| `BGC_RE_SYNTAX_POSIX_AWK` | As POSIX `awk` |
| `BGC_RE_SYNTAX_GREP` | As `grep` |
| `BGC_RE_SYNTAX_EGREP` | As `egrep` |
| `BGC_RE_SYNTAX_POSIX_EGREP` | As POSIX `grep -E` |
| `BGC_RE_SYNTAX_ED` | As the `ed` editor |
| `BGC_RE_SYNTAX_SED` | As `sed` |
| `BGC_RE_SYNTAX_POSIX_BASIC` | POSIX basic syntax |
| `BGC_RE_SYNTAX_POSIX_MINIMAL_BASIC` | POSIX basic without extensions |
| `BGC_RE_SYNTAX_POSIX_EXTENDED` | POSIX extended syntax |
| `BGC_RE_SYNTAX_POSIX_MINIMAL_EXTENDED` | POSIX extended without extensions |

## Characters

`xctype.h` classifies and converts Latin-1 characters with tables. `bgc_ctype_init` fills them (`bgc_init` calls it).

```c
void bgc_ctype_init(void);
extern char bgc_c_type[256];
extern unsigned char bgc_c_upper[256];
extern unsigned char bgc_c_lower[256];
```

| Name | What it does |
|---|---|
| `bgc_ctype_init` | Fills the character tables; `bgc_init` calls it |
| `bgc_c_type` | Table: the `BGC_CTYPE_...` bits of each of the 256 characters |
| `bgc_c_upper` | Table: the upper case of each character |
| `bgc_c_lower` | Table: the lower case of each character |

`BGC_TOUPPER` and `BGC_TOLOWER` turn a character into upper and lower case. The bits of each character:

| Bit of `bgc_c_type` | Macro that tests it | Meaning |
|---|---|---|
| `BGC_CTYPE_ALPHA` | `BGC_ISALPHA` | Letter |
| `BGC_CTYPE_NUM` | `BGC_ISNUM` | Digit |
| `BGC_CTYPE_ALNUM` | `BGC_ISALNUM` | Letter or digit |
| `BGC_CTYPE_SPACE` | `BGC_ISSPACE` | White space |
| `BGC_CTYPE_XNUM` | `BGC_ISXNUM` | Hexadecimal digit |
| `BGC_CTYPE_WORDCHAR` | `BGC_ISWORDCHAR` | May be part of an identifier |
| `BGC_CTYPE_WORDFIRST` | `BGC_ISWORDFIRST` | May start an identifier |

The other two tables translate between code page 850 and Latin-1.

```c
extern unsigned char bgc_cp850_to_iso8859_1[256];
extern unsigned char bgc_iso8859_1_to_cp850[256];
unsigned char bgc_cp850_to_latin1(unsigned char c);
int bgc_utf8_to_iso8859_1(unsigned char *in, int inlen, unsigned char *out, int outlen);
```

| Name | What it does |
|---|---|
| `bgc_cp850_to_iso8859_1` | Table from code page 850 to Latin-1 |
| `bgc_iso8859_1_to_cp850` | Table from Latin-1 to code page 850 |
| `bgc_cp850_to_latin1` | The Latin-1 character of a code page 850 character |
| `bgc_utf8_to_iso8859_1` | Converts `inlen` UTF-8 bytes to Latin-1, at most `outlen` characters. Returns how many it wrote |

`bgc_utf8_to_iso8859_1` writes at most `outlen` characters and a final NUL, and returns how many it wrote.

## Files

A file opens with `gzopen` unless the mode ends in `0` (`"rb0"`, `"wb0"`): reading works with plain and gzip files, and
writing without the `0` produces gzip. `BGC_PATH_SEP` is the folder separator of the system as a string,
`BGC_PATH_CHAR_SEP` as a character and `BGC_PATH_CHAR_ISEP` the other one, which is also accepted.

`bgc_file_close` accepts `NULL`. `bgc_file_opened_count` is the number of open files.

```c
void bgc_file_close(bgc_file *fp);
int bgc_file_opened_count(void);
```

| Name | What it does |
|---|---|
| `bgc_file_close` | Closes a file; accepts `NULL` |
| `bgc_file_opened_count` | How many files are open |

The typed reads and writes use little-endian order on every platform. The single-value forms return the bytes
transferred:

```c
int bgc_file_readSint8 (bgc_file *fp, int8_t *buffer);
int bgc_file_readUint8 (bgc_file *fp, uint8_t *buffer);
int bgc_file_readSint16(bgc_file *fp, int16_t *buffer);
int bgc_file_readUint16(bgc_file *fp, uint16_t *buffer);
int bgc_file_readSint32(bgc_file *fp, int32_t *buffer);
int bgc_file_readUint32(bgc_file *fp, uint32_t *buffer);
int bgc_file_readUint64(bgc_file *fp, uint64_t *buffer);
```

| Name | What it does |
|---|---|
| `bgc_file_readSint8` | Reads a signed 8-bit integer. Returns the bytes read |
| `bgc_file_readUint8` | Reads an unsigned 8-bit integer. Returns the bytes read |
| `bgc_file_readSint16` | Reads a signed 16-bit integer. Returns the bytes read |
| `bgc_file_readUint16` | Reads an unsigned 16-bit integer. Returns the bytes read |
| `bgc_file_readSint32` | Reads a signed 32-bit integer. Returns the bytes read |
| `bgc_file_readUint32` | Reads an unsigned 32-bit integer. Returns the bytes read |
| `bgc_file_readUint64` | Reads an unsigned 64-bit integer. Returns the bytes read |
```c
int bgc_file_writeSint8 (bgc_file *fp, const int8_t *buffer);
int bgc_file_writeUint8 (bgc_file *fp, const uint8_t *buffer);
int bgc_file_writeSint16(bgc_file *fp, const int16_t *buffer);
int bgc_file_writeUint16(bgc_file *fp, const uint16_t *buffer);
int bgc_file_writeUint32(bgc_file *fp, const uint32_t *buffer);
int bgc_file_writeUint64(bgc_file *fp, const uint64_t *buffer);
```

| Name | What it does |
|---|---|
| `bgc_file_writeSint8` | Writes a signed 8-bit integer. Returns the bytes written |
| `bgc_file_writeUint8` | Writes an unsigned 8-bit integer. Returns the bytes written |
| `bgc_file_writeSint16` | Writes a signed 16-bit integer. Returns the bytes written |
| `bgc_file_writeUint16` | Writes an unsigned 16-bit integer. Returns the bytes written |
| `bgc_file_writeUint32` | Writes an unsigned 32-bit integer. Returns the bytes written |
| `bgc_file_writeUint64` | Writes an unsigned 64-bit integer. Returns the bytes written |

The array forms return the elements transferred (the 8 bit ones, the bytes):

```c
int bgc_file_readSint8A (bgc_file *fp, int8_t *buffer, int n);
int bgc_file_readUint8A (bgc_file *fp, uint8_t *buffer, int n);
int bgc_file_readSint16A (bgc_file *fp, int16_t *buffer, int n);
int bgc_file_readSint32A (bgc_file *fp, int32_t *buffer, int n);
int bgc_file_readUint32A (bgc_file *fp, uint32_t *buffer, int n);
int bgc_file_readUint64A (bgc_file *fp, uint64_t *buffer, int n);
```

| Name | What it does |
|---|---|
| `bgc_file_readSint8A` | Reads `n` values (signed 8-bit integer each). Returns the bytes read |
| `bgc_file_readUint8A` | Reads `n` values (unsigned 8-bit integer each). Returns the bytes read |
| `bgc_file_readSint16A` | Reads `n` values (signed 16-bit integer each). Returns the elements read |
| `bgc_file_readSint32A` | Reads `n` values (signed 32-bit integer each). Returns the elements read |
| `bgc_file_readUint32A` | Reads `n` values (unsigned 32-bit integer each). Returns the elements read |
| `bgc_file_readUint64A` | Reads `n` values (unsigned 64-bit integer each). Returns the elements read |
```c
int bgc_file_writeSint8A (bgc_file *fp, const int8_t *buffer, int n);
int bgc_file_writeUint8A (bgc_file *fp, const uint8_t *buffer, int n);
int bgc_file_writeSint16A(bgc_file *fp, const int16_t *buffer, int n);
int bgc_file_writeUint16A(bgc_file *fp, const uint16_t *buffer, int n);
int bgc_file_writeSint32A(bgc_file *fp, const int32_t *buffer, int n);
int bgc_file_writeUint32A(bgc_file *fp, const uint32_t *buffer, int n);
int bgc_file_writeUint64A(bgc_file *fp, const uint64_t *buffer, int n);
```

| Name | What it does |
|---|---|
| `bgc_file_writeSint8A` | Writes `n` values (signed 8-bit integer each). Returns the bytes written |
| `bgc_file_writeUint8A` | Writes `n` values (unsigned 8-bit integer each). Returns the bytes written |
| `bgc_file_writeSint16A` | Writes `n` values (signed 16-bit integer each). Returns the elements written |
| `bgc_file_writeUint16A` | Writes `n` values (unsigned 16-bit integer each). Returns the elements written |
| `bgc_file_writeSint32A` | Writes `n` values (signed 32-bit integer each). Returns the elements written |
| `bgc_file_writeUint32A` | Writes `n` values (unsigned 32-bit integer each). Returns the elements written |
| `bgc_file_writeUint64A` | Writes `n` values (unsigned 64-bit integer each). Returns the elements written |

`bgc_file_qputs` writes one line with the line breaks and backslashes escaped; `bgc_file_qgets` reads it back and removes
the final line break.

```c
int bgc_file_qgets(bgc_file *fp, char *buffer, int len);
int bgc_file_qputs(bgc_file *fp, const char *buffer);
```

| Name | What it does |
|---|---|
| `bgc_file_qgets` | Reads a line of at most `len` characters, undoes the escapes and removes the newline |
| `bgc_file_qputs` | Writes a line with newlines and backslashes escaped |

A file opened for reading that is not on disk is looked for among the packaged files and then, by its base name, in the
folders added with `bgc_file_addp` (126 at most). `bgc_xfile_init` reserves room for packaged files, once, and
`bgc_file_add_xfile` registers one: `size` bytes at `offset` of the file `stubname`. It returns 0, or -1.

```c
void bgc_file_addp(const char *path);
void bgc_xfile_init(int maxfiles);
int bgc_file_add_xfile(bgc_file *fp, const char *stubname, long offset, const char *name, int size);
```

| Name | What it does |
|---|---|
| `bgc_file_addp` | Adds a folder where files opened for reading are searched |
| `bgc_xfile_init` | Reserves room for `maxfiles` packed files; called once |
| `bgc_file_add_xfile` | Registers a file packed inside another. Returns 0, or -1 |

`bgc_path_full` gives the absolute path, and `bgc_path_whereis` the folder of `$PATH` that holds a file; both return
memory to release with `free`, or `NULL`. `bgc_file_set_working_directory` sets the folder relative paths start at on PS3,
and does nothing elsewhere.

```c
char *bgc_path_full(const char *rel_path);
char *bgc_path_whereis(const char *filename);
void bgc_file_set_working_directory(const char *dir);
```

| Name | What it does |
|---|---|
| `bgc_path_full` | The absolute path, in memory freed with `free`, or `NULL` |
| `bgc_path_whereis` | The `$PATH` folder that holds the file, in memory freed with `free`, or `NULL` |
| `bgc_file_set_working_directory` | On PS3, sets the folder relative paths start from; elsewhere it does nothing |

```c
#include <stdio.h>
#include <bgdcore/bgdcore.h>
#include <bgdcore/file.h>

int main( void ) {
    int32_t values[3] = { 1, 2, 3 }, back[3];
    char line[64];
    bgc_file * f = bgc_file_open( "data.bin", "wb0" );
    bgc_file_writeSint32A( f, values, 3 );
    bgc_file_qputs( f, "two\nlines" );
    bgc_file_close( f );
    f = bgc_file_open( "data.bin", "rb0" );
    int n = bgc_file_readSint32A( f, back, 3 );
    bgc_file_qgets( f, line, sizeof line );
    printf( "%d %d %d %s\n", n, back[2], bgc_file_opened_count(), line );    /* 3 3 1 two, and "lines" on the next line */
    bgc_file_close( f );
    return 0;
}
```

## Directories

`bgc_dir_read` fills a `bgc_dir_info`:

```c
typedef struct bgc_dir_info {
    char path[BGC_MAX_PATH];
    char filename[BGC_MAX_PATH];
    long attributes;
    int64_t size;
    struct tm crtime;
    struct tm mtime;
    struct tm atime;
    struct tm ctime;
} bgc_dir_info;
```

| Field | Meaning |
|---|---|
| `path`, `filename` | Folder and name |
| `attributes` | `BGC_DIR_ATTR_...` bits |
| `size` | Size in bytes |
| `crtime` | Creation date |
| `mtime` | Last modification |
| `atime` | Last access |
| `ctime` | Last change of the file information |

`attributes` is a set of `BGC_DIR_ATTR_NORMAL` (no bits), `BGC_DIR_ATTR_DIRECTORY`, `BGC_DIR_ATTR_HIDDEN` (in Unix, a
name that starts with a period) and `BGC_DIR_ATTR_READONLY`. `bgc_dir_info_fullpath` joins folder and name into `out` and
returns 0, or -1 if it does not fit. `bgc_dir_path` is the pattern the folder was opened with. `bgc_dir_path_convert`
returns a copy, to release with `free`, with the separators of the system.

```c
int bgc_dir_info_fullpath(const bgc_dir_info *info, char *out, size_t size);
const char *bgc_dir_path(const bgc_dir *dir);
char *bgc_dir_path_convert(const char *path);
```

| Name | What it does |
|---|---|
| `bgc_dir_info_fullpath` | Joins folder and name of an entry into `out`. Returns 0, or -1 if it does not fit |
| `bgc_dir_path` | The pattern the folder was opened with |
| `bgc_dir_path_convert` | Copy of the path with the system separators, freed with `free` |

## Mathematics

`fmath.h` gives `BGC_PI`, 3.14159..., in radians. (The `PI` of BGDScript is another thing: 180 degrees as an angle, `180000`.)

`bgc_fmath_init` builds the sine table of the fixed angles now instead of at the first use. Call it first if several
threads are going to use it.

```c
void bgc_fmath_init(void);
```

| Name | What it does |
|---|---|
| `bgc_fmath_init` | Builds the sine table now instead of on first use |

`bgc_box` is a rectangle given by two corners, with decimals:

```c
typedef struct {
    double x;
    double y;
    double x2;
    double y2;
} bgc_box;
```

`BGC_bit_set`, `BGC_bit_clr` and `BGC_bit_tst` set, clear and test bit `b` of an array of 64 bit words.

## Input

`bgc_init` with `BGC_INIT_INPUT` starts input and registers its frame hooks. A program that runs without them calls the
steps itself, once per frame and after `bgc_platform_pump`; each part works without the others.

```c
int bgc_input_init(void);
void bgc_input_shutdown(void);
int bgc_input_is_initialized(void);
```

| Name | What it does |
|---|---|
| `bgc_input_init` | Starts keyboard, mouse, touches, pads and sensors and registers their hooks. Returns 0, or -1 |
| `bgc_input_shutdown` | Stops input and removes its hooks |
| `bgc_input_is_initialized` | Returns 1 if input is started |
```c
int bgc_input_keyboard_init(void);
void bgc_input_keyboard_process(void);
void bgc_input_keyboard_exit(void);
```

| Name | What it does |
|---|---|
| `bgc_input_keyboard_init` | Starts the keyboard only |
| `bgc_input_keyboard_process` | Reads the events of the keyboard; once per frame, after `bgc_platform_pump` |
| `bgc_input_keyboard_exit` | Stops the keyboard |
```c
void bgc_input_mouse_init(void);
void bgc_input_mouse_process(void);
```

| Name | What it does |
|---|---|
| `bgc_input_mouse_init` | Starts the mouse only |
| `bgc_input_mouse_process` | Reads the events of the mouse; once per frame, after `bgc_platform_pump` |
```c
int bgc_input_joy_init(void);
void bgc_input_joy_process(void);
void bgc_input_joy_exit(void);
```

| Name | What it does |
|---|---|
| `bgc_input_joy_init` | Starts the game pads only |
| `bgc_input_joy_process` | Reads the events of the game pads; once per frame, after `bgc_platform_pump` |
| `bgc_input_joy_exit` | Stops the game pads |
```c
void bgc_input_touch_init(void);
void bgc_input_touch_process(void);
```

| Name | What it does |
|---|---|
| `bgc_input_touch_init` | Starts the touch screen only |
| `bgc_input_touch_process` | Reads the events of the touch screen; once per frame, after `bgc_platform_pump` |
```c
void bgc_input_sensors_init(void);
void bgc_input_sensors_process(void);
void bgc_input_sensors_exit(void);
```

| Name | What it does |
|---|---|
| `bgc_input_sensors_init` | Starts the device sensors only |
| `bgc_input_sensors_process` | Reads the events of the device sensors; once per frame, after `bgc_platform_pump` |
| `bgc_input_sensors_exit` | Stops the device sensors |

`bgc_input_set_view` states how window coordinates become view coordinates, for the mouse and the touches:
`x_view = (x_window - off_x) / scale_w`. The graphics do it for a scaled window.

```c
void bgc_input_set_view(int width, int height, double off_x, double off_y, double scale_w, double scale_h);
```

| Name | What it does |
|---|---|
| `bgc_input_set_view` | Size of the view, and offset and scale of the window relative to it |

`bgc_input_mutable_state` is the state of `bgc_input_get_state`, writable. The touches (`BGC_MAX_TOUCHES`) and the sensors
can live in arrays of the caller.

```c
bgc_input_state *bgc_input_mutable_state(void);
void bgc_input_bind_touches(bgc_touch_point *external);
void bgc_input_bind_sensors(bgc_sensor_data *external);
```

| Name | What it does |
|---|---|
| `bgc_input_mutable_state` | The input state, writable |
| `bgc_input_bind_touches` | Writes the touches into an array of the caller of `BGC_MAX_TOUCHES`; `NULL`, the internal one |
| `bgc_input_bind_sensors` | Writes the sensors into an array of the caller; call it before `bgc_input_init` |

The touch modes:

| Constant | Meaning |
|---|---|
| `BGC_TOUCH_AUTO` | On in Android and Nintendo Switch when there is a touch screen |
| `BGC_TOUCH_ON` | On |
| `BGC_TOUCH_OFF` | Off |


A hotkey is a function called when a key is pressed with all the modifiers of `mod`. `scancode` is compared with the
key code (a `BGC_KEYCODE_...` constant of the table below), and 0 means any key. If the function returns non-zero, the program does not receive the key.

The `BGC_KEY_...` constants are the codes of `bgc_key_pressed`, `bgc_key_down` and `bgc_key_up`; the `BGC_KEYCODE_...`
ones, those of hotkeys and events. They are not interchangeable.

```c
typedef struct bgc_keysym {
    int32_t  scancode;
    int32_t  sym;
    uint16_t mod;
} bgc_keysym;

typedef int (*bgc_hotkey_fn)(const bgc_keysym *key);
```
```c
int bgc_hotkey_add(int64_t mod, int64_t scancode, bgc_hotkey_fn callback);
```

| Name | What it does |
|---|---|
| `bgc_hotkey_add` | Registers a hotkey: modifiers `mod`, key code `scancode` and function. Returns 0, or -1 |

The fields of `bgc_keysym`, received by the function:

| Field | Meaning |
|---|---|
| `scancode` | Physical position of the key (`BGC_SCANCODE_...`, table below) |
| `sym` | The key in the current layout (`BGC_KEYCODE_...`, table below) |
| `mod` | Modifiers held (`BGC_MOD_...`, table below) |

The values of `mod`:

| Constant | Modifier |
|---|---|
| `BGC_MOD_NONE` | No modifier |
| `BGC_MOD_LSHIFT` | Left Shift |
| `BGC_MOD_RSHIFT` | Right Shift |
| `BGC_MOD_LCTRL` | Left Ctrl |
| `BGC_MOD_RCTRL` | Right Ctrl |
| `BGC_MOD_LALT` | Left Alt |
| `BGC_MOD_RALT` | Right Alt (AltGr) |
| `BGC_MOD_LGUI` | Left system key (Windows, Command) |
| `BGC_MOD_RGUI` | Right system key |
| `BGC_MOD_NUM` | Num Lock on |
| `BGC_MOD_CAPS` | Caps Lock on |
| `BGC_MOD_MODE` | AltGr (mode) |
| `BGC_MOD_SCROLL` | Scroll Lock on |
| `BGC_MOD_CTRL` | Either Ctrl |
| `BGC_MOD_SHIFT` | Either Shift |
| `BGC_MOD_ALT` | Either Alt |
| `BGC_MOD_GUI` | Either system key |

The values of `sym` and of the `scancode` parameter of `bgc_hotkey_add`, with the name of each key:

| Constant | Key | Constant | Key |
|---|---|---|---|
| `BGC_KEYCODE_UNKNOWN` | — | `BGC_KEYCODE_RETURN` | `Return` |
| `BGC_KEYCODE_ESCAPE` | `Escape` | `BGC_KEYCODE_BACKSPACE` | `Backspace` |
| `BGC_KEYCODE_TAB` | `Tab` | `BGC_KEYCODE_SPACE` | `Space` |
| `BGC_KEYCODE_EXCLAIM` | `!` | `BGC_KEYCODE_QUOTEDBL` | `"` |
| `BGC_KEYCODE_HASH` | `#` | `BGC_KEYCODE_PERCENT` | `%` |
| `BGC_KEYCODE_DOLLAR` | `$` | `BGC_KEYCODE_AMPERSAND` | `&` |
| `BGC_KEYCODE_QUOTE` | `'` | `BGC_KEYCODE_LEFTPAREN` | `(` |
| `BGC_KEYCODE_RIGHTPAREN` | `)` | `BGC_KEYCODE_ASTERISK` | `*` |
| `BGC_KEYCODE_PLUS` | `+` | `BGC_KEYCODE_COMMA` | `,` |
| `BGC_KEYCODE_MINUS` | `-` | `BGC_KEYCODE_PERIOD` | `.` |
| `BGC_KEYCODE_SLASH` | `/` | `BGC_KEYCODE_0` | `0` |
| `BGC_KEYCODE_1` | `1` | `BGC_KEYCODE_2` | `2` |
| `BGC_KEYCODE_3` | `3` | `BGC_KEYCODE_4` | `4` |
| `BGC_KEYCODE_5` | `5` | `BGC_KEYCODE_6` | `6` |
| `BGC_KEYCODE_7` | `7` | `BGC_KEYCODE_8` | `8` |
| `BGC_KEYCODE_9` | `9` | `BGC_KEYCODE_COLON` | `:` |
| `BGC_KEYCODE_SEMICOLON` | `;` | `BGC_KEYCODE_LESS` | `<` |
| `BGC_KEYCODE_EQUALS` | `=` | `BGC_KEYCODE_GREATER` | `>` |
| `BGC_KEYCODE_QUESTION` | `?` | `BGC_KEYCODE_AT` | `@` |
| `BGC_KEYCODE_LEFTBRACKET` | `[` | `BGC_KEYCODE_BACKSLASH` | `\` |
| `BGC_KEYCODE_RIGHTBRACKET` | `]` | `BGC_KEYCODE_CARET` | `^` |
| `BGC_KEYCODE_UNDERSCORE` | `_` | `BGC_KEYCODE_BACKQUOTE` | `` ` `` |
| `BGC_KEYCODE_a` | `A` | `BGC_KEYCODE_b` | `B` |
| `BGC_KEYCODE_c` | `C` | `BGC_KEYCODE_d` | `D` |
| `BGC_KEYCODE_e` | `E` | `BGC_KEYCODE_f` | `F` |
| `BGC_KEYCODE_g` | `G` | `BGC_KEYCODE_h` | `H` |
| `BGC_KEYCODE_i` | `I` | `BGC_KEYCODE_j` | `J` |
| `BGC_KEYCODE_k` | `K` | `BGC_KEYCODE_l` | `L` |
| `BGC_KEYCODE_m` | `M` | `BGC_KEYCODE_n` | `N` |
| `BGC_KEYCODE_o` | `O` | `BGC_KEYCODE_p` | `P` |
| `BGC_KEYCODE_q` | `Q` | `BGC_KEYCODE_r` | `R` |
| `BGC_KEYCODE_s` | `S` | `BGC_KEYCODE_t` | `T` |
| `BGC_KEYCODE_u` | `U` | `BGC_KEYCODE_v` | `V` |
| `BGC_KEYCODE_w` | `W` | `BGC_KEYCODE_x` | `X` |
| `BGC_KEYCODE_y` | `Y` | `BGC_KEYCODE_z` | `Z` |
| `BGC_KEYCODE_CAPSLOCK` | `CapsLock` | `BGC_KEYCODE_F1` | `F1` |
| `BGC_KEYCODE_F2` | `F2` | `BGC_KEYCODE_F3` | `F3` |
| `BGC_KEYCODE_F4` | `F4` | `BGC_KEYCODE_F5` | `F5` |
| `BGC_KEYCODE_F6` | `F6` | `BGC_KEYCODE_F7` | `F7` |
| `BGC_KEYCODE_F8` | `F8` | `BGC_KEYCODE_F9` | `F9` |
| `BGC_KEYCODE_F10` | `F10` | `BGC_KEYCODE_F11` | `F11` |
| `BGC_KEYCODE_F12` | `F12` | `BGC_KEYCODE_PRINTSCREEN` | `PrintScreen` |
| `BGC_KEYCODE_SCROLLLOCK` | `ScrollLock` | `BGC_KEYCODE_PAUSE` | `Pause` |
| `BGC_KEYCODE_INSERT` | `Insert` | `BGC_KEYCODE_HOME` | `Home` |
| `BGC_KEYCODE_PAGEUP` | `PageUp` | `BGC_KEYCODE_DELETE` | `Delete` |
| `BGC_KEYCODE_END` | `End` | `BGC_KEYCODE_PAGEDOWN` | `PageDown` |
| `BGC_KEYCODE_RIGHT` | `Right` | `BGC_KEYCODE_LEFT` | `Left` |
| `BGC_KEYCODE_DOWN` | `Down` | `BGC_KEYCODE_UP` | `Up` |
| `BGC_KEYCODE_NUMLOCKCLEAR` | `Numlock` | `BGC_KEYCODE_KP_DIVIDE` | `Keypad /` |
| `BGC_KEYCODE_KP_MULTIPLY` | `Keypad *` | `BGC_KEYCODE_KP_MINUS` | `Keypad -` |
| `BGC_KEYCODE_KP_PLUS` | `Keypad +` | `BGC_KEYCODE_KP_ENTER` | `Keypad Enter` |
| `BGC_KEYCODE_KP_1` | `Keypad 1` | `BGC_KEYCODE_KP_2` | `Keypad 2` |
| `BGC_KEYCODE_KP_3` | `Keypad 3` | `BGC_KEYCODE_KP_4` | `Keypad 4` |
| `BGC_KEYCODE_KP_5` | `Keypad 5` | `BGC_KEYCODE_KP_6` | `Keypad 6` |
| `BGC_KEYCODE_KP_7` | `Keypad 7` | `BGC_KEYCODE_KP_8` | `Keypad 8` |
| `BGC_KEYCODE_KP_9` | `Keypad 9` | `BGC_KEYCODE_KP_0` | `Keypad 0` |
| `BGC_KEYCODE_KP_PERIOD` | `Keypad .` | `BGC_KEYCODE_APPLICATION` | `Application` |
| `BGC_KEYCODE_POWER` | `Power` | `BGC_KEYCODE_KP_EQUALS` | `Keypad =` |
| `BGC_KEYCODE_F13` | `F13` | `BGC_KEYCODE_F14` | `F14` |
| `BGC_KEYCODE_F15` | `F15` | `BGC_KEYCODE_F16` | `F16` |
| `BGC_KEYCODE_F17` | `F17` | `BGC_KEYCODE_F18` | `F18` |
| `BGC_KEYCODE_F19` | `F19` | `BGC_KEYCODE_F20` | `F20` |
| `BGC_KEYCODE_F21` | `F21` | `BGC_KEYCODE_F22` | `F22` |
| `BGC_KEYCODE_F23` | `F23` | `BGC_KEYCODE_F24` | `F24` |
| `BGC_KEYCODE_EXECUTE` | `Execute` | `BGC_KEYCODE_HELP` | `Help` |
| `BGC_KEYCODE_MENU` | `Menu` | `BGC_KEYCODE_SELECT` | `Select` |
| `BGC_KEYCODE_STOP` | `Stop` | `BGC_KEYCODE_AGAIN` | `Again` |
| `BGC_KEYCODE_UNDO` | `Undo` | `BGC_KEYCODE_CUT` | `Cut` |
| `BGC_KEYCODE_COPY` | `Copy` | `BGC_KEYCODE_PASTE` | `Paste` |
| `BGC_KEYCODE_FIND` | `Find` | `BGC_KEYCODE_MUTE` | `Mute` |
| `BGC_KEYCODE_VOLUMEUP` | `VolumeUp` | `BGC_KEYCODE_VOLUMEDOWN` | `VolumeDown` |
| `BGC_KEYCODE_KP_COMMA` | `Keypad ,` | `BGC_KEYCODE_KP_EQUALSAS400` | `Keypad = (AS400)` |
| `BGC_KEYCODE_ALTERASE` | `AltErase` | `BGC_KEYCODE_SYSREQ` | `SysReq` |
| `BGC_KEYCODE_CANCEL` | `Cancel` | `BGC_KEYCODE_CLEAR` | `Clear` |
| `BGC_KEYCODE_PRIOR` | `Prior` | `BGC_KEYCODE_RETURN2` | `Return` |
| `BGC_KEYCODE_SEPARATOR` | `Separator` | `BGC_KEYCODE_OUT` | `Out` |
| `BGC_KEYCODE_OPER` | `Oper` | `BGC_KEYCODE_CLEARAGAIN` | `Clear / Again` |
| `BGC_KEYCODE_CRSEL` | `CrSel` | `BGC_KEYCODE_EXSEL` | `ExSel` |
| `BGC_KEYCODE_KP_00` | `Keypad 00` | `BGC_KEYCODE_KP_000` | `Keypad 000` |
| `BGC_KEYCODE_THOUSANDSSEPARATOR` | `ThousandsSeparator` | `BGC_KEYCODE_DECIMALSEPARATOR` | `DecimalSeparator` |
| `BGC_KEYCODE_CURRENCYUNIT` | `CurrencyUnit` | `BGC_KEYCODE_CURRENCYSUBUNIT` | `CurrencySubUnit` |
| `BGC_KEYCODE_KP_LEFTPAREN` | `Keypad (` | `BGC_KEYCODE_KP_RIGHTPAREN` | `Keypad )` |
| `BGC_KEYCODE_KP_LEFTBRACE` | `Keypad {` | `BGC_KEYCODE_KP_RIGHTBRACE` | `Keypad }` |
| `BGC_KEYCODE_KP_TAB` | `Keypad Tab` | `BGC_KEYCODE_KP_BACKSPACE` | `Keypad Backspace` |
| `BGC_KEYCODE_KP_A` | `Keypad A` | `BGC_KEYCODE_KP_B` | `Keypad B` |
| `BGC_KEYCODE_KP_C` | `Keypad C` | `BGC_KEYCODE_KP_D` | `Keypad D` |
| `BGC_KEYCODE_KP_E` | `Keypad E` | `BGC_KEYCODE_KP_F` | `Keypad F` |
| `BGC_KEYCODE_KP_XOR` | `Keypad XOR` | `BGC_KEYCODE_KP_POWER` | `Keypad ^` |
| `BGC_KEYCODE_KP_PERCENT` | `Keypad %` | `BGC_KEYCODE_KP_LESS` | `Keypad <` |
| `BGC_KEYCODE_KP_GREATER` | `Keypad >` | `BGC_KEYCODE_KP_AMPERSAND` | `Keypad &` |
| `BGC_KEYCODE_KP_DBLAMPERSAND` | `Keypad &&` | `BGC_KEYCODE_KP_VERTICALBAR` | `Keypad \|` |
| `BGC_KEYCODE_KP_DBLVERTICALBAR` | `Keypad \|\|` | `BGC_KEYCODE_KP_COLON` | `Keypad :` |
| `BGC_KEYCODE_KP_HASH` | `Keypad #` | `BGC_KEYCODE_KP_SPACE` | `Keypad Space` |
| `BGC_KEYCODE_KP_AT` | `Keypad @` | `BGC_KEYCODE_KP_EXCLAM` | `Keypad !` |
| `BGC_KEYCODE_KP_MEMSTORE` | `Keypad MemStore` | `BGC_KEYCODE_KP_MEMRECALL` | `Keypad MemRecall` |
| `BGC_KEYCODE_KP_MEMCLEAR` | `Keypad MemClear` | `BGC_KEYCODE_KP_MEMADD` | `Keypad MemAdd` |
| `BGC_KEYCODE_KP_MEMSUBTRACT` | `Keypad MemSubtract` | `BGC_KEYCODE_KP_MEMMULTIPLY` | `Keypad MemMultiply` |
| `BGC_KEYCODE_KP_MEMDIVIDE` | `Keypad MemDivide` | `BGC_KEYCODE_KP_PLUSMINUS` | `Keypad +/-` |
| `BGC_KEYCODE_KP_CLEAR` | `Keypad Clear` | `BGC_KEYCODE_KP_CLEARENTRY` | `Keypad ClearEntry` |
| `BGC_KEYCODE_KP_BINARY` | `Keypad Binary` | `BGC_KEYCODE_KP_OCTAL` | `Keypad Octal` |
| `BGC_KEYCODE_KP_DECIMAL` | `Keypad Decimal` | `BGC_KEYCODE_KP_HEXADECIMAL` | `Keypad Hexadecimal` |
| `BGC_KEYCODE_LCTRL` | `Left Ctrl` | `BGC_KEYCODE_LSHIFT` | `Left Shift` |
| `BGC_KEYCODE_LALT` | `Left Alt` | `BGC_KEYCODE_LGUI` | `Left GUI` |
| `BGC_KEYCODE_RCTRL` | `Right Ctrl` | `BGC_KEYCODE_RSHIFT` | `Right Shift` |
| `BGC_KEYCODE_RALT` | `Right Alt` | `BGC_KEYCODE_RGUI` | `Right GUI` |
| `BGC_KEYCODE_MODE` | `ModeSwitch` | `BGC_KEYCODE_AUDIONEXT` | `AudioNext` |
| `BGC_KEYCODE_AUDIOPREV` | `AudioPrev` | `BGC_KEYCODE_AUDIOSTOP` | `AudioStop` |
| `BGC_KEYCODE_AUDIOPLAY` | `AudioPlay` | `BGC_KEYCODE_AUDIOMUTE` | `AudioMute` |
| `BGC_KEYCODE_MEDIASELECT` | `MediaSelect` | `BGC_KEYCODE_WWW` | `WWW` |
| `BGC_KEYCODE_MAIL` | `Mail` | `BGC_KEYCODE_CALCULATOR` | `Calculator` |
| `BGC_KEYCODE_COMPUTER` | `Computer` | `BGC_KEYCODE_AC_SEARCH` | `AC Search` |
| `BGC_KEYCODE_AC_HOME` | `AC Home` | `BGC_KEYCODE_AC_BACK` | `AC Back` |
| `BGC_KEYCODE_AC_FORWARD` | `AC Forward` | `BGC_KEYCODE_AC_STOP` | `AC Stop` |
| `BGC_KEYCODE_AC_REFRESH` | `AC Refresh` | `BGC_KEYCODE_AC_BOOKMARKS` | `AC Bookmarks` |
| `BGC_KEYCODE_BRIGHTNESSDOWN` | `BrightnessDown` | `BGC_KEYCODE_BRIGHTNESSUP` | `BrightnessUp` |
| `BGC_KEYCODE_DISPLAYSWITCH` | `DisplaySwitch` | `BGC_KEYCODE_KBDILLUMTOGGLE` | `KBDIllumToggle` |
| `BGC_KEYCODE_KBDILLUMDOWN` | `KBDIllumDown` | `BGC_KEYCODE_KBDILLUMUP` | `KBDIllumUp` |
| `BGC_KEYCODE_EJECT` | `Eject` | `BGC_KEYCODE_SLEEP` | `Sleep` |
| `BGC_KEYCODE_APP1` | `App1` | `BGC_KEYCODE_APP2` | `App2` |
| `BGC_KEYCODE_AUDIOREWIND` | `AudioRewind` | `BGC_KEYCODE_AUDIOFASTFORWARD` | `AudioFastForward` |
| `BGC_KEYCODE_SOFTLEFT` | `SoftLeft` | `BGC_KEYCODE_SOFTRIGHT` | `SoftRight` |
| `BGC_KEYCODE_CALL` | `Call` | `BGC_KEYCODE_ENDCALL` | `EndCall` |

The values of the `scancode` field, the physical position of the key, named as on a US keyboard:

| Constant | Constant | Constant |
|---|---|---|
| `BGC_SCANCODE_UNKNOWN` | `BGC_SCANCODE_A` | `BGC_SCANCODE_B` |
| `BGC_SCANCODE_C` | `BGC_SCANCODE_D` | `BGC_SCANCODE_E` |
| `BGC_SCANCODE_F` | `BGC_SCANCODE_G` | `BGC_SCANCODE_H` |
| `BGC_SCANCODE_I` | `BGC_SCANCODE_J` | `BGC_SCANCODE_K` |
| `BGC_SCANCODE_L` | `BGC_SCANCODE_M` | `BGC_SCANCODE_N` |
| `BGC_SCANCODE_O` | `BGC_SCANCODE_P` | `BGC_SCANCODE_Q` |
| `BGC_SCANCODE_R` | `BGC_SCANCODE_S` | `BGC_SCANCODE_T` |
| `BGC_SCANCODE_U` | `BGC_SCANCODE_V` | `BGC_SCANCODE_W` |
| `BGC_SCANCODE_X` | `BGC_SCANCODE_Y` | `BGC_SCANCODE_Z` |
| `BGC_SCANCODE_1` | `BGC_SCANCODE_2` | `BGC_SCANCODE_3` |
| `BGC_SCANCODE_4` | `BGC_SCANCODE_5` | `BGC_SCANCODE_6` |
| `BGC_SCANCODE_7` | `BGC_SCANCODE_8` | `BGC_SCANCODE_9` |
| `BGC_SCANCODE_0` | `BGC_SCANCODE_RETURN` | `BGC_SCANCODE_ESCAPE` |
| `BGC_SCANCODE_BACKSPACE` | `BGC_SCANCODE_TAB` | `BGC_SCANCODE_SPACE` |
| `BGC_SCANCODE_MINUS` | `BGC_SCANCODE_EQUALS` | `BGC_SCANCODE_LEFTBRACKET` |
| `BGC_SCANCODE_RIGHTBRACKET` | `BGC_SCANCODE_BACKSLASH` | `BGC_SCANCODE_NONUSHASH` |
| `BGC_SCANCODE_SEMICOLON` | `BGC_SCANCODE_APOSTROPHE` | `BGC_SCANCODE_GRAVE` |
| `BGC_SCANCODE_COMMA` | `BGC_SCANCODE_PERIOD` | `BGC_SCANCODE_SLASH` |
| `BGC_SCANCODE_CAPSLOCK` | `BGC_SCANCODE_F1` | `BGC_SCANCODE_F2` |
| `BGC_SCANCODE_F3` | `BGC_SCANCODE_F4` | `BGC_SCANCODE_F5` |
| `BGC_SCANCODE_F6` | `BGC_SCANCODE_F7` | `BGC_SCANCODE_F8` |
| `BGC_SCANCODE_F9` | `BGC_SCANCODE_F10` | `BGC_SCANCODE_F11` |
| `BGC_SCANCODE_F12` | `BGC_SCANCODE_PRINTSCREEN` | `BGC_SCANCODE_SCROLLLOCK` |
| `BGC_SCANCODE_PAUSE` | `BGC_SCANCODE_INSERT` | `BGC_SCANCODE_HOME` |
| `BGC_SCANCODE_PAGEUP` | `BGC_SCANCODE_DELETE` | `BGC_SCANCODE_END` |
| `BGC_SCANCODE_PAGEDOWN` | `BGC_SCANCODE_RIGHT` | `BGC_SCANCODE_LEFT` |
| `BGC_SCANCODE_DOWN` | `BGC_SCANCODE_UP` | `BGC_SCANCODE_NUMLOCKCLEAR` |
| `BGC_SCANCODE_KP_DIVIDE` | `BGC_SCANCODE_KP_MULTIPLY` | `BGC_SCANCODE_KP_MINUS` |
| `BGC_SCANCODE_KP_PLUS` | `BGC_SCANCODE_KP_ENTER` | `BGC_SCANCODE_KP_1` |
| `BGC_SCANCODE_KP_2` | `BGC_SCANCODE_KP_3` | `BGC_SCANCODE_KP_4` |
| `BGC_SCANCODE_KP_5` | `BGC_SCANCODE_KP_6` | `BGC_SCANCODE_KP_7` |
| `BGC_SCANCODE_KP_8` | `BGC_SCANCODE_KP_9` | `BGC_SCANCODE_KP_0` |
| `BGC_SCANCODE_KP_PERIOD` | `BGC_SCANCODE_NONUSBACKSLASH` | `BGC_SCANCODE_APPLICATION` |
| `BGC_SCANCODE_POWER` | `BGC_SCANCODE_KP_EQUALS` | `BGC_SCANCODE_F13` |
| `BGC_SCANCODE_F14` | `BGC_SCANCODE_F15` | `BGC_SCANCODE_F16` |
| `BGC_SCANCODE_F17` | `BGC_SCANCODE_F18` | `BGC_SCANCODE_F19` |
| `BGC_SCANCODE_F20` | `BGC_SCANCODE_F21` | `BGC_SCANCODE_F22` |
| `BGC_SCANCODE_F23` | `BGC_SCANCODE_F24` | `BGC_SCANCODE_EXECUTE` |
| `BGC_SCANCODE_HELP` | `BGC_SCANCODE_MENU` | `BGC_SCANCODE_SELECT` |
| `BGC_SCANCODE_STOP` | `BGC_SCANCODE_AGAIN` | `BGC_SCANCODE_UNDO` |
| `BGC_SCANCODE_CUT` | `BGC_SCANCODE_COPY` | `BGC_SCANCODE_PASTE` |
| `BGC_SCANCODE_FIND` | `BGC_SCANCODE_MUTE` | `BGC_SCANCODE_VOLUMEUP` |
| `BGC_SCANCODE_VOLUMEDOWN` | `BGC_SCANCODE_KP_COMMA` | `BGC_SCANCODE_KP_EQUALSAS400` |
| `BGC_SCANCODE_INTERNATIONAL1` | `BGC_SCANCODE_INTERNATIONAL2` | `BGC_SCANCODE_INTERNATIONAL3` |
| `BGC_SCANCODE_INTERNATIONAL4` | `BGC_SCANCODE_INTERNATIONAL5` | `BGC_SCANCODE_INTERNATIONAL6` |
| `BGC_SCANCODE_INTERNATIONAL7` | `BGC_SCANCODE_INTERNATIONAL8` | `BGC_SCANCODE_INTERNATIONAL9` |
| `BGC_SCANCODE_LANG1` | `BGC_SCANCODE_LANG2` | `BGC_SCANCODE_LANG3` |
| `BGC_SCANCODE_LANG4` | `BGC_SCANCODE_LANG5` | `BGC_SCANCODE_LANG6` |
| `BGC_SCANCODE_LANG7` | `BGC_SCANCODE_LANG8` | `BGC_SCANCODE_LANG9` |
| `BGC_SCANCODE_ALTERASE` | `BGC_SCANCODE_SYSREQ` | `BGC_SCANCODE_CANCEL` |
| `BGC_SCANCODE_CLEAR` | `BGC_SCANCODE_PRIOR` | `BGC_SCANCODE_RETURN2` |
| `BGC_SCANCODE_SEPARATOR` | `BGC_SCANCODE_OUT` | `BGC_SCANCODE_OPER` |
| `BGC_SCANCODE_CLEARAGAIN` | `BGC_SCANCODE_CRSEL` | `BGC_SCANCODE_EXSEL` |
| `BGC_SCANCODE_KP_00` | `BGC_SCANCODE_KP_000` | `BGC_SCANCODE_THOUSANDSSEPARATOR` |
| `BGC_SCANCODE_DECIMALSEPARATOR` | `BGC_SCANCODE_CURRENCYUNIT` | `BGC_SCANCODE_CURRENCYSUBUNIT` |
| `BGC_SCANCODE_KP_LEFTPAREN` | `BGC_SCANCODE_KP_RIGHTPAREN` | `BGC_SCANCODE_KP_LEFTBRACE` |
| `BGC_SCANCODE_KP_RIGHTBRACE` | `BGC_SCANCODE_KP_TAB` | `BGC_SCANCODE_KP_BACKSPACE` |
| `BGC_SCANCODE_KP_A` | `BGC_SCANCODE_KP_B` | `BGC_SCANCODE_KP_C` |
| `BGC_SCANCODE_KP_D` | `BGC_SCANCODE_KP_E` | `BGC_SCANCODE_KP_F` |
| `BGC_SCANCODE_KP_XOR` | `BGC_SCANCODE_KP_POWER` | `BGC_SCANCODE_KP_PERCENT` |
| `BGC_SCANCODE_KP_LESS` | `BGC_SCANCODE_KP_GREATER` | `BGC_SCANCODE_KP_AMPERSAND` |
| `BGC_SCANCODE_KP_DBLAMPERSAND` | `BGC_SCANCODE_KP_VERTICALBAR` | `BGC_SCANCODE_KP_DBLVERTICALBAR` |
| `BGC_SCANCODE_KP_COLON` | `BGC_SCANCODE_KP_HASH` | `BGC_SCANCODE_KP_SPACE` |
| `BGC_SCANCODE_KP_AT` | `BGC_SCANCODE_KP_EXCLAM` | `BGC_SCANCODE_KP_MEMSTORE` |
| `BGC_SCANCODE_KP_MEMRECALL` | `BGC_SCANCODE_KP_MEMCLEAR` | `BGC_SCANCODE_KP_MEMADD` |
| `BGC_SCANCODE_KP_MEMSUBTRACT` | `BGC_SCANCODE_KP_MEMMULTIPLY` | `BGC_SCANCODE_KP_MEMDIVIDE` |
| `BGC_SCANCODE_KP_PLUSMINUS` | `BGC_SCANCODE_KP_CLEAR` | `BGC_SCANCODE_KP_CLEARENTRY` |
| `BGC_SCANCODE_KP_BINARY` | `BGC_SCANCODE_KP_OCTAL` | `BGC_SCANCODE_KP_DECIMAL` |
| `BGC_SCANCODE_KP_HEXADECIMAL` | `BGC_SCANCODE_LCTRL` | `BGC_SCANCODE_LSHIFT` |
| `BGC_SCANCODE_LALT` | `BGC_SCANCODE_LGUI` | `BGC_SCANCODE_RCTRL` |
| `BGC_SCANCODE_RSHIFT` | `BGC_SCANCODE_RALT` | `BGC_SCANCODE_RGUI` |
| `BGC_SCANCODE_MODE` | `BGC_SCANCODE_AUDIONEXT` | `BGC_SCANCODE_AUDIOPREV` |
| `BGC_SCANCODE_AUDIOSTOP` | `BGC_SCANCODE_AUDIOPLAY` | `BGC_SCANCODE_AUDIOMUTE` |
| `BGC_SCANCODE_MEDIASELECT` | `BGC_SCANCODE_WWW` | `BGC_SCANCODE_MAIL` |
| `BGC_SCANCODE_CALCULATOR` | `BGC_SCANCODE_COMPUTER` | `BGC_SCANCODE_AC_SEARCH` |
| `BGC_SCANCODE_AC_HOME` | `BGC_SCANCODE_AC_BACK` | `BGC_SCANCODE_AC_FORWARD` |
| `BGC_SCANCODE_AC_STOP` | `BGC_SCANCODE_AC_REFRESH` | `BGC_SCANCODE_AC_BOOKMARKS` |
| `BGC_SCANCODE_BRIGHTNESSDOWN` | `BGC_SCANCODE_BRIGHTNESSUP` | `BGC_SCANCODE_DISPLAYSWITCH` |
| `BGC_SCANCODE_KBDILLUMTOGGLE` | `BGC_SCANCODE_KBDILLUMDOWN` | `BGC_SCANCODE_KBDILLUMUP` |
| `BGC_SCANCODE_EJECT` | `BGC_SCANCODE_SLEEP` | `BGC_SCANCODE_APP1` |
| `BGC_SCANCODE_APP2` | `BGC_SCANCODE_AUDIOREWIND` | `BGC_SCANCODE_AUDIOFASTFORWARD` |
| `BGC_SCANCODE_SOFTLEFT` | `BGC_SCANCODE_SOFTRIGHT` | `BGC_SCANCODE_CALL` |
| `BGC_SCANCODE_ENDCALL` |  |  |

### Game controllers

`BGC_MAX_JOYS` controllers at most. These functions ask about one controller, or, without `_specific`, about the one
selected with `bgc_joy_select`:

```c
int bgc_joy_type(void);
int bgc_joy_type_specific(int64_t joy);
int bgc_joy_has_led(void);
int bgc_joy_has_led_specific(int64_t joy);
int bgc_joy_has_rumble(void);
int bgc_joy_has_rumble_specific(int64_t joy);
```

| Name | What it does |
|---|---|
| `bgc_joy_type` | The pad type (`BGC_JOY_TYPE_...` of the table below). Selected pad |
| `bgc_joy_type_specific` | The pad type (`BGC_JOY_TYPE_...` of the table below). Pad `joy` |
| `bgc_joy_has_led` | Returns 1 if the pad has a coloured light. Selected pad |
| `bgc_joy_has_led_specific` | Returns 1 if the pad has a coloured light. Pad `joy` |
| `bgc_joy_has_rumble` | Returns 1 if the pad rumbles. Selected pad |
| `bgc_joy_has_rumble_specific` | Returns 1 if the pad rumbles. Pad `joy` |
```c
int bgc_joy_has_rumble_triggers(void);
int bgc_joy_has_rumble_triggers_specific(int64_t joy);
int64_t bgc_joy_powerlevel(void);
int64_t bgc_joy_powerlevel_specific(int64_t joy);
```

| Name | What it does |
|---|---|
| `bgc_joy_has_rumble_triggers` | Returns 1 if its triggers rumble. Selected pad |
| `bgc_joy_has_rumble_triggers_specific` | Returns 1 if its triggers rumble. Pad `joy` |
| `bgc_joy_powerlevel` | The battery (`BGC_JOY_POWER_...` of the table below); with no pad it returns 0. Selected pad |
| `bgc_joy_powerlevel_specific` | The battery (`BGC_JOY_POWER_...` of the table below); with no pad it returns 0. Pad `joy` |

**Buttons and axes** of the standard layout:

| Constant | Meaning |
|---|---|
| `BGC_JOY_BUTTON_A` | A |
| `BGC_JOY_BUTTON_B` | B |
| `BGC_JOY_BUTTON_X` | X |
| `BGC_JOY_BUTTON_Y` | Y |
| `BGC_JOY_BUTTON_BACK` | Back / Select |
| `BGC_JOY_BUTTON_GUIDE` | Guide (center button) |
| `BGC_JOY_BUTTON_START` | Start |
| `BGC_JOY_BUTTON_LEFTSTICK` | Press the left stick |
| `BGC_JOY_BUTTON_RIGHTSTICK` | Press the right stick |
| `BGC_JOY_BUTTON_LEFTSHOULDER` | Left shoulder button (LB, L1) |
| `BGC_JOY_BUTTON_RIGHTSHOULDER` | Right shoulder button (RB, R1) |
| `BGC_JOY_BUTTON_DPAD_UP` | D-pad up |
| `BGC_JOY_BUTTON_DPAD_DOWN` | D-pad down |
| `BGC_JOY_BUTTON_DPAD_LEFT` | D-pad left |
| `BGC_JOY_BUTTON_DPAD_RIGHT` | D-pad right |
| `BGC_JOY_BUTTON_MISC1` | Extra button (share, microphone, capture) |
| `BGC_JOY_BUTTON_PADDLE1` | Rear paddle 1 |
| `BGC_JOY_BUTTON_PADDLE2` | Rear paddle 2 |
| `BGC_JOY_BUTTON_PADDLE3` | Rear paddle 3 |
| `BGC_JOY_BUTTON_PADDLE4` | Rear paddle 4 |
| `BGC_JOY_BUTTON_TOUCHPAD` | Press the touchpad |

| Constant | Meaning |
|---|---|
| `BGC_JOY_AXIS_LEFTX` | Left stick, horizontal |
| `BGC_JOY_AXIS_LEFTY` | Left stick, vertical |
| `BGC_JOY_AXIS_RIGHTX` | Right stick, horizontal |
| `BGC_JOY_AXIS_RIGHTY` | Right stick, vertical |
| `BGC_JOY_AXIS_TRIGGERLEFT` | Left trigger |
| `BGC_JOY_AXIS_TRIGGERRIGHT` | Right trigger |
| `BGC_JOY_MAPPING_BASE` | First code of the standard layout |
| `BGC_JOY_BUTTON_MAX` | End of the buttons and first axis |
| `BGC_JOY_AXIS_MAX` | End of the axes |

**Queries**, the `element` of `bgc_joy_query_specific( joy, element, arg )`; it may also be a button or an axis, and returns its value:

| Constant | Meaning |
|---|---|
| `BGC_JOY_QUERY_FIRST_ATTACHED` | Number of the first connected pad, or -1 (does not use `joy`) |
| `BGC_JOY_QUERY_ATTACHED` | 1 if connected |
| `BGC_JOY_QUERY_HAS_LED` | 1 if it has a coloured light |
| `BGC_JOY_QUERY_HAS_RUMBLE` | 1 if it rumbles |
| `BGC_JOY_QUERY_HAS_RUMBLE_TRIGGERS` | 1 if the triggers rumble |
| `BGC_JOY_QUERY_NAME` | The name (pointer to text) |
| `BGC_JOY_QUERY_TYPE` | The type (`BGC_JOY_TYPE_...`) |
| `BGC_JOY_QUERY_POWERLEVEL` | The battery (`BGC_JOY_POWER_...`) |
| `BGC_JOY_QUERY_HAS` | 1 if it has button or axis `arg` |
| `BGC_JOY_QUERY_HAS_BUTTON` | 1 if it has button `arg` |
| `BGC_JOY_QUERY_HAS_AXIS` | 1 if it has axis `arg` |

**Commands**, the `element` of `bgc_joy_set_specific( joy, element, a1, a2, a3 )`, with what goes into `a1`, `a2` and `a3`:

| Constant | Meaning |
|---|---|
| `BGC_JOY_SET_RUMBLE` | Rumble: low frequency strength, high (0 to 65535) and milliseconds |
| `BGC_JOY_SET_RUMBLE_TRIGGERS` | Rumble the triggers: left, right and milliseconds |
| `BGC_JOY_SET_LED` | Light colour: red, green, blue (0 to 255) |
| `BGC_JOY_SET_SEND_EFFECT` | Send data specific to the pad: pointer and size |

**Pad types:**

| Constant | Meaning |
|---|---|
| `BGC_JOY_TYPE_UNKNOWN` | Unknown |
| `BGC_JOY_TYPE_GAMECONTROLLER` | Game pad |
| `BGC_JOY_TYPE_WHEEL` | Wheel |
| `BGC_JOY_TYPE_ARCADE_STICK` | Arcade stick |
| `BGC_JOY_TYPE_FLIGHT_STICK` | Flight stick |
| `BGC_JOY_TYPE_DANCE_PAD` | Dance pad |
| `BGC_JOY_TYPE_GUITAR` | Guitar |
| `BGC_JOY_TYPE_DRUM_KIT` | Drum kit |
| `BGC_JOY_TYPE_ARCADE_PAD` | Arcade pad |
| `BGC_JOY_TYPE_THROTTLE` | Throttle |

**Battery:**

| Constant | Meaning |
|---|---|
| `BGC_JOY_POWER_UNKNOWN` | Unknown |
| `BGC_JOY_POWER_EMPTY` | Empty (5 % or less) |
| `BGC_JOY_POWER_LOW` | Low (20 % or less) |
| `BGC_JOY_POWER_MEDIUM` | Medium (70 % or less) |
| `BGC_JOY_POWER_FULL` | Full |
| `BGC_JOY_POWER_WIRED` | Wired |

## Sound

`bgc_audio_system_init` starts the SDL audio subsystem and the decoders, before `bgc_audio_init`;
`bgc_audio_system_finalize` stops them. `bgc_audio_release_all` frees the sounds and music the program did not unload
(`bgc_shutdown` calls it).

```c
void bgc_audio_system_init(void);
void bgc_audio_system_finalize(void);
void bgc_audio_release_all(void);
```

| Name | What it does |
|---|---|
| `bgc_audio_system_init` | Starts SDL audio and the decoders, before `bgc_audio_init` |
| `bgc_audio_system_finalize` | Stops what `bgc_audio_system_init` started |
| `bgc_audio_release_all` | Frees the sounds and songs not unloaded; `bgc_shutdown` calls it |

```c
int bgc_audio_resume_sound(int channel);
int64_t bgc_audio_group_newer(int tag);
int bgc_audio_is_fading_music(void);
```

| Name | What it does |
|---|---|
| `bgc_audio_resume_sound` | Resumes a paused channel |
| `bgc_audio_group_newer` | The channel of the group that started last, or -1 |
| `bgc_audio_is_fading_music` | Tells whether the music is fading |

`bgc_audio_resume_sound` continues a paused channel, `bgc_audio_group_newer` is the channel of a group that started last
(-1 without sound) and `bgc_audio_is_fading_music` tells whether the music is fading.

The decoders available, the tags of a music file and the points of its loop, in seconds:

```c
int bgc_audio_get_num_music_decoders(void);
const char *bgc_audio_get_music_decoder(int index);
```

| Name | What it does |
|---|---|
| `bgc_audio_get_num_music_decoders` | How many music formats can be read |
| `bgc_audio_get_music_decoder` | The name of format number `index` |
```c
const char *bgc_audio_get_music_title_tag(int64_t id);
const char *bgc_audio_get_music_artist_tag(int64_t id);
const char *bgc_audio_get_music_album_tag(int64_t id);
const char *bgc_audio_get_music_copyright_tag(int64_t id);
```

| Name | What it does |
|---|---|
| `bgc_audio_get_music_title_tag` | The title stored in the music file, or an empty string (always empty with SDL_mixer older than 2.6) |
| `bgc_audio_get_music_artist_tag` | The artist stored in the music file, or an empty string (always empty with SDL_mixer older than 2.6) |
| `bgc_audio_get_music_album_tag` | The album stored in the music file, or an empty string (always empty with SDL_mixer older than 2.6) |
| `bgc_audio_get_music_copyright_tag` | The copyright stored in the music file, or an empty string (always empty with SDL_mixer older than 2.6) |
```c
double bgc_audio_get_music_loop_start_time(int64_t id);
double bgc_audio_get_music_loop_end_time(int64_t id);
double bgc_audio_get_music_loop_length_time(int64_t id);
```

| Name | What it does |
|---|---|
| `bgc_audio_get_music_loop_start_time` | Where the loop starts, in seconds (-1 with SDL_mixer older than 2.6; 0 without audio) |
| `bgc_audio_get_music_loop_end_time` | Where the loop ends, in seconds (-1 with SDL_mixer older than 2.6; 0 without audio) |
| `bgc_audio_get_music_loop_length_time` | How long the loop is, in seconds (-1 with SDL_mixer older than 2.6; 0 without audio) |

## Graphics state

`bgc_init` with `BGC_INIT_GFX` starts the graphics; `bgc_gfx_init` and `bgc_gfx_shutdown` do it by themselves.

```c
int bgc_gfx_init(void);
void bgc_gfx_shutdown(void);
int bgc_gfx_is_initialized(void);
```

| Name | What it does |
|---|---|
| `bgc_gfx_init` | Starts graphics |
| `bgc_gfx_shutdown` | Stops graphics |
| `bgc_gfx_is_initialized` | Returns 1 if graphics are started |

`bgc_gfx_state` is the structure behind the global variables of BGDScript: `screen`, `frame_info`, `fade_info`, `wm_info`,
`text` (defaults of new texts), `background` and `scroll_extra` (one per scroll). Its type is `bgc_gfx_state_s`,
`bgc_gfx_state_ptr` points to the one in use, and `bgc_gfx_mouse_globals` is the layout of `mouse`.
`BGC_STATE_BLOCK` is the attribute that packs its blocks.

```c
extern bgc_gfx_state_s *bgc_gfx_state_ptr;
void bgc_gfx_state_bind(void *external);
void bgc_gfx_state_reset(void);
```

| Name | What it does |
|---|---|
| `bgc_gfx_state_ptr` | Variable: the state in use |
| `bgc_gfx_state_bind` | Uses memory of the caller as the state; `NULL` goes back to the library one |
| `bgc_gfx_state_reset` | Restores the default values of the state |

`bgc_gfx_state_bind` makes the library use memory of the caller with that layout (`NULL` goes back to its own) and
`bgc_gfx_state_reset` restores the default values.

Settings to make before or after starting:

```c
typedef const char *(*bgc_gfx_string_fn)(int64_t id);

typedef int (*bgc_gfx_hold_fn)(void);
```
```c
void bgc_gfx_set_app_title(const char *title);
void bgc_gfx_set_verbose(int on);
void bgc_gfx_set_software(int on);
void bgc_gfx_set_string_resolver(bgc_gfx_string_fn fn);
void bgc_gfx_set_hold_callback(bgc_gfx_hold_fn fn);
```

| Name | What it does |
|---|---|
| `bgc_gfx_set_app_title` | Default window title (without one, `BennuGD`) |
| `bgc_gfx_set_verbose` | Turns the informational render messages on or off |
| `bgc_gfx_set_software` | Draws without GPU (SDL_Renderer backend only, before `bgc_gfx_set_mode`) |
| `bgc_gfx_set_string_resolver` | Function giving the text of a string identifier, for texts bound to variables |
| `bgc_gfx_set_hold_callback` | Function that stops animations, fades and scrolls while it returns 1 |

`bgc_gfx_set_software` renders without a GPU (only with the SDL_Renderer backend, before `bgc_gfx_set_mode`). The string
resolver gives the text of a string id for texts bound to a variable. While the hold callback returns 1, animations, fades
and scrolls stand still.

Functions that write fields of the state:

```c
void bgc_gfx_scroll_set_pos(int64_t n, double x0, double y0);
int bgc_gfx_scroll_get_pos(int64_t n, double *x0, double *y0);
void bgc_gfx_scroll_set_camera(int64_t n, int64_t instance_id);
void bgc_gfx_scroll_set_ratio(int64_t n, double ratio);
void bgc_gfx_scroll_set_speed(int64_t n, double speed);
void bgc_gfx_scroll_set_z(int64_t n, int64_t z);
void bgc_gfx_scroll_set_follow(int64_t n, int64_t other);
void bgc_gfx_scroll_set_camera_regions(int64_t n, int64_t region1, int64_t region2);
```

| Name | What it does |
|---|---|
| `bgc_gfx_scroll_set_pos` | Position (`x0`, `y0`) of scroll `n` |
| `bgc_gfx_scroll_get_pos` | Reads the position of scroll `n`; returns -1 if `n` is not valid |
| `bgc_gfx_scroll_set_camera` | Instance the scroll follows (0, none) |
| `bgc_gfx_scroll_set_ratio` | Relative speed of the background (0, the same as the foreground) |
| `bgc_gfx_scroll_set_speed` | Speed limit of the camera (0, no limit) |
| `bgc_gfx_scroll_set_z` | Depth of the scroll |
| `bgc_gfx_scroll_set_follow` | Another scroll whose position it copies (-1, none) |
| `bgc_gfx_scroll_set_camera_regions` | The two camera regions (-1, none) |

The camera is the id of the instance the scroll follows (0, none), the ratio the relative speed of the background (0, the
same as the foreground), the speed the limit of the camera (0, none), and `follow` another scroll to copy the position
from (-1, none). The camera regions are -1 for none.

```c
void bgc_gfx_text_set_default_color(uint8_t r, uint8_t g, uint8_t b);
void bgc_gfx_text_set_default_alpha(uint8_t alpha);
void bgc_gfx_text_set_default_z(int64_t z);
void bgc_gfx_text_set_default_region(int64_t region);
```

| Name | What it does |
|---|---|
| `bgc_gfx_text_set_default_color` | Colour of new texts |
| `bgc_gfx_text_set_default_alpha` | Opacity of new texts |
| `bgc_gfx_text_set_default_z` | Depth of new texts |
| `bgc_gfx_text_set_default_region` | Region of new texts (-1, the whole screen) |
```c
void bgc_gfx_background_set_graph(int64_t file, int64_t graph);
void bgc_gfx_background_set_color(uint8_t r, uint8_t g, uint8_t b);
void bgc_gfx_background_set_flags(int64_t flags);
```

| Name | What it does |
|---|---|
| `bgc_gfx_background_set_graph` | Background graphic (graphic 0, no background) |
| `bgc_gfx_background_set_color` | Colour that tints the background |
| `bgc_gfx_background_set_flags` | Flags the background is drawn with |

The graph 0 removes the background; the text region -1 is the whole screen.

### Fades

```c
void bgc_gfx_fade_screen_on(int ms, int region);
void bgc_gfx_fade_screen_off(int ms, int region);
```

| Name | What it does |
|---|---|
| `bgc_gfx_fade_screen_on` | The screen appears in `ms` milliseconds (region 0, all of it) |
| `bgc_gfx_fade_screen_off` | The screen goes to black in `ms` milliseconds |

The screen appears, or goes black, in `ms` milliseconds; region 0 is the whole screen. `bgc_gfx_state.fade_info.fading`
is 1 meanwhile. `bgc_gfx_fade_on` and `bgc_gfx_fade_set` are the internal flags of a fade in progress and of a fade still
drawn, and `bgc_gfx_fade_initalize` registers the fade in the render list (`bgc_gfx_init` does).

```c
extern int bgc_gfx_fade_on;
extern int bgc_gfx_fade_set;
void bgc_gfx_fade_initalize(void);
```

| Name | What it does |
|---|---|
| `bgc_gfx_fade_on` | Internal variable: a fade is in progress |
| `bgc_gfx_fade_set` | Internal variable: there is a fade still being drawn |
| `bgc_gfx_fade_initalize` | Registers the fade in the draw list; `bgc_gfx_init` does it |

## Video and window

`bgc_gfx_video_init` and `bgc_gfx_video_exit` start and stop the SDL video subsystem.

```c
void bgc_gfx_video_init(void);
void bgc_gfx_video_exit(void);
```

| Name | What it does |
|---|---|
| `bgc_gfx_video_init` | Starts SDL video |
| `bgc_gfx_video_exit` | Stops SDL video |

The current video mode. These variables are for reading; the mode is changed with `bgc_gfx_set_mode` and the window
functions.

```c
extern int64_t bgc_gfx_scr_initialized;
extern char * bgc_gfx_apptitle;
extern int64_t bgc_gfx_fullscreen;
extern int64_t bgc_gfx_grab_input;
extern int64_t bgc_gfx_frameless;
extern int64_t bgc_gfx_waitvsync;
extern int64_t bgc_gfx_scale_resolution;
extern int64_t bgc_gfx_scale_resolution_aspectratio;
```

| Name | What it does |
|---|---|
| `bgc_gfx_scr_initialized` | Read-only variable: the window is created |
| `bgc_gfx_apptitle` | Read-only variable: the window title |
| `bgc_gfx_fullscreen` | Read-only variable: full screen |
| `bgc_gfx_grab_input` | Read-only variable: mouse and keyboard are held in the window |
| `bgc_gfx_frameless` | Read-only variable: window without frame |
| `bgc_gfx_waitvsync` | Read-only variable: waits for the screen refresh |
| `bgc_gfx_scale_resolution` | Read-only variable: window resolution, `width * 10000 + height` |
| `bgc_gfx_scale_resolution_aspectratio` | Read-only variable: how the picture fits (`BGC_SRA_PRESERVE`, `BGC_SRA_OVERSCAN` or `BGC_SRA_FIT`) |
```c
extern int bgc_gfx_renderer_width;
extern int bgc_gfx_renderer_height;
extern double bgc_gfx_renderer_scale_factor_width;
extern double bgc_gfx_renderer_scale_factor_height;
```

| Name | What it does |
|---|---|
| `bgc_gfx_renderer_width` | Read-only variable: width of the picture drawn |
| `bgc_gfx_renderer_height` | Read-only variable: height of the picture drawn |
| `bgc_gfx_renderer_scale_factor_width` | Read-only variable: width in the window divided by the width drawn |
| `bgc_gfx_renderer_scale_factor_height` | Read-only variable: height in the window divided by the height drawn |
```c
extern double bgc_gfx_renderer_offset_x;
extern double bgc_gfx_renderer_offset_y;
extern double bgc_gfx_renderer_scaled_width;
extern double bgc_gfx_renderer_scaled_height;
extern int64_t bgc_gfx_gMaxTextureSize;
```

| Name | What it does |
|---|---|
| `bgc_gfx_renderer_offset_x` | Read-only variable: horizontal position of the picture in the window |
| `bgc_gfx_renderer_offset_y` | Read-only variable: vertical position of the picture in the window |
| `bgc_gfx_renderer_scaled_width` | Read-only variable: width of the picture in the window |
| `bgc_gfx_renderer_scaled_height` | Read-only variable: height of the picture in the window |
| `bgc_gfx_gMaxTextureSize` | Read-only variable: largest texture side the GPU accepts |

The values of the scaling orientation:

| Constant | Meaning |
|---|---|
| `BGC_SRO_NORMAL` | Not rotated |
| `BGC_SRO_LEFT` | Rotated to the left |
| `BGC_SRO_DOWN` | Upside down |
| `BGC_SRO_RIGHT` | Rotated to the right |


The window functions return 0 when there is no window.

```c
int bgc_gfx_window_hide(void);
int bgc_gfx_window_maximize(void);
int bgc_gfx_window_raise(void);
```

| Name | What it does |
|---|---|
| `bgc_gfx_window_hide` | Hides the window |
| `bgc_gfx_window_maximize` | Maximises the window |
| `bgc_gfx_window_raise` | Brings the window to the front |
```c
int bgc_gfx_wm_is_focused(void);
int bgc_gfx_wm_is_visible(void);
int bgc_gfx_wm_exit_requested(void);
void bgc_gfx_wm_request_exit(void);
void bgc_gfx_wm_clear_exit(void);
void bgc_gfx_wm_events(void);
```

| Name | What it does |
|---|---|
| `bgc_gfx_wm_is_focused` | Returns 1 if the window has the focus |
| `bgc_gfx_wm_is_visible` | Returns 0 if the window is minimised |
| `bgc_gfx_wm_exit_requested` | Returns 1 after the window was asked to close |
| `bgc_gfx_wm_request_exit` | Asks for closing from the program |
| `bgc_gfx_wm_clear_exit` | Cancels the request to close |
| `bgc_gfx_wm_events` | Processes the window events; the frame hook calls it |

`bgc_gfx_wm_exit_requested` is 1 after the window is closed; `bgc_gfx_wm_request_exit` does the same from the program and
`bgc_gfx_wm_clear_exit` cancels it. `bgc_gfx_wm_is_visible` is 0 when the window is minimized. `bgc_gfx_wm_events`
processes the window events (the frame hook calls it).

### Frame timing

```c
void bgc_gfx_frame_init(void);
void bgc_gfx_frame_exit(void);
```

| Name | What it does |
|---|---|
| `bgc_gfx_frame_init` | Starts the SDL timer used to measure frames |
| `bgc_gfx_frame_exit` | Stops it |
```c
extern uint64_t bgc_gfx_frames_count;
extern int64_t bgc_gfx_last_frame_ticks;
extern double bgc_gfx_frame_ms;
extern int64_t bgc_gfx_max_jump;
extern int64_t bgc_gfx_jump;
extern int64_t bgc_gfx_FPS_count;
extern int64_t bgc_gfx_FPS_init;
```

| Name | What it does |
|---|---|
| `bgc_gfx_frames_count` | Variable: frames elapsed |
| `bgc_gfx_last_frame_ticks` | Variable: time of the last frame, in milliseconds |
| `bgc_gfx_frame_ms` | Variable: length of a frame at the set speed, in milliseconds |
| `bgc_gfx_max_jump` | Variable: most frames that may go undrawn in a row |
| `bgc_gfx_jump` | Variable: not 0 when the current frame is not drawn |
| `bgc_gfx_FPS_count` | Variable: frames counted in the current second |
| `bgc_gfx_FPS_init` | Variable: start of the current second |

`bgc_gfx_frames_count` counts the frames, `bgc_gfx_last_frame_ticks` is the time of the last one in milliseconds,
`bgc_gfx_frame_ms` the length of a frame at the rate set, `bgc_gfx_max_jump` the largest number of frames skipped and
`bgc_gfx_jump` the one skipped now; `bgc_gfx_FPS_init` and `bgc_gfx_FPS_count` measure the current second.

## Bitmaps and libraries

`bgc_gfx_bitmap_destroy` releases a graph. With SDL_gpu its texture is released after the frame is shown:
`bgc_gfx_bitmap_release_deferred` releases the pending ones.

```c
void bgc_gfx_bitmap_destroy(bgc_graph * map);
void bgc_gfx_bitmap_release_deferred(void);
```

| Name | What it does |
|---|---|
| `bgc_gfx_bitmap_destroy` | Frees a graphic |
| `bgc_gfx_bitmap_release_deferred` | Frees the pending textures of destroyed graphics |

A new graph lives in memory, and becomes a texture when drawn. `bgc_gfx_texture_sync` uploads it now (from the main
thread) and `bgc_gfx_bitmap_update_surface` brings the copy in memory up to date after drawing on the texture.

```c
void bgc_gfx_texture_sync(bgc_graph * gr);
void bgc_gfx_bitmap_update_surface(bgc_graph * gr);
int bgc_gfx_create_image_for_graph(bgc_graph * gr);
```

| Name | What it does |
|---|---|
| `bgc_gfx_texture_sync` | Uploads the graphic to the GPU now; from the main thread |
| `bgc_gfx_bitmap_update_surface` | Updates the copy in memory after drawing into the texture |
| `bgc_gfx_create_image_for_graph` | Creates the GPU image of a graphic |

> **⚠ WARNING: VERY SLOW. DO NOT CALL THEM EVERY FRAME.** The pixels of a graphic live in video memory.
> `bgc_gfx_bitmap_lock` copies them to RAM, which stops the program until the graphics card has finished everything it had
> pending, and `bgc_gfx_bitmap_unlock` uploads the whole image again. Use them to create or change an image **once** (when
> loading a level, when generating a texture). To draw every frame use the drawing and blitting functions and
> `bgc_gfx_put_pixel`.

```c
bgc_surface * bgc_gfx_bitmap_lock(bgc_graph * map);
void bgc_gfx_bitmap_unlock(bgc_graph * map);
```

| Name | What it does |
|---|---|
| `bgc_gfx_bitmap_lock` | **Very slow.** Brings the pixels of the graphic to RAM and returns its `bgc_surface`, or `NULL` (paletted graphic, or failure) |
| `bgc_gfx_bitmap_unlock` | **Slow.** Uploads the whole image to video memory again |

The pixels are 32 bits, in the format of the engine: use `bgc_surface_map_rgba` to compute their value. Do not draw on the
graphic between `lock` and `unlock`, do not use the pointer after `unlock`, and call them from the main thread only.
BGDScript has no access to the memory of a graphic.

```c
#include <stdio.h>
#include <bgdcore/bgdcore.h>
#include <bgdcore/gfx.h>
#include <bgdcore/sdl_interop.h>

int main( void ) {
    bgc_config cfg = { .struct_size = sizeof cfg, .flags = BGC_INIT_GFX };
    bgc_init( &cfg );
    bgc_gfx_set_mode( 320, 200, 0 );
    bgc_graph * g = bgc_gfx_bitmap_new( 0, 4, 2, NULL );
    bgc_gfx_put_pixel( g, 1, 0, BGC_BGDCOLOR( 0, 255, 0, 255 ) );

    bgc_surface * s = bgc_gfx_bitmap_lock( g );    /* slow: brings the pixels back from video memory */
    if ( s ) {
        uint32_t * row = ( uint32_t * ) s->pixels;
        printf( "%d\n", row[1] == bgc_surface_map_rgba( s, 0, 255, 0, 255 ) );    /* 1 */
        row[2] = bgc_surface_map_rgba( s, 255, 0, 0, 255 );
        bgc_gfx_bitmap_unlock( g );
    }
    printf( "%d\n", bgc_gfx_get_pixel( g, 2, 0 ) == BGC_BGDCOLOR( 255, 0, 0, 255 ) );    /* 1 */

    bgc_gfx_bitmap_destroy( g );
    bgc_shutdown();
    return 0;
}
```


`bgc_gfx_bitmap_add_cpoint` adds a control point, of type `bgc_cpoint` (a `bgc_point`), and `bgc_gfx_getRGBA_mask` gives
the masks of a pixel format of `bpp` bits.

```c
typedef bgc_point bgc_cpoint;
```
```c
void bgc_gfx_bitmap_add_cpoint(bgc_graph * map, int64_t x, int64_t y);
void bgc_gfx_getRGBA_mask(int bpp, uint32_t * rmask, uint32_t * gmask, uint32_t * bmask, uint32_t * amask);
```

| Name | What it does |
|---|---|
| `bgc_gfx_bitmap_add_cpoint` | Adds a control point to the graphic |
| `bgc_gfx_getRGBA_mask` | Gives the red, green, blue and alpha masks of a `bpp`-bit format |

| Constant | Meaning |
|---|---|
| `BGC_BITMAP_SURFACE_ONLY` | The graph keeps only the copy in memory |
| `BGC_BITMAP_TEXTURE_STATIC`, `BGC_BITMAP_TEXTURE_STREAMING`, `BGC_BITMAP_TEXTURE_TARGET` | Kind of texture, fixed, updated often or drawing target, respectively |
| `BGC_BITMAP_CB_SHAPE_CIRCLE` | Collision box of circular shape |
| `BGC_BITMAP_CB_CIRCLE_GRAPH_WIDTH`, `BGC_BITMAP_CB_CIRCLE_GRAPH_HEIGHT`, `BGC_BITMAP_CB_CIRCLE_GRAPH_MIN_SIZE`, `BGC_BITMAP_CB_CIRCLE_GRAPH_MAX_SIZE`, `BGC_BITMAP_CB_CIRCLE_GRAPH_AVERAGE_SIZE` | Radius of a circular box taken from the size of the graph |

Libraries of graphs (`BGC_MAXLIBS` at most) are `bgc_grlib` structures. `bgc_gfx_syslib` is library 0, the one of the
loose graphs. `bgc_gfx_grlib_init` prepares the table and `bgc_gfx_grlib_newid` reserves the number of a library.

```c
typedef struct _grlib {
    bgc_graph ** maps;
    int64_t map_reserved;
    char name[ 64 ];
} bgc_grlib;
```
```c
extern bgc_grlib * bgc_gfx_syslib;
void bgc_gfx_grlib_init(void);
int64_t bgc_gfx_grlib_newid(void);
```

| Name | What it does |
|---|---|
| `bgc_gfx_syslib` | Variable: library 0, the one of loose graphics |
| `bgc_gfx_grlib_init` | Sets the library table up |
| `bgc_gfx_grlib_newid` | Reserves and returns a library number |

| Field | Meaning |
|---|---|
| `maps` | Array of graphics, by code |
| `map_reserved` | Allocated size of that array |
| `name` | Name of the library |

The files start with one of these marks:

| Constant | Meaning |
|---|---|
| `BGC_MAP_MAGIC` | 8-bit MAP graphic |
| `BGC_M32_MAGIC` | 32-bit MAP |
| `BGC_M16_MAGIC` | 16-bit MAP |
| `BGC_M01_MAGIC` | 1-bit MAP |
| `BGC_PAL_MAGIC` | PAL palette |
| `BGC_FNT_MAGIC` | FNT font |
| `BGC_FNX_MAGIC` | FNX font |
| `BGC_FPG_MAGIC` | 8-bit FPG library |
| `BGC_F32_MAGIC` | 32-bit FPG |
| `BGC_F16_MAGIC` | 16-bit FPG |
| `BGC_F01_MAGIC` | 1-bit FPG |


## Drawing and blending

`bgc_gfx_drawing_custom_blendmode` is the blend used by drawing when the blend mode is the custom one.

```c
extern bgc_custom_blendmode bgc_gfx_drawing_custom_blendmode;
void bgc_gfx_draw_rectangle_round_filled(bgc_graph * dest, bgc_region * clip, int64_t x, int64_t y, int64_t x2, int64_t y2, int64_t r);
bgc_drawing * bgc_gfx_drawing_rectangle_round_filled(int64_t x, int64_t y, int64_t w, int64_t h, int64_t radius);
```

| Name | What it does |
|---|---|
| `bgc_gfx_drawing_custom_blendmode` | Variable: the custom blend used by drawing |
| `bgc_gfx_draw_rectangle_round_filled` | Draws into a graphic a filled rectangle with rounded corners (radius `r`) |
| `bgc_gfx_drawing_rectangle_round_filled` | The same as an on-screen drawing object, which it returns |

The first function draws a filled rectangle with rounded corners on a graph; the second creates the same as a drawing
object on screen.

The blend factors and equations of a custom blend mode:

| Factors | |
|---|---|
| `BGC_GL_ZERO`, `BGC_GL_ONE` | 0 and 1 |
| `BGC_GL_SRC_COLOR`, `BGC_GL_ONE_MINUS_SRC_COLOR` | Source color and its complement |
| `BGC_GL_SRC_ALPHA`, `BGC_GL_ONE_MINUS_SRC_ALPHA` | Source alpha and its complement |
| `BGC_GL_DST_ALPHA`, `BGC_GL_ONE_MINUS_DST_ALPHA` | Destination alpha and its complement |
| `BGC_GL_DST_COLOR`, `BGC_GL_ONE_MINUS_DST_COLOR` | Destination color and its complement |
| `BGC_GL_SRC_ALPHA_SATURATE` | Source alpha, limited by the destination |
| `BGC_GL_CONSTANT_COLOR`, `BGC_GL_ONE_MINUS_CONSTANT_COLOR`, `BGC_GL_CONSTANT_ALPHA`, `BGC_GL_ONE_MINUS_CONSTANT_ALPHA` | Constant color or alpha and their complements |

The equations are `BGC_GL_FUNC_ADD`, `BGC_GL_FUNC_SUBTRACT`, `BGC_GL_FUNC_REVERSE_SUBTRACT`, `BGC_GL_MIN` and
`BGC_GL_MAX`.

## Text and fonts

There are `BGC_MAX_FONTS` fonts and `BGC_MAX_TEXTS` texts at most; a font has `BGC_MAX_GLYPH` characters in its base
table. `bgc_gfx_fonts` is the table of loaded fonts, of type `bgc_font`, and `bgc_gfx_font_get` returns one (font 0 is the
system font, built on first use by `bgc_gfx_font_systemfont`). `bgc_gfx_font_init` prepares the table.

```c
extern bgc_font * bgc_gfx_fonts[BGC_MAX_FONTS];
bgc_font * bgc_gfx_font_get(int64_t id);
int bgc_gfx_font_systemfont(void);
void bgc_gfx_font_init(void);
```

| Name | What it does |
|---|---|
| `bgc_gfx_fonts` | Variable: the table of loaded fonts |
| `bgc_gfx_font_get` | The font with that number; 0 is the system one |
| `bgc_gfx_font_systemfont` | Builds the system font |
| `bgc_gfx_font_init` | Sets the font table up |

`bgc_gfx_text_put` draws a text once on a graph, without creating a text object; `bgc_gfx_text_margintop` is the empty
space above it. `bgc_gfx_text_alloc` creates a text that is not in the list, whose color is set and read with the other
two functions.

```c
int64_t bgc_gfx_text_put(bgc_graph * dest, void * ptext, bgc_region * region, int64_t fontid, int64_t x, int64_t y, const unsigned char * text);
int64_t bgc_gfx_text_margintop(int64_t fontid, const unsigned char * text);
void * bgc_gfx_text_alloc(void);
void bgc_gfx_text_setrgba_ptext(void * t, uint8_t r, uint8_t g, uint8_t b, uint8_t a);
int64_t bgc_gfx_text_getrgba_ptext(void * t, uint8_t * r, uint8_t * g, uint8_t * b, uint8_t * a);
```

| Name | What it does |
|---|---|
| `bgc_gfx_text_put` | Draws a text once into a graphic, without creating a text object |
| `bgc_gfx_text_margintop` | Empty pixels above that text with that font |
| `bgc_gfx_text_alloc` | Creates a text that is not in the text list |
| `bgc_gfx_text_setrgba_ptext` | Sets the colour and opacity of that text |
| `bgc_gfx_text_getrgba_ptext` | Reads colour and opacity; returns 0, or -1 |

These macros are terminal colour sequences that, inside a text, change its colour:

| Constant | Meaning |
|---|---|
| `BGC_COLOR_BLACK` | Black |
| `BGC_COLOR_MAROON` | Maroon |
| `BGC_COLOR_GREEN` | Green |
| `BGC_COLOR_OLIVE` | Olive |
| `BGC_COLOR_NAVY` | Navy |
| `BGC_COLOR_PURPLE` | Purple |
| `BGC_COLOR_TEAL` | Teal |
| `BGC_COLOR_SILVER` | Silver |
| `BGC_COLOR_GRAY` | Gray |
| `BGC_COLOR_RED` | Red |
| `BGC_COLOR_LIME` | Lime |
| `BGC_COLOR_YELLOW` | Yellow |
| `BGC_COLOR_BLUE` | Blue |
| `BGC_COLOR_MAGENTA` | Magenta |
| `BGC_COLOR_AQUA` | Aqua |
| `BGC_COLOR_WHITE` | White |


## Instances on screen

`bgc_gfx_instance_create` creates an instance with a graph. An instance made with `bgc_instance_create` gets its render
and collision components with these, on memory of the caller:

```c
void bgc_collider_init(bgc_collider *c);
void bgc_instance_attach_collider(bgc_instance *o, bgc_collider *c);
```

| Name | What it does |
|---|---|
| `bgc_collider_init` | Sets a collision component to its defaults: box, no size of its own |
| `bgc_instance_attach_collider` | Gives it to an instance; `NULL` removes it |

The collider is needed by the instance that asks `bgc_gfx_collision` and by one that wants its own box; `NULL` removes it.
`bgc_gfx_collision_reset` restarts the walk of the collisions of an instance; the dispatcher calls it before running each
visible instance, and code that runs instances by itself calls it too.

```c
void bgc_gfx_collision_reset(bgc_instance * my);
```

| Name | What it does |
|---|---|
| `bgc_gfx_collision_reset` | Restarts the collision walk of an instance |

`bgc_gfx_instance_region_out` is 1 if the box of the instance is outside a region.

```c
int bgc_gfx_instance_region_out(bgc_instance * o, int64_t region);
```

| Name | What it does |
|---|---|
| `bgc_gfx_instance_region_out` | Returns 1 if the box of the instance is outside the region |

The drawing of one instance: at its own position, at a position of a graph, and the function that reports its `z` and
whether it is visible. A hook can take over the drawing of the instances of a `ctype`.

```c
typedef void (*bgc_instance_ctype_hook)(bgc_instance * i);
```
```c
void bgc_gfx_draw_instance(void * what, bgc_region * clip);
void bgc_gfx_draw_instance_at(bgc_instance * i, bgc_region * r, double x, double y, bgc_graph * dest);
int bgc_gfx_draw_instance_info(void * what, bgc_region * region, int64_t * z, int64_t * drawme);
void bgc_gfx_register_instance_ctype_hook(int64_t ctype, bgc_instance_ctype_hook hook);
```

| Name | What it does |
|---|---|
| `bgc_gfx_draw_instance` | Draws an instance at its position, clipped to the region |
| `bgc_gfx_draw_instance_at` | Draws it at position (`x`, `y`) of a graphic |
| `bgc_gfx_draw_instance_info` | Reports its `z` and whether there is something to draw |
| `bgc_gfx_register_instance_ctype_hook` | Function that draws the instances of a `ctype` |

The cursor is described by `bgc_gfx_cursor`, of type `bgc_cursor`:

```c
typedef struct bgc_cursor {
    int64_t file, graph;
    int64_t z;
    int64_t angle, flags, region;
    double  size, size_x, size_y;
    struct { int64_t x, y, w, h; } clip;
    struct { int64_t x, y; } center;
    uint8_t alpha, color_r, color_g, color_b;
    int64_t blendmode;
    bgc_custom_blendmode custom_blendmode;
    bgc_shader            *shader;
    bgc_shader_parameters *shader_params;
    const int64_t *x, *y;
} bgc_cursor;
```

| Field | Meaning |
|---|---|
| `file`, `graph` | Library and graphic of the pointer (graphic 0: no own one drawn) |
| `x`, `y` | Pointers to the coordinates it is drawn at |
| `z` | Depth |
| `angle`, `flags`, `region` | Rotation in thousandths of degree, `BGC_B_...` flags and region |
| `size`, `size_x`, `size_y` | Scale in percent |
| `clip`, `center` | Part of the graphic drawn and point placed at the coordinates |
| `alpha`, `color_r`, `color_g`, `color_b` | Opacity and tint |
| `blendmode`, `custom_blendmode` | Blend mode |
| `shader`, `shader_params` | Shader and its parameters |
```c
void bgc_gfx_cursor_reset(void);
void bgc_gfx_cursor_register(void);
```

| Name | What it does |
|---|---|
| `bgc_gfx_cursor_reset` | Restores the defaults of the mouse pointer |
| `bgc_gfx_cursor_register` | Adds to the draw list the object that draws the pointer |

`bgc_gfx_cursor_reset` restores the defaults; `bgc_gfx_cursor_register` adds the object that draws it (`bgc_gfx_init` does
with the automatic hooks).

## Render list

Everything on screen is in a list ordered by `z`. Each entry has two functions: `info` states the `z` and whether there is
something to draw, and `draw` draws it inside the clip region.

```c
typedef int (bgc_obj_info)(void * what, bgc_region * clip, int64_t * key, int64_t * ready);

typedef void (bgc_obj_draw)(void * what, bgc_region * clip);

typedef struct _object {
    int64_t z;
    bgc_obj_info * info;
    bgc_obj_draw * draw;
    void * what;
    int64_t ready;
    int64_t seq;
    struct _object * prev;
    struct _object * next;
} bgc_render_object;

typedef struct _container {
    int64_t key;
    bgc_render_object * first_in_key;
    struct _container * prev;
    struct _container * next;
} bgc_render_container;
```
```c
int64_t bgc_gfx_new_object(int64_t z, bgc_obj_info * info, bgc_obj_draw * draw, void * what);
void bgc_gfx_destroy_object(int64_t id);
void bgc_gfx_update_objects(void);
void bgc_gfx_draw_objects(void);
```

| Name | What it does |
|---|---|
| `bgc_gfx_new_object` | Adds an element to the draw list and returns its identifier, or 0 |
| `bgc_gfx_destroy_object` | Removes an element from the list |
| `bgc_gfx_update_objects` | Asks every element for its `z` and state; the frame hook does it |
| `bgc_gfx_draw_objects` | Draws the elements; the frame hook does it |
```c
bgc_render_container * bgc_gfx_search_container(int64_t key);
bgc_render_container * bgc_gfx_get_container(int64_t key);
void bgc_gfx_destroy_container(bgc_render_container * ctr);
```

| Name | What it does |
|---|---|
| `bgc_gfx_search_container` | The container of that `z`, or `NULL` |
| `bgc_gfx_get_container` | The container of that `z`, creating it if missing |
| `bgc_gfx_destroy_container` | Removes and frees a container |

The fields of `bgc_render_object` and of `bgc_render_container`:

| Field | Meaning |
|---|---|
| `z` | Depth |
| `info`, `draw` | The two functions of the element |
| `what` | Pointer they receive |
| `ready` | Whether there is something to draw |
| `seq` | Creation order, for elements with the same `z` |
| `prev`, `next` | Neighbours in the list |

| Field | Meaning |
|---|---|
| `key` | The `z` it groups |
| `first_in_key` | First element with that `z` |
| `prev`, `next` | Neighbour containers |

`bgc_gfx_new_object` returns the id of the entry, or 0. `bgc_gfx_update_objects` asks every entry for its `z` and state,
and `bgc_gfx_draw_objects` draws them; the frame hook calls both. A container groups the entries of one `z`:
`search` returns it or `NULL`, and `get` creates it.

```c
#include <stdio.h>
#include <bgdcore/bgdcore.h>
#include <bgdcore/gfx.h>

static int drawn;
static int info( void * what, bgc_region * clip, int64_t * z, int64_t * ready ) {
    ( void ) what; ( void ) clip; *z = -10; *ready = 1; return 1;
}
static void draw( void * what, bgc_region * clip ) { ( void ) what; ( void ) clip; drawn++; }

int main( void ) {
    bgc_config cfg = { .struct_size = sizeof cfg, .flags = BGC_INIT_GFX };
    bgc_init( &cfg );
    bgc_gfx_set_mode( 320, 200, 0 );
    int64_t id = bgc_gfx_new_object( -10, info, draw, NULL );
    bgc_gfx_update_objects();
    bgc_gfx_draw_objects();
    printf( "drawn %d\n", drawn );    /* drawn 1 */
    bgc_gfx_destroy_object( id );
    bgc_shutdown();
    return 0;
}
```

### Low level drawing

`bgc_gfx_prepare_renderer` sets up the blend of a drawing operation from its flags, and `bgc_gfx_get_bbox` calculates the
box a graph covers when drawn with a position, flags, angle, scale and center.

```c
int bgc_gfx_prepare_renderer(bgc_graph * dest, bgc_region * clip, int64_t flags, bgc_blendmode * blend_mode);
void bgc_gfx_get_bbox(bgc_region * dest, bgc_region * clip, double x, double y, int64_t flags, int64_t angle, double scalex, double scaley, double centerx, double centery, bgc_graph * gr, bgc_rect * map_clip);
```

| Name | What it does |
|---|---|
| `bgc_gfx_prepare_renderer` | Sets up the blending of a drawing operation from its flags and requested blend |
| `bgc_gfx_get_bbox` | Computes into `dest` the box a graphic covers with that position, flags, angle, scale and center |

`BGC_RESOLXY` and `BGC_RESOLXYZ` turn the coordinates of an instance with `resolution` into pixels.

## Regions, scroll and paths

There are `BGC_MAX_REGIONS` screen regions, in `bgc_gfx_regions`. `bgc_gfx_region_new` allocates one from position and
size, `bgc_gfx_region_destroy` releases it, `bgc_gfx_region_union` reduces the first one to the area both cover, and
`bgc_gfx_region_is_empty` tells whether no area is left.

```c
extern bgc_region bgc_gfx_regions[ BGC_MAX_REGIONS ];
bgc_region * bgc_gfx_region_new(int64_t x, int64_t y, int64_t width, int64_t height);
void bgc_gfx_region_destroy(bgc_region *);
void bgc_gfx_region_union(bgc_region * a, bgc_region * b);
int bgc_gfx_region_is_empty(bgc_region * a);
```

| Name | What it does |
|---|---|
| `bgc_gfx_regions` | Variable: the `BGC_MAX_REGIONS` regions |
| `bgc_gfx_region_new` | Reserves a region with that position and size |
| `bgc_gfx_region_destroy` | Frees a region |
| `bgc_gfx_region_union` | Shrinks `a` to the area covered by both `a` and `b` |
| `bgc_gfx_region_is_empty` | Returns 1 if the region has no area |

The `BGC_MAX_SCROLLS` scrolls are in `bgc_gfx_scrolls`. `bgc_gfx_scroll_draw` draws one inside a region, and
`bgc_gfx_scroll_region` moves a region from scroll coordinates to screen coordinates.

```c
extern bgc_scrolldata bgc_gfx_scrolls[ BGC_MAX_SCROLLS ];
void bgc_gfx_scroll_draw(int64_t n, bgc_region * clipping);
void bgc_gfx_scroll_region(int64_t n, bgc_region * r);
```

| Name | What it does |
|---|---|
| `bgc_gfx_scrolls` | Variable: the `BGC_MAX_SCROLLS` scrolls |
| `bgc_gfx_scroll_draw` | Draws scroll `n` inside a clipping region |
| `bgc_gfx_scroll_region` | Turns a region from the coordinates of scroll `n` into screen ones |

`bgc_node` is a cell reached by the path search:

```c
typedef struct _node {
    int64_t g, h;
    int x, y;
    uint32_t parent;
    uint32_t next, prev;
} bgc_node;
```

| Field | Meaning |
|---|---|
| `g`, `h` | Cost from the start and estimated cost to the goal |
| `x`, `y` | Cell |
| `parent` | Previous node of the path, plus 1 (0: none) |
| `next`, `prev` | Neighbours in the pending list, plus 1 (0: none) |

A program does not need these fields: it creates the grid with `bgc_gfx_path_new` and only passes it to the other functions.

The pending cells of a search are kept by total cost: `bgc_path_level` holds the cells with the same cost (`f`, `first`, `last`) and `bgc_path_open` the levels of one of the two ends of the search (`level`, `count`, `size`). They are internal to the grid; a program does not use them.

## Shaders

The kind of a uniform parameter (a variable the program passes to the shader) is one of these:

| Constant | Meaning |
|---|---|
| `BGC_UNIFORM_INT` | One integer |
| `BGC_UNIFORM_INT_ARRAY` | Array of integers |
| `BGC_UNIFORM_INT2_ARRAY`, `BGC_UNIFORM_INT3_ARRAY`, `BGC_UNIFORM_INT4_ARRAY` | Array of vectors of 2, 3 or 4 integers |
| `BGC_UNIFORM_UINT` | One unsigned integer |
| `BGC_UNIFORM_UINT_ARRAY`, `BGC_UNIFORM_UINT2_ARRAY`, `BGC_UNIFORM_UINT3_ARRAY`, `BGC_UNIFORM_UINT4_ARRAY` | Arrays of unsigned integers, single or in vectors of 2, 3 or 4 |
| `BGC_UNIFORM_FLOAT` | One float |
| `BGC_UNIFORM_FLOAT_ARRAY`, `BGC_UNIFORM_FLOAT2_ARRAY`, `BGC_UNIFORM_FLOAT3_ARRAY`, `BGC_UNIFORM_FLOAT4_ARRAY` | Arrays of floats, single or in vectors of 2, 3 or 4 |
| `BGC_UNIFORM_MATRIX` | Matrix |
| `BGC_SHADER_IMAGE` | An image (texture) |

These functions classify those values:

```c
static inline int bgc_gfx_shader_type_is_scalar(int t);
static inline int bgc_gfx_shader_type_is_integer_scalar(int t);
static inline int bgc_gfx_shader_type_is_vector(int t);
static inline int bgc_gfx_shader_type_is_matrix(int t);
```

| Name | What it does |
|---|---|
| `bgc_gfx_shader_type_is_scalar` | Returns 1 if the type is a single number |
| `bgc_gfx_shader_type_is_integer_scalar` | Returns 1 if it is a single integer |
| `bgc_gfx_shader_type_is_vector` | Returns 1 if it is an array or vector of integers or floats |
| `bgc_gfx_shader_type_is_matrix` | Returns 1 if it is a matrix |

`bgc_shader_block` has the positions of the standard attributes, and each entry of a parameter set is a `bgc_shader_param`:

```c
typedef struct { int position_loc, texcoord_loc, color_loc, modelViewProjection_loc; } bgc_shader_block;

typedef struct {
    int type;
    int location;
    int image_unit;
    int num_matrices;
    int num_rows;
    int num_columns;
    int transpose;
    int n_values;
    BGC_EXTENSION union {
        int32_t value;
        uint32_t uvalue;
        float fvalue;
        void * values;
    };
} bgc_shader_param;
```

| Field | Meaning |
|---|---|
| `position_loc`, `texcoord_loc`, `color_loc` | Locations of the vertex, texture and colour attributes |
| `modelViewProjection_loc` | Location of the transformation matrix uniform |

| Field | Meaning |
|---|---|
| `type` | Kind of parameter (table above) |
| `location` | Location of the uniform in the shader |
| `image_unit` | Texture unit, for an image |
| `num_matrices`, `num_rows`, `num_columns`, `transpose` | Sizes of the matrices and whether they are transposed |
| `n_values` | How many values |
| `value`, `uvalue`, `fvalue`, `values` | The value: integer, unsigned, float or pointer to an array |

`bgc_gfx_shader_activate` makes a shader the current one (`bgc_gfx_g_current_shader`; `NULL`, the default one),
`bgc_gfx_shader_apply_parameters` sends a parameter set to it and `bgc_gfx_shader_get_param` reads one back.

```c
extern bgc_shader * bgc_gfx_g_current_shader;
void bgc_gfx_shader_activate(bgc_shader * shader);
void bgc_gfx_shader_apply_parameters(bgc_shader_parameters* params);
int bgc_gfx_shader_get_param(bgc_shader_parameters * params, int location, int *type, int *n_values, void **values, int *image_unit, int *num_matrices, int *num_rows, int *num_columns, int *transpose);
```

| Name | What it does |
|---|---|
| `bgc_gfx_g_current_shader` | Variable: the active shader (`NULL`, the default one) |
| `bgc_gfx_shader_activate` | Makes a shader the active one |
| `bgc_gfx_shader_apply_parameters` | Sends a parameter set to the shader |
| `bgc_gfx_shader_get_param` | Reads the parameter at a location: type, number of values, values and sizes |

## Video playback

`media.h` is what BGDScript's `media_*` functions use. Beyond those in part 2:

```c
void bgc_gfx_media_init(void);
void bgc_gfx_media_exit(void);
void bgc_gfx_media_pause(bgc_media *mh);
void bgc_gfx_media_resume(bgc_media *mh);
void bgc_gfx_media_pause_action(bgc_media *mh, int do_pause);
```

| Name | What it does |
|---|---|
| `bgc_gfx_media_init` | Starts SDL audio for video playback |
| `bgc_gfx_media_exit` | Stops that audio |
| `bgc_gfx_media_pause` | Pauses playback |
| `bgc_gfx_media_resume` | Resumes it |
| `bgc_gfx_media_pause_action` | Pauses if `do_pause` is not 0; resumes if it is |
```c
int64_t bgc_gfx_media_get_time(bgc_media *mh);
int64_t bgc_gfx_media_get_duration(bgc_media *mh);
int bgc_gfx_media_get_mute(bgc_media *mh);
void bgc_gfx_media_set_mute(bgc_media *mh, int status);
```

| Name | What it does |
|---|---|
| `bgc_gfx_media_get_time` | Time played, in milliseconds; -1 without video |
| `bgc_gfx_media_get_duration` | Duration in milliseconds; -1 if unknown |
| `bgc_gfx_media_get_mute` | Returns 1 if muted, 0 if not, -1 without video |
| `bgc_gfx_media_set_mute` | Mutes (1) or not (0) |

Times are in milliseconds. `media_theora.h` is the player underneath, on a `bgc_thr_id`:

```c
bgc_thr_id* bgc_gfx_thr_open(const char *fname, const uint32_t timeout);
int bgc_gfx_thr_update(bgc_thr_id *ctx);
void bgc_gfx_thr_close(bgc_thr_id *ctx);
int bgc_gfx_thr_get_video_size(bgc_thr_id *ctx, int *w, int *h);
int bgc_gfx_thr_get_state(bgc_thr_id *ctx);
int bgc_gfx_thr_get_time(bgc_thr_id *ctx);
```

| Name | What it does |
|---|---|
| `bgc_gfx_thr_open` | Opens a video file and starts decoding; `timeout` in milliseconds. `NULL` on failure |
| `bgc_gfx_thr_update` | Decodes what is due; returns 1 when there is a new frame |
| `bgc_gfx_thr_close` | Stops decoding and frees everything |
| `bgc_gfx_thr_get_video_size` | Width and height of the video; returns 0, or -1 |
| `bgc_gfx_thr_get_state` | The state (`BGC_MEDIA_STATUS_...` of the table below) |
| `bgc_gfx_thr_get_time` | Time played, in milliseconds |
```c
void bgc_gfx_thr_pause(bgc_thr_id *ctx, int action);
int bgc_gfx_thr_get_mute(bgc_thr_id *ctx);
void bgc_gfx_thr_set_mute(bgc_thr_id *ctx, int status);
int bgc_gfx_thr_get_volume(bgc_thr_id *ctx);
int bgc_gfx_thr_set_volume(bgc_thr_id *ctx, int volume);
```

| Name | What it does |
|---|---|
| `bgc_gfx_thr_pause` | Pauses (1) or resumes (0) |
| `bgc_gfx_thr_get_mute` | Returns 1 if muted, 0 if not, -1 with `NULL` |
| `bgc_gfx_thr_set_mute` | Mutes (not 0) or not (0) |
| `bgc_gfx_thr_get_volume` | The volume, 0 to 128; -1 with `NULL` |
| `bgc_gfx_thr_set_volume` | Sets the volume (0 to 128) and returns the previous one, or -1 |

`bgc_gfx_thr_update` decodes what is due and returns 1 when there is a new frame. The volume goes from 0 to 128. The states:

| Constant | Meaning |
|---|---|
| `BGC_MEDIA_STATUS_ERROR` | Error, or no video |
| `BGC_MEDIA_STATUS_STOPPED` | Stopped |
| `BGC_MEDIA_STATUS_PLAYING` | Playing |
| `BGC_MEDIA_STATUS_PAUSED` | Paused |
| `BGC_MEDIA_STATUS_ENDED` | Ended |


## SDL access

`sdl_interop.h` gives access to the window, to the object that draws into it and to images in memory. `bgdcore.h` does
not include it: add `#include <bgdcore/sdl_interop.h>`.

| Name | Meaning |
|---|---|
| `bgc_surface` | Image in memory. Fields: `w`, `h` (size), `pitch` (bytes per row), `pixels` (the pixels) |
| `bgc_window` | The window |
| `bgc_renderer` | The object that draws into the window |
| `bgc_renderer_info` | Information of the drawing object |
| `bgc_pixel_format` | Format of the pixels |
| `bgc_rwops` | A file as the image and sound libraries read it |
| `bgc_filter` | Scaling filter (SDL_gpu backend only) |
| `BGC_FILTER_NEAREST` | No smoothing |
| `BGC_FILTER_LINEAR` | Smoothing |
| `BGC_FILTER_LINEAR_MIPMAP` | Smoothing with mipmaps |
| `bgc_texture` | A graphic as a texture, in video memory (field `tex` of `bgc_graph`) |
| `BGC_PIXELFORMAT_RGBA8888`, `BGC_PIXELFORMAT_ARGB8888` | Pixel formats of the engine (field `format` of `bgc_pixel_format`): with SDL_gpu and with SDL_Renderer |
| `BGC_RENDERER_SOFTWARE`, `BGC_RENDERER_ACCELERATED`, `BGC_RENDERER_PRESENTVSYNC`, `BGC_RENDERER_TARGETTEXTURE` | Bits of the field `flags` of `bgc_renderer_info`: software, accelerated, synchronized with the display, can draw into textures |

```c
extern bgc_window * bgc_gfx_gWindow;
extern bgc_renderer * bgc_gfx_gRenderer;
extern bgc_renderer_info bgc_gfx_gRendererInfo;
extern bgc_pixel_format * bgc_gfx_gPixelFormat;
bgc_pixel_format * bgc_gfx_get_system_pixel_format(void);
extern bgc_filter bgc_gfx_filter_mode;
```

| Name | What it does |
|---|---|
| `bgc_gfx_gWindow` | Variable: the window (`bgc_window`) |
| `bgc_gfx_gRenderer` | Variable: the object that draws into the window (`bgc_renderer`) |
| `bgc_gfx_gRendererInfo` | Variable: the information of that object (`bgc_renderer_info`) |
| `bgc_gfx_gPixelFormat` | Variable: the pixel format of graphics (`bgc_pixel_format`) |
| `bgc_gfx_get_system_pixel_format` | Returns that format, creating it if needed |
| `bgc_gfx_filter_mode` | Variable: filter used when scaling, nearest (default) or linear |

`bgc_file_rwops` wraps an open file in a `bgc_rwops`; closing it closes the file. `bgc_gfx_bitmap_new` creates a graph
from a copy of a surface, or an empty one of the size given. `bgc_gfx_thr_set_shadow_surface` makes the video player also
write each frame into a surface.

```c
bgc_rwops *bgc_file_rwops(bgc_file *fp);
bgc_graph * bgc_gfx_bitmap_new(int64_t code, int64_t width, int64_t height, bgc_surface * surface);
void bgc_gfx_thr_set_shadow_surface(bgc_thr_id *ctx, bgc_surface *shadow);
```

| Name | What it does |
|---|---|
| `bgc_file_rwops` | Wraps an open file into a `bgc_rwops`; closing it closes the file |
| `bgc_gfx_bitmap_new` | New graphic of that size, or with a copy of a surface (`bgc_surface`, an image in memory) |
| `bgc_gfx_thr_set_shadow_surface` | The player also writes every frame into that surface |

```c
bgc_surface * bgc_surface_new(int64_t width, int64_t height);
void bgc_surface_free(bgc_surface * surface);
uint32_t bgc_surface_map_rgba(const bgc_surface * surface, uint8_t r, uint8_t g, uint8_t b, uint8_t a);
int bgc_rwops_close(bgc_rwops *rw);
```

| Name | What it does |
|---|---|
| `bgc_surface_new` | Empty surface of that size, with the pixel format of the engine. `NULL` on failure |
| `bgc_surface_free` | Releases a surface |
| `bgc_surface_map_rgba` | Pixel value of that colour in that surface, to store it in `pixels` |
| `bgc_rwops_close` | Closes a `bgc_rwops`, and with it the file. 0 if done, negative on error |

```c
#include <stdio.h>
#include <bgdcore/bgdcore.h>
#include <bgdcore/sdl_interop.h>

int main( int argc, char ** argv ) {
    bgc_config cfg = { .struct_size = sizeof cfg, .flags = BGC_INIT_PLATFORM };
    bgc_init( &cfg );
    bgc_surface * s = bgc_surface_new( 4, 2 );
    uint32_t * first = ( uint32_t * ) s->pixels;
    first[0] = bgc_surface_map_rgba( s, 255, 0, 0, 255 );    /* the first pixel, in red */
    bgc_graph * g = bgc_gfx_bitmap_new( 0, 0, 0, s );
    bgc_surface_free( s );
    printf( "%d %d\n", (int) g->width, (int) g->height );    /* 4 2 */
    bgc_shutdown();
    return 0;
}
```
