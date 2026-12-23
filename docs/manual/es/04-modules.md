# Módulos propios

Un módulo propio añade a BGDScript funciones escritas en C. Sirve para usar una biblioteca externa o para hacer en C una parte del programa.

## Qué hay que escribir

El programa interpretado y el nativo llegan a tu código por caminos distintos, así que el módulo tiene dos partes:

| Parte | Archivo | La usa |
|---|---|---|
| Tu código, en C corriente | `hello.c`, `hello.h` | las dos |
| El módulo | `libmod_hello.c`, que se compila como `libmod3_hello.so` (`.dll` en Windows) | `bgd3i` |
| El manifiesto | `libmod_hello.bgdn` | `bgd3c -t c` |

El programa escribe `import "libmod_hello";`. El nombre del `import` es el lógico: el archivo que se carga es `libmod3_hello`.

## Un módulo mínimo

### 1. Tu código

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

### 2. El módulo para bgd3i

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

Todas las funciones exportadas tienen la misma forma: reciben el proceso que llama (`my`) y los argumentos en `params`, y devuelven un `int64_t`.

Cada línea `FUNC` de la tabla dice el nombre en BGDScript (en mayúsculas), una letra por parámetro (`I` entero, `D` `double`, `S` *string*; `""` sin parámetros), el tipo que devuelve y la función de C.

Una *string* llega como un número: `string_get` da su texto y `string_discard` la libera cuando ya no se usa. Para devolver una se usa `string_new`.

Un `double` viaja dentro de un `int64_t`, sin convertir: para leer un argumento, `*(double *) &params[i]`, y para devolverlo, lo mismo con el resultado.

### 3. El manifiesto para código nativo

`libmod_hello.bgdn`:

```
@source     hello.c        # se compila con el programa
@includedir .
@include    "hello.h"

HELLO_ADD      II : hello_add( $0, $1 )
HELLO_LENGTH   S  : hello_length( $s0 )
```

Las líneas que empiezan con `@` dicen qué hace falta para compilar. Las demás dicen en qué expresión de C se convierte cada llamada.

### 4. El programa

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

### 5. Compilar y ejecutar

`ROOT` es el árbol de BGD3 y `BIN` la carpeta donde está `bgd3c`.

Interpretado:

```sh
ROOT=$HOME/BennuGD3
BIN=$ROOT/build/linux-gnu/bin
export LD_LIBRARY_PATH=.:$BIN

gcc -O2 -fPIC -shared -DUSE_SDL2_GPU=1 -I$ROOT/bgdapps/include -I$ROOT/bgdapps/bgdrtm \
    -I$ROOT/bgdcore/include -I. libmod_hello.c hello.c -L$BIN -lbgd3rtm -o libmod3_hello.so

$BIN/bgd3c demo.prg -o demo.dcb3
$BIN/bgd3i demo.dcb3
```

Nativo:

```sh
$BIN/bgd3c -t c --project project demo.prg
cmake -S project -B project/build && cmake --build project/build
./project/build/demo
```

Las dos formas escriben:

```
5
4
```

## El manifiesto en detalle

### Funciones

Cada una se describe como `NOMBRE FIRMA : expresión en C`. La firma es la de la tabla `FUNC`, con `-` cuando no hay parámetros.

| En la expresión | Significa |
|---|---|
| `$0`, `$1`... | los argumentos |
| `$s0` | un argumento *string*, como `const char *` |
| `me` | el proceso que llama |
| `$glo(nombre)`, `$loc(nombre)` | dónde está una variable global o local del módulo |

Si una expresión no basta, se escribe una función auxiliar entre `@helper nombre` y `@end`.

### Compilación

| Directiva | Para qué |
|---|---|
| `@source f.c` | compilar `f.c` junto con el programa |
| `@includedir d` | carpeta de cabeceras |
| `@include <cab.h>` | cabecera que incluye el C generado |
| `@libdir d` | carpeta de bibliotecas |
| `@lib x`, `@staticlib f.a` | enlazar una biblioteca |
| `@define N=V` | definir un macro |
| `@cflags`, `@ldflags` | opciones del compilador y del enlazador |
| `@pkgconfig nombre` | opciones que da `pkg-config` |
| `@framework X`, `@frameworkdir d` | *frameworks* de macOS |

Las rutas relativas parten de la carpeta del `.bgdn`, que también puede escribirse como `${DIR}`.

Una directiva puede limitarse a unas plataformas: `@lib[unix] m`, `@libdir[!windows] extlib/lib`, `@lib[linux,android] x`. Las plataformas son `linux`, `windows`, `macos`, `ios`, `android`, `switch`, `ps3` y `bsd`, y `unix` agrupa las de tipo Unix.

### La vida del módulo

Un módulo que necesite preparar o liberar algo pone el código C entre una de estas líneas y `@end`: `@init` (arranque del programa), `@fini` (final), `@oncreate` y `@ondestroy` (se crea o se destruye un proceso), `@onexec` (un proceso se ejecuta). `@hook prioridad expresión()` llama a una función una vez por *frame*.

Los argumentos van de `$0` a `$99`. Una función que devuelve una *string* devuelve `bgdn_str_dup( texto )`. Una función del módulo sin línea en el manifiesto detiene la compilación, que muestra su nombre y su firma. Los programas nativos no tienen depurador.

### Dónde se busca

Para cada `import`, `bgd3c` busca `nombre.bgdn`, `nombre/nombre.bgdn` y `nombre.wrap.bgdn` en la carpeta del programa, en las indicadas con `-i`, y en las de `BGDN_PATH` (separadas por `:`). Sin `BGDN_PATH`, en la carpeta `bgdn` que hay junto a `bgd3c`.

## Variables del módulo

Un módulo puede declarar variables globales y locales que el programa usa como las demás. Las declara en una cabecera de exportaciones y el intérprete las encuentra por su nombre:

```c
char * __bgdexport( libmod_vec2, globals_def ) = "STRUCT vec2_info\n INT calls = 0;\n END\n";
char * __bgdexport( libmod_vec2, locals_def )  = "INT vec2_hits = 0;\n";

DLVARFIXUP __bgdexport( libmod_vec2, globals_fixup )[] = { { "vec2_info.calls", NULL, -1, -1 }, { NULL, NULL, -1, -1 } };
DLVARFIXUP __bgdexport( libmod_vec2, locals_fixup )[]  = { { "vec2_hits", NULL, -1, -1 }, { NULL, NULL, -1, -1 } };
```

En el módulo se usan con `GLOINT64( libmod_vec2, 0 )` y `LOCINT64( libmod_vec2, my, 0 )` (cabecera `dlvaracc.h`), donde el número es la posición en la tabla *fixup*. En el manifiesto, una función auxiliar llega a ellas con `$glo()` y `$loc()`:

```
VEC2_HIT  -  : bgdn_vec2_hit( me )

@helper bgdn_vec2_hit
static inline int64_t bgdn_vec2_hit( bgc_instance * proc ) {
    *( int64_t * )( bgdn_glo + $glo(vec2_info.calls) ) += 1;
    return *( int64_t * )( ( uint8_t * )( proc )->h + $loc(vec2_hits) ) += 1;
}
@end
```

## Con una biblioteca externa

El ejemplo de `examples/24-user-module/` es un módulo que usa una biblioteca propia (`extlib/`). El manifiesto la añade con `@includedir extlib/include`, `@libdir extlib/lib` y `@lib mini`. Se compila desde esa carpeta:

```sh
ROOT=../..
BIN=$ROOT/build/linux-gnu/bin
export LD_LIBRARY_PATH=.:$BIN

mkdir -p extlib/lib                                          # la biblioteca externa
gcc -O2 -fPIC -Iextlib/include -c extlib/src/mini.c -o extlib/lib/mini.o
ar rcs extlib/lib/libmini.a extlib/lib/mini.o

gcc -O2 -fPIC -shared -DUSE_SDL2_GPU=1 -I$ROOT/bgdapps/include -I$ROOT/bgdapps/bgdrtm -I$ROOT/bgdcore/include \
    -I. -Iextlib/include libmod_vec2.c vec2.c -Lextlib/lib -lmini -L$BIN -lbgd3rtm -lm -o libmod3_vec2.so

$BIN/bgd3c vec2_demo.prg -o vec2_demo.dcb3 && $BIN/bgd3i vec2_demo.dcb3
$BIN/bgd3c -t c --project project vec2_demo.prg
cmake -S project -B project/build && cmake --build project/build && ./project/build/vec2_demo
```
