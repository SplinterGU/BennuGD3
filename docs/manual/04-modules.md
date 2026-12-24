# Modules of your own

A module of your own adds BGDScript functions written in C. Use one to call an external library, or to write part of a program in C.

## What you write

The interpreted and the native program reach your code by different ways, so the module has two parts:

| Part | File | Used by |
|---|---|---|
| Your code, plain C | `hello.c`, `hello.h` | both |
| The module | `libmod_hello.c`, built as `libmod3_hello.so` (`.dll` on Windows) | `bgd3i` |
| The manifest | `libmod_hello.bgdn` | `bgd3c -t c` |

The program says `import "libmod_hello";`. The name in `import` is the logical one: the file loaded is `libmod3_hello`.

## A minimal module

### 1. Your code

`hello.h`:

```c
#include <stdint.h>

int64_t hello_add( int64_t a, int64_t b );
int64_t hello_length( const char * s );
```

`hello.c`:

```c
#include <stdio.h>
#include "hello.h"

int64_t hello_add( int64_t a, int64_t b ) { return a + b; }
int64_t hello_length( const char * s ) { int64_t n = 0; while ( s[n] ) n++; return n; }
```

### 2. The module for bgd3i

`libmod_hello.c`:

```c
#include "bgddl.h"
#include "xstrings.h"
#include "hello.h"

BGD_ABI_EXPORT_COMPATIBLE

static int64_t mod_add( INSTANCE * my, int64_t * params ) {
    return hello_add( params[0], params[1] );
}

static int64_t mod_length( INSTANCE * my, int64_t * params ) {
    const char * s = ( const char * ) string_get( params[0] );
    int64_t n = hello_length( s ? s : "" );
    string_discard( params[0] );
    return n;
}

DLSYSFUNCS __bgdexport( libmod_hello, functions_exports )[] = {
    FUNC( "HELLO_ADD"   , "II", TYPE_INT, mod_add    ),
    FUNC( "HELLO_LENGTH", "S" , TYPE_INT, mod_length ),
    FUNC( 0             , 0   , 0       , 0          )
};
```

Every exported function has the same shape: it receives the calling process (`my`) and the arguments in `params`, and returns an `int64_t`.

Each `FUNC` line of the table gives the name in BGDScript (in capitals), one letter per parameter (`I` integer, `D` `double`, `S` string; `""` for none), the type returned and the C function.

A string arrives as a number: `string_get` gives its text and `string_discard` releases it once used. To return one, use `string_new`.

A `double` travels inside an `int64_t`, not converted: read an argument with `*(double *) &params[i]`, and return a result the same way.

A `float` (letter `F`) takes only 4 of the 8 bytes. To read or return one, **always** use the `_STACK_FPTR` macro, which picks the right 4 bytes on each platform:

```c
#include "arrange.h"   /* in bgdapps/include, like bgddl.h */

static int64_t mod_twice( INSTANCE * my, int64_t * params ) {
    float x = *_STACK_FPTR( float, &params[0] );   /* read a float */
    int64_t r = 0;
    *_STACK_FPTR( float, &r ) = x * 2.0f;          /* return a float */
    return r;
}
```

Do not use `*(float *) &params[i]`: it works on a PC, but on PlayStation 3 (big endian) it reads the other 4 bytes and the value arrives as 0. The same goes for any value narrower than 8 bytes read through a pointer; converting the number (`(int) params[i]`) is correct everywhere. This only concerns the module for `bgd3i`: in the native program the manifest passes every argument already with its C type.

### 3. The manifest for native code

`libmod_hello.bgdn`:

```
@source     hello.c        # compiled with the program
@includedir .
@include    "hello.h"

HELLO_ADD      II : hello_add( $0, $1 )
HELLO_LENGTH   S  : hello_length( $s0 )
```

The lines starting with `@` say what is needed to build. The others say which C expression each call becomes.

### 4. The program

`demo.prg`:

```bgd
import "libmod_misc";
import "libmod_hello";

process main()
begin
    say( hello_add( 2, 3 ) );
    say( hello_length( "BGD3" ) );
end
```

### 5. Build and run

`ROOT` is the BGD3 tree and `BIN` the folder with `bgd3c`.

Interpreted:

```sh
ROOT=$HOME/BennuGD3
BIN=$ROOT/build/linux-gnu/bin
export LD_LIBRARY_PATH=.:$BIN

gcc -O2 -fPIC -shared -DUSE_SDL2_GPU=1 -I$ROOT/bgdapps/include -I$ROOT/bgdapps/bgdrtm \
    -I$ROOT/bgdcore/include -I. libmod_hello.c hello.c -L$BIN -lbgd3rtm -o libmod3_hello.so

$BIN/bgd3c demo.prg -o demo.dcb3
$BIN/bgd3i demo.dcb3
```

Native:

```sh
$BIN/bgd3c -t c --project project demo.prg
cmake -S project -B project/build && cmake --build project/build
./project/build/demo
```

Both print:

```
5
4
```

## The manifest in detail

### Functions

Each one is written as `NAME SIGNATURE : C expression`. The signature is that of the `FUNC` table, with `-` for no parameters.

| In the expression | Means |
|---|---|
| `$0`, `$1`... | the arguments |
| `$s0` | a string argument, as `const char *` |
| `me` | the calling process |
| `$glo(name)`, `$loc(name)` | where a global or local variable of the module is |

When an expression is not enough, write a helper function between `@helper name` and `@end`.

### Building

| Directive | Use |
|---|---|
| `@source f.c` | build `f.c` with the program |
| `@includedir d` | folder of headers |
| `@include <h.h>` | header that the generated C includes |
| `@libdir d` | folder of libraries |
| `@lib x`, `@staticlib f.a` | link a library |
| `@define N=V` | define a macro |
| `@cflags`, `@ldflags` | options of the compiler and the linker |
| `@pkgconfig name` | the options `pkg-config` gives |
| `@framework X`, `@frameworkdir d` | macOS frameworks |

Relative paths start at the folder of the `.bgdn`, which can also be written `${DIR}`.

A directive can be limited to some platforms: `@lib[unix] m`, `@libdir[!windows] extlib/lib`, `@lib[linux,android] x`. The platforms are `linux`, `windows`, `macos`, `ios`, `android`, `switch`, `ps3` and `bsd`, and `unix` groups the Unix-like ones.

### Life of the module

A module that needs to prepare or release something puts the C code between one of these lines and `@end`: `@init` (start of the program), `@fini` (end), `@oncreate` and `@ondestroy` (a process is created or destroyed), `@onexec` (a process runs). `@hook priority expression()` calls a function once per frame. If `@init` needs another module to be initialized already, see [Initializing another module first](#initializing-another-module-first).

The arguments go from `$0` to `$99`. A function that returns a string returns `bgdn_str_dup( text )`. A function of the module without a line in the manifest stops the compilation, which shows its name and signature. Native programs have no debugger.

### Where it is looked for

For each `import`, `bgd3c` looks for `name.bgdn`, `name/name.bgdn` and `name.wrap.bgdn` in the folder of the program, in those given with `-i`, and in those of `BGDN_PATH` (separated by `:`). Without `BGDN_PATH`, in the `bgdn` folder next to `bgd3c`.

## Module variables

A module can declare global and local variables that the program uses like any other. It declares them in a header of exports and the interpreter finds them by name:

```c
char * __bgdexport( libmod_vec2, globals_def ) = "STRUCT vec2_info\n INT calls = 0;\n END\n";
char * __bgdexport( libmod_vec2, locals_def )  = "INT vec2_hits = 0;\n";

DLVARFIXUP __bgdexport( libmod_vec2, globals_fixup )[] = { { "vec2_info.calls", NULL, -1, -1 }, { NULL, NULL, -1, -1 } };
DLVARFIXUP __bgdexport( libmod_vec2, locals_fixup )[]  = { { "vec2_hits", NULL, -1, -1 }, { NULL, NULL, -1, -1 } };
```

In the module they are used with `GLOINT64( libmod_vec2, 0 )` and `LOCINT64( libmod_vec2, my, 0 )` (header `dlvaracc.h`), where the number is the position in the fixup table. In the manifest, a helper reaches them with `$glo()` and `$loc()`:

```
VEC2_HIT  -  : bgdn_vec2_hit( me )

@helper bgdn_vec2_hit
static inline int64_t bgdn_vec2_hit( bgc_instance * proc ) {
    *( int64_t * )( bgdn_glo + $glo(vec2_info.calls) ) += 1;
    return *( int64_t * )( ( uint8_t * )( proc )->h + $loc(vec2_hits) ) += 1;
}
@end
```

## What a function of the manifest can use

The body of a function of the `.bgdn` is C code placed in the generated program. These helpers of `<bgdcore/native.h>` are
there for it:

| Helper | Use |
|---|---|
| `const char *bgdn_sg(const void *p)` | A string argument as a C string: `NULL` becomes `""` |
| `char *bgdn_str_dup(const char *a)` | The string to return, copied from a C string |
| `char *bgdn_str_take(char *m)` | The string to return, from memory obtained with `malloc` (which it frees) |
| `char *bgdn_strcat(const char *a, const char *b)` | A new string, `a` followed by `b` |
| `int bgdn_strcmp(const char *a, const char *b)` | `strcmp` that accepts `NULL` |
| `char *bgdn_itoa(int64_t n)`, `char *bgdn_utoa(uint64_t n)`, `char *bgdn_ftoa(double n)` | A number as a string, written as BGDScript writes it |
| `char *bgdn_chr2str(int64_t c)` | The string of one character |
| `char *bgdn_ptoa(int64_t p)`, `int64_t bgdn_atop(const char *s)` | A pointer as 16 hexadecimal digits, and back |
| `bgdn_use(x)`, `bgdn_discard(x)` | Keep a string that is stored somewhere, and release it |
| `void bgdn_fatal(const char *m)` | Ends the program with a run time error |
| `double bgdn_dbl(int64_t b)`, `int64_t bgdn_bits(double d)` | A `double` carried in a 64 bit integer |
| `float bgdn_f(int64_t b)`, `int64_t bgdn_fb(float f)` | A `float` carried in a 64 bit integer |
| `bgdn_i64`, `bgdn_u64`, `bgdn_i32`, `bgdn_u32`, `bgdn_i16`, `bgdn_u16` | Integer types to read and write variables of the program, which may not be aligned |

## With an external library

The example in `examples/24-user-module/` is a module that uses a library of its own (`extlib/`). The manifest adds it with `@includedir extlib/include`, `@libdir extlib/lib` and `@lib mini`. It is built from that folder:

```sh
ROOT=../..
BIN=$ROOT/build/linux-gnu/bin
export LD_LIBRARY_PATH=.:$BIN

mkdir -p extlib/lib                                          # the external library
gcc -O2 -fPIC -Iextlib/include -c extlib/src/mini.c -o extlib/lib/mini.o
ar rcs extlib/lib/libmini.a extlib/lib/mini.o

gcc -O2 -fPIC -shared -DUSE_SDL2_GPU=1 -I$ROOT/bgdapps/include -I$ROOT/bgdapps/bgdrtm -I$ROOT/bgdcore/include \
    -I. -Iextlib/include libmod_vec2.c vec2.c -Lextlib/lib -lmini -L$BIN -lbgd3rtm -lm -o libmod3_vec2.so

$BIN/bgd3c vec2_demo.prg -o vec2_demo.dcb3 && $BIN/bgd3i vec2_demo.dcb3
$BIN/bgd3c -t c --project project vec2_demo.prg
cmake -S project -B project/build && cmake --build project/build && ./project/build/vec2_demo
```

## Initializing another module first

If a module needs another one to be initialized before its own initialization, it asks the engine with `bgd_module_initialize` (in `bgdrtm.h`):

```c
void __bgdexport( libmod_hello, module_initialize )() {
    bgd_module_initialize( "libmod_gfx" );   /* the video first */
    /* own initialization */
}
```

The manifest writes it the same way, inside `@init`:

```
@init
    bgd_module_initialize("libmod_gfx");
@end
```

The requested module is initialized only once, so the order of the program's `import` lines no longer matters. It must also be declared in `modules_dependency`: without that the native program does not include it and the translation fails. The function returns -1 if the module does not exist. Finalizations run in the reverse order of the initializations.

