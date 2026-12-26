# 2. Reference: shaders and video

In BGDScript these functions come from `libmod_gfx`; in C, from `<bgdcore/bgdcore.h>`.

| Function | What it does |
|---|---|
| [`shader_create`, `shader_free`](#shader_create-shader_free) | Compile a shader |
| [`shader_get_language`, ...](#shader_get_language) | Which language the machine takes |
| [`shader_create_params`, `shader_set_param`, ...](#parameters) | Values for a shader |
| [`map_shader`](#map_shader) | Shader of `map_put` |
| [`media_load`, ...](#video) | Play video |

## Common concepts

**Shaders** need the SDL_gpu renderer: PC, Android, Switch, PS3 (with OpenGL), PS4 with Vulkan and the web. Elsewhere `shader_create` returns 0. The code goes as it is to the driver: desktop GLSL on a PC, GLSL ES on a mobile, a console or the web; with Vulkan it is compiled to SPIR-V when the program runs. The attributes are `bgd_Vertex`, `bgd_TexCoord` and `bgd_Color`, and the matrix is `bgd_ModelViewProjectionMatrix`.

On PS3 the shader compiler has 48 temporary registers: a shader that needs more closes the program with the message `out of temps`. Constant arrays use the most (each element takes a register); use a texture or a chain of `mix()` instead, as the `18-shaders` example does.

A shader is applied to a process with its variables `shader` and `shader_params`.

The C examples are lines of a program that has already started the graphics.

## shader_create, shader_free

```
BGDScript   pointer shader_create(string vertex, string fragment)    C   bgc_shader *bgc_gfx_shader_create(char *vertex, char *fragment);
            int shader_free(pointer shader)                              void bgc_gfx_shader_free(bgc_shader *shader);
            string shader_get_message()                                  const char *bgc_gfx_shader_get_message(void);
```

`shader_create` returns `null` if it does not compile, and `shader_get_message` gives the error. A shader may be freed while processes still use it: they are drawn without it.

```bgd
int * sh = (int *) shader_create("x", "y");
say(sh == null);                          // 1
say(len(shader_get_message()) > 0);       // 1
```

```c
bgc_shader *sh = bgc_gfx_shader_create("x", "y");
printf("%d\n", sh == NULL);               // 1
printf("%d\n", strlen(bgc_gfx_shader_get_message()) > 0);    // 1
```

A shader that paints everything green, on the process that runs these lines:

```bgd
string vs = "#version 130\n in vec2 bgd_Vertex; uniform mat4 bgd_ModelViewProjectionMatrix; void main() { gl_Position = bgd_ModelViewProjectionMatrix * vec4(bgd_Vertex, 0.0, 1.0); }";
string fs = "#version 130\n out vec4 frag; uniform float green; void main() { frag = vec4(0.0, green, 0.0, 1.0); }";
uint * sh = (uint *) shader_create(vs, fs);
int * params = (int *) shader_create_params(1);
shader_set_param(params, UNIFORM_FLOAT, shader_get_param_location(sh, "green"), 1.0);
graph = map_new(4, 4, B_CLEAR);
map_clear(0, graph, rgb(255, 0, 0));
x = 50; y = 50;
shader = sh;
shader_params = params;
frame;
int shot = screen_get();
say(map_get_pixel(0, shot, 50, 50) == rgb(0, 255, 0));    // 1
shader_free_params(params);
shader_free(sh);
```

In C, put the two pointers in the `shader` and `shader_params` fields of the `bgc_render` of the process:

```c
char *vs = "#version 130\n in vec2 bgd_Vertex; uniform mat4 bgd_ModelViewProjectionMatrix;"
           " void main() { gl_Position = bgd_ModelViewProjectionMatrix * vec4(bgd_Vertex, 0.0, 1.0); }";
char *fs = "#version 130\n out vec4 frag; uniform float green; void main() { frag = vec4(0.0, green, 0.0, 1.0); }";
bgc_shader *sh = bgc_gfx_shader_create(vs, fs);
bgc_shader_parameters *params = bgc_gfx_shader_create_parameters(1);
float green = 1.0f;
void *bits = NULL;
memcpy(&bits, &green, sizeof(green));     /* a float goes in the pointer itself */
bgc_gfx_shader_set_param(params, BGC_UNIFORM_FLOAT, bgc_gfx_shader_getuniformlocation(sh, "green"),
                         0, bits, 0, 0, 0, 0, 0);
bgc_render r;
bgc_render_init(&r);
r.shader = (intptr_t)sh;
r.shader_params = (intptr_t)params;
bgc_gfx_shader_free_parameters(params);
bgc_gfx_shader_free(sh);
```

## shader_get_language

```
BGDScript   int shader_get_language()          C   int bgc_gfx_shader_get_language(void);
            int shader_get_min_version()           int bgc_gfx_shader_get_min_version(void);
            int shader_get_max_version()           int bgc_gfx_shader_get_max_version(void);
```

The language is one of the constants of the table below, usually `SHADER_LANGUAGE_GLSL` (BGDScript) / `BGC_SHADER_LANGUAGE_GLSL` (C) or `SHADER_LANGUAGE_GLSLES` (BGDScript) / `BGC_SHADER_LANGUAGE_GLSLES` (C); the versions are numbers like 130 or 460.

| BGDScript | C |
|---|---|
| `SHADER_LANGUAGE_NONE` | `BGC_SHADER_LANGUAGE_NONE` |
| `SHADER_LANGUAGE_ARB_ASSEMBLY` | `BGC_SHADER_LANGUAGE_ARB_ASSEMBLY` |
| `SHADER_LANGUAGE_GLSL` | `BGC_SHADER_LANGUAGE_GLSL` |
| `SHADER_LANGUAGE_GLSLES` | `BGC_SHADER_LANGUAGE_GLSLES` |
| `SHADER_LANGUAGE_HLSL` | `BGC_SHADER_LANGUAGE_HLSL` |
| `SHADER_LANGUAGE_CG` | `BGC_SHADER_LANGUAGE_CG` |

```bgd
int lang = shader_get_language();
say(lang == SHADER_LANGUAGE_GLSL || lang == SHADER_LANGUAGE_GLSLES);    // 1
```

```c
int lang = bgc_gfx_shader_get_language();
printf("%d\n", lang == BGC_SHADER_LANGUAGE_GLSL || lang == BGC_SHADER_LANGUAGE_GLSLES);    // 1
```

## Parameters

```
BGDScript   pointer shader_create_params(int count)
            int shader_free_params(pointer params)
            int shader_get_param_location(pointer shader, string name)
            int shader_set_param(pointer params, int type, int location, int value)
            int shader_set_param(pointer params, int type, int location, float value)
            int shader_set_param(pointer params, int type, int location, int count, pointer values)
            int shader_set_param(pointer params, int type, int location, pointer values,
                                 int matrices, int rows, int columns, int transpose)
            int shader_set_param(pointer params, int type, int location, int file, int graph, int image_unit)
            int shader_get_param(pointer params, int location, int pointer type, pointer value)
            int shader_get_param(pointer params, int location, int pointer type, int pointer count,
                                 pointer pointer values)
            int shader_get_param(pointer params, int location, int pointer type, pointer pointer values,
                                 int pointer matrices, int pointer rows, int pointer columns,
                                 int pointer transpose)
C           bgc_shader_parameters *bgc_gfx_shader_create_parameters(int num_params);
            void bgc_gfx_shader_free_parameters(bgc_shader_parameters *params);
            int bgc_gfx_shader_getuniformlocation(bgc_shader *shader, const char *name);
            int bgc_gfx_shader_set_param(bgc_shader_parameters *params, int type, int location, int n_values,
                                         void *values, int image_unit, int num_matrices, int num_rows,
                                         int num_columns, int transpose);
            int bgc_gfx_shader_set_param_image(bgc_shader_parameters *params, int location, int64_t file,
                                               int64_t code, int image_unit);
```

A set of parameters holds `count` values for the uniforms of a shader. `location` is what `shader_get_param_location` returns, -1 if there is no such uniform. `type` is one of the constants of the table below. `shader_set_param` returns 0, or -1 if the type does not fit the form.

| BGDScript | C |
|---|---|
| `UNIFORM_INT` | `BGC_UNIFORM_INT` |
| `UNIFORM_INT_ARRAY` | `BGC_UNIFORM_INT_ARRAY` |
| `UNIFORM_INT2_ARRAY` | `BGC_UNIFORM_INT2_ARRAY` |
| `UNIFORM_INT3_ARRAY` | `BGC_UNIFORM_INT3_ARRAY` |
| `UNIFORM_INT4_ARRAY` | `BGC_UNIFORM_INT4_ARRAY` |
| `UNIFORM_UINT` | `BGC_UNIFORM_UINT` |
| `UNIFORM_UINT_ARRAY` | `BGC_UNIFORM_UINT_ARRAY` |
| `UNIFORM_UINT2_ARRAY` | `BGC_UNIFORM_UINT2_ARRAY` |
| `UNIFORM_UINT3_ARRAY` | `BGC_UNIFORM_UINT3_ARRAY` |
| `UNIFORM_UINT4_ARRAY` | `BGC_UNIFORM_UINT4_ARRAY` |
| `UNIFORM_FLOAT` | `BGC_UNIFORM_FLOAT` |
| `UNIFORM_FLOAT_ARRAY` | `BGC_UNIFORM_FLOAT_ARRAY` |
| `UNIFORM_FLOAT2_ARRAY` | `BGC_UNIFORM_FLOAT2_ARRAY` |
| `UNIFORM_FLOAT3_ARRAY` | `BGC_UNIFORM_FLOAT3_ARRAY` |
| `UNIFORM_FLOAT4_ARRAY` | `BGC_UNIFORM_FLOAT4_ARRAY` |
| `UNIFORM_MATRIX` | `BGC_UNIFORM_MATRIX` |

- A single `int` or `float` is copied.
- **Vectors and matrices** keep the **address**: the values are read at each draw, so the memory must live as long as the parameters are in use.
- **Images** keep `file` and `graph`; if the graphic is unloaded the parameter is no longer set.

`shader_get_param(params, location, &type, ...)` reads a parameter back, and returns 0 or -1. For a single value, pass a variable of its kind: `&v`, with `int v` or `float v`. For a vector, `&count, &pointer`; for a matrix, `&pointer, &matrices, &rows, &columns, &transpose`. The pointer is the address given to `shader_set_param`.

Compile and link errors are kept for `shader_get_message` and also written to the standard output.

## map_shader

```
BGDScript   int map_shader(pointer shader)
            int map_shader(pointer shader, pointer params)
C           bgc_gfx_map_shader = shader;  bgc_gfx_map_shader_params = params;
            void bgc_gfx_map_shader_begin(void);   void bgc_gfx_shader_deactivate(void);
```

Shader that every [`map_put`](02-graphics.md#map_put) and `map_block_copy` uses, with the values of `params` in the second form, until another call; `null` is none. To draw without it, call `map_shader(NULL)` first. It applies on every call, also on those that draw into an intermediate graphic.

With rotation or scaling the shader runs on the result: what it places with `bgd_TexCoord` turns and grows with the image, and what it places with `gl_FragCoord` stays in the pixels of the destination. The color and alpha of `map_put` reach the shader as `bgd_Color`, and are lost if it does not use it.

In C, `bgc_gfx_blit` does not use it by itself: call `bgc_gfx_map_shader_begin` before and `bgc_gfx_shader_deactivate` after.

## Video

```
BGDScript   pointer media_load(string filename, int pointer graph)
            pointer media_load(string filename, int pointer graph, int timeout)
            int media_unload(pointer media)
            int media_play(pointer media)
            int media_pause(pointer media)          int media_pause(pointer media, int pause)
            int media_resume(pointer media)         int media_stop(pointer media)
            int media_get_status(pointer media)
            int media_get_time(pointer media)       int media_get_duration(pointer media)
            int media_get_volume(pointer media)     int media_set_volume(pointer media, int volume)
            int media_get_mute(pointer media)       int media_set_mute(pointer media, int mute)
C           the same names with the prefix bgc_gfx_; bgc_media *bgc_gfx_media_load(const char *media,
                                                                  int64_t *graph_id, int timeout);
```

Plays **Ogg Theora** video (`.ogv`), with Vorbis sound. `media_load` returns `null` if it cannot, and stores in `graph` the code of a graphic whose content is the current frame: give it to a process to show the video. The video starts paused; `media_play` starts it and returns 0.

- `media_get_status` is one of the constants of the table below.
- Times are in milliseconds.
- The volume goes from 0 to 128. `media_set_volume` returns the previous one.
- `media_unload` frees the video and its graphic.

| BGDScript | C | Note |
|---|---|---|
| `MEDIA_STATUS_ERROR` | `BGC_MEDIA_STATUS_ERROR` | -1 |
| `MEDIA_STATUS_STOPPED` | `BGC_MEDIA_STATUS_STOPPED` |  |
| `MEDIA_STATUS_PLAYING` | `BGC_MEDIA_STATUS_PLAYING` |  |
| `MEDIA_STATUS_PAUSED` | `BGC_MEDIA_STATUS_PAUSED` |  |
| `MEDIA_STATUS_ENDED` | `BGC_MEDIA_STATUS_ENDED` |  |

```bgd
int vg;
int * video = (int *) media_load("clip.ogv", &vg);
say(map_info(0, vg, G_WIDTH) + " " + map_info(0, vg, G_HEIGHT));    // 64 48
graph = vg; x = 160; y = 100;
media_play(video);
say(media_get_status(video) == MEDIA_STATUS_PLAYING);               // 1
media_set_volume(video, 64);
say(media_get_volume(video));                                       // 64
media_stop(video);
media_unload(video);
```

```c
int64_t vg;
bgc_media *video = bgc_gfx_media_load("clip.ogv", &vg, 0);
bgc_graph *frame = bgc_gfx_bitmap_get(0, vg);
printf("%d %d\n", (int)frame->width, (int)frame->height);           // 64 48
bgc_gfx_media_play(video);
printf("%d\n", bgc_gfx_media_get_status(video) == BGC_MEDIA_STATUS_PLAYING);    // 1
bgc_gfx_media_set_volume(video, 64);
printf("%d\n", bgc_gfx_media_get_volume(video));                    // 64
bgc_gfx_media_stop(video);
bgc_gfx_media_unload(video);
```

**Videos for PS3** (prepare them like this; the engine does not convert them):

- Colour in **4:2:0** (`yuv420p`), the only format that is read, on PS3 and on every other platform. With 4:4:4 or 4:2:2 the video does not load.
- Sound at 48000 Hz is the output of the console: it saves the conversion. Other rates work too.
- Each open video keeps up to 16 decoded frames in memory: about 59 MB at 1280×720 and 15 MB at 640×360. The console has 256 MB for everything, so four videos of 1280×720 at once do not fit; four of 640×360 do.
- The video is decoded on the CPU. 1280×720 at 60 fps plays well on the emulator; it is not tested on a console. 30 fps is half the work.
