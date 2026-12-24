# 2. Reference: time, output and system

In BGDScript these functions come from `libmod_misc`. In C they are in `<bgdcore/timer.h>`, `<bgdcore/timefmt.h>`, `<bgdcore/paths.h>` and `<bgdcore/rterror.h>`; where BGD3 has no function, use the C library.

| Function | What it does |
|---|---|
| [`say`](#say) | Write a line |
| [`get_timer`, `timer`](#get_timer-timer) | Measure time |
| [`time`, `ftime`](#time-ftime) | Date and hour |
| [`getenv`](#getenv) | Environment variable |
| [`get_pref_language`](#get_pref_language) | Language of the user |
| [`exec`](#exec) | Run another program |
| [`error_code`, `error_message`](#error_code-error_message) | Last runtime error |

`exit` is described with the [processes](02-processes.md#exit).

## say

```
BGDScript   say(string s)                         C   puts(s)
            say_fast(string s)                        puts(s)
```

Writes `s` and a line break to standard output (on Android, to the log). `say` sends it at once; `say_fast` leaves it in the buffer, which is faster for many lines but can be lost if the program crashes.

```bgd
say("hello " + 5);                        // hello 5
```

```c
printf("hello %d\n", 5);                  // hello 5
```

## get_timer, timer

```
BGDScript   qword get_timer()                     C   int64_t bgc_ticks(void);
            qword uptime()                            int64_t bgc_ticks(void);
            int timer[0..9]                           int64_t bgc_timers[BGC_MAX_TIMERS];
```

`get_timer` and `uptime` return the milliseconds since the program started.

`timer` is an array of 10 global counters in **hundredths of a second**. They advance once per frame, can be written (for example set to 0) and stop during [`pause`](02-processes.md#pause-resume).

```bgd
timer[0] = 0;
while (timer[0] < 20)
    frame;
end
say(timer[0] >= 20);                      // 1
```

```c
int64_t start = bgc_ticks();
while (bgc_ticks() - start < 200) { }
printf("%d\n", bgc_ticks() - start >= 200);    // 1
```

In a C program the counters of `bgc_timers` advance at each completed frame when the core is initialized with `BGC_INIT_PLATFORM`.

## time, ftime

```
BGDScript   qword time()
C           time(NULL)

BGDScript   string ftime(string format, qword time)
C           size_t bgc_format_time(char *buf, size_t size, const char *format, int64_t time);
```

`time` returns the seconds since 1970. `ftime` writes a time, in local hour, with the codes of the C function `strftime`, such as `%d`, `%m`, `%Y`, `%H`, `%M` and `%S`. The result has at most 127 characters.

```bgd
say(ftime("%Y-%m-%d", 86400 * 200 + 43200));    // 1970-07-20
```

```c
char date[32];
bgc_format_time(date, sizeof(date), "%Y-%m-%d", 86400 * 200 + 43200);
puts(date);                               // 1970-07-20
```

## getenv

```
BGDScript   string getenv(string name)
C           char *getenv(const char *name);
```

Returns the value of an environment variable, or `""` (`NULL` in C) if it does not exist.

```bgd
say("[" + getenv("NO_SUCH_VARIABLE") + "]");    // []
```

```c
printf("%d\n", getenv("NO_SUCH_VARIABLE") == NULL);    // 1
```

## get_pref_language

```
BGDScript   string get_pref_language()
C           char *bgc_system_preferred_language(void);
```

Returns the short code of the preferred language of the user, such as `es` or `en`, or `""` (`NULL` in C) if unknown. In C release it with `free`.

```bgd
string language = get_pref_language();
if (language == "es")
    say("Hola");
else
    say("Hello");
end
```

```c
char *language = bgc_system_preferred_language();
puts(language && !strcmp(language, "es") ? "Hola" : "Hello");
free(language);
```

## exec

```
BGDScript   int exec(int mode, string program, int argc, string pointer argv)
C           no BGD3 function: use the functions of the platform
```

Runs a program, searched in the `PATH`, with `argc` arguments from `argv`. With `_P_WAIT` (BGDScript) / `BGC_P_WAIT` (C) it waits and returns the exit code; with `_P_NOWAIT` (BGDScript) / `BGC_P_NOWAIT` (C) it returns at once, with the process number on Unix. Returns -1 if it cannot be launched. It is not available on Switch or PS3.

```bgd
string args[1];
args[0] = "-c";
args[1] = "exit 3";
say(exec(_P_WAIT, "sh", 2, &args));       // 3
```

```c
/* POSIX */
int code = system("sh -c 'exit 3'");
printf("%d\n", code >> 8);                // 3
```

## error_code, error_message

```
BGDScript   int error_code()                      C   int64_t bgc_rt_error_code(void);
            string error_message()                    const char *bgc_rt_error_message(void);
```

Information about the last runtime error, to be used in an [error handler](01-language.md#18-runtime-errors).

`error_message` returns `ERROR: Runtime error in PROCESS(id) - text`, with no newline at the end, the same in the interpreter and in the native program. If there has been no error it returns an empty string.

| Code (BGDScript) | C | Error |
|---|---|---|
| `ERR_NONE` (0) | `BGC_ERR_NONE` | none |
| `ERR_DIV_ZERO` (1) | `BGC_ERR_DIV_ZERO` | division by zero |
| `ERR_NO_PROCESS` (2) | `BGC_ERR_NO_PROCESS` | the process does not exist |
| `ERR_UNKNOWN` (3) | `BGC_ERR_UNKNOWN` | unknown function, process or type |
| `ERR_STACK` (4) | `BGC_ERR_STACK` | stack overflow |
| `ERR_OTHER` (5) | `BGC_ERR_OTHER` | any other |
| `ERR_NULL_POINTER` (6) | `BGC_ERR_NULL_POINTER` | read or write through a null pointer |

`ERR_NULL_POINTER` (BGDScript) / `BGC_ERR_NULL_POINTER` (C) is raised by BGDScript programs, on every platform, when they
read or write through a null pointer: read, write, compound assignment, `++` and `--`, `p[n]`, `p.field`, strings, fixed-size
strings and struct and array copies. It is handled by the handler of the process that does the access; in the interpreter,
without a handler the program ends with the message of the error. The native program only checks it in programs that use
`ONERROR`; in the others the program crashes.

Not detected, and the program may crash: a null pointer passed to a function of a module, a negative offset (`p[-1]`) or one
of 64 KiB or more, and any other invalid address.
handled by the handler of the process that does the access; without one the program crashes too. Other invalid addresses are never caught.

In C these functions report the errors raised by BGD3 modules. Errors of your own code, such as a division by zero, are not caught.

```bgd
int zero = 0;
on error jmp failed;
say(1 / zero);
return;
failed:
    say(error_code() == ERR_DIV_ZERO);    // 1
    ignore;
```

```c
printf("%d\n", bgc_rt_error_code() == BGC_ERR_NONE);    // 1
```

## Example

```bgd
import "libmod_misc";

private
    int start;
end

begin
    start = get_timer();
    while (get_timer() - start < 100)
        frame;
    end
    say("elapsed " + (get_timer() - start >= 100));
    say("year " + ftime("%Y", 0 + 86400 * 200));
end
```

The same program in C:

```c
#include <stdio.h>
#include <bgdcore/bgdcore.h>
#include <bgdcore/timer.h>
#include <bgdcore/timefmt.h>

int main(void) {
    int64_t start = bgc_ticks();
    char year[8];

    while (bgc_ticks() - start < 100) { }
    printf("elapsed %d\n", bgc_ticks() - start >= 100);
    bgc_format_time(year, sizeof(year), "%Y", 86400 * 200);
    printf("year %s\n", year);
    return 0;
}
```
