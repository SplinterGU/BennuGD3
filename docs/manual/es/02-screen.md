# 2. Referencia: pantalla y ventana

Modo de vídeo, velocidad de *frames*, ventana, regiones de recorte, *scrolls* y fundidos. En BGDScript estas funciones vienen de `libmod_gfx`; en C, de `<bgdcore/bgdcore.h>`.

| Función | Qué hace |
|---|---|
| [`set_mode`](#set_mode) | Abrir la pantalla |
| [`get_renderer`](#get_renderer) | *Renderer* en uso |
| [`set_fps`](#set_fps) | *Frames* por segundo |
| [`window_set_title`, ...](#ventana) | La ventana |
| [`desktop_get_size`, `display_get_orientation`](#desktop_get_size-display_get_orientation) | El monitor |
| [`texture_set_quality`](#texture_set_quality) | Suavizado al escalar |
| [`screen_get`](#screen_get) | Capturar la pantalla |
| [`region_define`, `region_out`](#regiones) | Regiones de recorte |
| [`scroll_start`, `scroll_stop`, `scroll_move`](#scrolls) | *Scrolls* |
| [`fade`, `fade_on`, `fade_off`](#fundidos) | Fundidos |

## Conceptos comunes

La pantalla se dibuja una vez por *frame*, cuando todos los procesos han ejecutado su `frame`: el fondo, los procesos con `graph`, los *scrolls* y los textos, ordenados por `z`.

Los ejemplos en C son líneas de un programa que ya ha arrancado los gráficos, como en [gráficos](02-graphics.md#ejemplo). En C las variables globales de esta página son campos de `bgc_gfx_state`.

## set_mode

```
BGDScript   int set_mode(int width, int height)
            int set_mode(int width, int height, int flags)
C           int bgc_gfx_set_mode(int width, int height, int flags);
```

Crea la ventana o la cambia. Devuelve 0, o -1 si no puede. Un ancho o alto de 0 toma el tamaño del monitor.

| *Flag* (BGDScript) | C | Efecto |
|---|---|---|
| `MODE_WINDOW` | `BGC_MODE_WINDOW` | Una ventana (0, el valor por defecto) |
| `MODE_FULLSCREEN` | `BGC_MODE_FULLSCREEN` | Pantalla completa |
| `MODE_FRAMELESS` | `BGC_MODE_FRAMELESS` | Ventana sin bordes |
| `MODE_GRAB_INPUT` | `BGC_MODE_GRAB_INPUT` | Retiene ratón y teclado en la ventana |
| `MODE_WAITVSYNC` | `BGC_MODE_WAITVSYNC` | Espera al sincronismo vertical |
| `MODE_VULKAN`, `MODE_OPENGL` | `BGC_MODE_VULKAN`, `BGC_MODE_OPENGL` | Fuerza el *renderer*; solo al crear la ventana |

En C los nombres empiezan por `BGC_`. En Android la pantalla es siempre completa.

**Escalado.** Para dibujar con una resolución y mostrar otra, pon `screen.scale_resolution` a `ancho * 10000 + alto` de la ventana **antes** de `set_mode`; 0 toma el tamaño del monitor y -1 (el valor por defecto) no escala. `screen.scale_resolution_aspectratio` es `SRA_PRESERVE` (BGDScript) / `BGC_SRA_PRESERVE` (C) (bandas negras), `SRA_OVERSCAN` (BGDScript) / `BGC_SRA_OVERSCAN` (C) (recorta) o `SRA_FIT` (BGDScript) / `BGC_SRA_FIT` (C) (estira). `screen.fullscreen` = 1 es lo mismo que el *flag*. Las variables de entorno `SCALE_RESOLUTION` y `SCALE_RESOLUTION_ASPECTRATIO` mandan sobre las dos. Al escalar, todo se dibuja a la resolución de `set_mode` y el fotograma terminado se amplía a la ventana, así que las rotaciones, los *zooms* y las figuras se ven con el mismo tamaño de píxel que el resto.

```bgd
say(set_mode(320, 200, MODE_WAITVSYNC));  // 0
screen.scale_resolution = 06400400;
screen.scale_resolution_aspectratio = SRA_PRESERVE;
set_mode(320, 200);                       // 320x200 mostrado en una ventana de 640x400
```

```c
printf("%d\n", bgc_gfx_set_mode(320, 200, BGC_MODE_WAITVSYNC));    // 0
bgc_gfx_state.screen.scale_resolution = 6400400;
bgc_gfx_state.screen.scale_resolution_aspectratio = BGC_SRA_PRESERVE;
bgc_gfx_set_mode(320, 200, 0);
```

## get_renderer

```
BGDScript   string get_renderer()
C           const char *bgc_gfx_get_renderer(void);
```

Devuelve `"vulkan"`, `"opengl"` o una *string* vacía antes de `set_mode`. Por defecto se intenta primero Vulkan y después OpenGL. La variable de entorno `VIDEO_RENDERER` (`vulkan`, `opengl`, `auto`) tiene prioridad sobre los *flags*.

```bgd
string r = get_renderer();
say(r == "vulkan" || r == "opengl");      // 1
```

```c
const char *r = bgc_gfx_get_renderer();
printf("%d\n", strcmp(r, "vulkan") == 0 || strcmp(r, "opengl") == 0);    // 1
```

## set_fps

```
BGDScript   int set_fps(int fps, int skip)
C           void bgc_gfx_set_fps(int64_t fps, int64_t skip);
```

Fija los *frames* por segundo; 0 es sin límite. `skip` es el número de *frames* que pueden quedar sin dibujar seguidos cuando la máquina va demasiado lenta. Devuelve `fps`. El valor por defecto es 60.

`frame_info` tiene los datos del último *frame*: `fps` (*frames* dibujados en el último segundo), `speed_gauge` (porcentaje de la velocidad pedida), `frame_time` (segundos) y `frames_count`.

```bgd
say(set_fps(30, 0));                      // 30
frame;
double seconds = frame_info.frame_time;
```

```c
bgc_gfx_set_fps(30, 0);
double seconds = bgc_gfx_state.frame_info.frame_time;
(void)seconds;
```

## Ventana

```
BGDScript   int window_set_title(string title)        C   void bgc_gfx_set_caption(char *title);
            int window_set_icon(int file, int graph)      int bgc_gfx_set_icon(bgc_graph *map);
            int window_move(int x, int y)                 int bgc_gfx_window_move(int64_t x, int64_t y);
            int window_get_pos(int pointer x,             int bgc_gfx_window_get_pos(int64_t *x, int64_t *y);
                               int pointer y)
            int window_get_size(int pointer w,            int bgc_gfx_window_get_size(int64_t *w, int64_t *h,
                                int pointer h,                int64_t *max_w, int64_t *max_h,
                                int pointer max_w,            int64_t *min_w, int64_t *min_h);
                                int pointer max_h,
                                int pointer min_w,
                                int pointer min_h)
            int window_show()                             int bgc_gfx_window_show(void);
            int window_hide()                             int bgc_gfx_window_hide(void);
            int window_minimize()                         int bgc_gfx_window_minimize(void);
            int window_maximize()                         int bgc_gfx_window_maximize(void);
            int window_restore()                          int bgc_gfx_window_restore(void);
            int window_raise()                            int bgc_gfx_window_raise(void);
            int window_set_dpi_aware()                    int bgc_gfx_window_set_dpi_aware(void);
```

`window_move` se llama también `window_set_pos`. `window_get_pos` devuelve -1 en pantalla completa. Un máximo o mínimo de 0 significa sin límite. `window_set_dpi_aware` solo tiene efecto en Windows.

`wm_info` dice qué le pasó a la ventana: `exit_status` vale 1 durante el *frame* en que el usuario pidió cerrarla (el programa decide qué hacer); `window_status` es 0 si está minimizada; `focus_status` y `mouse_status` valen 1 mientras tiene el foco del teclado y el ratón.

```bgd
int w, h, mw, mh, nw, nh;
window_set_title("My game");
window_get_size(&w, &h, &mw, &mh, &nw, &nh);
say(w + " " + h);                         // 320 200
if (wm_info.exit_status) exit(); end
```

```c
int64_t w, h, mw, mh, nw, nh;
bgc_gfx_set_caption("My game");
bgc_gfx_window_get_size(&w, &h, &mw, &mh, &nw, &nh);
printf("%d %d\n", (int)w, (int)h);        // 320 200
if (bgc_gfx_state.wm_info.exit_status) bgc_quit(0);
```

## desktop_get_size, display_get_orientation

```
BGDScript   int desktop_get_size(int pointer w, int pointer h)
            int display_get_orientation()
C           int bgc_gfx_desktop_get_size(int64_t *w, int64_t *h);
            int bgc_gfx_display_get_orientation(void);
```

El tamaño del escritorio (1, o -1 si no se sabe) y la orientación del monitor, que es una de las constantes de la tabla de abajo.

| BGDScript | C |
|---|---|
| `ORIENTATION_UNKNOWN` | `BGC_ORIENTATION_UNKNOWN` |
| `ORIENTATION_LANDSCAPE` | `BGC_ORIENTATION_LANDSCAPE` |
| `ORIENTATION_PORTRAIT` | `BGC_ORIENTATION_PORTRAIT` |
| `ORIENTATION_LANDSCAPE_FLIPPED` | `BGC_ORIENTATION_LANDSCAPE_FLIPPED` |
| `ORIENTATION_PORTRAIT_FLIPPED` | `BGC_ORIENTATION_PORTRAIT_FLIPPED` |

```bgd
int w, h;
say(desktop_get_size(&w, &h));            // 1
```

```c
int64_t w, h;
printf("%d\n", bgc_gfx_desktop_get_size(&w, &h));    // 1
```

## texture_set_quality

```
BGDScript   int texture_set_quality(int quality)
C           int64_t bgc_gfx_set_texture_quality(int64_t quality);
```

`Q_NEAREST` (BGDScript) / `BGC_Q_NEAREST` (C) (píxeles nítidos), `Q_LINEAR` (BGDScript) / `BGC_Q_LINEAR` (C), `Q_BEST` (BGDScript) / `BGC_Q_BEST` (C) o `Q_MIPMAP` (BGDScript) / `BGC_Q_MIPMAP` (C). Se aplica a los gráficos que se creen o carguen **después**. Devuelve 1, o 0 con cualquier otro valor.

```bgd
texture_set_quality(Q_LINEAR);
```

```c
bgc_gfx_set_texture_quality(BGC_Q_LINEAR);
```

## screen_get

```
BGDScript   int screen_get()
C           bgc_graph *bgc_gfx_g_get_screen(void);
```

Crea un gráfico con lo que hay en la pantalla y devuelve su código, o 0. Descárgalo cuando ya no haga falta. El gráfico tiene el tamaño dado a `set_mode`, sea cual sea el de la ventana.

```bgd
frame;
int shot = screen_get();
say(map_info(0, shot, G_WIDTH));          // 320
map_unload(0, shot);
```

```c
bgc_graph *shot = bgc_gfx_g_get_screen();
printf("%d\n", (int)shot->width);         // 320
bgc_gfx_grlib_unload_map(0, shot->code);
```

## Regiones

```
BGDScript   int region_define(int region, int x, int y, int width, int height)
            int region_out(int id, int region)
C           void bgc_gfx_region_define(int64_t region, int64_t x, int64_t y, int64_t width, int64_t height);
            int bgc_gfx_region_is_out(bgc_region *a, bgc_region *b);
```

Una región es un rectángulo de la pantalla. Un proceso cuya variable `region` es un número de región solo se dibuja dentro de ella. La región 0 es la pantalla entera y no puede cambiarse; las regiones 1 a 255 se definen con `region_define`, que devuelve el número, o -1 si no puede definirse.

`region_out` devuelve 1 si el gráfico del proceso está totalmente fuera de la región, y 0 si está al menos en parte dentro, o si no hay proceso o gráfico. En C, da a `bgc_gfx_region_is_out` la región y la caja de `bgc_gfx_instance_get_bbox`.

```bgd
region_define(1, 0, 0, 100, 100);
graph = map_new(16, 16, B_CLEAR);
x = 50; y = 50;
frame;
say(region_out(id, 1));                   // 0
x = 500;
frame;
say(region_out(id, 1));                   // 1
```

```c
bgc_gfx_region_define(1, 0, 0, 100, 100);
bgc_region box = { .x = 500, .y = 40, .x2 = 515, .y2 = 55 };
printf("%d\n", bgc_gfx_region_is_out(bgc_gfx_region_get(1), &box));    // 1
```

## *Scrolls*

```
BGDScript   int scroll_start(int n, int file, int graph, int back, int region, int flags)
            int scroll_start(int n, int file, int graph, int back_file, int back, int region, int flags)
            int scroll_start(int n, int file, int graph, int back_file, int back, int region, int flags,
                             int dest_file, int dest_graph)
            int scroll_stop(int n)
            int scroll_move(int n)
C           void bgc_gfx_scroll_start(int64_t n, int64_t fileid, int64_t graphid, int64_t filebackid,
                             int64_t backid, int64_t region, int64_t flags, int64_t destfile, int64_t destid);
            void bgc_gfx_scroll_stop(int64_t n);
            void bgc_gfx_scroll_update(int64_t n);
```

Un *scroll* muestra, dentro de una región, una parte de un gráfico más grande que ella, sobre un segundo gráfico opcional (`back`, 0 para ninguno). Hay 64, numerados desde 0. Con `dest_file` y `dest_graph` se dibuja en un gráfico en vez de en la pantalla.

`scroll_start` devuelve 0 si `n` está fuera de rango, y `scroll_stop` devuelve 0 si no hay un *scroll* con ese número.

`flags` repite el gráfico en vez de detenerse en sus bordes: `SCROLL_HWRAP` (BGDScript) / `BGC_SCROLL_HWRAP` (C) en horizontal y `SCROLL_VWRAP` (BGDScript) / `BGC_SCROLL_VWRAP` (C) en vertical para `graph`, `SCROLL_BACK_HWRAP` (BGDScript) / `BGC_SCROLL_BACK_HWRAP` (C) y `SCROLL_BACK_VWRAP` (BGDScript) / `BGC_SCROLL_BACK_VWRAP` (C) para `back` (en C, con `BGC_` delante).

Cada *scroll* se controla con `scroll[n]` (en C, `bgc_gfx_state.scroll_extra[n]`):

| Campo | Significado |
|---|---|
| `x0`, `y0` | Posición en el gráfico principal |
| `x1`, `y1` | Posición en el gráfico de fondo |
| `z` | Profundidad, 512 por defecto |
| `camera` | Identificador de un proceso al que sigue el *scroll* |
| `speed` | Máximo de píxeles por *frame* al seguir; 0 es sin límite |
| `region1` | El *scroll* no se mueve mientras la cámara está dentro de esta región |
| `region2` | El *scroll* se mueve lo bastante rápido para mantener la cámara dentro de esta región |
| `ratio` | Si no es 0, `x1 = x0 * 100 / ratio` |
| `follow` (`follows` en C) | Número de otro *scroll* del que copiar la posición; -1 es ninguno |
| `alpha`, `color_r/g/b`, `blendmode1` | Dibujo del gráfico principal; con `2`, el del fondo |

Un proceso se dibuja dentro de un *scroll*, con coordenadas de *scroll*, si su variable `ctype` es `C_SCROLL` (BGDScript) / `BGC_C_SCROLL` (C); `cnumber` es una máscara de bits de los *scrolls*, 0 para todos.

La posición se aplica al dibujar el *frame*, así que `scroll_move` solo hace falta para tener los valores nuevos dentro del mismo *frame*.

```bgd
int g = map_new(640, 200, B_CLEAR);
scroll_start(0, 0, g, 0, 0, 0);
scroll[0].x0 = 1000;
frame;
int pos = scroll[0].x0;
say(pos);                                 // 320
scroll_stop(0);
```

```c
bgc_graph *g = bgc_gfx_bitmap_new_syslib(640, 200);
bgc_gfx_clear(g);
bgc_gfx_scroll_start(0, 0, g->code, 0, 0, 0, 0, 0, 0);
bgc_gfx_state.scroll_extra[0].x0 = 1000;
bgc_gfx_scroll_update(0);
printf("%d\n", (int)bgc_gfx_state.scroll_extra[0].x0);    // 320
bgc_gfx_scroll_stop(0);
```

## Fundidos

```
BGDScript   int fade_off(int ms)                    int fade_off(int ms, int region)
            int fade_on(int ms)                     int fade_on(int ms, int region)
            int fade(int r, int g, int b, int a, int ms)
            int fade(int r, int g, int b, int a, int ms, int region)
C           void bgc_gfx_fade_init(int to_r, int to_g, int to_b, int to_a, int duration, int region);
```

Un fundido cubre la pantalla, o una región, con un color. `fade` va del color actual a (r, g, b) con opacidad `a`, de 0 (pantalla visible) a 255, en `ms` milisegundos. `fade_off` va a negro y `fade_on` vuelve a la pantalla. `fade_info.fading` vale 1 mientras dura.

```bgd
fade_off(100);
while (fade_info.fading) frame; end
fade_on(100);
```

```c
bgc_gfx_fade_init(0, 0, 0, 255, 100, 0);    /* fade_off; un proceso llamaría a FRAME durante el fundido */
printf("%d\n", (int)bgc_gfx_state.fade_info.fading);    // 1
bgc_gfx_fade_init(0, 0, 0, 0, 100, 0);      /* fade_on */
```
