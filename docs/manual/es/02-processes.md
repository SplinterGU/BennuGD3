# 2. Referencia: procesos

Funciones que buscan, señalan, pausan y terminan procesos. En BGDScript vienen de `libmod_misc`; en C, de `<bgdcore/bgdcore.h>`.

| Función | Qué hace |
|---|---|
| [`exists`](#exists) | ¿Está vivo? |
| [`get_id`](#get_id) | Recorrer los procesos vivos |
| [`get_type`](#get_type) | Tipo de un proceso |
| [`get_status`](#get_status) | Estado de un proceso |
| [`signal`](#signal) | Matar, dormir, congelar o despertar |
| [`signal_action`](#signal_action) | Ignorar una señal |
| [`let_me_alone`](#let_me_alone) | Matar a todos los demás |
| [`pause`, `resume`](#pause-resume) | Detener a todos los demás y continuar |
| [`exit`](#exit) | Terminar el programa |

Cómo se crean y se ejecutan los procesos se explica en [1.6](01-language.md#16-procesos-y-funciones).

## Conceptos comunes

**Destino.** Una función que actúa sobre procesos recibe un identificador (una instancia), un tipo (`type nombre`: todas sus instancias) o, para las señales, `ALL_PROCESS` (BGDScript) / `BGC_ALL_INSTANCES` (C).

**Vivo.** Un proceso está vivo mientras está en ejecución, dormido o congelado. Un proceso matado, y uno que ejecuta su `onexit`, no está vivo.

**Orden.** En cada *frame* los procesos se ejecutan de la `priority` más alta a la más baja. `priority` va de -32768 a 32767, empieza en 0, y un cambio vale desde el siguiente *frame*.

**En C.** Un proceso es un `bgc_instance`, y su identificador es `obj->h->id`. El tipo es el número dado en `bgc_instance_desc.type`, de 1 a 65535. `me` y `caller` son la instancia cuyo *callback* está haciendo la llamada. `bgc_instance_spawn` crea un proceso, lo ejecuta hasta su primer `FRAME` y devuelve su identificador, como hace en BGDScript una llamada a un proceso.

Los ejemplos en C de cada función son líneas de un *callback* que recibe `me`, donde `TYPE_ENEMY` es un tipo definido por el programa e `id`, `boss` son identificadores. El [último ejemplo](#ejemplo) es un programa completo.

## exists

```
BGDScript   int exists(int target)
C           int bgc_exists(int64_t target);
```

Devuelve 1 si `target`, un identificador o un tipo, tiene un proceso vivo; 0 si no. `exists(0)` es 0.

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

Cada llamada devuelve el identificador del siguiente proceso vivo de `type`, del más nuevo al más antiguo, y 0 cuando no quedan.

- Con un tipo, no se incluye al que llama. Después del 0, la siguiente llamada vuelve a empezar.
- Con `type` 0 se devuelven todos los procesos vivos, incluido el que llama. Después del 0, sigue devolviendo 0 durante ese *frame*.
- El recorrido pertenece al que llama y vuelve a empezar en cada *frame*, así que termínalo antes de `frame`.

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

Devuelve el tipo del proceso, comparable con `type nombre`, o 0 si `id` es 0 o ya no existe. En C, `bgc_instance_get` devuelve `NULL` en ese caso.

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

Devuelve el estado del proceso, o 0 si ya no existe.

| Valor | BGDScript | C | Estado |
|---|---|---|---|
| 1 | `STATUS_DEAD` | `BGC_STATUS_DEAD` | ejecutando su `onexit` |
| 2 | `STATUS_KILLED` | `BGC_STATUS_KILLED` | matado, aún sin eliminar |
| 4 | `STATUS_RUNNING` | `BGC_STATUS_RUNNING` | en ejecución |
| 8 | `STATUS_SLEEPING` | `BGC_STATUS_SLEEPING` | dormido |
| 16 | `STATUS_FROZEN` | `BGC_STATUS_FROZEN` | congelado |

Mientras el proceso está en pausa se suma 16384 (`STATUS_PAUSED` en BGDScript, `BGC_STATUS_PAUSED_MASK` en C). Mientras espera a una función que está usando `frame`, se suma 32768 (`STATUS_WAITING` en BGDScript, `BGC_STATUS_WAITING_MASK` en C).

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

Envía una señal a los procesos vivos de `target`: un identificador, un tipo o `ALL_PROCESS` (BGDScript) / `BGC_ALL_INSTANCES` (C) (todos los procesos menos el que llama). Devuelve 1 para un identificador, aunque no exista, y 0 para un tipo o `ALL_PROCESS` (BGDScript) / `BGC_ALL_INSTANCES` (C).

| BGDScript | C | Efecto en el proceso |
|---|---|---|
| `S_KILL` | `BGC_SIGNAL_KILL` | lo termina; se ejecuta su `onexit` |
| `S_SLEEP` | `BGC_SIGNAL_SLEEP` | ni se ejecuta ni se dibuja |
| `S_FREEZE` | `BGC_SIGNAL_FREEZE` | no se ejecuta, pero se dibuja y colisiona |
| `S_WAKEUP` | `BGC_SIGNAL_WAKEUP` | vuelve a ejecutarse |

Una señal puede modificarse:

| BGDScript | C | Efecto |
|---|---|---|
| `S_KILL_TREE` | `BGC_SIGNAL_KILL + BGC_SIGNAL_TREE` | también se envía a los hijos, y a los de ellos |
| `S_WAKEUP_TREE` | `BGC_SIGNAL_WAKEUP + BGC_SIGNAL_TREE` | también se envía a los hijos, y a los de ellos |
| `S_SLEEP_TREE` | `BGC_SIGNAL_SLEEP + BGC_SIGNAL_TREE` | también se envía a los hijos, y a los de ellos |
| `S_FREEZE_TREE` | `BGC_SIGNAL_FREEZE + BGC_SIGNAL_TREE` | también se envía a los hijos, y a los de ellos |
| `S_KILL_FORCE` | `BGC_SIGNAL_KILL + BGC_SIGNAL_FORCE` | no puede ignorarse |
| `S_WAKEUP_FORCE` | `BGC_SIGNAL_WAKEUP + BGC_SIGNAL_FORCE` | no puede ignorarse |
| `S_SLEEP_FORCE` | `BGC_SIGNAL_SLEEP + BGC_SIGNAL_FORCE` | no puede ignorarse |
| `S_FREEZE_FORCE` | `BGC_SIGNAL_FREEZE + BGC_SIGNAL_FORCE` | no puede ignorarse |
| `S_KILL_TREE_FORCE` | `BGC_SIGNAL_KILL + BGC_SIGNAL_TREE + BGC_SIGNAL_FORCE` | las dos cosas |
| `S_WAKEUP_TREE_FORCE` | `BGC_SIGNAL_WAKEUP + BGC_SIGNAL_TREE + BGC_SIGNAL_FORCE` | las dos cosas |
| `S_SLEEP_TREE_FORCE` | `BGC_SIGNAL_SLEEP + BGC_SIGNAL_TREE + BGC_SIGNAL_FORCE` | las dos cosas |
| `S_FREEZE_TREE_FORCE` | `BGC_SIGNAL_FREEZE + BGC_SIGNAL_TREE + BGC_SIGNAL_FORCE` | las dos cosas |

`ALL_PROCESS` (BGDScript) es `BGC_ALL_INSTANCES` (C).

- Un proceso que se mata a sí mismo se detiene en esa sentencia; su `onexit` se ejecuta enseguida. En C, el *callback* continúa hasta que retorna.
- Un proceso que se duerme o se congela a sí mismo continúa hasta su siguiente `frame`.
- Otro proceso al que se mata ejecuta su `onexit` en su siguiente turno.

```bgd
signal(type enemy, s_freeze);
signal(boss, s_kill_tree);       // el jefe y todo lo que creó
```

```c
bgc_signal(TYPE_ENEMY, BGC_SIGNAL_FREEZE, me);
bgc_signal(boss, BGC_SIGNAL_KILL + BGC_SIGNAL_TREE, me);   /* el jefe y todo lo que creó */
```

En C, un proceso es hijo de la instancia dada en `bgc_instance_desc.father`; sin ella, las señales `TREE` no lo alcanzan.

## signal_action

```
BGDScript   int signal_action(int sig, int action)
C           int64_t bgc_signal_action(bgc_instance *obj, int64_t sig, int64_t action);

BGDScript   int signal_action(int target, int sig, int action)
C           int64_t bgc_signal_action_target(int64_t target, int64_t sig, int64_t action);
```

Fija qué hace un proceso cuando recibe `sig`: `S_IGN` la ignora y `S_DFL` vuelve a obedecerla (`BGC_SIGNAL_IGN` y `BGC_SIGNAL_DFL` en C). La primera forma se aplica al que llama; la segunda, a `target`.

- Una señal con `FORCE` no puede ignorarse.
- Una señal y su variante `TREE` se fijan por separado. Un proceso que ignora una señal `TREE` la sigue pasando a sus hijos.
- Devuelve 1 para un identificador y en la primera forma, y 0 para un tipo o `ALL_PROCESS` (BGDScript) / `BGC_ALL_INSTANCES` (C).
- Aplicada a un tipo o a `ALL_PROCESS` (BGDScript) / `BGC_ALL_INSTANCES` (C), cambia los procesos que existen en ese momento, no los creados después.

```bgd
signal_action(s_kill, s_ign);    // signal(x, s_kill) ya no termina este proceso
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

Mata a todos los procesos menos al que llama. No puede ignorarse. Cada uno ejecuta su `onexit` en su siguiente turno. Devuelve 1.

```bgd
let_me_alone();                  // por ejemplo, antes de volver al menú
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

`pause` detiene a todos los procesos menos al que llama. Los procesos en pausa se siguen dibujando. `resume` los deja continuar a todos y conserva el estado que tenía cada uno. Las dos devuelven 0.

Los procesos creados durante la pausa se ejecutan normalmente. En C, `bgc_system_paused()` dice si la pausa está activa.

```bgd
pause();
// ... el menú se ejecuta aquí, el juego está detenido
resume();
```

```c
bgc_pause_all(me);
/* ... aquí corre el menú, el juego está detenido */
bgc_resume_all();
```

## exit

```
BGDScript   int exit()
            int exit(string message)
            int exit(string message, int code)
C           void bgc_quit(int64_t exit_code);
```

Termina el programa. `message` se escribe en la salida estándar, y `code` es el código de salida del programa (0 por defecto). No se ejecuta ningún `onexit`.

En BGDScript no se ejecuta nada después de `exit`. En C, el *callback* continúa hasta que retorna. Si ese *callback* llama a `bgc_quit` y devuelve `BGC_END`, el `on_exit` de su proceso sí se ejecuta.

```bgd
exit("Cannot load the level", 1);
```

```c
fprintf(stdout, "Cannot load the level\n");
bgc_quit(1);
return BGC_END;                  /* salir del callback */
```

## Ejemplo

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

El mismo programa en C:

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
