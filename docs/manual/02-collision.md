# 2. Reference: collisions, movement and paths

In BGDScript these functions come from `libmod_gfx`; in C, from `<bgdcore/bgdcore.h>`.

| Function | What it does |
|---|---|
| [`collision`](#collision) | Is a process touching another? |
| [`box_set`, `box_get`, ...](#collision-boxes) | Collision boxes of a graphic |
| [`box_get_real_vertex`](#box_get_real_vertex) | Position of a box on the screen |
| [`advance`, `xadvance`](#advance-xadvance) | Move in a direction |
| [`get_angle`, `get_dist`](#get_angle-get_dist) | Direction and distance between processes |
| [`path_new`, `path_find`, ...](#paths) | Shortest path on a map |

## Common concepts

These functions work on processes that have a position and a `graph`. Angles are in thousandths of a degree, 0 to the right, growing counterclockwise on the screen.

In C a process needs the drawing and collision components: `bgc_gfx_instance_create(&desc, file, graph, x, y)` adds both, and `bgc_gfx_instance_render(o)` gives the position and graphic. The C examples are lines from a callback that receives `me` and has these processes: `me` at (100, 100) and `enemy` (a `bgc_instance *`) at (108, 100), both with a 16x16 graphic. The BGDScript examples are lines of this program:

```bgd-context
process enemy() begin graph = father.graph; x = 108; y = 100; loop frame; end end
```

## collision

```
BGDScript   int collision(int target)
            int collision(int id, int target)
C           int64_t bgc_gfx_collision(bgc_instance *my, int64_t id);
```

Returns the identifier of a process of `target` that touches the caller (or `id`), or 0. `target` is:

- an identifier: that process;
- a type (`type name`): the processes of that type;
- 0: every process;
- `type mouse`: the mouse pointer; returns 1 or 0.

Each call returns the **next** one, so a `while` visits them all; after the 0 it starts again. It starts again in every frame too.

Only processes with the same `ctype` collide, running or frozen. `collision_info` has the data of the last one found: `collided_id`, `collider_cbox` and `collided_cbox` (box codes, -1 for the virtual box) and `penetration_x`, `penetration_y`, how much they overlap; moving the caller by these values separates them.

If the graphic has no collision boxes, a **virtual box** is used: `cshape` (`SHAPE_BOX` (BGDScript) / `BGC_SHAPE_BOX` (C) or `SHAPE_CIRCLE` (BGDScript) / `BGC_SHAPE_CIRCLE` (C)) and `cbox`, by default the whole graphic.

```bgd
graph = map_new(16, 16, B_CLEAR);
map_clear(0, graph, rgb(255, 0, 0));
x = 100; y = 100;
int e = enemy();
int other;
frame;
while ((other = collision(type enemy)))
    say(other == e);                                  // 1
end
say(collision_info.penetration_x + " " + collision_info.penetration_y);    // -8 -16
```

```c
int64_t other;
while ((other = bgc_gfx_collision(me, ENEMY_TYPE))) {
    bgc_signal(other, BGC_SIGNAL_KILL, me);
}
bgc_collider *c = (bgc_collider *)me->collider;
printf("%d %d\n", (int)c->penetration_x, (int)c->penetration_y);    // -8 -16
```

## Collision boxes

```
BGDScript   int box_set(int file, int graph, int code, int shape, int x, int y, int width, int height)
            int box_set(int code, int shape, int x, int y, int width, int height)
            int box_get(int file, int graph, int code, int pointer shape, int pointer x, int pointer y,
                        int pointer width, int pointer height)
            int box_get(int code, int pointer shape, int pointer x, int pointer y, int pointer width,
                        int pointer height)
            int box_get_by_pos(int file, int graph, int pos, int pointer code, int pointer shape,
                               int pointer x, int pointer y, int pointer width, int pointer height)
            int box_get_by_pos(int pos, int pointer code, int pointer shape, int pointer x, int pointer y,
                               int pointer width, int pointer height)
            int box_remove(int file, int graph, int code)
            int box_remove(int code)
C           void bgc_gfx_bitmap_set_cbox(bgc_graph *map, int64_t code, int64_t shape, int64_t x, int64_t y,
                                         int64_t width, int64_t height);
            bgc_cbox *bgc_gfx_bitmap_get_cbox(bgc_graph *map, int64_t code);
            bgc_cbox *bgc_gfx_bitmap_get_cbox_by_pos(bgc_graph *map, int64_t pos);
            void bgc_gfx_bitmap_remove_cbox(bgc_graph *map, int64_t code);
```

A graphic can have several boxes, each with a `code` chosen by the program. The short forms use the graphic of the caller.

- With `SHAPE_BOX` (BGDScript) / `BGC_SHAPE_BOX` (C), (x, y) is the top left corner in the graphic. A width or height of 0 is that of the graphic.
- With `SHAPE_CIRCLE` (BGDScript) / `BGC_SHAPE_CIRCLE` (C), (x, y) is the center and `width` the radius, or one of the constants of the table below; `height` is not used.

| BGDScript | C |
|---|---|
| `GRAPH_SIZE` | `BGC_BITMAP_CB_CIRCLE_GRAPH_SIZE` |
| `GRAPH_WIDTH` | `BGC_BITMAP_CB_CIRCLE_GRAPH_WIDTH` |
| `GRAPH_HEIGHT` | `BGC_BITMAP_CB_CIRCLE_GRAPH_HEIGHT` |
| `GRAPH_MIN_SIZE` | `BGC_BITMAP_CB_CIRCLE_GRAPH_MIN_SIZE` |
| `GRAPH_MAX_SIZE` | `BGC_BITMAP_CB_CIRCLE_GRAPH_MAX_SIZE` |
| `GRAPH_AVERAGE_SIZE` | `BGC_BITMAP_CB_CIRCLE_GRAPH_AVERAGE_SIZE` |

`box_get_by_pos` walks the boxes, `pos` from 0. The `get` functions return 1 if the box exists and 0 otherwise.

```bgd
int g = map_new(16, 16, B_CLEAR);
box_set(0, g, 5, SHAPE_BOX, 1, 2, 3, 4);
int shape, bx, by, bw, bh;
say(box_get(0, g, 5, &shape, &bx, &by, &bw, &bh));    // 1
say(bx + " " + by + " " + bw + " " + bh);             // 1 2 3 4
box_remove(0, g, 5);
say(box_get(0, g, 5, &shape, &bx, &by, &bw, &bh));    // 0
```

```c
bgc_graph *g = bgc_gfx_bitmap_new_syslib(16, 16);
bgc_gfx_bitmap_set_cbox(g, 5, BGC_BITMAP_CB_SHAPE_BOX, 1, 2, 3, 4);
bgc_cbox *box = bgc_gfx_bitmap_get_cbox(g, 5);
printf("%d %d\n", (int)box->x, (int)box->width);    // 1 3
bgc_gfx_bitmap_remove_cbox(g, 5);
```

`box_remove` returns 1, or 0 if the graphic or the box does not exist.

## box_get_real_vertex

```
BGDScript   int box_get_real_vertex(int code, double pointer vertices, int pointer radius)
            int box_get_real_vertex(int file, int graph, int code, double pointer vertices, int pointer radius)
            int box_get_real_vertex(int id, int file, int graph, int code, double pointer vertices,
                                    int pointer radius)
C           int bgc_gfx_get_real_box_vertex(bgc_instance *o, bgc_graph *graph, int64_t code,
                                            double *vertices, int64_t *radius);
```

Where a box is on the screen, with the position, angle, size and mirroring of the process. `code` -1 is the virtual box. For a box, `vertices` receives **8 values**, the x and y of its four corners; for a circle, 2 values, the center, and `radius`.

```bgd
graph = map_new(16, 16, B_CLEAR);
x = 100; y = 100;
box_set(1, SHAPE_BOX, 0, 0, 0, 0);
double v[7];                              // 8 values
int r;
box_get_real_vertex(1, &v, &r);
say((int)v[0] + " " + (int)v[1]);         // 92 92
```

```c
double v[8];
int64_t radius;
bgc_gfx_bitmap_set_cbox(bgc_gfx_instance_graph(me), 1, BGC_BITMAP_CB_SHAPE_BOX, 0, 0, 0, 0);
bgc_gfx_get_real_box_vertex(me, NULL, 1, v, &radius);
printf("%d %d\n", (int)v[0], (int)v[1]);    // 92 92
```

## advance, xadvance

```
BGDScript   int advance(double distance)                 C   void bgc_gfx_advance(bgc_instance *o, double distance);
            int xadvance(int angle, double distance)         void bgc_gfx_xadvance(bgc_instance *o, int64_t angle,
                                                                                   double distance);
```

`advance` moves the process in the direction of its `angle`; `xadvance`, in the direction given. Both always return 1.

```bgd
x = 100; y = 100;
angle = 90000;
advance(10);
say((int)x + " " + (int)y);               // 100 90
xadvance(0, 5);
say((int)x + " " + (int)y);               // 105 90
```

```c
bgc_render *r = bgc_gfx_instance_render(me);
r->angle = 90000;
bgc_gfx_advance(me, 10);
bgc_gfx_xadvance(me, 0, 5);
printf("%d %d\n", (int)r->x, (int)r->y);    // 105 90
```

## get_angle, get_dist

```
BGDScript   int get_angle(int id)                  C   int64_t bgc_gfx_get_angle(const bgc_instance *a, const bgc_instance *b);
            int get_angle(int id1, int id2)
            double get_dist(int id)                    double bgc_gfx_get_distance(bgc_instance *a, bgc_instance *b);
            double get_dist(int id1, int id2)
```

The angle and distance from the caller (or `id1`) to the other process. Both return -1 if a process does not exist.

```bgd
x = 100; y = 100;
int e = enemy();
say(get_angle(e) + " " + (int)get_dist(e));    // 0 8
```

```c
printf("%d %d\n", (int)bgc_gfx_get_angle(me, enemy), (int)bgc_gfx_get_distance(me, enemy));    // 0 8
```

## Paths

```
BGDScript   pointer path_new(int file, int graph)
            pointer path_find(pointer grid, int x0, int y0, int x1, int y1, int options)
            pointer path_find(pointer grid, int x0, int y0, int x1, int y1, int options, int weight, int heuristic)
            int path_free_results(pointer path)
            int path_destroy(pointer grid)
C           bgc_grid *bgc_gfx_path_new(bgc_graph *gr);
            int64_t *bgc_gfx_path_find(bgc_grid *grid, int x0, int y0, int x1, int y1, int options,
                                       int weight, int heuristic);
            free(path);
            void bgc_gfx_path_destroy(bgc_grid *grid);
```

`path_new` makes a grid from a map, one cell per pixel: black or transparent pixels can be walked, the others are walls. It is a copy, so later changes to the map are not seen. The same grid serves for any number of searches: create it once and, if the map changes, create it again.

`path_find` returns the cells from (x0, y0) to (x1, y1), as pairs x, y ended by -1, -1, or `null` if there is no path. `options` is 0 or `PF_DIAG` (BGDScript) / `BGC_PF_DIAG` (C) to allow diagonals. `heuristic` is `PF_MANHATTAN` (BGDScript) / `BGC_PF_MANHATTAN` (C) (the default), `PF_EUCLIDEAN` (BGDScript) / `BGC_PF_EUCLIDEAN` (C), `PF_OCTILE` (BGDScript) / `BGC_PF_OCTILE` (C) or `PF_CHEBYSHEV` (BGDScript) / `BGC_PF_CHEBYSHEV` (C), and a `weight` above 1 searches faster for a path that may not be the shortest. Free each result with `path_free_results`.

```bgd
int m = map_new(10, 5, B_CLEAR);
map_clear(0, m, 5, 0, 5, 3, rgb(255, 255, 255));      // a wall with a gap below
int * grid = (int *) path_new(0, m);
int * p = (int *) path_find(grid, 1, 1, 8, 1, 0);
int cells = 0;
while (p[cells * 2] != -1) cells++; end
say(cells);                                           // 14
path_free_results(p);
path_destroy(grid);
```

```c
bgc_graph *m = bgc_gfx_bitmap_new_syslib(10, 5);
bgc_gfx_clear(m);
bgc_region wall = { .x = 5, .y = 0, .x2 = 5, .y2 = 3 };
bgc_gfx_clear_region_as(m, &wall, BGC_BGDCOLOR(255, 255, 255, 255));
bgc_grid *grid = bgc_gfx_path_new(m);
int64_t *p = bgc_gfx_path_find(grid, 1, 1, 8, 1, 0, 1, BGC_PF_MANHATTAN);
int cells = 0;
while (p[cells * 2] != -1) cells++;
printf("%d\n", cells);                    // 14
free(p);
bgc_gfx_path_destroy(grid);
```
