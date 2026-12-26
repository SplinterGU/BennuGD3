# 2. Referencia: *shaders* y vídeo

En BGDScript estas funciones vienen de `libmod_gfx`; en C, de `<bgdcore/bgdcore.h>`.

| Función | Qué hace |
|---|---|
| [`shader_create`, `shader_free`](#shader_create-shader_free) | Compilar un *shader* |
| [`shader_get_language`, ...](#shader_get_language) | Qué lenguaje admite la máquina |
| [`shader_create_params`, `shader_set_param`, ...](#parámetros) | Valores para un *shader* |
| [`map_shader`](#map_shader) | *Shader* de `map_put` |
| [`media_load`, ...](#vídeo) | Reproducir vídeo |

## Conceptos comunes

Los ***shaders*** necesitan el *renderer* SDL_gpu: PC, Android, Switch, PS3 (con OpenGL), PS4 con Vulkan y la web. En el resto `shader_create` devuelve 0. El código llega tal cual al controlador: GLSL de escritorio en un PC, GLSL ES en un móvil, una consola o la web; con Vulkan se compila a SPIR-V cuando el programa se ejecuta. Los atributos son `bgd_Vertex`, `bgd_TexCoord` y `bgd_Color`, y la matriz es `bgd_ModelViewProjectionMatrix`.

En PS3 el compilador de *shaders* tiene 48 registros temporales: un *shader* que necesite más cierra el programa con el mensaje `out of temps`. Lo que más gasta son los *arrays* de constantes (cada elemento ocupa un registro); en su lugar se puede usar una textura o una cadena de `mix()`, como hace el ejemplo `18-shaders`.

Un *shader* se aplica a un proceso con sus variables `shader` y `shader_params`.

Los ejemplos en C son líneas de un programa que ya ha arrancado los gráficos.

## shader_create, shader_free

```
BGDScript   pointer shader_create(string vertex, string fragment)    C   bgc_shader *bgc_gfx_shader_create(char *vertex, char *fragment);
            int shader_free(pointer shader)                              void bgc_gfx_shader_free(bgc_shader *shader);
            string shader_get_message()                                  const char *bgc_gfx_shader_get_message(void);
```

`shader_create` devuelve `null` si no compila, y `shader_get_message` da el error. Un *shader* puede liberarse mientras hay procesos usándolo: se dibujan sin él.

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

Un *shader* que lo pinta todo de verde, en el proceso que ejecuta estas líneas:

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

En C, pon los dos punteros en los campos `shader` y `shader_params` del `bgc_render` del proceso:

```c
char *vs = "#version 130\n in vec2 bgd_Vertex; uniform mat4 bgd_ModelViewProjectionMatrix;"
           " void main() { gl_Position = bgd_ModelViewProjectionMatrix * vec4(bgd_Vertex, 0.0, 1.0); }";
char *fs = "#version 130\n out vec4 frag; uniform float green; void main() { frag = vec4(0.0, green, 0.0, 1.0); }";
bgc_shader *sh = bgc_gfx_shader_create(vs, fs);
bgc_shader_parameters *params = bgc_gfx_shader_create_parameters(1);
float green = 1.0f;
void *bits = NULL;
memcpy(&bits, &green, sizeof(green));     /* un float va en el propio puntero */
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

El lenguaje es una de las constantes de la tabla de abajo, normalmente `SHADER_LANGUAGE_GLSL` (BGDScript) / `BGC_SHADER_LANGUAGE_GLSL` (C) o `SHADER_LANGUAGE_GLSLES` (BGDScript) / `BGC_SHADER_LANGUAGE_GLSLES` (C); las versiones son números como 130 o 460.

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

## Parámetros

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

Un juego de parámetros contiene `count` valores para los *uniforms* de un *shader*. `location` es lo que devuelve `shader_get_param_location`, -1 si no existe ese *uniform*. `type` es una de las constantes de la tabla de abajo. `shader_set_param` devuelve 0, o -1 si el tipo no corresponde a la forma.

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

- Un `int` o un `float` sueltos se copian.
- De los **vectores y matrices** se guarda la **dirección**: los valores se leen en cada dibujo, así que la memoria debe existir mientras los parámetros estén en uso.
- De las **imágenes** se guardan `file` y `graph`; si el gráfico se descarga, el parámetro deja de estar fijado.

`shader_get_param(params, location, &type, ...)` lee un parámetro, y devuelve 0 o -1. Para un valor suelto, pasa una variable de su clase: `&v`, con `int v` o `float v`. Para un vector, `&count, &pointer`; para una matriz, `&pointer, &matrices, &rows, &columns, &transpose`. El puntero es la dirección que se dio a `shader_set_param`.

Los errores de compilación y enlazado se guardan para `shader_get_message` y además se escriben en la salida estándar.

## map_shader

```
BGDScript   int map_shader(pointer shader)
            int map_shader(pointer shader, pointer params)
C           bgc_gfx_map_shader = shader;  bgc_gfx_map_shader_params = params;
            void bgc_gfx_map_shader_begin(void);   void bgc_gfx_shader_deactivate(void);
```

*Shader* que usan todos los [`map_put`](02-graphics.md#map_put) y `map_block_copy`, con los valores de `params` en la segunda forma, hasta otra llamada; `null` es ninguno. Para dibujar sin él, llama antes a `map_shader(NULL)`. Se aplica en todas las llamadas, también en las que dibujan en un gráfico intermedio.

Con giro o escalado el *shader* actúa sobre el resultado: lo que coloca con `bgd_TexCoord` gira y crece con la imagen, y lo que coloca con `gl_FragCoord` se queda en los píxeles del destino. El color y el alfa de `map_put` llegan al *shader* como `bgd_Color`, y se pierden si no lo usa.

En C, `bgc_gfx_blit` no lo usa por sí solo: llama antes a `bgc_gfx_map_shader_begin` y después a `bgc_gfx_shader_deactivate`.

## Vídeo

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
C           los mismos nombres con el prefijo bgc_gfx_; bgc_media *bgc_gfx_media_load(const char *media,
                                                                  int64_t *graph_id, int timeout);
```

Reproduce vídeo **Ogg Theora** (`.ogv`), con sonido Vorbis. `media_load` devuelve `null` si no puede, y guarda en `graph` el código de un gráfico cuyo contenido es el *frame* actual: dáselo a un proceso para mostrar el vídeo. El vídeo empieza en pausa; `media_play` lo arranca y devuelve 0.

- `media_get_status` es una de las constantes de la tabla de abajo.
- Los tiempos van en milisegundos.
- El volumen va de 0 a 128. `media_set_volume` devuelve el anterior.
- `media_unload` libera el vídeo y su gráfico.

| BGDScript | C | Nota |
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

**Vídeos para PS3** (hay que prepararlos así; el motor no los convierte):

- Color en **4:2:0** (`yuv420p`), el único formato que se lee, en PS3 y en las demás plataformas. Con 4:4:4 o 4:2:2 el vídeo no carga.
- El sonido a 48000 Hz es la salida de la consola: se ahorra la conversión. Otras frecuencias también funcionan.
- Cada vídeo abierto guarda en memoria hasta 16 *frames* decodificados: unos 59 MB a 1280×720 y 15 MB a 640×360. La consola tiene 256 MB para todo, así que cuatro vídeos de 1280×720 a la vez no caben; cuatro de 640×360, sí.
- El vídeo se decodifica en la CPU. 1280×720 a 60 fps va bien en el emulador; en consola no está probado. A 30 fps hay la mitad de trabajo.
