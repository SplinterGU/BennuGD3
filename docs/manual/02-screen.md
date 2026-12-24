# 2. Reference: screen and window

Video mode, frame rate, window, clipping regions, scrolls and fades. In BGDScript these functions come from `libmod_gfx`; in C, from `<bgdcore/bgdcore.h>`.

| Function | What it does |
|---|---|
| [`set_mode`](#set_mode) | Open the screen |
| [`get_renderer`](#get_renderer) | Renderer in use |
| [`set_fps`](#set_fps) | Frames per second |
| [`window_set_title`, ...](#window) | The window |
| [`desktop_get_size`, `display_get_orientation`](#desktop_get_size-display_get_orientation) | The display |
| [`texture_set_quality`](#texture_set_quality) | Smoothing when scaling |
| [`screen_get`](#screen_get) | Capture the screen |
| [`region_define`, `region_out`](#regions) | Clipping regions |
| [`scroll_start`, `scroll_stop`, `scroll_move`](#scrolls) | Scrolls |
| [`fade`, `fade_on`, `fade_off`](#fades) | Fades |

## Common concepts

The screen is drawn once per frame, when every process has run its `frame`: the background, the processes with a `graph`, the scrolls and the texts, ordered by `z`.

The C examples are lines of a program that has already started the graphics, as in [graphics](02-graphics.md#example). In C, the global variables of this page are fields of `bgc_gfx_state`.

## set_mode

```
BGDScript   int set_mode(int width, int height)
            int set_mode(int width, int height, int flags)
C           int bgc_gfx_set_mode(int width, int height, int flags);
```

Creates the window, or changes it. Returns 0, or -1 if it cannot. A width or height of 0 takes the size of the display.

| Flag (BGDScript) | C | Effect |
|---|---|---|
| `MODE_WINDOW` | `BGC_MODE_WINDOW` | A window (0, the default) |
| `MODE_FULLSCREEN` | `BGC_MODE_FULLSCREEN` | Full screen |
| `MODE_FRAMELESS` | `BGC_MODE_FRAMELESS` | Window without borders |
| `MODE_GRAB_INPUT` | `BGC_MODE_GRAB_INPUT` | Keeps mouse and keyboard in the window |
| `MODE_WAITVSYNC` | `BGC_MODE_WAITVSYNC` | Waits for the vertical sync |
| `MODE_VULKAN`, `MODE_OPENGL` | `BGC_MODE_VULKAN`, `BGC_MODE_OPENGL` | Forces the renderer; only when the window is created |

In C the names begin with `BGC_`. On Android the screen is always full.

**Scaling.** To draw with one resolution and show another, set `screen.scale_resolution` to `width * 10000 + height` of the window **before** `set_mode`; 0 takes the size of the display and -1 (the default) does not scale. `screen.scale_resolution_aspectratio` is `SRA_PRESERVE` (BGDScript) / `BGC_SRA_PRESERVE` (C) (black bars), `SRA_OVERSCAN` (BGDScript) / `BGC_SRA_OVERSCAN` (C) (crops) or `SRA_FIT` (BGDScript) / `BGC_SRA_FIT` (C) (stretches). `screen.fullscreen` = 1 is the same as the flag. The environment variables `SCALE_RESOLUTION` and `SCALE_RESOLUTION_ASPECTRATIO` override both. When scaling, everything is drawn at the resolution of `set_mode` and the finished frame is enlarged to the window, so rotations, zooms and shapes show the same pixel size as the rest.

```bgd
say(set_mode(320, 200, MODE_WAITVSYNC));  // 0
screen.scale_resolution = 06400400;
screen.scale_resolution_aspectratio = SRA_PRESERVE;
set_mode(320, 200);                       // 320x200 shown in a 640x400 window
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

Returns `"vulkan"`, `"opengl"`, or an empty string before `set_mode`. By default Vulkan is tried first and then OpenGL. The environment variable `VIDEO_RENDERER` (`vulkan`, `opengl`, `auto`) takes precedence over the flags.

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

Sets the frames per second; 0 is no limit. `skip` is the number of frames that may go undrawn in a row when the machine is too slow. Returns `fps`. The default is 60.

`frame_info` has the data of the last frame: `fps` (frames drawn in the last second), `speed_gauge` (percentage of the requested speed), `frame_time` (seconds) and `frames_count`.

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

## Window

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

`window_move` is also named `window_set_pos`. `window_get_pos` returns -1 in full screen. A maximum or minimum of 0 means no limit. `window_set_dpi_aware` only has an effect on Windows.

`wm_info` tells what happened to the window: `exit_status` is 1 during the frame in which the user asked to close it (the program decides what to do); `window_status` is 0 if minimized; `focus_status` and `mouse_status` are 1 while it has the keyboard focus and the mouse.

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

The size of the desktop (1, or -1 if unknown) and the orientation of the display, which is one of the constants of the table below.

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

`Q_NEAREST` (BGDScript) / `BGC_Q_NEAREST` (C) (sharp pixels), `Q_LINEAR` (BGDScript) / `BGC_Q_LINEAR` (C), `Q_BEST` (BGDScript) / `BGC_Q_BEST` (C) or `Q_MIPMAP` (BGDScript) / `BGC_Q_MIPMAP` (C). It applies to the graphics created or loaded **afterwards**. Returns 1, or 0 for any other value.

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

Makes a graphic with what is on the screen and returns its code, or 0. Unload it when it is no longer needed. The graphic has the size given to `set_mode`, whatever the size of the window.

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

## Regions

```
BGDScript   int region_define(int region, int x, int y, int width, int height)
            int region_out(int id, int region)
C           void bgc_gfx_region_define(int64_t region, int64_t x, int64_t y, int64_t width, int64_t height);
            int bgc_gfx_region_is_out(bgc_region *a, bgc_region *b);
```

A region is a rectangle of the screen. A process whose `region` variable is a region number is drawn only inside it. Region 0 is the whole screen and cannot be changed; regions 1 to 255 are defined with `region_define`, which returns the number, or -1 if it cannot be defined.

`region_out` returns 1 if the graphic of the process is completely outside the region, and 0 if it is at least partly inside, or if there is no process or graphic. In C, give `bgc_gfx_region_is_out` the region and the box from `bgc_gfx_instance_get_bbox`.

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

## Scrolls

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

A scroll shows, inside a region, a part of a graphic larger than it, over an optional second graphic (`back`, 0 for none). There are 64, numbered from 0. With `dest_file` and `dest_graph` it is drawn into a graphic instead of the screen.

`scroll_start` returns 0 if `n` is out of range, and `scroll_stop` returns 0 if there is no scroll with that number.

`flags` repeats the graphic instead of stopping at its edges: `SCROLL_HWRAP` (BGDScript) / `BGC_SCROLL_HWRAP` (C) horizontally and `SCROLL_VWRAP` (BGDScript) / `BGC_SCROLL_VWRAP` (C) vertically for `graph`, `SCROLL_BACK_HWRAP` (BGDScript) / `BGC_SCROLL_BACK_HWRAP` (C) and `SCROLL_BACK_VWRAP` (BGDScript) / `BGC_SCROLL_BACK_VWRAP` (C) for `back` (in C, with `BGC_` in front).

Each scroll is controlled by `scroll[n]` (in C, `bgc_gfx_state.scroll_extra[n]`):

| Field | Meaning |
|---|---|
| `x0`, `y0` | Position in the main graphic |
| `x1`, `y1` | Position in the back graphic |
| `z` | Depth, 512 by default |
| `camera` | Identifier of a process the scroll follows |
| `speed` | Maximum pixels per frame when following; 0 is no limit |
| `region1` | The scroll does not move while the camera is inside this region |
| `region2` | The scroll moves fast enough to keep the camera inside this region |
| `ratio` | If not 0, `x1 = x0 * 100 / ratio` |
| `follow` (`follows` in C) | Number of another scroll to copy the position of; -1 is none |
| `alpha`, `color_r/g/b`, `blendmode1` | Drawing of the main graphic; with `2`, of the back one |

A process is drawn inside a scroll, with scroll coordinates, if its variable `ctype` is `C_SCROLL` (BGDScript) / `BGC_C_SCROLL` (C); `cnumber` is a bit mask of the scrolls, 0 for all.

The position is applied when the frame is drawn, so `scroll_move` is only needed to have the new values within the same frame.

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

## Fades

```
BGDScript   int fade_off(int ms)                    int fade_off(int ms, int region)
            int fade_on(int ms)                     int fade_on(int ms, int region)
            int fade(int r, int g, int b, int a, int ms)
            int fade(int r, int g, int b, int a, int ms, int region)
C           void bgc_gfx_fade_init(int to_r, int to_g, int to_b, int to_a, int duration, int region);
```

A fade covers the screen, or a region, with a color. `fade` goes from the current color to (r, g, b) with opacity `a`, from 0 (screen visible) to 255, in `ms` milliseconds. `fade_off` goes to black and `fade_on` back to the screen. `fade_info.fading` is 1 while it lasts.

```bgd
fade_off(100);
while (fade_info.fading) frame; end
fade_on(100);
```

```c
bgc_gfx_fade_init(0, 0, 0, 255, 100, 0);    /* fade_off; a process would call FRAME while fading */
printf("%d\n", (int)bgc_gfx_state.fade_info.fading);    // 1
bgc_gfx_fade_init(0, 0, 0, 0, 100, 0);      /* fade_on */
```
