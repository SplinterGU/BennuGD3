# 2. Reference: text and fonts

In BGDScript these functions come from `libmod_gfx`; in C, from `<bgdcore/bgdcore.h>`.

| Function | What it does |
|---|---|
| [`write`](#write) | Put a text on the screen |
| [`write_var`, `write_value`](#write_var-write_value) | Show the value of a variable |
| [`write_move`, `write_delete`](#write_move-write_delete) | Move and remove texts |
| [`write_set_rgba`, `write_get_rgba`](#write_set_rgba-write_get_rgba) | Color of a text |
| [`text_width`, `text_height`](#text_width-text_height) | Size of a string |
| [`write_in_map`](#write_in_map) | Write into a graphic |
| [`fnt_load`, `fnt_unload`](#fnt_load-fnt_unload) | Fonts from files |
| [`fnt_new`](#fnt_new) | Make a font |
| [`glyph_get`, `glyph_set`](#glyph_get-glyph_set) | Characters of a font |

## Common concepts

**A text** stays on the screen until it is deleted. `write` returns its identifier, a number greater than 0, or 0 if it cannot.

**Fonts** are numbers. Font 0 is the system font, always available.

**Alignment** tells which point of the text is at (x, y). It is one of the constants of the table below. In C they begin with `BGC_`.

| BGDScript | C |
|---|---|
| `ALIGN_TOP_LEFT` | `BGC_ALIGN_TOP_LEFT` |
| `ALIGN_TOP` | `BGC_ALIGN_TOP` |
| `ALIGN_TOP_RIGHT` | `BGC_ALIGN_TOP_RIGHT` |
| `ALIGN_CENTER_LEFT` | `BGC_ALIGN_CENTER_LEFT` |
| `ALIGN_CENTER` | `BGC_ALIGN_CENTER` |
| `ALIGN_CENTER_RIGHT` | `BGC_ALIGN_CENTER_RIGHT` |
| `ALIGN_BOTTOM_LEFT` | `BGC_ALIGN_BOTTOM_LEFT` |
| `ALIGN_BOTTOM` | `BGC_ALIGN_BOTTOM` |
| `ALIGN_BOTTOM_RIGHT` | `BGC_ALIGN_BOTTOM_RIGHT` |

**Style.** A new text takes `text.z` (-512), `text.color_r`, `text.color_g`, `text.color_b`, `text.alpha` and `text.region`. In C they are in `bgc_gfx_state.text`.

The C examples are lines of a program that has already started the graphics.

## write

```
BGDScript   int write(int font, int x, int y, int alignment, string text)
            int write(int font, int x, int y, int z, int alignment, string text)
C           int64_t bgc_gfx_text_new(int64_t fontid, int64_t x, int64_t y, int64_t alignment, const char *text);
            int64_t bgc_gfx_text_new2(int64_t fontid, int64_t x, int64_t y, int64_t z, int64_t alignment,
                                      const char *text);
```

```bgd
text.color_r = 255; text.color_g = 0; text.color_b = 0;
int t = write(0, 160, 100, ALIGN_CENTER, "Hello");
say(t > 0);                               // 1
write_delete(t);
```

```c
bgc_gfx_state.text.color_g = 0;
bgc_gfx_state.text.color_b = 0;
int64_t t = bgc_gfx_text_new(0, 160, 100, BGC_ALIGN_CENTER, "Hello");
printf("%d\n", t > 0);                    // 1
bgc_gfx_text_destroy(t);
```

## write_var, write_value

```
BGDScript   int write_var(int font, int x, int y, int alignment, var)
            int write_var(int font, int x, int y, int z, int alignment, var)
            int write_value(int font, int x, int y, int alignment, int type, pointer value)
            int write_value(int font, int x, int y, int z, int alignment, int type, pointer value)
C           int64_t bgc_gfx_text_new_var(int64_t fontid, int64_t x, int64_t y, int64_t alignment,
                                         const void *var, int64_t type);
            int64_t bgc_gfx_text_new_var2(..., int64_t z, ...);
```

The text shows the current value of the variable, so it changes on the screen when the variable does. The variable must exist while the text does. `write_var` finds its type; `write_value` takes it in `type`: one of the constants of the table below, or else `TEXT_CHARARRAY` or `TEXT_POINTER` (BGDScript) / `BGC_TEXT_POINTER` (C). In C, `TEXT_STRING` (BGDScript) / `BGC_TEXT_STRING` (C) is a string of the interpreter; use `BGC_TEXT_CHARARRAY` for a `char` array.

| BGDScript | C |
|---|---|
| `TEXT_INT` | `BGC_TEXT_INT` |
| `TEXT_QWORD` | `BGC_TEXT_QWORD` |
| `TEXT_INT32` | `BGC_TEXT_INT32` |
| `TEXT_DWORD` | `BGC_TEXT_DWORD` |
| `TEXT_SHORT` | `BGC_TEXT_SHORT` |
| `TEXT_WORD` | `BGC_TEXT_WORD` |
| `TEXT_SBYTE` | `BGC_TEXT_SBYTE` |
| `TEXT_BYTE` | `BGC_TEXT_BYTE` |
| `TEXT_CHAR` | `BGC_TEXT_CHAR` |
| `TEXT_DOUBLE` | `BGC_TEXT_DOUBLE` |
| `TEXT_FLOAT` | `BGC_TEXT_FLOAT` |
| `TEXT_STRING` | `BGC_TEXT_STRING` |

```bgd
int score = 0;
int t = write_var(0, 0, 0, ALIGN_TOP_LEFT, score);
score = 100;                              // the screen shows 100 from the next frame
write_delete(t);
```

```c
static int64_t score = 0;
int64_t t = bgc_gfx_text_new_var(0, 0, 0, BGC_ALIGN_TOP_LEFT, &score, BGC_TEXT_INT);
score = 100;
bgc_gfx_text_destroy(t);
```

## write_move, write_delete

```
BGDScript   int write_move(int id, int x, int y)                C   void bgc_gfx_text_move(int64_t textid, int64_t x, int64_t y);
            int write_move(int id, int x, int y, int z)             void bgc_gfx_text_move2(..., int64_t z);
            int write_delete(int id)                                void bgc_gfx_text_destroy(int64_t textid);
```

`write_delete(0)` removes all the texts. Both always return 1.

```bgd
int t = write(0, 0, 0, ALIGN_TOP_LEFT, "one");
write_move(t, 10, 10);
write_delete(0);
```

```c
int64_t t = bgc_gfx_text_new(0, 0, 0, BGC_ALIGN_TOP_LEFT, "one");
bgc_gfx_text_move(t, 10, 10);
bgc_gfx_text_destroy(0);
```

## write_set_rgba, write_get_rgba

```
BGDScript   int write_set_rgba(int id, byte r, byte g, byte b, byte a)
            int write_get_rgba(int id, byte pointer r, byte pointer g, byte pointer b, byte pointer a)
C           void bgc_gfx_text_setrgba(int64_t textid, uint8_t r, uint8_t g, uint8_t b, uint8_t a);
            int64_t bgc_gfx_text_getrgba(int64_t textid, uint8_t *r, uint8_t *g, uint8_t *b, uint8_t *a);
```

Change or read the color and opacity of an existing text. The variables of `write_get_rgba` must be `byte`. It returns 0, or -1 if the text does not exist, and then the values it gives have no meaning.

```bgd
int t = write(0, 0, 0, ALIGN_TOP_LEFT, "x");
write_set_rgba(t, 1, 2, 3, 4);
byte r, g, b, a;
write_get_rgba(t, &r, &g, &b, &a);
say(r + " " + g + " " + b + " " + a);     // 1 2 3 4
```

```c
int64_t t = bgc_gfx_text_new(0, 0, 0, BGC_ALIGN_TOP_LEFT, "x");
bgc_gfx_text_setrgba(t, 1, 2, 3, 4);
uint8_t r, g, b, a;
bgc_gfx_text_getrgba(t, &r, &g, &b, &a);
printf("%u %u %u %u\n", r, g, b, a);      // 1 2 3 4
```

## text_width, text_height

```
BGDScript   int text_width(int font, string text)      C   int64_t bgc_gfx_text_width(int64_t fontid, const unsigned char *text);
            int text_height(int font, string text)         int64_t bgc_gfx_text_height(int64_t fontid, const unsigned char *text);
```

Size in pixels of the string with that font.

```bgd
say(text_width(0, "abc") > text_width(0, "a"));    // 1
int h = text_height(0, "abc");
```

```c
int64_t wide = bgc_gfx_text_width(0, (const unsigned char *)"abc");
int64_t narrow = bgc_gfx_text_width(0, (const unsigned char *)"a");
printf("%d\n", wide > narrow);            // 1
int64_t h = bgc_gfx_text_height(0, (const unsigned char *)"abc");
(void)h;
```

## write_in_map

```
BGDScript   int write_in_map(int font, string text, int alignment)
            int write_in_map(int file, int graph, int font, int x, int y, string text, int alignment)
C           bgc_graph *bgc_gfx_text_bitmap(int64_t fontid, const char *text, int64_t alignment);
            int64_t bgc_gfx_text_in_bitmap(bgc_graph *gr, int64_t fontid, int64_t x, int64_t y,
                                           const char *text, int64_t alignment);
```

The first form makes a new graphic with the text and returns its code, or 0; the alignment sets its center. The second writes into an existing graphic and returns 0 if it cannot.

```bgd
int g = write_in_map(0, "abc", ALIGN_TOP_LEFT);
say(map_info(0, g, G_WIDTH) == text_width(0, "abc"));    // 1
say(map_info(0, g, G_CENTER_X));                         // 0
int dest = map_new(64, 32, B_CLEAR);
write_in_map(0, dest, 0, 32, 16, "abc", ALIGN_CENTER);
```

```c
bgc_graph *g = bgc_gfx_text_bitmap(0, "abc", BGC_ALIGN_TOP_LEFT);
printf("%d\n", (int64_t)g->width == bgc_gfx_text_width(0, (const unsigned char *)"abc"));    // 1
printf("%d\n", g->cpoints[0].x);          // 0
bgc_graph *dest = bgc_gfx_bitmap_new_syslib(64, 32);
bgc_gfx_clear(dest);
bgc_gfx_text_in_bitmap(dest, 0, 32, 16, "abc", BGC_ALIGN_CENTER);
```

## fnt_load, fnt_unload

```
BGDScript   int fnt_load(string filename)                     C   int64_t bgc_gfx_font_load_file(const char *filename);
            int fnt_load(string filename, int pointer result)     bgc_load_async(bgc_gfx_font_load_file, path, &result)
            int fnt_unload(int font)                              void bgc_gfx_font_destroy(int64_t fontid);
```

`fnt_load` loads an FNT file and returns the font, or -1. With a second parameter it loads in the background, as [`map_load`](02-graphics.md#map_load) does. `fnt_unload` frees a font; it returns 1, or 0 if there is no such font.

```bgd
say(fnt_load("missing.fnt"));             // -1
```

```c
printf("%d\n", (int)bgc_gfx_font_load_file("missing.fnt"));    // -1
```

## fnt_new

```
BGDScript   int fnt_new(
            int fnt_new(int charset)
            int fnt_new(int file, int graph, int charset, int width, int height, int first, int last,
                        int flags)
            int fnt_new(int file, int graph, int charset, int width, int height, int first, int last,
                        int flags, string charmap)
            int fnt_new(int file, int graph, int charset, int width, int height, int first, int last,
                        int flags, int cell_width, int cell_height, int margin_left, int margin_top,
                        int spacing)
            int fnt_new(int file, int graph, int charset, int width, int height, int first, int last,
                        int flags, string charmap, int cell_width, int cell_height, int margin_left,
                        int margin_top, int spacing)
            int fnt_new(int file, int graph, int x, int y, int area_width, int area_height, int charset,
                        int width, int height, int first, int last, int flags)
            int fnt_new(int file, int graph, int x, int y, int area_width, int area_height, int charset,
                        int width, int height, int first, int last, int flags, string charmap)
            int fnt_new(int file, int graph, int x, int y, int area_width, int area_height, int charset,
                        int width, int height, int first, int last, int flags, int cell_width,
                        int cell_height, int margin_left, int margin_top, int spacing)
            int fnt_new(int file, int graph, int x, int y, int area_width, int area_height, int charset,
                        int width, int height, int first, int last, int flags, string charmap,
                        int cell_width, int cell_height, int margin_left, int margin_top, int spacing)
C           int64_t bgc_gfx_font_new(int64_t charset);
            int64_t bgc_gfx_font_new_from_bitmap(bgc_graph *map, bgc_surface *source, bgc_region *clip,
                        int64_t charset, int64_t width, int64_t height, int64_t first, int64_t last,
                        int64_t options, const unsigned char *charmap, int64_t cell_width,
                        int64_t cell_height, int64_t cell_margin_left, int64_t cell_margin_top,
                        int64_t spacing);
```

Every font, the system one included, draws the UTF-8 sequences of a string as one character. Fonts have 256 glyphs, those of Latin-1; other characters are shown as `?`. A Latin-1 text whose bytes happen to form a UTF-8 sequence (such as `Ã±`) is drawn as that character.

A font of charset `CHARSET_UTF8` (BGDScript) / `BGC_CHARSET_UTF8` (C) holds the glyphs of Latin-1 (0 to 255) and reads the strings written with it as UTF-8, so text from a file can be written without converting it; the other characters are shown as `?`. The system font is not of this kind: see [`utf8_to_latin1`](02-strings.md#utf8_to_latin1-latin1_to_utf8).

```bgd
int sheet = map_new(128, 48, B_CLEAR);    // 16 x 3 cells of 8 x 16: characters 32 to 79
map_clear(0, sheet, rgb(255, 255, 255));
int f = fnt_new(0, sheet, 0, 8, 16, 32, 79, NFB_FIXEDWIDTH);
say(text_width(f, "AB"));                 // 16
fnt_unload(f);
```

```c
bgc_graph *sheet = bgc_gfx_bitmap_new_syslib(128, 48);
bgc_gfx_clear_as(sheet, BGC_BGDCOLOR(255, 255, 255, 255));
int64_t f = bgc_gfx_font_new_from_bitmap(sheet, NULL, NULL, 0, 8, 16, 32, 79, BGC_NFB_FIXEDWIDTH,
                                         NULL, 0, 0, 0, 0, 0);
printf("%d\n", (int)bgc_gfx_text_width(f, (const unsigned char *)"AB"));    // 16
bgc_gfx_font_destroy(f);
```

## glyph_get, glyph_set

```
BGDScript   int glyph_get(int font, int character)                        C   int64_t bgc_gfx_font_glyph_get(int64_t fontid, int64_t c);
            int glyph_set(int font, int character, int file, int graph)       int64_t bgc_gfx_font_glyph_set(int64_t fontid, int64_t c, bgc_graph *map);
```

`glyph_get` makes a graphic with a copy of one character and returns its code, or 0. `glyph_set` gives the font a copy of a graphic for that character.

```bgd
int f = fnt_new();
int g = map_new(8, 12, B_CLEAR);
glyph_set(f, asc("A"), 0, g);
int copy = glyph_get(f, asc("A"));
say(map_info(0, copy, G_WIDTH));          // 8
say(glyph_get(f, asc("B")));              // 0
fnt_unload(f);
```

```c
int64_t f = bgc_gfx_font_new(0);
bgc_graph *g = bgc_gfx_bitmap_new_syslib(8, 12);
bgc_gfx_clear(g);
bgc_gfx_font_glyph_set(f, 'A', g);
int64_t copy = bgc_gfx_font_glyph_get(f, 'A');
printf("%d\n", (int)bgc_gfx_bitmap_get(0, copy)->width);    // 8
printf("%d\n", (int)bgc_gfx_font_glyph_get(f, 'B'));        // 0
bgc_gfx_font_destroy(f);
```
