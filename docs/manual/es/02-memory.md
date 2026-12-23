# 2. Referencia: memoria, ordenación y listas

En BGDScript estas funciones vienen de `libmod_misc`. En C usa la biblioteca de C, más `<bgdcore/util.h>` y `<bgdcore/list.h>`.

| Función | Qué hace |
|---|---|
| [`alloc`, `calloc`, `realloc`, `free`](#alloc-calloc-realloc-free) | Memoria dinámica |
| [`memset`, ...](#memset) | Rellenar memoria |
| [`memcopy`, `memmove`, `memcmp`](#memcopy-memmove-memcmp) | Copiar y comparar |
| [`memory_free`, `memory_total`](#memory_free-memory_total) | Memoria de la máquina |
| [`sort`, `ksort`](#sort-ksort) | Ordenar un *array* |
| [`isort`](#isort) | Ordenar memoria por una clave |
| [`list_create`, ...](#listas) | Listas de punteros |

## Conceptos comunes

Los punteros se explican en [1.3](01-language.md#13-tipos). Los tamaños van en **bytes** salvo que se diga otra cosa; usa `sizeof`. La memoria que pidas tienes que liberarla con `free`.

## alloc, calloc, realloc, free

```
BGDScript   pointer alloc(int size)               C   malloc(size)
            pointer calloc(int count, int size)       calloc(count, size)
            pointer realloc(pointer p, int size)      realloc(p, size)
            int free(pointer p)                       free(p)
```

`alloc` devuelve memoria con contenido indefinido y `calloc` con ceros. Las dos devuelven `null` si no hay. `realloc` cambia el tamaño conservando el contenido, y puede mover el bloque: usa el puntero que devuelve. Las mismas funciones se llaman también `mem_alloc`, `mem_calloc`, `mem_realloc` y `mem_free`.

Un puntero devuelto a una variable de otro tipo necesita una conversión, `(int pointer)`, para evitar un aviso.

```bgd
int pointer p = (int pointer) calloc(4, sizeof(int));
p[0] = 7;
p = (int pointer) realloc(p, 8 * sizeof(int));
say(p[0] + " " + p[3]);                   // 7 0
free(p);
```

```c
int64_t *p = calloc(4, sizeof(*p));
p[0] = 7;
p = realloc(p, 8 * sizeof(*p));
printf("%d %d\n", (int)p[0], (int)p[3]);  // 7 0
free(p);
```

## memset

```
BGDScript   int memset(pointer p, int value, int bytes)
C           memset(p, value, bytes)

BGDScript   int memsetw(pointer p, int value, int count)
C           void bgc_mem_set16(void *dst, uint16_t value, size_t count);

BGDScript   int memsetd(pointer p, int value, int count)
C           void bgc_mem_set32(void *dst, uint32_t value, size_t count);

BGDScript   int memseti(pointer p, int value, int count)
C           void bgc_mem_set64(void *dst, uint64_t value, size_t count);
```

`memset` rellena bytes. Las otras rellenan elementos de 2, 4 y 8 bytes, y `count` es un número de elementos. También `mem_set`, `mem_setw`, `mem_setd` y `mem_seti`.

```bgd
int v[3];
memseti(&v, 5, 4);
say(v[0] + " " + v[3]);                   // 5 5
memset(&v, 0, sizeof(v));
say(v[0] + " " + v[3]);                   // 0 0
```

```c
int64_t v[4];
bgc_mem_set64(v, 5, 4);
printf("%d %d\n", (int)v[0], (int)v[3]);  // 5 5
memset(v, 0, sizeof(v));
printf("%d %d\n", (int)v[0], (int)v[3]);  // 0 0
```

## memcopy, memmove, memcmp

```
BGDScript   int memcopy(pointer dest, pointer src, int bytes)    C   memcpy(dest, src, bytes)
            int memmove(pointer dest, pointer src, int bytes)        memmove(dest, src, bytes)
            int memcmp(pointer a, pointer b, int bytes)              memcmp(a, b, bytes)
```

`memmove` funciona cuando los dos bloques se solapan; `memcopy` no. `memcmp` devuelve 0 si los bloques son iguales. También `mem_copy`, `mem_move` y `mem_cmp`. No copies con estas funciones *strings* ni estructuras que contengan *strings*.

```bgd
int a[3] = 1, 2, 3, 4;
int b[3];
memcopy(&b, &a, sizeof(a));
say(memcmp(&a, &b, sizeof(a)));           // 0
memmove(&a[1], &a[0], 3 * sizeof(int));
say(a[0] + " " + a[1] + " " + a[2] + " " + a[3]);    // 1 1 2 3
```

```c
int64_t a[4] = { 1, 2, 3, 4 };
int64_t b[4];
memcpy(b, a, sizeof(a));
printf("%d\n", memcmp(a, b, sizeof(a)));  // 0
memmove(&a[1], &a[0], 3 * sizeof(*a));
printf("%d %d %d %d\n", (int)a[0], (int)a[1], (int)a[2], (int)a[3]);    // 1 1 2 3
```

## memory_free, memory_total

```
BGDScript   int memory_free()                     C   int64_t bgc_memory_free(void);
            int memory_total()                        int64_t bgc_memory_total(void);
```

Memoria física de la máquina en bytes. Devuelven 0 donde la plataforma no la informa (solo lo hacen Linux y Windows) y -1 si la consulta falla. También `mem_available` y `mem_total`.

```bgd
say(memory_total() >= memory_free());     // 1
```

```c
printf("%d\n", bgc_memory_total() >= bgc_memory_free());    // 1
```

## sort, ksort

```
BGDScript   int sort(array)
            int sort(array, int count)
            int ksort(array, array[0].field)
            int ksort(array, array[0].field, int count)
C           qsort(base, count, size, compare)
```

Ordenan un *array* de menor a mayor, entero o sus primeros `count` elementos. Un *array* de estructuras se ordena por su primer campo con `sort`, y por el campo que indiques con `ksort`. El *array* debe tener al menos 2 elementos.

```bgd
int v[4] = 3, 1, 4, 1, 5;
sort(v);
say(v[0] + " " + v[1] + " " + v[2] + " " + v[3] + " " + v[4]);    // 1 1 3 4 5
```

```c
int64_t v[5] = { 3, 1, 4, 1, 5 };
/* para orden descendente o por un campo, cambia la comparación */
for (int i = 1; i < 5; i++)
    for (int j = i; j > 0 && v[j - 1] > v[j]; j--) {
        int64_t t = v[j]; v[j] = v[j - 1]; v[j - 1] = t;
    }
for (int i = 0; i < 5; i++) printf("%d\n", (int)v[i]);           // 1 1 3 4 5
```

## isort

```
BGDScript   int isort(pointer data, int element_size, int count, int key_offset, int key_size, int key_type)
C           qsort(data, count, element_size, compare)
```

Ordena `count` elementos de `element_size` bytes por la clave que está `key_offset` bytes dentro de cada uno. `key_type` es 0 para una clave entera de 1, 2, 4 u 8 bytes, leída como **sin signo**, y 1 para una clave `float` o `double`.

```bgd
int v[2] = 30, 10, 20;
isort(&v, sizeof(int), 3, 0, sizeof(int), 0);
say(v[0] + " " + v[1] + " " + v[2]);      // 10 20 30
```

```c
uint64_t v[3] = { 30, 10, 20 };
for (int i = 1; i < 3; i++)
    for (int j = i; j > 0 && v[j - 1] > v[j]; j--) {
        uint64_t t = v[j]; v[j] = v[j - 1]; v[j - 1] = t;
    }
printf("%d %d %d\n", (int)v[0], (int)v[1], (int)v[2]);    // 10 20 30
```

## Listas

```
BGDScript   pointer list_create()
            pointer list_create(int max_pool_size)
C           bgc_list *bgc_list_create(int max_pool_size);

BGDScript   int list_insertitem(pointer list, pointer data)
C           void bgc_list_insertItem(bgc_list *list, void *data);

BGDScript   int list_removeitem(pointer list, pointer data)
C           void bgc_list_removeItem(bgc_list *list, void *data, bgc_free_fn free_fn);

BGDScript   pointer list_walk(pointer list, int pointer context)
C           void *bgc_list_walk(bgc_list *list, void **context);

BGDScript   int list_size(pointer list)          C   int bgc_list_size(bgc_list *list);
            int list_empty(pointer list)             void bgc_list_empty(bgc_list *list, bgc_free_fn free_fn);
            int list_free(pointer list)              void bgc_list_free(bgc_list *list, bgc_free_fn free_fn);
```

Una lista guarda punteros; no es dueña de lo que apuntan. `list_walk` devuelve el siguiente elemento, del más nuevo al más antiguo, y `null` al final; empieza con `context` a 0. `list_empty` quita todos los elementos y `list_free` libera la lista. En C se llama a `free_fn` por cada elemento quitado, o se pasa `NULL`. `max_pool_size` es cuántos nodos sin usar se guardan para reutilizar (-1: 1024).

```bgd
int a = 1, b = 2, ctx = 0;
int pointer list = (int pointer) list_create();
int pointer item;
list_insertitem(list, &a);
list_insertitem(list, &b);
say(list_size(list));                     // 2
while ((item = (int pointer) list_walk(list, &ctx)))
    say(*item);                           // 2 1
end
list_removeitem(list, &a);
say(list_size(list));                     // 1
list_free(list);
```

```c
int a = 1, b = 2;
void *ctx = NULL;
int *item;
bgc_list *list = bgc_list_create(-1);
bgc_list_insertItem(list, &a);
bgc_list_insertItem(list, &b);
printf("%d\n", bgc_list_size(list));      // 2
while ((item = bgc_list_walk(list, &ctx)))
    printf("%d\n", *item);                // 2 1
bgc_list_removeItem(list, &a, NULL);
printf("%d\n", bgc_list_size(list));      // 1
bgc_list_free(list, NULL);
```

## Ejemplo

Mantiene un *array* creciente de puntuaciones y muestra las mejores.

```bgd
import "libmod_misc";

private
    int pointer score;
    int count, size, i;
end

begin
    rand_seed(1);
    for (i = 0; i < 10; i++)
        if (count == size)
            size += 4;
            score = (int pointer) realloc(score, size * sizeof(int));
        end
        score[count] = 100 + i * 37 % 50;
        count++;
    end
    isort(score, sizeof(int), count, 0, sizeof(int), 0);
    say("best " + score[count - 1] + " " + score[count - 2] + " " + score[count - 3]);
    free(score);
end
```

El mismo programa en C:

```c
#include <stdio.h>
#include <stdlib.h>

static int compare(const void *a, const void *b) {
    long long x = *(const long long *)a, y = *(const long long *)b;
    return (x > y) - (x < y);
}

int main(void) {
    long long *score = NULL;
    int count = 0, size = 0;

    for (int i = 0; i < 10; i++) {
        if (count == size) {
            size += 4;
            score = realloc(score, size * sizeof(*score));
        }
        score[count++] = 100 + i * 37 % 50;
    }
    qsort(score, count, sizeof(*score), compare);
    printf("best %lld %lld %lld\n", score[count - 1], score[count - 2], score[count - 3]);
    free(score);
    return 0;
}
```
