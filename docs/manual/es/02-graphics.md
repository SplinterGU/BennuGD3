# 2. Referencia: gráficos

Colores, gráficos en memoria, bibliotecas de gráficos (FPG) y puntos de control. En BGDScript estas funciones vienen de `libmod_gfx`; en C, de `<bgdcore/bgdcore.h>`.

| Función | Qué hace |
|---|---|
| [`rgb`, `rgba`](#rgb-rgba) | Componer un color |
| [`rgb_get`, `rgba_get`](#rgb_get-rgba_get) | Descomponer un color |
| [`map_new`](#map_new) | Crear un gráfico |
| [`map_load`](#map_load) | Cargar un gráfico |
| [`map_save`](#map_save) | Guardar un gráfico |
| [`map_clone`](#map_clone) | Copiar un gráfico entero |
| [`map_exists`, `map_unload`](#map_exists-map_unload) | Comprobar y liberar |
| [`map_name`, `map_set_name`](#map_name-map_set_name) | Nombre de un gráfico |
| [`map_get_pixel`, `map_put_pixel`](#map_get_pixel-map_put_pixel) | Leer y escribir un píxel |
| [`map_clear`](#map_clear) | Rellenar un gráfico |
| [`map_put`](#map_put) | Dibujar un gráfico en otro |
| [`map_block_copy`](#map_block_copy) | Copiar un rectángulo |
| [`map_info`, `map_info_set`](#map_info-map_info_set) | Tamaño y centro |
| [`point_get`, ...](#puntos-de-control) | Puntos de control |
| [`get_real_point`](#get_real_point) | Posición en pantalla de un punto de un proceso |
| [`fpg_new`, `fpg_load`, ...](#bibliotecas-de-gráficos) | Bibliotecas de gráficos |
| [`map_set_palette`, `map_get_palette`](#map_set_palette-map_get_palette) | Paletas |

## Conceptos comunes

**Un gráfico** es una imagen en memoria. En BGDScript se nombra con dos números, `file` y `graph`: la biblioteca y el código del gráfico dentro de ella. Son los números de las variables `file` y `graph` de un proceso.

- Los códigos 1 a 999 pertenecen a una biblioteca (un FPG). La primera biblioteca es la número 0.
- Los códigos mayores que 999 son los gráficos creados con `map_new`, `map_load` y `map_clone`. Se encuentran con cualquier `file`; lo habitual es `0`.

**En C** un gráfico es un `bgc_graph *`. `bgc_gfx_bitmap_get(file, graph)` lo devuelve, o `NULL` si no existe, y `graph->code` es su código.

**Modo de vídeo.** Fíjalo con `set_mode` (`bgc_gfx_set_mode`) antes de trabajar con gráficos. Los ejemplos en C son líneas de un programa que arrancó como en el [último ejemplo](#ejemplo).

Las **coordenadas** empiezan en (0, 0), la esquina superior izquierda del gráfico.

## rgb, rgba

```
BGDScript   int rgb(byte r, byte g, byte b)
            int rgba(byte r, byte g, byte b, byte a)
            int rgb(int file, int graph, byte r, byte g, byte b)
            int rgba(int file, int graph, byte r, byte g, byte b, byte a)
C           BGC_BGDCOLOR(r, g, b, a)
```

Un color es el número `0xRRGGBBAA`. `rgb` da un color opaco (alfa 255). Las dos admiten además `file, graph` antes de las componentes, que se ignoran.

```bgd
say(rgb(1, 2, 3));                        // 16909311
say(rgba(1, 2, 3, 4));                    // 16909060
```

```c
printf("%u\n", BGC_BGDCOLOR(1, 2, 3, 255));    // 16909311
printf("%u\n", BGC_BGDCOLOR(1, 2, 3, 4));      // 16909060
```

## rgb_get, rgba_get

```
BGDScript   int rgb_get(int color, byte pointer r, byte pointer g, byte pointer b)
            int rgba_get(int color, byte pointer r, byte pointer g, byte pointer b, byte pointer a)
            int rgb_get(int file, int graph, int color, byte pointer r, byte pointer g, byte pointer b)
            int rgba_get(int file, int graph, int color, byte pointer r, byte pointer g, byte pointer b,
                         byte pointer a)
C           BGC_BGDCOLOR_R(c), BGC_BGDCOLOR_G(c), BGC_BGDCOLOR_B(c), BGC_BGDCOLOR_A(c)
```

Descomponen un color. **Las variables deben ser `byte`**: solo se escribe un byte en cada una, así que una variable más ancha conserva el resto de su valor anterior. Las dos admiten además `file, graph` antes del color, que se ignoran.

```bgd
byte r, g, b;
rgb_get(rgb(10, 20, 30), &r, &g, &b);
say(r + " " + g + " " + b);               // 10 20 30
```

```c
uint32_t c = BGC_BGDCOLOR(10, 20, 30, 255);
printf("%u %u %u\n", BGC_BGDCOLOR_R(c), BGC_BGDCOLOR_G(c), BGC_BGDCOLOR_B(c));    // 10 20 30
```

## map_new

```
BGDScript   int map_new(int width, int height)
            int map_new(int width, int height, int flags)
C           bgc_graph *bgc_gfx_bitmap_new_syslib(int64_t w, int64_t h);
```

Crea un gráfico y devuelve su código, o 0 si no puede. Con el *flag* `B_CLEAR` (BGDScript) / `BGC_B_CLEAR` (C) queda borrado a transparente; en C llama a `bgc_gfx_clear`.

```bgd
int g = map_new(32, 16, B_CLEAR);
say(map_info(0, g, G_WIDTH) + " " + map_info(0, g, G_HEIGHT));    // 32 16
```

```c
bgc_graph *g = bgc_gfx_bitmap_new_syslib(32, 16);
bgc_gfx_clear(g);
printf("%d %d\n", (int)g->width, (int)g->height);    // 32 16
```

## map_load

```
BGDScript   int map_load(string filename)
            int map_load(string filename, int pointer result)
C           int64_t bgc_gfx_load_image(const char *filename);
            int bgc_load_async(bgc_load_fn fn, const char *path, int64_t *result);
```

Carga un archivo MAP o una imagen (PNG y los demás formatos de SDL_image) y devuelve su código, o 0 si no puede.

Con un segundo parámetro carga en segundo plano y vuelve enseguida. `result` vale `LOAD_WAITING` (BGDScript) / `BGC_LOAD_WAITING` (C) (-2, de `libmod_misc`) mientras carga y después toma el valor que devolvería la forma corta. La variable debe existir hasta entonces.

```bgd
int g = map_new(8, 8, B_CLEAR);
map_save(0, g, "a.png");
int r;
map_load("a.png", &r);
while (r == LOAD_WAITING) frame; end
say(map_info(0, r, G_WIDTH));             // 8
say(map_load("missing.png"));             // 0
```

```c
bgc_graph *g = bgc_gfx_bitmap_new_syslib(8, 8);
bgc_gfx_clear(g);
bgc_gfx_map_save(g, "a.png");
int64_t r;
bgc_load_async(bgc_gfx_load_image, "a.png", &r);
while (*(volatile int64_t *)&r == BGC_LOAD_WAITING) { }    /* un proceso llamaría aquí a FRAME */
printf("%d\n", (int)bgc_gfx_bitmap_get(0, r)->width);        // 8
printf("%d\n", (int)bgc_gfx_load_image("missing.png"));      // 0
```

## map_save

```
BGDScript   int map_save(int file, int graph, string filename)
C           int64_t bgc_gfx_map_save(bgc_graph *gr, const char *filename);
```

Guarda el gráfico como imagen; la extensión elige el formato (`.png`). Devuelve 1 si tiene éxito, y -1 si el gráfico no existe.

```bgd
int g = map_new(8, 8, B_CLEAR);
say(map_save(0, g, "a.png"));             // 1
```

```c
bgc_graph *g = bgc_gfx_bitmap_new_syslib(8, 8);
bgc_gfx_clear(g);
printf("%d\n", (int)bgc_gfx_map_save(g, "a.png"));    // 1
```

## map_clone

```
BGDScript   int map_clone(int file, int graph)
C           bgc_graph *bgc_gfx_bitmap_clone(bgc_graph *map);
            int64_t bgc_gfx_bitmap_next_code(void);
            int64_t bgc_gfx_grlib_add_map(int64_t libid, bgc_graph *map);
```

Hace una copia de un gráfico, con su nombre y sus puntos de control, y devuelve su código, o 0. En C la copia no tiene código: dale uno y añádela a una biblioteca.

```bgd
int g = map_new(8, 8, B_CLEAR);
map_set_name(0, g, "ship");
int copy = map_clone(0, g);
say(map_name(0, copy));                   // ship
```

```c
bgc_graph *g = bgc_gfx_bitmap_new_syslib(8, 8);
bgc_gfx_clear(g);
snprintf(g->name, sizeof(g->name), "ship");
bgc_graph *copy = bgc_gfx_bitmap_clone(g);
copy->code = bgc_gfx_bitmap_next_code();
bgc_gfx_grlib_add_map(0, copy);
puts(copy->name);                         // ship
```

## map_exists, map_unload

```
BGDScript   int map_exists(int file, int graph)        C   bgc_gfx_bitmap_get(file, graph) != NULL
            int map_unload(int file, int graph)            int64_t bgc_gfx_grlib_unload_map(int64_t libid, int64_t mapcode);
```

`map_unload`, que también se llama `map_del`, libera un gráfico. Devuelve 1 si existía y 0 si no.

```bgd
int g = map_new(8, 8);
say(map_exists(0, g));                    // 1
say(map_unload(0, g));                    // 1
say(map_unload(0, g));                    // 0
```

```c
bgc_graph *g = bgc_gfx_bitmap_new_syslib(8, 8);
int64_t code = g->code;                   /* g no es válido tras descargar */
printf("%d\n", bgc_gfx_bitmap_get(0, code) != NULL);         // 1
printf("%d\n", (int)bgc_gfx_grlib_unload_map(0, code));      // 1
printf("%d\n", (int)bgc_gfx_grlib_unload_map(0, code));      // 0
```

## map_name, map_set_name

```
BGDScript   string map_name(int file, int graph)                 C   gr->name
            int map_set_name(int file, int graph, string name)
```

El nombre tiene como máximo 63 caracteres. `map_set_name` devuelve 1, o 0 si el gráfico no existe. [`map_clone`](#map_clone) tiene un ejemplo.

## map_get_pixel, map_put_pixel

```
BGDScript   int map_get_pixel(int file, int graph, int x, int y)
            int map_put_pixel(int file, int graph, int x, int y, int color)
C           int64_t bgc_gfx_get_pixel(bgc_graph *gr, int64_t x, int64_t y);
            void bgc_gfx_put_pixel(bgc_graph *gr, int64_t x, int64_t y, int64_t color);
```

`map_get_pixel` devuelve el color, o -1 fuera del gráfico. `map_put_pixel` sustituye el píxel, alfa incluido, sin mezclar. Devuelve 1, o 0 si el gráfico no existe o el punto está fuera.

```bgd
int g = map_new(8, 8, B_CLEAR);
map_put_pixel(0, g, 2, 3, rgb(1, 2, 3));
say(map_get_pixel(0, g, 2, 3));           // 16909311
say(map_get_pixel(0, g, 50, 0));          // -1
```

```c
bgc_graph *g = bgc_gfx_bitmap_new_syslib(8, 8);
bgc_gfx_clear(g);
bgc_gfx_put_pixel(g, 2, 3, BGC_BGDCOLOR(1, 2, 3, 255));
printf("%d\n", (int)bgc_gfx_get_pixel(g, 2, 3));     // 16909311
printf("%d\n", (int)bgc_gfx_get_pixel(g, 50, 0));    // -1
```

## map_clear

```
BGDScript   int map_clear(int file, int graph)
            int map_clear(int file, int graph, int color)
            int map_clear(int file, int graph, int x0, int y0, int x1, int y1)
            int map_clear(int file, int graph, int x0, int y0, int x1, int y1, int color)
C           void bgc_gfx_clear(bgc_graph *dest);
            void bgc_gfx_clear_as(bgc_graph *dest, int color);
            void bgc_gfx_clear_region(bgc_graph *dest, bgc_region *region);
            void bgc_gfx_clear_region_as(bgc_graph *dest, bgc_region *region, int color);
```

Rellena el gráfico entero, o el rectángulo entre dos esquinas, ambas incluidas. Sin color lo deja transparente. Devuelve 1, o 0 si el gráfico no existe.

```bgd
int g = map_new(8, 8, B_CLEAR);
map_clear(0, g, 2, 2, 4, 4, rgb(1, 2, 3));
say(map_get_pixel(0, g, 4, 4));           // 16909311
say(map_get_pixel(0, g, 5, 5));           // 0
```

```c
bgc_graph *g = bgc_gfx_bitmap_new_syslib(8, 8);
bgc_gfx_clear(g);
bgc_region area = { .x = 2, .y = 2, .x2 = 4, .y2 = 4 };
bgc_gfx_clear_region_as(g, &area, BGC_BGDCOLOR(1, 2, 3, 255));
printf("%d\n", (int)bgc_gfx_get_pixel(g, 4, 4));     // 16909311
printf("%d\n", (int)bgc_gfx_get_pixel(g, 5, 5));     // 0
```

## map_put

```
BGDScript   int map_put(int file, int dest, int src_file, int src, int x, int y)
            int map_put(int file, int dest, int src_file, int src, int x, int y, int angle, int size_x,
                        int size_y, int flags, int r, int g, int b, int alpha)
            int map_put(int file, int dest, int src_file, int src, int x, int y, int angle, int size_x,
                        int size_y, int flags, int r, int g, int b, int alpha, int blend_mode)
            int map_put(int file, int dest, int src_file, int src, int x, int y, int angle, int size_x,
                        int size_y, int flags, int r, int g, int b, int alpha, int blend_mode,
                        int src_rgb, int dst_rgb,
                        int src_alpha, int dst_alpha, int eq_rgb, int eq_alpha)
C           int bgc_gfx_map_put(bgc_graph *dest, bgc_graph *orig, int64_t x, int64_t y);
            void bgc_gfx_blit(bgc_graph *dest, bgc_region *clip, double x, double y, int64_t flags,
                              int64_t angle, double size_x, double size_y, double center_x, double center_y,
                              bgc_graph *gr, bgc_rect *gr_clip, uint8_t alpha, uint8_t r, uint8_t g,
                              uint8_t b, bgc_blendmode blend_mode, bgc_custom_blendmode *custom);
```

Dibuja `src` en `dest`, con el **centro** de `src` en (x, y). Devuelve 1, o 0 si un gráfico no existe.

`angle` va en milésimas de grado y `size_x`, `size_y` son porcentajes, como en las variables de un proceso. `flags` añade `B_HMIRROR` (BGDScript) / `BGC_B_HMIRROR` (C), `B_VMIRROR` (BGDScript) / `BGC_B_VMIRROR` (C), `B_TRANSLUCENT` (BGDScript) / `BGC_B_TRANSLUCENT` (C), `B_NOCOLORKEY` (BGDScript) / `BGC_B_NOCOLORKEY` (C) y otros. `r`, `g`, `b` y `alpha` multiplican los colores de `src`; 255 los deja igual. `blend_mode` es una de las constantes de la tabla de abajo; `BLEND_CUSTOM` (BGDScript) / `BGC_BLEND_CUSTOM` (C) usa los seis últimos valores. En C, pasa `BGC_POINT_UNDEFINED` como centro para usar el del gráfico.

| BGDScript | C | Qué hace |
|---|---|---|
| `BLEND_CUSTOM` | `BGC_BLEND_CUSTOM` | Mezcla con los factores y las ecuaciones que indiques |
| `BLEND_DISABLED` | `BGC_BLEND_DISABLED` | Automático, según los *flags*: con `B_NOCOLORKEY` (BGDScript) / `BGC_B_NOCOLORKEY` (C) funciona como `SET`; con `B_ABLEND` (BGDScript) / `BGC_B_ABLEND` (C) como `ADD`; con `B_SBLEND` (BGDScript) / `BGC_B_SBLEND` (C) como `SUBTRACT`; en otro caso como `NORMAL` |
| `BLEND_NONE` | `BGC_BLEND_NONE` | Igual que `DISABLED` |
| `BLEND_NORMAL` | `BGC_BLEND_NORMAL` | La transparencia habitual: color = s×a + d×(1−a); alpha = a×a + dA×(1−a) |
| `BLEND_PREMULTIPLIED_ALPHA` | `BGC_BLEND_PREMULTIPLIED_ALPHA` | Para colores ya multiplicados por su alpha: color = s + d×(1−a); alpha = a + dA×(1−a) |
| `BLEND_MULTIPLY` | `BGC_BLEND_MULTIPLY` | Oscurece: color = s×d; alpha como en `NORMAL` |
| `BLEND_ADD` | `BGC_BLEND_ADD` | Aclara: color = d + s×a; alpha = a×a + dA |
| `BLEND_SUBTRACT` | `BGC_BLEND_SUBTRACT` | Color = s − d (el origen menos el destino, nunca menor que 0); alpha = a − dA, que sobre un gráfico opaco da 0 y lo deja invisible |
| `BLEND_MOD_ALPHA` | `BGC_BLEND_MOD_ALPHA` | Conserva los colores; alpha = dA×a |
| `BLEND_SET_ALPHA` | `BGC_BLEND_SET_ALPHA` | Conserva los colores; alpha = a |
| `BLEND_SET` | `BGC_BLEND_SET` | Sustituye el destino por el origen, alpha incluido |
| `BLEND_NORMAL_KEEP_ALPHA` | `BGC_BLEND_NORMAL_KEEP_ALPHA` | Color como en `NORMAL`; el alpha del destino no cambia |
| `BLEND_NORMAL_ADD_ALPHA` | `BGC_BLEND_NORMAL_ADD_ALPHA` | Color como en `NORMAL`; alpha = a + dA |
| `BLEND_NORMAL_FACTOR_ALPHA` | `BGC_BLEND_NORMAL_FACTOR_ALPHA` | Color como en `NORMAL`; alpha = a×(1−dA) + dA, así que un destino opaco sigue opaco |
| `BLEND_ALPHA_MASK` | `BGC_BLEND_ALPHA_MASK` | Conserva los colores; alpha = dA×(1−a): el origen borra el destino donde es opaco |

En la tabla, `s` y `a` son el color y el alpha de lo que se dibuja, `d` y `dA` los del destino (de 0 a 1); los nombres sin prefijo son los modos de esta tabla. Con el *renderer* por software (PS3 compilado con `use_sdl2`, PS4 con `PS4_RENDERER=software`) solo están `NORMAL`, `MULTIPLY`, `ADD` y `SET`; los demás modos dibujan como `NORMAL`, y el alpha del destino no sigue estas fórmulas.

```bgd
int src = map_new(3, 3, B_CLEAR);
map_clear(0, src, rgb(1, 2, 3));
int dest = map_new(10, 10, B_CLEAR);
map_put(0, dest, 0, src, 5, 5);                      // cubre de (4,4) a (6,6)
say(map_get_pixel(0, dest, 4, 4));                   // 16909311
say(map_get_pixel(0, dest, 3, 3));                   // 0
map_put(0, dest, 0, src, 5, 5, 45000, 200, 200, 0, 255, 255, 255, 128);
```

```c
bgc_graph *src = bgc_gfx_bitmap_new_syslib(3, 3);
bgc_gfx_clear_as(src, BGC_BGDCOLOR(1, 2, 3, 255));
bgc_graph *dest = bgc_gfx_bitmap_new_syslib(10, 10);
bgc_gfx_clear(dest);
bgc_gfx_map_put(dest, src, 5, 5);
printf("%d\n", (int)bgc_gfx_get_pixel(dest, 4, 4));      // 16909311
printf("%d\n", (int)bgc_gfx_get_pixel(dest, 3, 3));      // 0
bgc_gfx_blit(dest, NULL, 5, 5, 0, 45000, 200, 200, BGC_POINT_UNDEFINED, BGC_POINT_UNDEFINED,
             src, NULL, 128, 255, 255, 255, BGC_BLEND_DISABLED, NULL);
```

## map_block_copy

```
BGDScript   int map_block_copy(int file, int dest, int dx, int dy, int src_file, int src, int x, int y,
                               int width, int height, int flags)
            int map_block_copy(int file, int dest, int dx, int dy, int src_file, int src, int x, int y,
                               int width, int height, int flags, int r, int g, int b, int alpha)
            int map_block_copy(int file, int dest, int dx, int dy, int src_file, int src, int x, int y,
                               int width, int height, int flags, int r, int g, int b, int alpha,
                               int blend_mode)
            int map_block_copy(int file, int dest, int dx, int dy, int src_file, int src, int x, int y,
                               int width, int height, int flags, int r, int g, int b, int alpha,
                               int blend_mode,
                        int src_rgb, int dst_rgb, int src_alpha, int dst_alpha, int eq_rgb,
                               int eq_alpha)
            int map_block_copy(int file, int dest, int dx, int dy, int src, int x, int y, int width,
                               int height, int flags)
C           int bgc_gfx_map_block_copy(int64_t dest_file, int64_t dest_graph, int64_t dest_x, int64_t dest_y,
                               int64_t file, int64_t graph, int64_t x, int64_t y, int64_t w, int64_t h,
                               int64_t flags, uint8_t r, uint8_t g, uint8_t b, uint8_t alpha,
                               int64_t blend_mode, bgc_custom_blendmode *custom_blendmode);
```

Copia el rectángulo de `src` que empieza en (x, y) al punto (dx, dy) de `dest`. La última forma de BGDScript toma los dos gráficos de la misma biblioteca. Devuelve 1, o 0 si un gráfico no existe o el tamaño no es positivo. Los demás parámetros son los de [`map_put`](#map_put).

```bgd
int src = map_new(8, 8, B_CLEAR);
map_put_pixel(0, src, 4, 4, rgb(1, 2, 3));
int dest = map_new(8, 8, B_CLEAR);
map_block_copy(0, dest, 0, 0, 0, src, 4, 4, 2, 2, 0);
say(map_get_pixel(0, dest, 0, 0));        // 16909311
```

```c
bgc_graph *src = bgc_gfx_bitmap_new_syslib(8, 8);
bgc_gfx_clear(src);
bgc_gfx_put_pixel(src, 4, 4, BGC_BGDCOLOR(1, 2, 3, 255));
bgc_graph *dest = bgc_gfx_bitmap_new_syslib(8, 8);
bgc_gfx_clear(dest);
bgc_gfx_map_block_copy(0, dest->code, 0, 0, 0, src->code, 4, 4, 2, 2, 0,
                       255, 255, 255, 255, BGC_BLEND_DISABLED, NULL);
printf("%d\n", (int)bgc_gfx_get_pixel(dest, 0, 0));      // 16909311
```

## map_info, map_info_set

```
BGDScript   int map_info(int file, int graph, int what)
            int map_info_set(int file, int graph, int what, int value)
            int map_info(int file, int graph, int what, int value)
C           gr->width, gr->height
            void bgc_gfx_graphic_center(bgc_graph *gr, int64_t *x, int64_t *y);
            void bgc_gfx_bitmap_set_cpoint(bgc_graph *map, uint64_t point, int64_t x, int64_t y);
```

`what` es una de las constantes de la tabla de abajo; solo los dos últimos pueden fijarse. `map_info` devuelve 0 si el gráfico no existe. `map_info(0, 0, ...)` da los datos de la pantalla. Las mismas funciones se llaman también `graphic_info` y `graphic_set`, y `map_info` con cuatro parámetros es `map_info_set`.

| BGDScript | C | Nota |
|---|---|---|
| `G_WIDTH` | `BGC_G_WIDTH` |  |
| `G_HEIGHT` | `BGC_G_HEIGHT` |  |
| `G_DEPTH` | `BGC_G_DEPTH` | 32 |
| `G_CENTER_X` | `BGC_G_CENTER_X` |  |
| `G_CENTER_Y` | `BGC_G_CENTER_Y` |  |

El centro es el punto medio del gráfico hasta que se fija. `center_set(file, graph, x, y)` fija los dos valores, y devuelve 1 o -1; `map_info_set` con uno de ellos deja el otro como estaba, o en el medio si no estaba fijado.

```bgd
int g = map_new(10, 8);
say(map_info(0, g, G_CENTER_X) + " " + map_info(0, g, G_CENTER_Y));    // 5 4
center_set(0, g, 1, 2);
say(map_info(0, g, G_CENTER_X) + " " + map_info(0, g, G_CENTER_Y));    // 1 2
say(map_info(0, 0, G_WIDTH) + " " + map_info(0, 0, G_HEIGHT));         // 320 200
```

```c
bgc_graph *g = bgc_gfx_bitmap_new_syslib(10, 8);
int64_t x, y;
bgc_gfx_graphic_center(g, &x, &y);
printf("%d %d\n", (int)x, (int)y);        // 5 4
bgc_gfx_bitmap_set_cpoint(g, 0, 1, 2);
bgc_gfx_graphic_center(g, &x, &y);
printf("%d %d\n", (int)x, (int)y);        // 1 2
printf("%d %d\n", (int)bgc_gfx_scr_width, (int)bgc_gfx_scr_height);    // 320 200
```

## Puntos de control

```
BGDScript   int point_get(int file, int graph, int n, int pointer x, int pointer y)
            int point_set(int file, int graph, int n, int x, int y)
            int point_get_total(int file, int graph)
C           gr->ncpoints, gr->cpoints[n].x, gr->cpoints[n].y
            void bgc_gfx_bitmap_set_cpoint(bgc_graph *map, uint64_t point, int64_t x, int64_t y);
```

Un gráfico puede tener puntos numerados de 0 a 999. **El punto 0 es el centro.**

- `point_get` devuelve 1 y rellena `x`, `y`, o 0 si el punto no está definido. El punto 0 siempre está disponible.
- `point_set` devuelve 1, o -1 si el gráfico no existe o `n` está fuera de rango. Crea el punto y deja sin definir los inferiores.
- `point_get_total` devuelve el último punto definido más uno.

En C un punto sin definir tiene el valor `BGC_CPOINT_UNDEFINED`.

```bgd
int g = map_new(10, 8);
int px, py;
point_set(0, g, 2, 7, 6);
say(point_get_total(0, g));               // 3
say(point_get(0, g, 1, &px, &py));        // 0
point_get(0, g, 2, &px, &py);
say(px + " " + py);                       // 7 6
```

```c
bgc_graph *g = bgc_gfx_bitmap_new_syslib(10, 8);
bgc_gfx_bitmap_set_cpoint(g, 2, 7, 6);
printf("%d\n", (int)g->ncpoints);                        // 3
printf("%d\n", g->cpoints[1].x == BGC_CPOINT_UNDEFINED); // 1
printf("%d %d\n", g->cpoints[2].x, g->cpoints[2].y);     // 7 6
```

## get_real_point

```
BGDScript   int get_real_point(int n, double pointer x, double pointer y)
            int get_real_point(int id, int n, double pointer x, double pointer y)
            int get_real_point(int id, double px, double py, double pointer x, double pointer y)
C           int bgc_gfx_get_real_cpoint(bgc_instance *o, int64_t index, double *x, double *y);
            int bgc_gfx_get_real_point(bgc_instance *o, double px, double py, double *x, double *y);
```

Da dónde está en la pantalla un punto del gráfico de un proceso, teniendo en cuenta su posición, ángulo, tamaño y espejado. El punto es un punto de control `n`, o (px, py) dentro del gráfico. La primera forma usa al que llama. Devuelve 1, o 0 si no hay proceso, gráfico o punto. Un punto sin definir por debajo del último da la posición del proceso.

```bgd
int g = map_new(10, 10, B_CLEAR);
point_set(0, g, 1, 8, 5);
graph = g;
x = 100; y = 50;
double rx, ry;
get_real_point(1, &rx, &ry);
say((int) rx + " " + (int) ry);           // 103 50
```

```c
#include <stdio.h>
#include <bgdcore/bgdcore.h>
#include <bgdcore/process.h>

static bgc_render hero;

static int hero_exec(bgc_instance *me) {
    BEGIN(me);
    bgc_graph *g = bgc_gfx_bitmap_new_syslib(10, 10);
    bgc_gfx_bitmap_set_cpoint(g, 1, 8, 5);
    bgc_render_init(&hero);
    hero.x = 100; hero.y = 50; hero.graph = g->code;
    bgc_instance_attach_render(me, &hero);

    double rx, ry;
    bgc_gfx_get_real_cpoint(me, 1, &rx, &ry);
    printf("%d %d\n", (int)rx, (int)ry);      // 103 50
    bgc_instance_detach_render(me);
    END;
}

int main(void) {
    bgc_config cfg = { .struct_size = sizeof(cfg), .flags = BGC_INIT_GFX };
    if (bgc_init(&cfg) != 0 || bgc_gfx_set_mode(320, 200, 0) < 0) return 1;
    bgc_instance_desc d = { 0 };
    d.type = 1;
    d.exec = hero_exec;
    bgc_instance_create(&d);
    bgc_run();
    bgc_shutdown();
    return 0;
}
```

## Bibliotecas de gráficos

```
BGDScript   int fpg_new()                              C   int64_t bgc_gfx_grlib_new(void);
            int fpg_load(string filename)                  int64_t bgc_gfx_load_fpg(const char *libname);
            int fpg_load(string filename, int pointer result)
                                                           bgc_load_async(bgc_gfx_load_fpg, path, &result)
            int fpg_add(int file, int code,                bgc_gfx_bitmap_clone + bgc_gfx_grlib_add_map
                        int src_file, int src)
            int fpg_exists(int file)                       bgc_gfx_grlib_get(file) != NULL
            int fpg_unload(int file)                       void bgc_gfx_grlib_destroy(int64_t libid);
```

Una biblioteca contiene gráficos con códigos del 1 al 999.

- `fpg_new` crea una vacía y `fpg_load` carga un archivo FPG. Las dos devuelven su número, desde 0, o -1.
- Con un segundo parámetro `fpg_load` carga en segundo plano, como [`map_load`](#map_load).
- `fpg_add` pone una **copia** de un gráfico en la biblioteca con el código dado, sustituyendo al que lo tenía. Devuelve el código, o -1 si la biblioteca no existe. Los códigos mayores que 999 son los de los gráficos del sistema, sea cual sea `file`: `fpg_unload` no los libera. Devuelve 0 si el gráfico de origen no existe.
- `fpg_unload`, que también se llama `fpg_del`, libera la biblioteca y sus gráficos. Devuelve 1, o 0 si la biblioteca no existe.

```bgd
int g = map_new(8, 8, B_CLEAR);
int f = fpg_new();
say(fpg_add(f, 1, 0, g));                 // 1
say(map_exists(f, 1));                    // 1
fpg_unload(f);
say(fpg_exists(f));                       // 0
say(fpg_load("missing.fpg"));             // -1
```

```c
bgc_graph *g = bgc_gfx_bitmap_new_syslib(8, 8);
bgc_gfx_clear(g);
int64_t f = bgc_gfx_grlib_new();
bgc_graph *copy = bgc_gfx_bitmap_clone(g);
copy->code = 1;
printf("%d\n", (int)bgc_gfx_grlib_add_map(f, copy));     // 1
printf("%d\n", bgc_gfx_bitmap_get(f, 1) != NULL);        // 1
bgc_gfx_grlib_destroy(f);
printf("%d\n", bgc_gfx_grlib_get(f) != NULL);            // 0
printf("%d\n", (int)bgc_gfx_load_fpg("missing.fpg"));    // -1
```

## map_set_palette, map_get_palette

```
BGDScript   int map_set_palette(int file, int graph, int first, int count, pointer colors)
            int map_get_palette(int file, int graph, int first, int count, pointer colors)
C           int bgc_gfx_map_set_palette(bgc_graph *gr, int first, int count, const bgc_color *colors);
            int bgc_gfx_map_get_palette(bgc_graph *gr, int first, int count, bgc_color *colors);
```

Todos los gráficos tienen 32 bits por píxel; las imágenes con paleta se convierten al cargarlas. Con el *renderer* actual estas funciones no hacen nada y devuelven 0.

## Ejemplo

Crea un gráfico, se lo da a un proceso y lo mueve por la pantalla.

```bgd
import "libmod_gfx";
import "libmod_misc";

process ball(int graph)
begin
    x = 0; y = 100;
    while (x < 320)
        x += 32;
        frame;
    end
    say("ball at " + x);
end

begin
    set_mode(320, 200);
    int g = map_new(8, 8, B_CLEAR);
    map_clear(0, g, rgb(255, 255, 0));
    ball(g);
    while (exists(type ball))
        frame;
    end
    map_unload(0, g);
    say("done");
end
```

```c
#include <stdio.h>
#include <bgdcore/bgdcore.h>
#include <bgdcore/process.h>

static bgc_render ball_render;            /* debe existir mientras esté asignado */

static int ball_exec(bgc_instance *me) {
    BEGIN(me);
    while (ball_render.x < 320) {
        ball_render.x += 32;
        FRAME(100);
    }
    printf("ball at %d\n", (int)ball_render.x);
    END;
}

static void ball_destroy(bgc_instance *me) {
    bgc_instance_detach_render(me);
}

static int main_exec(bgc_instance *me) {
    BEGIN(me);
    bgc_graph *g = bgc_gfx_bitmap_new_syslib(8, 8);
    bgc_gfx_clear_as(g, BGC_BGDCOLOR(255, 255, 0, 255));
    me->user = g;

    bgc_instance_desc d = { 0 };
    d.type = 2;
    d.father = me;
    d.exec = ball_exec;
    d.on_destroy = ball_destroy;
    bgc_instance *ball = bgc_instance_create(&d);
    bgc_render_init(&ball_render);
    ball_render.y = 100;
    ball_render.graph = g->code;
    bgc_instance_attach_render(ball, &ball_render);

    while (bgc_exists(2)) FRAME(100);
    bgc_gfx_grlib_unload_map(0, ((bgc_graph *)me->user)->code);
    puts("done");
    END;
}

int main(void) {
    bgc_config cfg = { .struct_size = sizeof(cfg), .flags = BGC_INIT_GFX };
    if (bgc_init(&cfg) != 0 || bgc_gfx_set_mode(320, 200, 0) < 0) {
        fprintf(stderr, "%s\n", bgc_last_error());
        return 1;
    }
    bgc_instance_desc d = { 0 };
    d.type = 1;
    d.exec = main_exec;
    bgc_instance_create(&d);
    bgc_run();
    bgc_shutdown();
    return 0;
}
```
