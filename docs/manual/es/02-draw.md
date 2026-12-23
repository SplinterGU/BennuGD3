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
BGDScript   int drawing_color(int color)              C   bgc_gfx_drawing_color_r, _g, _b, _a
            int drawing_rgba(byte r, byte g, byte b, byte a)
            int drawing_color(int id, int color)          void bgc_gfx_drawing_set_color(bgc_drawing *d, uint8_t r,
            int drawing_rgba(int id, byte r, byte g,          uint8_t g, uint8_t b, uint8_t a);
                             byte b, byte a)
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
            ... optionally preceded by: int id              bgc_gfx_drawing_set_custom_blend
```

`z` ordena los dibujos entre procesos y textos. `mode` es una constante `BLEND_*`; la forma con seis valores fija `BLEND_CUSTOM`.

## Figuras

Cada figura tiene estas funciones en BGDScript, y en C `bgc_gfx_draw_NOMBRE(graph, clip, ...)` y `bgc_gfx_drawing_NOMBRE(...)`, con los mismos parámetros. `clip` es una región del gráfico, o `NULL`.

| BGDScript | Parámetros | Figura |
|---|---|---|
| `draw_point` | `x, y` | Un píxel |
| `draw_line` | `x1, y1, x2, y2` | Una línea, con los dos extremos incluidos |
| `draw_rectangle`, `draw_rectangle_filled` | `x, y, width, height` | Un rectángulo |
| `draw_rectangle_round`, `..._filled` | `x, y, width, height, radius` | Con las esquinas redondeadas |
| `draw_circle`, `draw_circle_filled` | `x, y, radius` | Un círculo |
| `draw_ellipse`, `draw_ellipse_filled` | `x, y, radius_x, radius_y, angle` | Una elipse, girada `angle` |
| `draw_arc`, `draw_arc_filled` | `x, y, radius, start, end` | Parte de un círculo |
| `draw_sector`, `draw_sector_filled` | `x, y, inner_radius, outer_radius, start, end` | Parte de un anillo |
| `draw_triangle`, `draw_triangle_filled` | `x1, y1, x2, y2, x3, y3` | Un triángulo |
| `draw_curve` (`bezier` en C) | `x1, y1, x2, y2, x3, y3, x4, y4, segments` | Una curva de Bézier |
| `draw_polygon`, `draw_polygon_filled` | `count, points` | Un polígono cerrado |
| `draw_polyline` | `count, points, close` | Líneas encadenadas |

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
C           bgc_gfx_draw_points / lines / rectangles / rectangles_filled, with bgc_point and bgc_irect
```

Cada llamada dibuja todas las figuras como un solo dibujo, mucho más rápido que una llamada por figura. Pueden dejarse fuera del motor con la opción de CMake `-DBGDCORE_MULTIDRAW=OFF`.
