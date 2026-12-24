# 2. Reference: graphics

Colors, graphics in memory, graphic libraries (FPG) and control points. In BGDScript these functions come from `libmod_gfx`; in C, from `<bgdcore/bgdcore.h>`.

| Function | What it does |
|---|---|
| [`rgb`, `rgba`](#rgb-rgba) | Make a color |
| [`rgb_get`, `rgba_get`](#rgb_get-rgba_get) | Split a color |
| [`map_new`](#map_new) | Create a graphic |
| [`map_load`](#map_load) | Load a graphic |
| [`map_save`](#map_save) | Save a graphic |
| [`map_clone`](#map_clone) | Copy a whole graphic |
| [`map_exists`, `map_unload`](#map_exists-map_unload) | Check and free |
| [`map_name`, `map_set_name`](#map_name-map_set_name) | Name of a graphic |
| [`map_get_pixel`, `map_put_pixel`](#map_get_pixel-map_put_pixel) | Read and write a pixel |
| [`map_clear`](#map_clear) | Fill a graphic |
| [`map_put`](#map_put) | Draw a graphic into another |
| [`map_block_copy`](#map_block_copy) | Copy a rectangle |
| [`map_info`, `map_info_set`](#map_info-map_info_set) | Size and center |
| [`point_get`, ...](#control-points) | Control points |
| [`get_real_point`](#get_real_point) | Screen position of a point of a process |
| [`fpg_new`, `fpg_load`, ...](#graphic-libraries) | Graphic libraries |
| [`map_set_palette`, `map_get_palette`](#map_set_palette-map_get_palette) | Palettes |

## Common concepts

**A graphic** is an image in memory. In BGDScript it is named by two numbers, `file` and `graph`: the library and the code of the graphic inside it. They are the numbers of the `file` and `graph` variables of a process.

- Codes 1 to 999 belong to a library (an FPG). The first library is number 0.
- Codes above 999 are the graphics made by `map_new`, `map_load` and `map_clone`. They are found with any `file`; `0` is usual.

**In C** a graphic is a `bgc_graph *`. `bgc_gfx_bitmap_get(file, graph)` returns it, or `NULL` if there is none, and `graph->code` is its code.

**Video mode.** Set it with `set_mode` (`bgc_gfx_set_mode`) before working with graphics. The C examples are lines of a program that started as in the [last example](#example).

**Coordinates** start at (0, 0), the top left corner of the graphic.

## rgb, rgba

```
BGDScript   int rgb(byte r, byte g, byte b)
            int rgba(byte r, byte g, byte b, byte a)
            int rgb(int file, int graph, byte r, byte g, byte b)
            int rgba(int file, int graph, byte r, byte g, byte b, byte a)
C           BGC_BGDCOLOR(r, g, b, a)
```

A color is the number `0xRRGGBBAA`. `rgb` gives an opaque color (alpha 255). Both also accept `file, graph` before the components, which are ignored.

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

Splits a color into its components. **The variables must be `byte`**: only one byte is written in each, so a wider variable keeps the rest of its previous value. Both also accept `file, graph` before the color, which are ignored.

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

Creates a graphic and returns its code, or 0 if it cannot. With the flag `B_CLEAR` (BGDScript) / `BGC_B_CLEAR` (C) it is cleared to transparent; in C call `bgc_gfx_clear`.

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

Loads a MAP file or an image (PNG and the other formats of SDL_image) and returns its code, or 0 if it cannot.

With a second parameter it loads in the background and returns at once. `result` is `LOAD_WAITING` (BGDScript) / `BGC_LOAD_WAITING` (C) (-2, from `libmod_misc`) while loading and then takes the value that the short form would return. The variable must exist until then.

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
while (*(volatile int64_t *)&r == BGC_LOAD_WAITING) { }    /* a process would call FRAME here */
printf("%d\n", (int)bgc_gfx_bitmap_get(0, r)->width);        // 8
printf("%d\n", (int)bgc_gfx_load_image("missing.png"));      // 0
```

## map_save

```
BGDScript   int map_save(int file, int graph, string filename)
C           int64_t bgc_gfx_map_save(bgc_graph *gr, const char *filename);
```

Saves the graphic as an image; the extension chooses the format (`.png`). Returns 1 on success, and -1 if the graphic does not exist.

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

Makes a copy of a graphic, with its name and control points, and returns its code, or 0. In C the copy has no code: give it one and add it to a library.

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

`map_unload`, also named `map_del`, frees a graphic. It returns 1 if it existed and 0 otherwise.

```bgd
int g = map_new(8, 8);
say(map_exists(0, g));                    // 1
say(map_unload(0, g));                    // 1
say(map_unload(0, g));                    // 0
```

```c
bgc_graph *g = bgc_gfx_bitmap_new_syslib(8, 8);
int64_t code = g->code;                   /* g is not valid after unloading */
printf("%d\n", bgc_gfx_bitmap_get(0, code) != NULL);         // 1
printf("%d\n", (int)bgc_gfx_grlib_unload_map(0, code));      // 1
printf("%d\n", (int)bgc_gfx_grlib_unload_map(0, code));      // 0
```

## map_name, map_set_name

```
BGDScript   string map_name(int file, int graph)                 C   gr->name
            int map_set_name(int file, int graph, string name)
```

The name has up to 63 characters. `map_set_name` returns 1, or 0 if the graphic does not exist. [`map_clone`](#map_clone) has an example.

## map_get_pixel, map_put_pixel

```
BGDScript   int map_get_pixel(int file, int graph, int x, int y)
            int map_put_pixel(int file, int graph, int x, int y, int color)
C           int64_t bgc_gfx_get_pixel(bgc_graph *gr, int64_t x, int64_t y);
            void bgc_gfx_put_pixel(bgc_graph *gr, int64_t x, int64_t y, int64_t color);
```

`map_get_pixel` returns the color, or -1 outside the graphic. `map_put_pixel` replaces the pixel, alpha included, without blending. It returns 1, or 0 if the graphic does not exist or the point is outside it.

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

Fills the whole graphic, or the rectangle between two corners, both included. Without a color it leaves it transparent. Returns 1, or 0 if the graphic does not exist.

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

Draws `src` into `dest`, with the **center** of `src` at (x, y). Returns 1, or 0 if a graphic does not exist.

`angle` is in thousandths of a degree and `size_x`, `size_y` are percentages, as in the variables of a process. `flags` adds `B_HMIRROR` (BGDScript) / `BGC_B_HMIRROR` (C), `B_VMIRROR` (BGDScript) / `BGC_B_VMIRROR` (C), `B_TRANSLUCENT` (BGDScript) / `BGC_B_TRANSLUCENT` (C), `B_NOCOLORKEY` (BGDScript) / `BGC_B_NOCOLORKEY` (C) and others. `r`, `g`, `b` and `alpha` multiply the colors of `src`; 255 leaves them unchanged. `blend_mode` is one of the constants of the table below; `BLEND_CUSTOM` (BGDScript) / `BGC_BLEND_CUSTOM` (C) uses the last six values. In C, pass `BGC_POINT_UNDEFINED` as center to use the one of the graphic.

| BGDScript | C | What it does |
|---|---|---|
| `BLEND_CUSTOM` | `BGC_BLEND_CUSTOM` | Mixes with the factors and equations that you give |
| `BLEND_DISABLED` | `BGC_BLEND_DISABLED` | Automatic, by the flags: with `B_NOCOLORKEY` (BGDScript) / `BGC_B_NOCOLORKEY` (C) it works as `SET`; with `B_ABLEND` (BGDScript) / `BGC_B_ABLEND` (C) as `ADD`; with `B_SBLEND` (BGDScript) / `BGC_B_SBLEND` (C) as `SUBTRACT`; otherwise as `NORMAL` |
| `BLEND_NONE` | `BGC_BLEND_NONE` | The same as `DISABLED` |
| `BLEND_NORMAL` | `BGC_BLEND_NORMAL` | Usual transparency: color = s×a + d×(1−a); alpha = a×a + dA×(1−a) |
| `BLEND_PREMULTIPLIED_ALPHA` | `BGC_BLEND_PREMULTIPLIED_ALPHA` | For colors already multiplied by their alpha: color = s + d×(1−a); alpha = a + dA×(1−a) |
| `BLEND_MULTIPLY` | `BGC_BLEND_MULTIPLY` | Darkens: color = s×d; alpha as in `NORMAL` |
| `BLEND_ADD` | `BGC_BLEND_ADD` | Lightens: color = d + s×a; alpha = a×a + dA |
| `BLEND_SUBTRACT` | `BGC_BLEND_SUBTRACT` | Color = s − d (the source minus the destination, never below 0); alpha = a − dA, which is 0 over an opaque graphic and leaves it invisible |
| `BLEND_MOD_ALPHA` | `BGC_BLEND_MOD_ALPHA` | Keeps the colors; alpha = dA×a |
| `BLEND_SET_ALPHA` | `BGC_BLEND_SET_ALPHA` | Keeps the colors; alpha = a |
| `BLEND_SET` | `BGC_BLEND_SET` | Replaces the destination with the source, alpha included |
| `BLEND_NORMAL_KEEP_ALPHA` | `BGC_BLEND_NORMAL_KEEP_ALPHA` | Color as in `NORMAL`; the alpha of the destination does not change |
| `BLEND_NORMAL_ADD_ALPHA` | `BGC_BLEND_NORMAL_ADD_ALPHA` | Color as in `NORMAL`; alpha = a + dA |
| `BLEND_NORMAL_FACTOR_ALPHA` | `BGC_BLEND_NORMAL_FACTOR_ALPHA` | Color as in `NORMAL`; alpha = a×(1−dA) + dA, so an opaque destination stays opaque |
| `BLEND_ALPHA_MASK` | `BGC_BLEND_ALPHA_MASK` | Keeps the colors; alpha = dA×(1−a): the source erases the destination where it is opaque |

In the table, `s` and `a` are the color and alpha of what is drawn, `d` and `dA` those of the destination (from 0 to 1); names without prefix are the modes of this table. With the software renderer (PS3 built with `use_sdl2`, PS4 with `PS4_RENDERER=software`) only `NORMAL`, `MULTIPLY`, `ADD` and `SET` are available; the other modes draw as `NORMAL`, and the alpha of the destination does not follow these formulas.

```bgd
int src = map_new(3, 3, B_CLEAR);
map_clear(0, src, rgb(1, 2, 3));
int dest = map_new(10, 10, B_CLEAR);
map_put(0, dest, 0, src, 5, 5);                      // covers from (4,4) to (6,6)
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

Copies the rectangle of `src` that starts at (x, y) to the point (dx, dy) of `dest`. The last BGDScript form takes both graphics from the same library. Returns 1, or 0 if a graphic does not exist or the size is not positive. The other parameters are those of [`map_put`](#map_put).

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

`what` is one of the constants of the table below; only the last two can be set. `map_info` returns 0 if the graphic does not exist. `map_info(0, 0, ...)` gives the data of the screen. The same functions are also named `graphic_info` and `graphic_set`, and `map_info` with four parameters is `map_info_set`.

| BGDScript | C | Note |
|---|---|---|
| `G_WIDTH` | `BGC_G_WIDTH` |  |
| `G_HEIGHT` | `BGC_G_HEIGHT` |  |
| `G_DEPTH` | `BGC_G_DEPTH` | 32 |
| `G_CENTER_X` | `BGC_G_CENTER_X` |  |
| `G_CENTER_Y` | `BGC_G_CENTER_Y` |  |

The center is the middle of the graphic until it is set. `center_set(file, graph, x, y)` sets both values, and returns 1 or -1; `map_info_set` with one of them leaves the other as it was, or in the middle if it was not set.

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

## Control points

```
BGDScript   int point_get(int file, int graph, int n, int pointer x, int pointer y)
            int point_set(int file, int graph, int n, int x, int y)
            int point_get_total(int file, int graph)
C           gr->ncpoints, gr->cpoints[n].x, gr->cpoints[n].y
            void bgc_gfx_bitmap_set_cpoint(bgc_graph *map, uint64_t point, int64_t x, int64_t y);
```

A graphic can hold points numbered from 0 to 999. **Point 0 is the center.**

- `point_get` returns 1 and fills `x`, `y`, or 0 if the point is not defined. Point 0 is always available.
- `point_set` returns 1, or -1 if the graphic does not exist or `n` is out of range. It creates the point and leaves undefined the ones below it.
- `point_get_total` returns the last point defined plus one.

In C an undefined point has the value `BGC_CPOINT_UNDEFINED`.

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

Gives where a point of the graphic of a process is on the screen, taking into account its position, angle, size and mirroring. The point is a control point `n`, or (px, py) in the graphic. The first form uses the caller. Returns 1, or 0 if there is no process, graphic or point. An undefined point below the last one gives the position of the process.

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

## Graphic libraries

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

A library holds graphics with codes from 1 to 999.

- `fpg_new` creates an empty one and `fpg_load` loads an FPG file. Both return its number, from 0, or -1.
- With a second parameter `fpg_load` loads in the background, as [`map_load`](#map_load) does.
- `fpg_add` puts a **copy** of a graphic in the library with the given code, replacing the one that had it. It returns the code, or -1 if the library does not exist. Codes greater than 999 are those of the system graphics, whatever `file` is: `fpg_unload` does not free them. It returns 0 if the source graphic does not exist.
- `fpg_unload`, also named `fpg_del`, frees the library and its graphics. It returns 1, or 0 if the library does not exist.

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

All graphics have 32 bits per pixel; images with a palette are converted when they are loaded. With the current renderer these functions do nothing and return 0.

## Example

Makes a graphic, gives it to a process and moves it across the screen.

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

static bgc_render ball_render;            /* must live as long as it is attached */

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
