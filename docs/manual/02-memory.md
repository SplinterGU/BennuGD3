# 2. Reference: memory, sorting and lists

In BGDScript these functions come from `libmod_misc`. In C, use the C library, plus `<bgdcore/util.h>` and `<bgdcore/list.h>`.

| Function | What it does |
|---|---|
| [`alloc`, `calloc`, `realloc`, `free`](#alloc-calloc-realloc-free) | Dynamic memory |
| [`memset`, ...](#memset) | Fill memory |
| [`memcopy`, `memmove`, `memcmp`](#memcopy-memmove-memcmp) | Copy and compare |
| [`memory_free`, `memory_total`](#memory_free-memory_total) | Memory of the machine |
| [`sort`, `ksort`](#sort-ksort) | Sort an array |
| [`isort`](#isort) | Sort memory by a key |
| [`list_create`, ...](#lists) | Lists of pointers |

## Common concepts

Pointers are explained in [1.3](01-language.md#13-types). Sizes are in **bytes** unless stated otherwise; use `sizeof`. Memory that you ask for has to be released with `free`.

## alloc, calloc, realloc, free

```
BGDScript   pointer alloc(int size)               C   malloc(size)
            pointer calloc(int count, int size)       calloc(count, size)
            pointer realloc(pointer p, int size)      realloc(p, size)
            int free(pointer p)                       free(p)
```

`alloc` returns memory with undefined content and `calloc` with zeros. Both return `null` if there is none. `realloc` changes the size, keeping the content, and may move the block: use the pointer it returns. The same functions are also named `mem_alloc`, `mem_calloc`, `mem_realloc` and `mem_free`.

A pointer returned to a variable of another type needs a conversion, `(int pointer)`, to avoid a warning.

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

`memset` fills bytes. The others fill elements of 2, 4 and 8 bytes, and `count` is a number of elements. Also `mem_set`, `mem_setw`, `mem_setd` and `mem_seti`.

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

`memmove` works when the two blocks overlap; `memcopy` does not. `memcmp` returns 0 if the blocks are equal. Also `mem_copy`, `mem_move` and `mem_cmp`. Do not copy strings or structures holding strings with these functions.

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

Physical memory of the machine in bytes. They return 0 where the platform does not report it (only Linux and Windows do) and -1 if the query fails. Also `mem_available` and `mem_total`.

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

Sort an array in ascending order, all of it or its first `count` elements. An array of structures is sorted by its first field with `sort`, and by the field you name with `ksort`. The array must have at least 2 elements.

```bgd
int v[4] = 3, 1, 4, 1, 5;
sort(v);
say(v[0] + " " + v[1] + " " + v[2] + " " + v[3] + " " + v[4]);    // 1 1 3 4 5
```

```c
int64_t v[5] = { 3, 1, 4, 1, 5 };
/* for a descending or a field order, change the comparison */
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

Sorts `count` elements of `element_size` bytes by the key found `key_offset` bytes inside each one. `key_type` is 0 for an integer key of 1, 2, 4 or 8 bytes, read as **unsigned**, and 1 for a `float` or `double` key.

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

## Lists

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

A list keeps pointers; it does not own what they point to. `list_walk` returns the next item, from the newest to the oldest, and `null` at the end; start with `context` at 0. `list_empty` removes every item and `list_free` releases the list. In C, `free_fn` is called for each removed item, or `NULL`. `max_pool_size` is how many unused nodes are kept for reuse (-1: 1024).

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

## Example

Keeps a growing array of scores and shows the best ones.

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

The same program in C:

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
