# 2. Referencia: tiempo, salida y sistema

En BGDScript estas funciones vienen de `libmod_misc`. En C están en `<bgdcore/timer.h>`, `<bgdcore/timefmt.h>`, `<bgdcore/paths.h>` y `<bgdcore/rterror.h>`; donde BGD3 no tiene función, usa la biblioteca de C.

| Función | Qué hace |
|---|---|
| [`say`](#say) | Escribir una línea |
| [`get_timer`, `timer`](#get_timer-timer) | Medir el tiempo |
| [`time`, `ftime`](#time-ftime) | Fecha y hora |
| [`getenv`](#getenv) | Variable de entorno |
| [`get_pref_language`](#get_pref_language) | Idioma del usuario |
| [`exec`](#exec) | Ejecutar otro programa |
| [`error_code`, `error_message`](#error_code-error_message) | Último error de ejecución |

`exit` se describe con los [procesos](02-processes.md#exit).

## say

```
BGDScript   say(string s)                         C   puts(s)
            say_fast(string s)                        puts(s)
```

Escribe `s` y un salto de línea en la salida estándar (en Android, en el registro). `say` lo envía enseguida; `say_fast` lo deja en el *buffer*, que es más rápido con muchas líneas pero puede perderse si el programa falla.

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

`get_timer` y `uptime` devuelven los milisegundos desde que arrancó el programa.

`timer` es un *array* de 10 contadores globales en **centésimas de segundo**. Avanzan una vez por *frame*, pueden escribirse (por ejemplo, ponerse a 0) y se detienen durante [`pause`](02-processes.md#pause-resume).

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

En un programa C los contadores de `bgc_timers` avanzan en cada *frame* completado cuando el núcleo se inicializa con `BGC_INIT_PLATFORM`.

## time, ftime

```
BGDScript   qword time()
C           time(NULL)

BGDScript   string ftime(string format, qword time)
C           size_t bgc_format_time(char *buf, size_t size, const char *format, int64_t time);
```

`time` devuelve los segundos desde 1970. `ftime` escribe un instante, en hora local, con los códigos de la función `strftime` de C, como `%d`, `%m`, `%Y`, `%H`, `%M` y `%S`. El resultado tiene como máximo 127 caracteres.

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

Devuelve el valor de una variable de entorno, o `""` (`NULL` en C) si no existe.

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

Devuelve el código corto del idioma preferido del usuario, como `es` o `en`, o `""` (`NULL` en C) si no se sabe. En C libéralo con `free`.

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
C           sin función de BGD3: usa las de la plataforma
```

Ejecuta un programa, buscado en el `PATH`, con `argc` argumentos de `argv`. Con `_P_WAIT` (BGDScript) / `BGC_P_WAIT` (C) espera y devuelve el código de salida; con `_P_NOWAIT` (BGDScript) / `BGC_P_NOWAIT` (C) vuelve enseguida, con el número de proceso en Unix. Devuelve -1 si no se puede lanzar. No está disponible en Switch ni en PS3.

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

Información sobre el último error de ejecución, para usarla en un [gestor de errores](01-language.md#18-errores-de-ejecución).

`error_message` devuelve `ERROR: Runtime error in PROCESO(id) - texto`, sin salto de línea al final, igual en el intérprete y en el programa nativo. Si no ha habido ningún error, devuelve una cadena vacía.

| Código (BGDScript) | C | Error |
|---|---|---|
| `ERR_NONE` (0) | `BGC_ERR_NONE` | ninguno |
| `ERR_DIV_ZERO` (1) | `BGC_ERR_DIV_ZERO` | división por cero |
| `ERR_NO_PROCESS` (2) | `BGC_ERR_NO_PROCESS` | el proceso no existe |
| `ERR_UNKNOWN` (3) | `BGC_ERR_UNKNOWN` | función, proceso o tipo desconocido |
| `ERR_STACK` (4) | `BGC_ERR_STACK` | desbordamiento de pila |
| `ERR_OTHER` (5) | `BGC_ERR_OTHER` | cualquier otro |
| `ERR_NULL_POINTER` (6) | `BGC_ERR_NULL_POINTER` | lectura o escritura por un puntero nulo |

`ERR_NULL_POINTER` (BGDScript) / `BGC_ERR_NULL_POINTER` (C) lo generan los programas BGDScript, en todas las plataformas,
al leer o escribir por un puntero nulo: lectura, escritura, asignación compuesta, `++` y `--`, `p[n]`, `p.campo`, *strings*,
*strings* de tamaño fijo y copias de *struct* y de *array*. Lo trata el gestor del proceso que hace el acceso; en el
intérprete, si no tiene gestor, el programa acaba con el mensaje del error. En el programa nativo solo se comprueba en los
programas que usan `ONERROR`; en los demás, el programa cae.

No se detectan, y el programa puede caer: un puntero nulo pasado a una función de un módulo, un desplazamiento negativo
(`p[-1]`) o de 64 KiB o más, y cualquier otra dirección no válida.
programa. Lo trata el gestor del proceso que hace el acceso; si no tiene, el programa también cae. Otras direcciones inválidas no se capturan.

En C estas funciones informan de los errores que producen los módulos de BGD3. Los errores de tu propio código, como una división por cero, no se capturan.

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

## Ejemplo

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

El mismo programa en C:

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
