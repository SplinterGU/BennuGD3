# 1. The BGDScript language

A BGDScript program is a `.prg` text file. `bgd3c game.prg` compiles it to `game.dcb3`; `bgd3i game.dcb3` runs it.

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

## 1.1 Lexical rules

- Keywords and identifiers are case-insensitive.
- Statements end with `;`.
- Comments: `// to end of line` and `/* block */`.
- Strings use `"double"` or `'single'` quotes. Escapes such as `\n` work.

| Number | Form |
|---|---|
| Decimal | `255`, `3.5` |
| Hexadecimal | `0xFF`, `0FFh` |
| Binary | `1010b` |
| Octal | `17o` |

## 1.2 Program structure

```
program name;            // optional
import "libmod_misc";    // modules that provide functions, constants and variables
const ... end
type name ... end
global ... end           // shared by every process
local ... end            // every process gets its own copy, visible to the others
private ... end          // private variables of the main process
begin                    // main process
end
process name(...) ... begin ... end
function name(...) ... begin ... end
```

## 1.3 Types

| Type | Size in bytes |
|---|---|
| `byte`, `int8`, `char` | 1 |
| `short`, `int16`, `word`, `uint16` | 2 |
| `int32`, `dword`, `uint32` | 4 |
| `int`, `int64`, `uint64` | 8 |
| `float` | 4 |
| `double` | 8 |
| `string` | managed text of any length |

`signed` and `unsigned` can precede an integer type. **`int` is 64 bits.** Integer types wrap around: a `byte` holding 255 becomes 0 after `++`.

A conversion is written `(type) value`. Converting a float to an integer drops the decimals.

A string used as a number is converted: `"7"` gives 7. There is no character type: `'H'` is a string too and gives 0, so use `asc("H")`. The compiler warns when a literal is not a number.

As in C, `.`, `[]`, `++` and `--` bind tighter than a conversion: `(int) one.a` converts the field. To apply them to the converted value, use parentheses: `((node pointer) p).next`. The compiler warns when a conversion is followed by one of them without parentheses.

```bgd
int i; float f;
f = 3.9;
i = f;                 // 3
i = (int) "12";        // 12
```

`sizeof(type_or_variable)` returns a size in bytes.

### Declarations

```bgd
int a, b = 5;
int list[3] = 10, 20, 30, 40;    // indices 0..3: the number is the last index
int grid[1][2];                  // 2 x 3 elements
char name[15];                   // fixed-size text buffer
int * p;                         // pointer; "int pointer p" also works
void * q;                        // pointer to no particular type; "void pointer q" also works
```

A variable can also be declared in the middle of a block, and in a `for` header: `for (int i = 0; i < 10; i++) ... end`.

### Constants

```bgd
const
    MAX = 4;
    TITLE = "Demo";
end
```

### Structures and user types

```bgd
struct enemy[2]        // three elements
    int hp = 3;        // initial value of every element
    string name;
end

type point
    float x, y;
end

global
    point origin;
end
```

Fields are read with `.`: `enemy[1].name`, `origin.x`. A type cannot declare a field that points to itself.

### Pointers

```bgd
p = &list[0];          // address of
p = p + 2;             // advances two elements
say(*p);               // 30
say(p[1]);             // 40

p = alloc(4 * sizeof(int));    // libmod_misc
free(p);
```

A pointer to a structure reaches its fields with `.`: `ptr.x` is the same as `(*ptr).x`. Parameters are passed by value; pass a pointer to let a function change a variable.

A `void *` holds any address, such as what `path_new` or `shader_create` return: every other pointer can be assigned to it and from it without a conversion. It cannot be read or moved (`*q`, `q[0]`, `q + 1`, `q++`); convert it first: `((int *) q)[0]`. `void` is only valid as a pointer: there are no `void` variables, parameters or return values.

### Strings

`+` concatenates. A number added to a string is converted to text: `"a" + 1 + 2` is `"a12"`, `(1 + 2) + "a"` is `"3a"`. Comparisons are case-sensitive.

## 1.4 Expressions

Operators, from the ones that bind tightest to the loosest. Operators on the same row are applied left to right.

| Operators | Meaning |
|---|---|
| `()` `[]` `.` | call, index, field |
| `++` `--` `-` `not` `!` `bnot` `~` `*` `&` `(type)` | unary |
| `*` `/` `%` | multiply, divide, remainder |
| `+` `-` | add, subtract, concatenate |
| `<<` `>>` | shift |
| `<` `>` `<=` `>=` | order (`=<` and `=>` also work) |
| `==` `!=` `<>` | equality |
| `&` `band` | bitwise and |
| `^` `bxor` | bitwise exclusive or |
| `\|` `bor` | bitwise or |
| `and` `&&` | logical and |
| `xor` `^^` | logical exclusive or |
| `or` `\|\|` | logical or |
| `? :` | conditional |
| `=` `+=` `-=` `*=` `/=` `%=` `&=` `\|=` `^=` `<<=` `>>=` | assignment |

- `1 << 2 + 1` is `8`.
- `6 & 3 == 3` is `6 & (3 == 3)`, that is `0`. Use parentheses.
- Division of two integers is an integer: `7 / 2` is `3`; `7 / 2.0` is `3.5`.
- `and` and `or` skip the right side when the left side decides the result.
- `=` assigns; `==` compares.

## 1.5 Control flow

```bgd
if (i == 0)
    ...
elseif (i == 3)
    ...
else
    ...
end

while (i < 3) ... end

repeat ... until (i == 0)          // runs at least once

loop ... end                       // until break

for (i = 0; i < 4; i++) ... end

from i = 10 to 1 step -3; ... end  // 10, 7, 4, 1
from i = 3 to 1; ... end           // 3, 2, 1: constant limits set the direction

switch (i)
    case 1, 2: ... end             // each case has its own "end"
    case 3..5: ... end
    default:   ... end
end
```

`break` leaves a loop and `continue` starts its next iteration. `switch` also works with strings, including ranges such as `"a".."c"`. A `case` does not fall through to the next one. The `step` of `from` must be a constant; if the limits are not both constants and there is no `step`, it counts up.

### Labels

```bgd
    call sub;          // runs from the label until "return"
    jmp done;          // jumps
sub:                   // a label starts in the first column
    say("sub");
    return;
done:
```

## 1.6 Processes and functions

A **process** is a piece of code that runs alongside the others. Each call creates a new instance and returns its identifier. The new instance runs immediately, until its first `frame` or its end; then the caller continues. From then on, every live process runs once per frame.

A **function** runs to completion and returns a value to its caller.

```bgd
function int add(int a, int b = 5)     // b is optional, see Parameters
begin
    return a + b;
end

declare function int later(int v)      // lets a function be used before its definition
end

process worker(int n)
public
    int score;                         // readable from other processes
end
private
    int i;                             // only this process
end
begin
    for (i = 0; i < n; i++)
        score += 10;
        frame;                         // waits for the next frame
    end
onexit
    say("done " + score);              // runs when the process ends
end
```

- `frame;` ends this process's turn. `frame(200);` runs it every second frame; `frame(50);` twice per frame. `yield` is the same as `frame`.
- `return;` ends the process; `return value;` returns a value.
- The statements after `onexit` run when the process ends.

### Parameters

A parameter is a private variable that starts with the argument of the call. A parameter without a type takes the type of the one before it; the first one is an `int`.

A parameter with `= value` is optional, and that value is used when the call omits the argument:

```bgd
import "libmod_misc";

declare process shot(int x, int speed = 8)     // needed: the calls come before the definition
end

begin
    shot(10);              // speed is 8
    shot(10, 20);          // speed is 20
end

process shot(int x, int speed)
begin
    say(x + " " + speed);
end
```

- The value must be a constant.
- After the first optional parameter, all the following ones must be optional.
- To omit arguments, the call must come after the definition or after a `declare` with the values.

A parameter may have the name of a `local` or `public` variable. The argument is then stored in that variable, which replaces its initial value, and the parameter takes its type:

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

### Accessing another process

```bgd
worker w;              // identifier typed as "worker": its public variables are visible
w = worker(3);
say(w.score);
```

Reading a variable of a process that no longer exists is a runtime error; check with `exists(w)` first.

Every process has these predefined variables: `id`, `father`, `son`, `bigbro`, `smallbro` (identifiers, read-only), `priority` and `reserved` (engine state, including `reserved.process_type`). Modules add more, such as `x`, `y` and `graph` from `libmod_gfx`.

`type name` is the type of a process, used to find instances: `exists(type worker)`, `get_id(type worker)`, `signal(type worker, s_kill)`.

### Clone

```bgd
clone
    // only the new copy runs this block
end
// the original continues here first
```

## 1.7 Variable scopes

| Kind | Declared in | Copies | Who can use it |
|---|---|---|---|
| global | `global ... end`, or a declaration outside any block | one | every process |
| local | `local ... end`, at program level | one per process, including the main one | its owner by name; the others as `id.name` |
| public | `public ... end`, in a process | one per instance of that process | its owner by name; the others through a typed identifier |
| private | `private ... end`, or a declaration inside the code | one per instance | only its owner |

Variables without an initial value start at 0, or as an empty string.

```bgd
import "libmod_misc";

global
    int total;                  // one for the whole program
end

local
    int energy = 100;           // every process has its own
end

process worker()
public
    int score = 3;              // only workers have it
end
private
    int steps;                  // only this instance sees it
end
begin
    energy -= 10;               // its own copy
    total++;
    loop frame; end
end

begin
    worker a; worker b;         // typed identifiers
    a = worker();
    b = worker();
    say(total);                 // 2
    say(a.energy);              // 90
    say(energy);                // 100: the main process's copy
    a.energy = 1;
    say(b.energy);              // 90
    say(a.score);               // 3
    signal(type worker, s_kill);
end
```

- **local or public:** a `local` exists in every process and can be reached from a plain `int` identifier. A `public` exists only in the processes that declare it, so the identifier must have the type of that process.
- A `local ... end` block inside a process works as `public ... end`.
- The `private ... end` block at program level belongs to the main process. Other processes cannot see it.
- A `private` or `public` variable may have the same name as a global, and hides it inside that process. No other repetition is allowed: a name cannot be both global and local, nor both local and private or public.
- A variable declared inside the code is private and is visible only until the `end` of its block; in a `for` header, only inside the loop.
- A declaration must come before the code that uses it. To read a public variable of a process, define that process first.
- Functions have private variables too, which start again on every call.

## 1.8 Runtime errors

`onerror` adds a block that runs when the process hits a runtime error. `on exit jmp label;` and `on error jmp label;` set handlers. Inside a handler, `ignore;` continues after the failed statement and `terminate;` ends the process. `on error ignore;`, `on error terminate;`, `on error exit;` and `on error default;` choose the action without a handler.

## 1.9 Preprocessor

```bgd
#define SQ(x) ((x)*(x))          // no space before "("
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

`__FILE__` and `__LINE__` give the current position. A `\` at the end of a line continues a `#define`.
