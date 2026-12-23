# 2. Reference: drawing

Points, lines and shapes, on the screen or into a graphic. In BGDScript these functions come from `libmod_gfx`; in C, from `<bgdcore/bgdcore.h>`.

| Function | What it does |
|---|---|
| [`drawing_map`](#drawing_map) | Where to draw |
| [`drawing_color`, `drawing_rgba`](#drawing_color-drawing_rgba) | Color |
| [`draw_set_thickness`, ...](#draw_set_thickness-draw_get_thickness) | Line width |
| [`drawing_z`, `drawing_blendmode`](#drawing_z-drawing_blendmode) | Depth and blending |
| [`draw_point`, `draw_line`, ...](#shapes) | Shapes |
| [`draw_move`, `draw_coords`, `draw_delete`](#draw_move-draw_coords-draw_delete) | Manage drawings on the screen |
| [`draw_points`, ...](#several-shapes-at-once) | Several shapes at once |

## Common concepts

There are two ways of drawing:

- **On the screen** (the default): each call creates a **drawing**, an object that stays there, in every frame, until it is deleted. The call returns its identifier.
- **Into a graphic**, after `drawing_map`: the shape is painted once into the graphic and the call returns 1.

A drawing keeps the color, thickness, depth and blend mode that were set when it was created.

In C there are two families of functions: `bgc_gfx_draw_*` paints into a graphic and `bgc_gfx_drawing_*` creates a drawing. The C examples are lines of a program that has already started the graphics.

## drawing_map

```
BGDScript   int drawing_map(int file, int graph)
C           the first parameter of bgc_gfx_draw_*
```

Chooses the graphic that the next shapes paint into. `drawing_map(0, 0)` goes back to the screen.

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

Sets the color of the next shapes, or changes the one of an existing drawing (returns -1 if `id` is 0). Every shape also accepts a color as an extra last parameter, which is used only for that call.

## draw_set_thickness, draw_get_thickness

```
BGDScript   float draw_set_thickness(float width)        C   bgc_gfx_drawing_thickness
            float draw_set_thickness(int id, float width)    float bgc_gfx_drawing_set_thickness(bgc_drawing *d, float width);
            float draw_get_thickness()
            float draw_get_thickness(int id)                 float bgc_gfx_drawing_get_thickness(const bgc_drawing *d);
```

Line width in pixels of the outlines, 1 by default. `draw_set_thickness` returns the previous one.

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

`z` orders the drawings among processes and texts. `mode` is a `BLEND_*` constant; the form with six values sets `BLEND_CUSTOM`.

## Shapes

Each shape has these BGDScript functions, and in C `bgc_gfx_draw_NAME(graph, clip, ...)` and `bgc_gfx_drawing_NAME(...)`, with the same parameters. `clip` is a region of the graphic, or `NULL`.

| BGDScript | Parameters | Shape |
|---|---|---|
| `draw_point` | `x, y` | A pixel |
| `draw_line` | `x1, y1, x2, y2` | A line, both ends included |
| `draw_rectangle`, `draw_rectangle_filled` | `x, y, width, height` | A rectangle |
| `draw_rectangle_round`, `..._filled` | `x, y, width, height, radius` | With rounded corners |
| `draw_circle`, `draw_circle_filled` | `x, y, radius` | A circle |
| `draw_ellipse`, `draw_ellipse_filled` | `x, y, radius_x, radius_y, angle` | An ellipse, rotated by `angle` |
| `draw_arc`, `draw_arc_filled` | `x, y, radius, start, end` | Part of a circle |
| `draw_sector`, `draw_sector_filled` | `x, y, inner_radius, outer_radius, start, end` | Part of a ring |
| `draw_triangle`, `draw_triangle_filled` | `x1, y1, x2, y2, x3, y3` | A triangle |
| `draw_curve` (`bezier` in C) | `x1, y1, x2, y2, x3, y3, x4, y4, segments` | A Bezier curve |
| `draw_polygon`, `draw_polygon_filled` | `count, points` | A closed polygon |
| `draw_polyline` | `count, points, close` | Connected lines |

All of them are `int`. Angles are in thousandths of a degree, 0 to the right, growing clockwise on the screen. `points` is an array of `g_pointf` (in C, `float` pairs x, y).

```bgd
int g = map_new(64, 64, B_CLEAR);
drawing_map(0, g);
draw_rectangle_filled(10, 10, 8, 4, rgb(1, 2, 3));
say(map_get_pixel(0, g, 17, 13) == rgb(1, 2, 3));    // 1
say(map_get_pixel(0, g, 18, 13));                    // 0
draw_arc_filled(32, 32, 10, 0, 90000);               // lower right quarter
g_pointf p[2];
p[0].x = 1;  p[0].y = 1;
p[1].x = 21; p[1].y = 1;
p[2].x = 1;  p[2].y = 21;
draw_polygon_filled(3, &p);
drawing_map(0, 0);
int circle = draw_circle(160, 100, 40);              // stays on the screen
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

`draw_move` moves a drawing so that its first point is at (x, y). `draw_coords` gives that point and the depth, and returns 1, or -1 if `id` is 0. `draw_delete(0)` removes all the drawings. 

> **Warning:** the identifier is not checked. Using it after deleting the drawing (also with `draw_delete(0)`) can crash the program. Set your variable to 0 when you delete it.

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

## Several shapes at once

```
BGDScript   int draw_points(int count, pointer points)          array of g_pointw
            int draw_lines(int count, pointer points)           count points, joined one after another
            int draw_rectangles(int count, pointer rects)       array of g_rectw
            int draw_rectangles_filled(int count, pointer rects)
C           bgc_gfx_draw_points / lines / rectangles / rectangles_filled, with bgc_point and bgc_irect
```

Each call draws all the shapes as a single drawing, much faster than one call per shape. They can be left out of the engine with the CMake option `-DBGDCORE_MULTIDRAW=OFF`.
