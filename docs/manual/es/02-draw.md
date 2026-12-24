# 2. Referencia: dibujo

Puntos, líneas y figuras, en la pantalla o dentro de un gráfico. En BGDScript estas funciones vienen de `libmod_gfx`; en C, de `<bgdcore/bgdcore.h>`.

| Función | Qué hace |
|---|---|
| [`drawing_map`](#drawing_map) | Dónde dibujar |
| [`drawing_color`, `drawing_rgba`](#drawing_color-drawing_rgba) | Color |
| [`draw_set_thickness`, ...](#draw_set_thickness-draw_get_thickness) | Grosor de línea |
| [`drawing_z`, `drawing_blendmode`](#drawing_z-drawing_blendmode) | Profundidad y mezcla |
| [`draw_point`, `draw_line`, ...](#figuras) | Figuras |
| [`draw_move`, `draw_coords`, `draw_delete`](#draw_move-draw_coords-draw_delete) | Gestionar los dibujos de la pantalla |
| [`draw_points`, ...](#varias-figuras-a-la-vez) | Varias figuras a la vez |

## Conceptos comunes

Hay dos formas de dibujar:

- **En la pantalla** (por defecto): cada llamada crea un **dibujo**, un objeto que se queda ahí, en todos los *frames*, hasta que se borra. La llamada devuelve su identificador.
- **Dentro de un gráfico**, después de `drawing_map`: la figura se pinta una vez en el gráfico y la llamada devuelve 1.

Un dibujo conserva el color, grosor, profundidad y modo de mezcla que había al crearlo.

En C hay dos familias de funciones: `bgc_gfx_draw_*` pinta en un gráfico y `bgc_gfx_drawing_*` crea un dibujo. Los ejemplos en C son líneas de un programa que ya ha arrancado los gráficos.

## drawing_map

```
BGDScript   int drawing_map(int file, int graph)
C           el primer parámetro de bgc_gfx_draw_*
```

Elige el gráfico en el que pintan las siguientes figuras. `drawing_map(0, 0)` vuelve a la pantalla.

```bgd
int g = map_new(64, 64, B_CLEAR);
drawing_map(0, g);
drawing_rgba(255, 0, 0, 255);
draw_point(1, 1);
say(map_get_pixel(0, g, 1, 1) == rgb(255, 0, 0));    // 1
drawing_map(0, 0);
```

```c
bgc_graph *g = bgc_gfx_bitmap_new_syslib(64, 64);
bgc_gfx_clear(g);
bgc_gfx_drawing_color_r = 255;
bgc_gfx_drawing_color_g = 0;
bgc_gfx_drawing_color_b = 0;
bgc_gfx_drawing_color_a = 255;
bgc_gfx_draw_point(g, NULL, 1, 1);
printf("%d\n", bgc_gfx_get_pixel(g, 1, 1) == (int64_t)BGC_BGDCOLOR(255, 0, 0, 255));    // 1
```

## drawing_color, drawing_rgba

```
BGDScript   int drawing_color(int color)
            int drawing_color(int id, int color)
            int drawing_rgba(byte r, byte g, byte b, byte a)
            int drawing_rgba(int id, byte r, byte g, byte b, byte a)
C           uint8_t bgc_gfx_drawing_color_r, bgc_gfx_drawing_color_g,
                    bgc_gfx_drawing_color_b, bgc_gfx_drawing_color_a;
            void bgc_gfx_drawing_set_color(bgc_drawing *d, uint8_t r, uint8_t g, uint8_t b, uint8_t a);
```

Fija el color de las siguientes figuras, o cambia el de un dibujo existente (devuelve -1 si `id` es 0). Todas las figuras admiten además un color como último parámetro extra, que solo vale para esa llamada.

## draw_set_thickness, draw_get_thickness

```
BGDScript   float draw_set_thickness(float width)        C   bgc_gfx_drawing_thickness
            float draw_set_thickness(int id, float width)    float bgc_gfx_drawing_set_thickness(bgc_drawing *d, float width);
            float draw_get_thickness()
            float draw_get_thickness(int id)                 float bgc_gfx_drawing_get_thickness(const bgc_drawing *d);
```

Grosor en píxeles de las líneas de los contornos, 1 por defecto. `draw_set_thickness` devuelve el anterior.

```bgd
say(draw_set_thickness(5.0) == 1.0);      // 1
say(draw_get_thickness() == 5.0);         // 1
```

```c
printf("%d\n", bgc_gfx_drawing_thickness == 1.0f);    // 1
bgc_gfx_drawing_thickness = 5.0f;
```

## drawing_z, drawing_blendmode

```
BGDScript   int drawing_z()                             C   bgc_gfx_drawing_z
            int drawing_z(int z)
            int drawing_z(int id, int z)                    void bgc_gfx_drawing_set_z(bgc_drawing *d, int64_t z);
            int drawing_blendmode(int mode)                 bgc_gfx_drawing_blend_mode
            int drawing_blendmode(int id, int mode)         void bgc_gfx_drawing_set_blend_mode(bgc_drawing *d, int64_t mode);
            int drawing_blendmode(int src_rgb, int dst_rgb, int src_alpha, int dst_alpha,
                                  int eq_rgb, int eq_alpha)
            int drawing_blendmode(int id, int src_rgb, int dst_rgb, int src_alpha, int dst_alpha,
                                  int eq_rgb, int eq_alpha)        bgc_gfx_drawing_set_custom_blend
```

`z` ordena los dibujos entre procesos y textos. `mode` es una de las constantes de la tabla de abajo; la forma con seis valores fija `BLEND_CUSTOM` (BGDScript) / `BGC_BLEND_CUSTOM` (C).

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

## Figuras

Cada figura tiene estas funciones en BGDScript, y en C `bgc_gfx_draw_NOMBRE(graph, clip, ...)` y `bgc_gfx_drawing_NOMBRE(...)`, con los mismos parámetros. `clip` es una región del gráfico, o `NULL`.

| BGDScript | Parámetros | Figura |
|---|---|---|
| `draw_point` | `x, y` | Un píxel |
| `draw_line` | `x1, y1, x2, y2` | Una línea, con los dos extremos incluidos |
| `draw_rectangle`, `draw_rectangle_filled` | `x, y, width, height` | Un rectángulo |
| `draw_rectangle_round`, `draw_rectangle_round_filled` | `x, y, width, height, radius` | Con las esquinas redondeadas |
| `draw_circle`, `draw_circle_filled` | `x, y, radius` | Un círculo |
| `draw_ellipse`, `draw_ellipse_filled` | `x, y, radius_x, radius_y, angle` | Una elipse, girada `angle` |
| `draw_arc`, `draw_arc_filled` | `x, y, radius, start, end` | Parte de un círculo |
| `draw_sector`, `draw_sector_filled` | `x, y, inner_radius, outer_radius, start, end` | Parte de un anillo |
| `draw_triangle`, `draw_triangle_filled` | `x1, y1, x2, y2, x3, y3` | Un triángulo |
| `draw_curve` (`bezier` en C) | `x1, y1, x2, y2, x3, y3, x4, y4, segments` | Una curva de Bézier |
| `draw_polygon`, `draw_polygon_filled` | `count, points` | Un polígono cerrado |
| `draw_polyline` | `count, points, close` | Líneas encadenadas |

Todas, con y sin color, y sus funciones de C:

```
BGDScript   int draw_point(int x, int y)
            int draw_point(int x, int y, int color)
            int draw_line(int x1, int y1, int x2, int y2)
            int draw_line(int x1, int y1, int x2, int y2, int color)
            int draw_rectangle(int x, int y, int width, int height)
            int draw_rectangle(int x, int y, int width, int height, int color)
            int draw_rectangle_filled(int x, int y, int width, int height)
            int draw_rectangle_filled(int x, int y, int width, int height, int color)
            int draw_rectangle_round(int x, int y, int width, int height, int radius)
            int draw_rectangle_round(int x, int y, int width, int height, int radius, int color)
            int draw_rectangle_round_filled(int x, int y, int width, int height, int radius)
            int draw_rectangle_round_filled(int x, int y, int width, int height, int radius, int color)
            int draw_circle(int x, int y, int radius)
            int draw_circle(int x, int y, int radius, int color)
            int draw_circle_filled(int x, int y, int radius)
            int draw_circle_filled(int x, int y, int radius, int color)
            int draw_ellipse(int x, int y, int radius_x, int radius_y, int angle)
            int draw_ellipse(int x, int y, int radius_x, int radius_y, int angle, int color)
            int draw_ellipse_filled(int x, int y, int radius_x, int radius_y, int angle)
            int draw_ellipse_filled(int x, int y, int radius_x, int radius_y, int angle, int color)
            int draw_arc(int x, int y, int radius, int start, int end)
            int draw_arc(int x, int y, int radius, int start, int end, int color)
            int draw_arc_filled(int x, int y, int radius, int start, int end)
            int draw_arc_filled(int x, int y, int radius, int start, int end, int color)
            int draw_sector(int x, int y, int inner_radius, int outer_radius, int start, int end)
            int draw_sector(int x, int y, int inner_radius, int outer_radius, int start, int end, int color)
            int draw_sector_filled(int x, int y, int inner_radius, int outer_radius, int start, int end)
            int draw_sector_filled(int x, int y, int inner_radius, int outer_radius, int start, int end, int color)
            int draw_triangle(int x1, int y1, int x2, int y2, int x3, int y3)
            int draw_triangle(int x1, int y1, int x2, int y2, int x3, int y3, int color)
            int draw_triangle_filled(int x1, int y1, int x2, int y2, int x3, int y3)
            int draw_triangle_filled(int x1, int y1, int x2, int y2, int x3, int y3, int color)
            int draw_curve(int x1, int y1, int x2, int y2, int x3, int y3, int x4, int y4, int segments)
            int draw_curve(int x1, int y1, int x2, int y2, int x3, int y3, int x4, int y4, int segments, int color)
            int draw_polygon(int count, pointer points)
            int draw_polygon(int count, pointer points, int color)
            int draw_polygon_filled(int count, pointer points)
            int draw_polygon_filled(int count, pointer points, int color)
            int draw_polyline(int count, pointer points, int close)
            int draw_polyline(int count, pointer points, int close, int color)
C           void bgc_gfx_draw_point(bgc_graph * dest, bgc_region * clip, int64_t x, int64_t y);
            bgc_drawing * bgc_gfx_drawing_point(int64_t x, int64_t y);
            void bgc_gfx_draw_line(bgc_graph * dest, bgc_region * clip, int64_t x, int64_t y, int64_t x2, int64_t y2);
            bgc_drawing * bgc_gfx_drawing_line(int64_t x1, int64_t y1, int64_t x2, int64_t y2);
            void bgc_gfx_draw_rectangle(bgc_graph * dest, bgc_region * clip, int64_t x, int64_t y, int64_t w, int64_t h);
            bgc_drawing * bgc_gfx_drawing_rectangle(int64_t x, int64_t y, int64_t w, int64_t h);
            void bgc_gfx_draw_rectangle_filled(bgc_graph * dest, bgc_region * clip, int64_t x, int64_t y, int64_t w, int64_t h);
            bgc_drawing * bgc_gfx_drawing_rectangle_filled(int64_t x, int64_t y, int64_t w, int64_t h);
            void bgc_gfx_draw_rectangle_round(bgc_graph * dest, bgc_region * clip, int64_t x, int64_t y, int64_t x2, int64_t y2, int64_t r);
            bgc_drawing * bgc_gfx_drawing_rectangle_round(int64_t x, int64_t y, int64_t w, int64_t h, int64_t radius);
            void bgc_gfx_draw_rectangle_round_filled(bgc_graph * dest, bgc_region * clip, int64_t x, int64_t y, int64_t x2, int64_t y2, int64_t r);
            bgc_drawing * bgc_gfx_drawing_rectangle_round_filled(int64_t x, int64_t y, int64_t w, int64_t h, int64_t radius);
            void bgc_gfx_draw_circle(bgc_graph * dest, bgc_region * clip, int64_t x, int64_t y, int64_t r, int64_t * cache_size, void ** cache);
            bgc_drawing * bgc_gfx_drawing_circle(int64_t x, int64_t y, int64_t radius);
            void bgc_gfx_draw_circle_filled(bgc_graph * dest, bgc_region * clip, int64_t x, int64_t y, int64_t r, int64_t * cache_size, void ** cache);
            bgc_drawing * bgc_gfx_drawing_circle_filled(int64_t x, int64_t y, int64_t radius);
            void bgc_gfx_draw_ellipse(bgc_graph * dest, bgc_region * clip, int64_t x, int64_t y, int64_t rx, int64_t ry, int64_t degrees);
            bgc_drawing * bgc_gfx_drawing_ellipse(int64_t x, int64_t y, int64_t rx, int64_t ry, int64_t degrees);
            void bgc_gfx_draw_ellipse_filled(bgc_graph * dest, bgc_region * clip, int64_t x, int64_t y, int64_t rx, int64_t ry, int64_t degrees);
            bgc_drawing * bgc_gfx_drawing_ellipse_filled(int64_t x, int64_t y, int64_t rx, int64_t ry, int64_t degrees);
            void bgc_gfx_draw_arc(bgc_graph * dest, bgc_region * clip, int64_t x, int64_t y, int64_t r, int64_t start_angle, int64_t end_angle);
            bgc_drawing * bgc_gfx_drawing_arc(int64_t x, int64_t y, int64_t radius, int64_t start_angle, int64_t end_angle);
            void bgc_gfx_draw_arc_filled(bgc_graph * dest, bgc_region * clip, int64_t x, int64_t y, int64_t r, int64_t start_angle, int64_t end_angle);
            bgc_drawing * bgc_gfx_drawing_arc_filled(int64_t x, int64_t y, int64_t radius, int64_t start_angle, int64_t end_angle);
            void bgc_gfx_draw_sector(bgc_graph * dest, bgc_region * clip, int64_t x, int64_t y, int64_t inner_radius, int64_t outer_radius, int64_t start_angle, int64_t end_angle);
            bgc_drawing * bgc_gfx_drawing_sector(int64_t x, int64_t y, int64_t inner_radius, int64_t outer_radius, int64_t start_angle, int64_t end_angle);
            void bgc_gfx_draw_sector_filled(bgc_graph * dest, bgc_region * clip, int64_t x, int64_t y, int64_t inner_radius, int64_t outer_radius, int64_t start_angle, int64_t end_angle);
            bgc_drawing * bgc_gfx_drawing_sector_filled(int64_t x, int64_t y, int64_t inner_radius, int64_t outer_radius, int64_t start_angle, int64_t end_angle);
            void bgc_gfx_draw_triangle(bgc_graph * dest, bgc_region * clip, int64_t x, int64_t y, int64_t x2, int64_t y2, int64_t x3, int64_t y3);
            bgc_drawing * bgc_gfx_drawing_triangle(int64_t x1, int64_t y1, int64_t x2, int64_t y2, int64_t x3, int64_t y3);
            void bgc_gfx_draw_triangle_filled(bgc_graph * dest, bgc_region * clip, int64_t x, int64_t y, int64_t x2, int64_t y2, int64_t x3, int64_t y3);
            bgc_drawing * bgc_gfx_drawing_triangle_filled(int64_t x1, int64_t y1, int64_t x2, int64_t y2, int64_t x3, int64_t y3);
            void bgc_gfx_draw_bezier(bgc_graph * dest, bgc_region * clip, int64_t x1, int64_t y1, int64_t x2, int64_t y2, int64_t x3, int64_t y3, int64_t x4, int64_t y4, int64_t level, int64_t * cache_size, void ** cache);
            bgc_drawing * bgc_gfx_drawing_bezier(int64_t x1, int64_t y1, int64_t x2, int64_t y2, int64_t x3, int64_t y3, int64_t x4, int64_t y4, int64_t level);
            void bgc_gfx_draw_polygon(bgc_graph * dest, bgc_region * clip, int nun_vertices, float * vertices);
            bgc_drawing * bgc_gfx_drawing_polygon(int64_t num_vertices, float * vertices);
            void bgc_gfx_draw_polygon_filled(bgc_graph * dest, bgc_region * clip, int nun_vertices, float * vertices);
            bgc_drawing * bgc_gfx_drawing_polygon_filled(int64_t num_vertices, float * vertices);
            void bgc_gfx_draw_polyline(bgc_graph * dest, bgc_region * clip, int nun_vertices, float * vertices, int close_loop);
            bgc_drawing * bgc_gfx_drawing_polyline(int64_t num_vertices, float * vertices, int64_t close_loop);
```

Todas son `int`. Los ángulos van en milésimas de grado, 0 hacia la derecha, y crecen en el sentido de las agujas del reloj en la pantalla. `points` es un *array* de `g_pointf` (en C, parejas x, y de `float`).

```bgd
int g = map_new(64, 64, B_CLEAR);
drawing_map(0, g);
draw_rectangle_filled(10, 10, 8, 4, rgb(1, 2, 3));
say(map_get_pixel(0, g, 17, 13) == rgb(1, 2, 3));    // 1
say(map_get_pixel(0, g, 18, 13));                    // 0
draw_arc_filled(32, 32, 10, 0, 90000);               // cuarto inferior derecho
g_pointf p[2];
p[0].x = 1;  p[0].y = 1;
p[1].x = 21; p[1].y = 1;
p[2].x = 1;  p[2].y = 21;
draw_polygon_filled(3, &p);
drawing_map(0, 0);
int circle = draw_circle(160, 100, 40);              // se queda en la pantalla
draw_delete(circle);
```

```c
bgc_graph *g = bgc_gfx_bitmap_new_syslib(64, 64);
bgc_gfx_clear(g);
bgc_gfx_drawing_color_r = 1;
bgc_gfx_drawing_color_g = 2;
bgc_gfx_drawing_color_b = 3;
bgc_gfx_drawing_color_a = 255;
bgc_gfx_draw_rectangle_filled(g, NULL, 10, 10, 8, 4);
printf("%d\n", bgc_gfx_get_pixel(g, 17, 13) == (int64_t)BGC_BGDCOLOR(1, 2, 3, 255));    // 1
printf("%d\n", (int)bgc_gfx_get_pixel(g, 18, 13));                                      // 0
bgc_gfx_draw_arc_filled(g, NULL, 32, 32, 10, 0, 90000);
float p[] = { 1, 1,  21, 1,  1, 21 };
bgc_gfx_draw_polygon_filled(g, NULL, 3, p);
bgc_drawing *circle = bgc_gfx_drawing_circle(160, 100, 40);
bgc_gfx_drawing_destroy(circle);
```

## draw_move, draw_coords, draw_delete

```
BGDScript   int draw_move(int id, int x, int y)       C   void bgc_gfx_drawing_move(bgc_drawing *d, int64_t x, int64_t y);
            int draw_coords(int id, int pointer x,        void bgc_gfx_drawing_get_position(const bgc_drawing *d,
                            int pointer y, int pointer z)     int64_t *x, int64_t *y, int64_t *z);
            int draw_delete(int id)                       void bgc_gfx_drawing_destroy(bgc_drawing *d);
                                                          void bgc_gfx_drawing_destroy_all(void);
```

`draw_move` mueve un dibujo para que su primer punto quede en (x, y). `draw_coords` da ese punto y la profundidad, y devuelve 1, o -1 si `id` es 0. `draw_delete(0)` elimina todos los dibujos. 

> **Aviso:** el identificador no se comprueba. Usarlo después de borrar el dibujo (también con `draw_delete(0)`) puede hacer fallar el programa. Pon tu variable a 0 cuando lo borres.

```bgd
int d = draw_rectangle(1, 2, 3, 4);
draw_move(d, 7, 8);
int px, py, pz;
draw_coords(d, &px, &py, &pz);
say(px + " " + py);                       // 7 8
draw_delete(d);
```

```c
bgc_drawing *d = bgc_gfx_drawing_rectangle(1, 2, 3, 4);
bgc_gfx_drawing_move(d, 7, 8);
int64_t x, y, z;
bgc_gfx_drawing_get_position(d, &x, &y, &z);
printf("%d %d\n", (int)x, (int)y);        // 7 8
bgc_gfx_drawing_destroy(d);
```

## Varias figuras a la vez

```
BGDScript   int draw_points(int count, pointer points)          array de g_pointw
            int draw_lines(int count, pointer points)           count puntos, unidos uno tras otro
            int draw_rectangles(int count, pointer rects)       array de g_rectw
            int draw_rectangles_filled(int count, pointer rects)
C           void bgc_gfx_draw_points(bgc_graph * dest, bgc_region * clip, int64_t count, bgc_point * points);
            bgc_drawing * bgc_gfx_drawing_points(int64_t count, bgc_point * points);
            void bgc_gfx_draw_lines(bgc_graph * dest, bgc_region * clip, int64_t count, bgc_point * points);
            bgc_drawing * bgc_gfx_drawing_lines(int64_t count, bgc_point * points);
            void bgc_gfx_draw_rectangles(bgc_graph * dest, bgc_region * clip, int64_t count, bgc_irect * rects);
            bgc_drawing * bgc_gfx_drawing_rectangles(int64_t count, bgc_irect * rects);
            void bgc_gfx_draw_rectangles_filled(bgc_graph * dest, bgc_region * clip, int64_t count, bgc_irect * rects);
            bgc_drawing * bgc_gfx_drawing_rectangles_filled(int64_t count, bgc_irect * rects);
```

Cada llamada dibuja todas las figuras como un solo dibujo, mucho más rápido que una llamada por figura. Pueden dejarse fuera del motor con la opción de CMake `-DBGDCORE_MULTIDRAW=OFF`.
