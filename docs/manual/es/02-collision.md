# 2. Referencia: colisiones, movimiento y caminos

En BGDScript estas funciones vienen de `libmod_gfx`; en C, de `<bgdcore/bgdcore.h>`.

| Función | Qué hace |
|---|---|
| [`collision`](#collision) | ¿Un proceso está tocando a otro? |
| [`box_set`, `box_get`, ...](#cajas-de-colisión) | Cajas de colisión de un gráfico |
| [`box_get_real_vertex`](#box_get_real_vertex) | Posición de una caja en la pantalla |
| [`advance`, `xadvance`](#advance-xadvance) | Moverse en una dirección |
| [`get_angle`, `get_dist`](#get_angle-get_dist) | Dirección y distancia entre procesos |
| [`path_new`, `path_find`, ...](#caminos) | Camino más corto en un mapa |

## Conceptos comunes

Estas funciones trabajan con procesos que tienen posición y un `graph`. Los ángulos van en milésimas de grado, 0 hacia la derecha, y crecen en sentido contrario a las agujas del reloj en la pantalla.

En C un proceso necesita los componentes de dibujo y de colisión: `bgc_gfx_instance_create(&desc, file, graph, x, y)` añade los dos, y `bgc_gfx_instance_render(o)` da la posición y el gráfico. Los ejemplos en C son líneas de un *callback* que recibe `me` y tiene estos procesos: `me` en (100, 100) y `enemy` (un `bgc_instance *`) en (108, 100), los dos con un gráfico de 16x16. Los ejemplos en BGDScript son líneas de este programa:

```bgd-context
process enemy() begin graph = father.graph; x = 108; y = 100; loop frame; end end
```

## collision

```
BGDScript   int collision(int target)
            int collision(int id, int target)
C           int64_t bgc_gfx_collision(bgc_instance *my, int64_t id);
```

Devuelve el identificador de un proceso de `target` que toca al que llama (o a `id`), o 0. `target` es:

- un identificador: ese proceso;
- un tipo (`type nombre`): los procesos de ese tipo;
- 0: todos los procesos;
- `type mouse`: el puntero del ratón; devuelve 1 o 0.

Cada llamada devuelve el **siguiente**, así que un `while` los recorre todos; después del 0 vuelve a empezar. También vuelve a empezar en cada *frame*.

Solo colisionan los procesos con el mismo `ctype`, en ejecución o congelados. `collision_info` tiene los datos de la última encontrada: `collided_id`, `collider_cbox` y `collided_cbox` (códigos de caja, -1 para la virtual) y `penetration_x`, `penetration_y`, cuánto se solapan; mover al que llama esos valores los separa.

Si el gráfico no tiene cajas de colisión se usa una **caja virtual**: `cshape` (`SHAPE_BOX` (BGDScript) / `BGC_SHAPE_BOX` (C) o `SHAPE_CIRCLE` (BGDScript) / `BGC_SHAPE_CIRCLE` (C)) y `cbox`, por defecto el gráfico entero.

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

## Cajas de colisión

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

Un gráfico puede tener varias cajas, cada una con un `code` que elige el programa. Las formas cortas usan el gráfico del que llama.

- Con `SHAPE_BOX` (BGDScript) / `BGC_SHAPE_BOX` (C), (x, y) es la esquina superior izquierda dentro del gráfico. Un ancho o alto de 0 es el del gráfico.
- Con `SHAPE_CIRCLE` (BGDScript) / `BGC_SHAPE_CIRCLE` (C), (x, y) es el centro y `width` el radio, o una de las constantes de la tabla de abajo; `height` no se usa.

| BGDScript | C |
|---|---|
| `GRAPH_SIZE` | `BGC_BITMAP_CB_CIRCLE_GRAPH_SIZE` |
| `GRAPH_WIDTH` | `BGC_BITMAP_CB_CIRCLE_GRAPH_WIDTH` |
| `GRAPH_HEIGHT` | `BGC_BITMAP_CB_CIRCLE_GRAPH_HEIGHT` |
| `GRAPH_MIN_SIZE` | `BGC_BITMAP_CB_CIRCLE_GRAPH_MIN_SIZE` |
| `GRAPH_MAX_SIZE` | `BGC_BITMAP_CB_CIRCLE_GRAPH_MAX_SIZE` |
| `GRAPH_AVERAGE_SIZE` | `BGC_BITMAP_CB_CIRCLE_GRAPH_AVERAGE_SIZE` |

`box_get_by_pos` recorre las cajas, con `pos` desde 0. Las funciones `get` devuelven 1 si la caja existe y 0 si no.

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

`box_remove` devuelve 1, o 0 si el gráfico o la caja no existen.

## box_get_real_vertex

```
BGDScript   int box_get_real_vertex(int code, double pointer vertices, int pointer radius)
            int box_get_real_vertex(int file, int graph, int code, double pointer vertices, int pointer radius)
            int box_get_real_vertex(int id, int file, int graph, int code, double pointer vertices,
                                    int pointer radius)
C           int bgc_gfx_get_real_box_vertex(bgc_instance *o, bgc_graph *graph, int64_t code,
                                            double *vertices, int64_t *radius);
```

Dónde está una caja en la pantalla, con la posición, el ángulo, el tamaño y el espejado del proceso. `code` -1 es la caja virtual. Para un rectángulo, `vertices` recibe **8 valores**, la x y la y de sus cuatro esquinas; para un círculo, 2 valores, el centro, y `radius`.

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

`advance` mueve el proceso en la dirección de su `angle`; `xadvance`, en la dirección indicada. Las dos devuelven siempre 1.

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

El ángulo y la distancia desde el que llama (o `id1`) hasta el otro proceso. Las dos devuelven -1 si un proceso no existe.

```bgd
x = 100; y = 100;
int e = enemy();
say(get_angle(e) + " " + (int)get_dist(e));    // 0 8
```

```c
printf("%d %d\n", (int)bgc_gfx_get_angle(me, enemy), (int)bgc_gfx_get_distance(me, enemy));    // 0 8
```

## Caminos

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

`path_new` crea una rejilla a partir de un mapa, una celda por píxel: los píxeles negros o transparentes se pueden recorrer; los demás son muros. Es una copia, así que los cambios posteriores en el mapa no se ven. La misma rejilla sirve para todas las búsquedas que hagan falta: se crea una vez y, si el mapa cambia, se vuelve a crear.

`path_find` devuelve las celdas desde (x0, y0) hasta (x1, y1), en parejas x, y terminadas en -1, -1, o `null` si no hay camino. `options` es 0 o `PF_DIAG` (BGDScript) / `BGC_PF_DIAG` (C) para permitir diagonales. `heuristic` es `PF_MANHATTAN` (BGDScript) / `BGC_PF_MANHATTAN` (C) (la predeterminada), `PF_EUCLIDEAN` (BGDScript) / `BGC_PF_EUCLIDEAN` (C), `PF_OCTILE` (BGDScript) / `BGC_PF_OCTILE` (C) o `PF_CHEBYSHEV` (BGDScript) / `BGC_PF_CHEBYSHEV` (C), y un `weight` mayor que 1 busca más rápido un camino que quizá no sea el más corto. Libera cada resultado con `path_free_results`.

```bgd
int m = map_new(10, 5, B_CLEAR);
map_clear(0, m, 5, 0, 5, 3, rgb(255, 255, 255));      // un muro con un hueco abajo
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
