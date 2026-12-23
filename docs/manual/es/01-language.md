# 1. El lenguaje BGDScript

Un programa BGDScript es un archivo de texto `.prg`. `bgd3c game.prg` lo compila a `game.dcb3`; `bgd3i game.dcb3` lo ejecuta.

```bgd
import "libmod_misc";

global
    int score;
end

process counter(int limit)
begin
    while (score < limit)
        score++;
        frame;
    end
end

begin
    counter(3);
    while (exists(type counter)) frame; end
    say("score " + score);      // score 3
end
```

## 1.1 Reglas léxicas

- Las palabras reservadas y los identificadores no distinguen mayúsculas de minúsculas.
- Las sentencias terminan en `;`.
- Comentarios: `// hasta el final de la línea` y `/* bloque */`.
- Las cadenas van entre comillas `"dobles"` o `'simples'`. Los escapes como `\n` funcionan.

| Número | Forma |
|---|---|
| Decimal | `255`, `3.5` |
| Hexadecimal | `0xFF`, `0FFh` |
| Binario | `1010b` |
| Octal | `17o` |

## 1.2 Estructura de un programa

```
program name;            // opcional
import "libmod_misc";    // módulos que aportan funciones, constantes y variables
const ... end
type name ... end
global ... end           // compartidas por todos los procesos
local ... end            // cada proceso tiene su copia, visible para los demás
private ... end          // variables privadas del proceso principal
begin                    // proceso principal
end
process name(...) ... begin ... end
function name(...) ... begin ... end
```

## 1.3 Tipos

| Tipo | Tamaño en bytes |
|---|---|
| `byte`, `int8`, `char` | 1 |
| `short`, `int16`, `word`, `uint16` | 2 |
| `int32`, `dword`, `uint32` | 4 |
| `int`, `int64`, `uint64` | 8 |
| `float` | 4 |
| `double` | 8 |
| `string` | texto de cualquier longitud, gestionado por el motor |

`signed` y `unsigned` pueden preceder a un tipo entero. **`int` tiene 64 bits.** Los enteros dan la vuelta: un `byte` que vale 255 pasa a 0 tras `++`.

Una conversión se escribe `(tipo) valor`. Convertir un número con decimales a entero descarta los decimales.

Una cadena usada como número se convierte: `"7"` da 7. No hay tipo carácter: `'H'` también es una cadena y da 0; usa `asc("H")`. El compilador avisa cuando un literal no es un número.

Como en C, `.`, `[]`, `++` y `--` tienen más prioridad que una conversión: `(int) one.a` convierte el campo. Para aplicarlos al valor convertido, usa paréntesis: `((node pointer) p).next`. El compilador avisa cuando a una conversión le sigue uno de ellos sin paréntesis.

```bgd
int i; float f;
f = 3.9;
i = f;                 // 3
i = (int) "12";        // 12
```

`sizeof(tipo_o_variable)` devuelve un tamaño en bytes.

### Declaraciones

```bgd
int a, b = 5;
int list[3] = 10, 20, 30, 40;    // índices 0..3: el número es el último índice
int grid[1][2];                  // 2 x 3 elementos
char name[15];                   // texto de tamaño fijo
int * p;                         // puntero; también vale "int pointer p"
void * q;                        // puntero sin tipo concreto; también vale "void pointer q"
```

Una variable también puede declararse en medio de un bloque y en la cabecera de un `for`: `for (int i = 0; i < 10; i++) ... end`.

### Constantes

```bgd
const
    MAX = 4;
    TITLE = "Demo";
end
```

### Estructuras y tipos propios

```bgd
struct enemy[2]        // tres elementos
    int hp = 3;        // valor inicial en todos los elementos
    string name;
end

type point
    float x, y;
end

global
    point origin;
end
```

Los campos se leen con `.`: `enemy[1].name`, `origin.x`. Un tipo no puede declarar un campo que apunte a sí mismo.

### Punteros

```bgd
p = &list[0];          // dirección de
p = p + 2;             // avanza dos elementos
say(*p);               // 30
say(p[1]);             // 40

p = alloc(4 * sizeof(int));    // libmod_misc
free(p);
```

Un puntero a una estructura accede a sus campos con `.`: `ptr.x` es lo mismo que `(*ptr).x`. Los parámetros se pasan por valor; pasa un puntero para que una función cambie una variable.

Un `void *` guarda cualquier dirección, como las que devuelven `path_new` o `shader_create`: cualquier otro puntero puede asignarse a él y desde él sin conversión. No se puede leer ni mover (`*q`, `q[0]`, `q + 1`, `q++`); conviértelo antes: `((int *) q)[0]`. `void` solo vale como puntero: no hay variables, parámetros ni valores de retorno `void`.

### Cadenas

`+` concatena. Un número sumado a una cadena se convierte en texto: `"a" + 1 + 2` es `"a12"`, `(1 + 2) + "a"` es `"3a"`. Las comparaciones distinguen mayúsculas de minúsculas.

## 1.4 Expresiones

Operadores, de mayor a menor prioridad. Los de una misma fila se aplican de izquierda a derecha.

| Operadores | Significado |
|---|---|
| `()` `[]` `.` | llamada, índice, campo |
| `++` `--` `-` `not` `!` `bnot` `~` `*` `&` `(tipo)` | unarios |
| `*` `/` `%` | multiplicar, dividir, resto |
| `+` `-` | sumar, restar, concatenar |
| `<<` `>>` | desplazamiento |
| `<` `>` `<=` `>=` | orden (también valen `=<` y `=>`) |
| `==` `!=` `<>` | igualdad |
| `&` `band` | y bit a bit |
| `^` `bxor` | o exclusivo bit a bit |
| `\|` `bor` | o bit a bit |
| `and` `&&` | y lógico |
| `xor` `^^` | o exclusivo lógico |
| `or` `\|\|` | o lógico |
| `? :` | condicional |
| `=` `+=` `-=` `*=` `/=` `%=` `&=` `\|=` `^=` `<<=` `>>=` | asignación |

- `1 << 2 + 1` es `8`.
- `6 & 3 == 3` es `6 & (3 == 3)`, es decir, `0`. Usa paréntesis.
- La división de dos enteros es entera: `7 / 2` es `3`; `7 / 2.0` es `3.5`.
- `and` y `or` no evalúan el lado derecho cuando el izquierdo ya decide el resultado.
- `=` asigna; `==` compara.

## 1.5 Control de flujo

```bgd
if (i == 0)
    ...
elseif (i == 3)
    ...
else
    ...
end

while (i < 3) ... end

repeat ... until (i == 0)          // se ejecuta al menos una vez

loop ... end                       // hasta un break

for (i = 0; i < 4; i++) ... end

from i = 10 to 1 step -3; ... end  // 10, 7, 4, 1
from i = 3 to 1; ... end           // 3, 2, 1: con límites constantes, ellos marcan el sentido

switch (i)
    case 1, 2: ... end             // cada case tiene su propio "end"
    case 3..5: ... end
    default:   ... end
end
```

`break` sale de un bucle y `continue` pasa a la siguiente vuelta. `switch` también funciona con cadenas, incluidos rangos como `"a".."c"`. Un `case` no continúa en el siguiente. El `step` de `from` debe ser constante; si los dos límites no son constantes y no hay `step`, cuenta hacia arriba.

### Etiquetas

```bgd
    call sub;          // ejecuta desde la etiqueta hasta "return"
    jmp done;          // salta
sub:                   // una etiqueta empieza en la primera columna
    say("sub");
    return;
done:
```

## 1.6 Procesos y funciones

Un **proceso** es un fragmento de código que se ejecuta a la vez que los demás. Cada llamada crea una instancia nueva y devuelve su identificador. La instancia nueva se ejecuta de inmediato, hasta su primer `frame` o hasta que termina; entonces continúa el que la llamó. A partir de ahí, cada proceso vivo se ejecuta una vez por *frame*.

Una **función** se ejecuta hasta el final y devuelve un valor al que la llamó.

```bgd
function int add(int a, int b = 5)     // b es opcional, ver Parámetros
begin
    return a + b;
end

declare function int later(int v)      // permite usar una función antes de definirla
end

process worker(int n)
public
    int score;                         // otros procesos pueden leerla
end
private
    int i;                             // solo este proceso
end
begin
    for (i = 0; i < n; i++)
        score += 10;
        frame;                         // espera al siguiente frame
    end
onexit
    say("done " + score);              // se ejecuta al terminar el proceso
end
```

- `frame;` acaba el turno de este proceso. `frame(200);` lo ejecuta cada dos *frames*; `frame(50);`, dos veces por *frame*. `yield` es lo mismo que `frame`.
- `return;` termina el proceso; `return valor;` devuelve un valor.
- Las sentencias que siguen a `onexit` se ejecutan cuando el proceso termina.

### Parámetros

Un parámetro es una variable privada que empieza con el argumento de la llamada. Un parámetro sin tipo toma el del anterior; el primero es un `int`.

Un parámetro con `= valor` es opcional, y ese valor se usa cuando la llamada omite el argumento:

```bgd
import "libmod_misc";

declare process shot(int x, int speed = 8)     // hace falta: las llamadas van antes de la definición
end

begin
    shot(10);              // speed vale 8
    shot(10, 20);          // speed vale 20
end

process shot(int x, int speed)
begin
    say(x + " " + speed);
end
```

- El valor debe ser constante.
- Después del primer parámetro opcional, todos los siguientes deben serlo.
- Para omitir argumentos, la llamada debe ir después de la definición o de un `declare` con los valores.

Un parámetro puede llamarse como una variable `local` o `public`. El argumento se guarda entonces en esa variable, sustituye a su valor inicial y el parámetro toma su tipo:

```bgd
import "libmod_misc";

process ship(energy, name = "none")
public
    int energy = 100;
    string name;
end
begin
    frame;
end

begin
    ship s;
    s = ship(50);
    say(s.energy + " " + s.name);       // 50 none
    signal(s, s_kill);
end
```

### Acceder a otro proceso

```bgd
worker w;              // identificador de tipo "worker": sus variables públicas son visibles
w = worker(3);
say(w.score);
```

Leer una variable de un proceso que ya no existe es un error de ejecución; compruébalo antes con `exists(w)`.

Todos los procesos tienen estas variables predefinidas: `id`, `father`, `son`, `bigbro`, `smallbro` (identificadores, solo lectura), `priority` y `reserved` (estado del motor, incluido `reserved.process_type`). Los módulos añaden más, como `x`, `y` y `graph` de `libmod_gfx`.

`type nombre` es el tipo de un proceso y sirve para buscar instancias: `exists(type worker)`, `get_id(type worker)`, `signal(type worker, s_kill)`.

### Clone

```bgd
clone
    // este bloque solo lo ejecuta la copia nueva
end
// el original continúa antes por aquí
```

## 1.7 Ámbito de las variables

| Clase | Se declara en | Copias | Quién puede usarla |
|---|---|---|---|
| global | `global ... end`, o una declaración fuera de todo bloque | una | todos los procesos |
| local | `local ... end`, a nivel de programa | una por proceso, incluido el principal | su dueño por el nombre; los demás como `id.nombre` |
| public | `public ... end`, en un proceso | una por instancia de ese proceso | su dueño por el nombre; los demás mediante un identificador con tipo |
| private | `private ... end`, o una declaración dentro del código | una por instancia | solo su dueño |

Las variables sin valor inicial empiezan en 0, o como cadena vacía.

```bgd
import "libmod_misc";

global
    int total;                  // una para todo el programa
end

local
    int energy = 100;           // cada proceso tiene la suya
end

process worker()
public
    int score = 3;              // solo la tienen los workers
end
private
    int steps;                  // solo la ve esta instancia
end
begin
    energy -= 10;               // su propia copia
    total++;
    loop frame; end
end

begin
    worker a; worker b;         // identificadores con tipo
    a = worker();
    b = worker();
    say(total);                 // 2
    say(a.energy);              // 90
    say(energy);                // 100: la copia del proceso principal
    a.energy = 1;
    say(b.energy);              // 90
    say(a.score);               // 3
    signal(type worker, s_kill);
end
```

- **local o public:** una `local` existe en todos los procesos y se alcanza desde un identificador `int` cualquiera. Una `public` solo existe en los procesos que la declaran, así que el identificador debe tener el tipo de ese proceso.
- Un bloque `local ... end` dentro de un proceso funciona como `public ... end`.
- El bloque `private ... end` a nivel de programa pertenece al proceso principal. Los demás no lo ven.
- Una variable `private` o `public` puede llamarse como una global, y la oculta dentro de ese proceso. No se admite otra repetición: un nombre no puede ser a la vez global y local, ni local y private o public.
- Una variable declarada dentro del código es privada y solo se ve hasta el `end` de su bloque; en la cabecera de un `for`, solo dentro del bucle.
- Una declaración debe ir antes del código que la usa. Para leer una variable pública de un proceso, define antes ese proceso.
- Las funciones también tienen variables privadas, que vuelven a empezar en cada llamada.

## 1.8 Errores de ejecución

`onerror` añade un bloque que se ejecuta cuando el proceso sufre un error de ejecución. `on exit jmp etiqueta;` y `on error jmp etiqueta;` fijan manejadores. Dentro de uno, `ignore;` continúa tras la sentencia que falló y `terminate;` termina el proceso. `on error ignore;`, `on error terminate;`, `on error exit;` y `on error default;` eligen la acción sin manejador.

## 1.9 Preprocesador

```bgd
#define SQ(x) ((x)*(x))          // sin espacio antes de "("
#define DEBUG_BUILD

#ifdef DEBUG_BUILD
    ...
#else
    ...
#endif

#if 2 > 1
    ...
#endif

#undef SQ
#include "other.prg"
```

`__FILE__` y `__LINE__` dan la posición actual. Un `\` al final de una línea continúa un `#define`.
