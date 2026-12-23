# Apéndice: constantes y variables de `libmod_gfx`

## Variables locales

Cada proceso tiene las suyas. Todas pueden escribirse.

### Qué dibujar y dónde

| Variable | Predeterminado | Contenido |
|---|---|---|
| `x`, `y` | 0 | Posición del centro del gráfico |
| `z` | 0 | Profundidad: cuanto mayor, más al fondo |
| `file`, `graph` | 0 | Biblioteca y código del gráfico; con `graph` 0 no se dibuja nada |
| `xgraph` | | Puntero a una lista de gráficos por ángulo: la cantidad y después los códigos; un código negativo se espeja |
| `ctype` | `C_SCREEN` | Coordenadas de pantalla, o de un *scroll* (`C_SCROLL`) |
| `cnumber` | 0 | *Scrolls* en los que aparece el proceso, como bits `C_0`...; 0 son todos |
| `csubtype` | 0 | El módulo gráfico no la usa |
| `region` | 0 | Región a la que se recorta; 0 es la pantalla |
| `resolution` | 0 | Unidades de `x` e `y`: si es positiva se dividen por ella (100 significa centésimas de píxel), si es negativa se multiplican |
| `clip` | 0,0,0,0 | Parte del gráfico que se dibuja (`x`, `y`, `w`, `h`); con ceros se dibuja entero |
| `render_file`, `render_graph` | 0 | Si `render_graph` no es 0, el proceso se dibuja en ese gráfico |

### Qué aspecto tiene

| Variable | Predeterminado | Contenido |
|---|---|---|
| `size` | 100 | Escala en porcentaje |
| `size_x`, `size_y` | 100 | Escala de cada eje; si las dos valen 100, se usa `size` |
| `angle` | 0 | Giro en milésimas de grado |
| `flags` | 0 | Bits `B_*` |
| `center.x`, `center.y` | `POINT_UNDEFINED` | Punto del gráfico que se coloca en (`x`, `y`); sin definir es su propio centro |
| `alpha` | 255 | Opacidad |
| `color_r`, `color_g`, `color_b` | 255 | Tinte |
| `blendmode` | `BLEND_DISABLED` | `BLEND_*` |
| `custom_blendmode` | | Factores que se usan con `BLEND_CUSTOM` |
| `shader`, `shader_params` | `NULL` | [*Shader*](02-shaders-video.md) y sus parámetros |

### Colisiones

| Variable | Predeterminado | Contenido |
|---|---|---|
| `cshape` | `SHAPE_BOX` | Forma de la caja virtual, usada si el gráfico no tiene cajas |
| `cbox.x`, `.y`, `.w`, `.h` | todo el gráfico | La caja virtual |
| `collision_info.collided_id` | | Proceso de la última [colisión](02-collision.md) encontrada |
| `collision_info.collider_cbox`, `.collided_cbox` | | Códigos de las cajas; -1 es la virtual |
| `collision_info.penetration_x`, `.penetration_y` | | Cuánto se solapan |

`_render_reserved_` y `__collision_reserved` son internas.

## Variables globales

### screen, frame_info, fade_info, wm_info

| Variable | Contenido |
|---|---|
| `screen.fullscreen` | 1 para pantalla completa |
| `screen.scale_resolution` | `ancho * 10000 + alto` de la ventana, se fija antes de `set_mode`; 0 es la del monitor, -1 (predeterminado) no escala |
| `screen.scale_resolution_aspectratio` | `SRA_*` |
| `frame_info.fps` | *Frames* dibujados en el último segundo |
| `frame_info.speed_gauge` | Porcentaje de la velocidad pedida |
| `frame_info.frame_time` | Segundos del último *frame* |
| `frame_info.frames_count` | *Frames* hasta ahora |
| `fade_info.fading` | 1 mientras dura un fundido |
| `wm_info.exit_status` | 1 en el *frame* en que el usuario pide cerrar la ventana; el programa decide qué hacer |
| `wm_info.window_status` | 0 si está minimizada |
| `wm_info.focus_status`, `.mouse_status` | 1 mientras la ventana tiene el foco del teclado, el ratón |

### text y background

`text` guarda el estilo que reciben los textos **nuevos**: `z` (-512), `region`, `flags`, `alpha`, `color_r`, `color_g`, `color_b`, `blendmode`, `custom_blendmode`, `shader`, `shader_params`.

`background` es la imagen que queda detrás de todo: `file`, `graph`, `flags`, `angle`, `size`, `size_x`, `size_y`, `color_r`, `color_g`, `color_b`, `blendmode`, `custom_blendmode`, `shader`, `shader_params`. Funcionan como las variables locales del mismo nombre.

### scroll[0..63]

Un elemento por cada [*scroll*](02-screen.md).

| Campo | Contenido |
|---|---|
| `x0`, `y0` | Posición en el gráfico principal |
| `x1`, `y1` | Posición en el gráfico de fondo |
| `z` | Profundidad, 512 por defecto |
| `camera` | Identificador de un proceso al que sigue el *scroll* |
| `speed` | Máximo de píxeles por *frame* al seguir; 0 es sin límite |
| `ratio` | Si no es 0, `x1 = x0 * 100 / ratio` |
| `region1` | El *scroll* no se mueve mientras la cámara está dentro de esta región |
| `region2` | El *scroll* se mueve lo bastante rápido para mantener la cámara dentro de esta región |
| `flags1`, `flags2` | `B_*` del gráfico principal y del de fondo |
| `follow` | Número de otro *scroll* del que copiar la posición; -1 es ninguno |
| `alpha`, `color_r/g/b`, `blendmode1`, `custom_blendmode1`, `shader1`, `shader_params1` | Dibujo del gráfico principal |
| `alpha2`, `color_r2/g2/b2`, `blendmode2`, `custom_blendmode2`, `shader2`, `shader_params2` | Dibujo del gráfico de fondo |

### mouse

| Campo | Contenido |
|---|---|
| `x`, `y` | Posición en coordenadas de pantalla; 99999 hasta que el ratón se mueve sobre la ventana |
| `left`, `middle`, `right`, `x1`, `x2` | 0 si está suelto; el número de clics mientras se mantiene |
| `wheelup`, `wheeldown`, `wheelleft`, `wheelright` | Pasos de la rueda en este *frame* |
| `file`, `graph` | Gráfico del puntero |
| `z` (-512), `angle`, `size`, `size_x`, `size_y`, `flags`, `region`, `clip`, `center`, `alpha`, `color_r/g/b`, `blendmode`, `custom_blendmode`, `shader`, `shader_params` | Cómo se dibuja el puntero, como las variables locales |

## Constantes: vídeo

| Constante | Valor | Significado | Se usa con |
|---|---|---|---|
| `MODE_WINDOW` | 0 | Una ventana | `set_mode` |
| `MODE_FULLSCREEN` | 512 | Pantalla completa | igual |
| `MODE_GRAB_INPUT`, `MODE_MODAL` | 4096 | Retener ratón y teclado en la ventana | igual |
| `MODE_FRAMELESS` | 8192 | Ventana sin bordes | igual |
| `MODE_WAITVSYNC`, `WAITVSYNC` | 16384 | Esperar al sincronismo vertical | igual |
| `MODE_OPENGL`, `MODE_VULKAN` | 32768, 65536 | Forzar el *renderer*, al crear la ventana | igual |
| `SRA_PRESERVE`, `SRA_OVERSCAN`, `SRA_FIT` | 0, 1, 2 | Bandas negras, recortar o estirar | `screen.scale_resolution_aspectratio` |
| `ORIENTATION_UNKNOWN`, `_LANDSCAPE`, `_LANDSCAPE_FLIPPED`, `_PORTRAIT`, `_PORTRAIT_FLIPPED` | 0 a 4 | Orientación del monitor | [pantalla](02-screen.md) |
| `C_SCREEN`, `C_SCROLL` | 0, 1 | Tipo de coordenadas | `ctype` |
| `C_0` a `C_63` | 1, 2, 4... | Bit de cada *scroll* | `cnumber` |
| `SCROLL_HWRAP`, `SCROLL_VWRAP` | 1, 2 | Repetir el gráfico principal | `scroll_start` |
| `SCROLL_BACK_HWRAP`, `SCROLL_BACK_VWRAP` | 4, 8 | Repetir el gráfico de fondo | igual |

## Constantes: gráficos

| Constante | Valor | Significado | Se usa con |
|---|---|---|---|
| `B_HMIRROR`, `B_VMIRROR` | 1, 2 | Espejar | `flags` |
| `B_TRANSLUCENT` | 4 | Media opacidad | igual |
| `B_ABLEND`, `B_SBLEND` | 16, 32 | Sumar a, restar de lo que hay debajo | igual |
| `B_NOCOLORKEY` | 128 | Dibujar sin transparencia | igual |
| `B_CLEAR` | 1 | Mapa nuevo relleno de transparente | `map_new` |
| `POINT_UNDEFINED` | 134217727 | Usar el centro del gráfico | `center`, `cbox` |
| `CPOINT_UNDEFINED` | 32767 | Punto de control sin definir | puntos de control |
| `G_WIDTH`, `G_WIDE` | 0 | Ancho | `map_info` |
| `G_HEIGHT` | 1 | Alto | igual |
| `G_CENTER_X`, `G_X_CENTER` | 2 | Centro x | `map_info`, `map_info_set` |
| `G_CENTER_Y`, `G_Y_CENTER` | 3 | Centro y | igual |
| `G_DEPTH` | 5 | Bits por píxel, 32 | `map_info` |
| `Q_NEAREST`, `Q_LINEAR`, `Q_BEST`, `Q_MIPMAP` | 0 a 3 | Suavizado de los gráficos que se creen después | [pantalla](02-screen.md) |

## Constantes: mezcla

| Constante | Valor | Significado |
|---|---|---|
| `BLEND_CUSTOM` | -2 | Usar `custom_blendmode` |
| `BLEND_DISABLED` | -1 | Sin fijar: el dibujo normal |
| `BLEND_NONE` | 0 | Sustituir, sin transparencia |
| `BLEND_NORMAL` | 1 | Transparencia por alfa |
| `BLEND_PREMULTIPLIED_ALPHA` | 2 | Para colores ya multiplicados por el alfa |
| `BLEND_MULTIPLY`, `BLEND_ADD`, `BLEND_SUBTRACT` | 3, 4, 5 | Multiplicar, sumar, restar |
| `BLEND_MOD_ALPHA`, `BLEND_SET_ALPHA` | 6, 7 | Modular, sustituir el alfa de lo que hay debajo |
| `BLEND_SET` | 8 | Sustituir |
| `BLEND_NORMAL_KEEP_ALPHA`, `_NORMAL_ADD_ALPHA`, `_NORMAL_FACTOR_ALPHA` | 9, 10, 11 | Normal, conservando, sumando o combinando el alfa de debajo |
| `BLEND_ALPHA_MASK` | 12 | Usar el alfa como máscara |

`custom_blendmode` tiene `src_rgb`, `dst_rgb`, `src_alpha`, `dst_alpha`, que reciben los factores, y `equation_rgb`, `equation_alpha`, que reciben las ecuaciones. Los valores son los de OpenGL.

* Factores: `GL_ZERO`, `GL_ONE`, `GL_SRC_COLOR`, `GL_DST_COLOR`, `GL_SRC_ALPHA`, `GL_DST_ALPHA`, `GL_CONSTANT_COLOR`, `GL_CONSTANT_ALPHA`, sus formas `GL_ONE_MINUS_*` y `GL_SRC_ALPHA_SATURATE`.
* Ecuaciones: `GL_FUNC_ADD`, `GL_FUNC_SUBTRACT`, `GL_FUNC_REVERSE_SUBTRACT`, `GL_MIN`, `GL_MAX`.

## Constantes: texto y fuentes

| Constante | Valor | Significado | Se usa con |
|---|---|---|---|
| `ALL_TEXT` | 0 | Todos los textos | `write_delete`, `write_move` y otras |
| `ALIGN_TOP_LEFT` a `ALIGN_BOTTOM_RIGHT` (`_TOP`, `_TOP_RIGHT`, `_CENTER_LEFT`, `_CENTER`, `_CENTER_RIGHT`, `_BOTTOM_LEFT`, `_BOTTOM`) | 0 a 8 | Punto del texto que se coloca en (x, y) | `write` |
| `TEXT_TEXT`, `_STRING`, `_INT`, `_QWORD`, `_INT32`, `_DWORD`, `_SHORT`, `_WORD`, `_SBYTE`, `_BYTE`, `_CHAR`, `_DOUBLE`, `_FLOAT`, `_POINTER`, `_CHARARRAY` | 1 a 15 | Tipo de la variable que se muestra | `write_value` |
| `CHARSET_ISO8859`, `CHARSET_CP850`, `CHARSET_UTF8` | 0, 1, 2 | Juego de caracteres de una fuente | [fuentes](02-text.md) |
| `NFB_VARIABLEWIDTH`, `NFB_FIXEDWIDTH`, `NFB_FIXEDWIDTHCENTER` | 0, 1, 2 | Proporcional, fija, fija y centrada | fuentes recortadas de un gráfico |

## Constantes: colisiones y caminos

| Constante | Valor | Significado | Se usa con |
|---|---|---|---|
| `SHAPE_BOX`, `SHAPE_CIRCLE` | 0, 1 | Forma de una caja | `cshape`, cajas de colisión |
| `GRAPH_SIZE`, `_WIDTH`, `_HEIGHT`, `_MIN_SIZE`, `_MAX_SIZE`, `_AVERAGE_SIZE` | 0 a -5 | Tamaño tomado del gráfico | ancho o radio de una caja |
| `PF_DIAG` | 1 | Permitir diagonales | opciones de `path_find` |
| `PF_MANHATTAN`, `_EUCLIDEAN`, `_OCTILE`, `_CHEBYSHEV` | 0 a 3 | Estimación de la distancia | heurística de `path_find` |

## Constantes: vídeos y *shaders*

| Constante | Valor | Significado | Se usa con |
|---|---|---|---|
| `MEDIA_STATUS_ERROR`, `_STOPPED`, `_PLAYING`, `_PAUSED`, `_ENDED` | -1 a 3 | Estado de un vídeo | `media_get_status` |
| `SHADER_LANGUAGE_NONE`, `_ARB_ASSEMBLY`, `_GLSL`, `_GLSLES`, `_HLSL`, `_CG` | 0 a 5 | Lenguaje de *shaders* del dispositivo | [*shaders*](02-shaders-video.md) |
| `SHADER_IMAGE` | 0 | Un parámetro que es una imagen | parámetros de *shader* |
| `UNIFORM_INT`, `_INT_ARRAY`, `_INT2_ARRAY`, `_INT3_ARRAY`, `_INT4_ARRAY` | 1 a 5 | Tipo de un parámetro | parámetros de *shader* |
| `UNIFORM_UINT`, `_UINT_ARRAY`, `_UINT2_ARRAY`, `_UINT3_ARRAY`, `_UINT4_ARRAY` | 6 a 10 | igual | igual |
| `UNIFORM_FLOAT`, `_FLOAT_ARRAY`, `_FLOAT2_ARRAY`, `_FLOAT3_ARRAY`, `_FLOAT4_ARRAY`, `_MATRIX` | 11 a 16 | igual | igual |
