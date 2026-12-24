# Apéndice: constantes y variables de `libmod_gfx`

## Variables locales

Cada proceso tiene las suyas. Todas pueden escribirse.

En C, `me` es el `bgc_instance *` del proceso, `r` es `bgc_gfx_instance_render(me)` (un `bgc_render *`) y `c` es `(bgc_collider *)me->collider`.

### Qué dibujar y dónde

| BGDScript | C | Predeterminado | Contenido |
|---|---|---|---|
| `x`, `y` | `r->x`, `r->y` | 0 | Posición del centro del gráfico |
| `z` | `r->z` | 0 | Profundidad: cuanto mayor, más al fondo |
| `file`, `graph` | `r->file`, `r->graph` | 0 | Biblioteca y código del gráfico; con `graph` 0 no se dibuja nada |
| `xgraph` | `r->xgraph` | | Puntero a una lista de gráficos por ángulo: la cantidad y después los códigos; un código negativo se espeja |
| `ctype` | `r->ctype` | `C_SCREEN` (BGDScript) / `BGC_C_SCREEN` (C) | Coordenadas de pantalla, o de un *scroll* (`C_SCROLL` (BGDScript) / `BGC_C_SCROLL` (C)) |
| `cnumber` | `r->cnumber` | 0 | *Scrolls* en los que aparece el proceso, como bits `C_0` (BGDScript) / `1ULL << 0` (C)...; 0 son todos |
| `csubtype` | `r->csubtype` | 0 | El módulo gráfico no la usa |
| `region` | `r->region` | 0 | Región a la que se recorta; 0 es la pantalla |
| `resolution` | `r->resolution` | 0 | Unidades de `x` e `y`: si es positiva se dividen por ella (100 significa centésimas de píxel), si es negativa se multiplican |
| `clip` | `r->clip.x, r->clip.y, r->clip.w, r->clip.h` | 0,0,0,0 | Parte del gráfico que se dibuja (`x`, `y`, `w`, `h`); con ceros se dibuja entero |
| `render_file`, `render_graph` | `r->render_file`, `r->render_graph` | 0 | Si `render_graph` no es 0, el proceso se dibuja en ese gráfico |

### Qué aspecto tiene

| BGDScript | C | Predeterminado | Contenido |
|---|---|---|---|
| `size` | `r->size` | 100 | Escala en porcentaje |
| `size_x`, `size_y` | `r->size_x`, `r->size_y` | 100 | Escala de cada eje; si las dos valen 100, se usa `size` |
| `angle` | `r->angle` | 0 | Giro en milésimas de grado |
| `flags` | `r->flags` | 0 | Bits `B_HMIRROR` (BGDScript) / `BGC_B_HMIRROR` (C), `B_VMIRROR` (BGDScript) / `BGC_B_VMIRROR` (C), `B_TRANSLUCENT` (BGDScript) / `BGC_B_TRANSLUCENT` (C), `B_ABLEND` (BGDScript) / `BGC_B_ABLEND` (C), `B_SBLEND` (BGDScript) / `BGC_B_SBLEND` (C), `B_NOCOLORKEY` (BGDScript) / `BGC_B_NOCOLORKEY` (C), `B_CLEAR` (BGDScript) / `BGC_B_CLEAR` (C) |
| `center.x`, `center.y` | `r->center.x`, `r->center.y` | `POINT_UNDEFINED` (BGDScript) / `BGC_POINT_UNDEFINED` (C) | Punto del gráfico que se coloca en (`x`, `y`); sin definir es su propio centro |
| `alpha` | `r->alpha` | 255 | Opacidad |
| `color_r`, `color_g`, `color_b` | `r->color_r`, `r->color_g`, `r->color_b` | 255 | Tinte |
| `blendmode` | `r->blendmode` | `BLEND_DISABLED` (BGDScript) / `BGC_BLEND_DISABLED` (C) | `BLEND_CUSTOM` (BGDScript) / `BGC_BLEND_CUSTOM` (C), `BLEND_DISABLED` (BGDScript) / `BGC_BLEND_DISABLED` (C), `BLEND_NONE` (BGDScript) / `BGC_BLEND_NONE` (C), `BLEND_NORMAL` (BGDScript) / `BGC_BLEND_NORMAL` (C), `BLEND_PREMULTIPLIED_ALPHA` (BGDScript) / `BGC_BLEND_PREMULTIPLIED_ALPHA` (C), `BLEND_MULTIPLY` (BGDScript) / `BGC_BLEND_MULTIPLY` (C), `BLEND_ADD` (BGDScript) / `BGC_BLEND_ADD` (C), `BLEND_SUBTRACT` (BGDScript) / `BGC_BLEND_SUBTRACT` (C), `BLEND_MOD_ALPHA` (BGDScript) / `BGC_BLEND_MOD_ALPHA` (C), `BLEND_SET_ALPHA` (BGDScript) / `BGC_BLEND_SET_ALPHA` (C), `BLEND_SET` (BGDScript) / `BGC_BLEND_SET` (C), `BLEND_NORMAL_KEEP_ALPHA` (BGDScript) / `BGC_BLEND_NORMAL_KEEP_ALPHA` (C), `BLEND_NORMAL_ADD_ALPHA` (BGDScript) / `BGC_BLEND_NORMAL_ADD_ALPHA` (C), `BLEND_NORMAL_FACTOR_ALPHA` (BGDScript) / `BGC_BLEND_NORMAL_FACTOR_ALPHA` (C), `BLEND_ALPHA_MASK` (BGDScript) / `BGC_BLEND_ALPHA_MASK` (C) |
| `custom_blendmode` | `r->custom_blendmode` | | Factores que se usan con `BLEND_CUSTOM` (BGDScript) / `BGC_BLEND_CUSTOM` (C) |
| `shader`, `shader_params` | `r->shader`, `r->shader_params` | `NULL` | [*Shader*](02-shaders-video.md) y sus parámetros |

### Colisiones

| BGDScript | C | Predeterminado | Contenido |
|---|---|---|---|
| `cshape` | `c->shape` | `SHAPE_BOX` (BGDScript) / `BGC_SHAPE_BOX` (C) | Forma de la caja virtual, usada si el gráfico no tiene cajas |
| `cbox.x`, `.y`, `.w`, `.h` | `c->cbox_x`, `c->cbox_y`, `c->cbox_width`, `c->cbox_height` | todo el gráfico | La caja virtual |
| `collision_info.collided_id` | `c->collided_id` | | Proceso de la última [colisión](02-collision.md) encontrada |
| `collision_info.collider_cbox`, `.collided_cbox` | `c->collider_cbox`, `c->collided_cbox` | | Códigos de las cajas; -1 es la virtual |
| `collision_info.penetration_x`, `.penetration_y` | `c->penetration_x`, `c->penetration_y` | | Cuánto se solapan |

`_render_reserved_` y `__collision_reserved` son internas: el motor guarda en ellas `object_id` y `xgraph_flags`, y `mode`, `type_scan`, `id_scan`, `context`, `id_scroll`, `idx_cboxA` e `idx_cboxB`.

## Variables globales

### screen, frame_info, fade_info, wm_info

| BGDScript | C | Contenido |
|---|---|---|
| `screen.fullscreen` | `bgc_gfx_state.screen.fullscreen` | 1 para pantalla completa |
| `screen.scale_resolution` | `bgc_gfx_state.screen.scale_resolution` | `ancho * 10000 + alto` de la ventana, se fija antes de `set_mode`; 0 es la del monitor, -1 (predeterminado) no escala |
| `screen.scale_resolution_aspectratio` | `bgc_gfx_state.screen.scale_resolution_aspectratio` | `SRA_PRESERVE` (BGDScript) / `BGC_SRA_PRESERVE` (C), `SRA_OVERSCAN` (BGDScript) / `BGC_SRA_OVERSCAN` (C), `SRA_FIT` (BGDScript) / `BGC_SRA_FIT` (C) |
| `frame_info.fps` | `bgc_gfx_state.frame_info.fps` | *Frames* dibujados en el último segundo |
| `frame_info.speed_gauge` | `bgc_gfx_state.frame_info.speed_gauge` | Porcentaje de la velocidad pedida |
| `frame_info.frame_time` | `bgc_gfx_state.frame_info.frame_time` | Segundos del último *frame* |
| `frame_info.frames_count` | `bgc_gfx_state.frame_info.frames_count` | *Frames* hasta ahora |
| `fade_info.fading` | `bgc_gfx_state.fade_info.fading` | 1 mientras dura un fundido |
| `wm_info.exit_status` | `bgc_gfx_state.wm_info.exit_status` | 1 en el *frame* en que el usuario pide cerrar la ventana; el programa decide qué hacer |
| `wm_info.window_status` | `bgc_gfx_state.wm_info.window_status` | 0 si está minimizada |
| `wm_info.focus_status`, `.mouse_status` | `bgc_gfx_state.wm_info.focus_status`, `bgc_gfx_state.wm_info.mouse_status` | 1 mientras la ventana tiene el foco del teclado, el ratón |

### text y background

`text` guarda el estilo que reciben los textos **nuevos**: `z` (-512), `region`, `flags`, `alpha`, `color_r`, `color_g`, `color_b`, `blendmode`, `custom_blendmode`, `shader`, `shader_params`.

`background` es la imagen que queda detrás de todo: `file`, `graph`, `flags`, `angle`, `size`, `size_x`, `size_y`, `color_r`, `color_g`, `color_b`, `blendmode`, `custom_blendmode`, `shader`, `shader_params`. Funcionan como las variables locales del mismo nombre.

| BGDScript | C |
|---|---|
| `text.region` | `bgc_gfx_state.text.region` |
| `text.z` | `bgc_gfx_state.text.z` |
| `text.flags` | `bgc_gfx_state.text.flags` |
| `text.alpha` | `bgc_gfx_state.text.alpha` |
| `text.color_r` | `bgc_gfx_state.text.color_r` |
| `text.color_g` | `bgc_gfx_state.text.color_g` |
| `text.color_b` | `bgc_gfx_state.text.color_b` |
| `text.blendmode` | `bgc_gfx_state.text.blendmode` |
| `text.custom_blendmode` | `bgc_gfx_state.text.custom_blendmode` |
| `text.shader` | `bgc_gfx_state.text.shader` |
| `text.shader_params` | `bgc_gfx_state.text.shader_params` |
| `background.file` | `bgc_gfx_state.background.file` |
| `background.graph` | `bgc_gfx_state.background.graph` |
| `background.flags` | `bgc_gfx_state.background.flags` |
| `background.angle` | `bgc_gfx_state.background.angle` |
| `background.size` | `bgc_gfx_state.background.size` |
| `background.size_x` | `bgc_gfx_state.background.size_x` |
| `background.size_y` | `bgc_gfx_state.background.size_y` |
| `background.color_r` | `bgc_gfx_state.background.color_r` |
| `background.color_g` | `bgc_gfx_state.background.color_g` |
| `background.color_b` | `bgc_gfx_state.background.color_b` |
| `background.blendmode` | `bgc_gfx_state.background.blendmode` |
| `background.custom_blendmode` | `bgc_gfx_state.background.custom_blendmode` |
| `background.shader` | `bgc_gfx_state.background.shader` |
| `background.shader_params` | `bgc_gfx_state.background.shader_params` |

### scroll[0..63]

Un elemento por cada [*scroll*](02-screen.md).

| BGDScript | C | Contenido |
|---|---|---|
| `x0`, `y0` | `bgc_gfx_state.scroll_extra[n].x0`, `bgc_gfx_state.scroll_extra[n].y0` | Posición en el gráfico principal |
| `x1`, `y1` | `bgc_gfx_state.scroll_extra[n].x1`, `bgc_gfx_state.scroll_extra[n].y1` | Posición en el gráfico de fondo |
| `z` | `bgc_gfx_state.scroll_extra[n].z` | Profundidad, 512 por defecto |
| `camera` | `bgc_gfx_state.scroll_extra[n].camera` | Identificador de un proceso al que sigue el *scroll* |
| `speed` | `bgc_gfx_state.scroll_extra[n].speed` | Máximo de píxeles por *frame* al seguir; 0 es sin límite |
| `ratio` | `bgc_gfx_state.scroll_extra[n].ratio` | Si no es 0, `x1 = x0 * 100 / ratio` |
| `region1` | `bgc_gfx_state.scroll_extra[n].region1` | El *scroll* no se mueve mientras la cámara está dentro de esta región |
| `region2` | `bgc_gfx_state.scroll_extra[n].region2` | El *scroll* se mueve lo bastante rápido para mantener la cámara dentro de esta región |
| `flags1`, `flags2` | `bgc_gfx_state.scroll_extra[n].flags1`, `bgc_gfx_state.scroll_extra[n].flags2` | `B_HMIRROR` (BGDScript) / `BGC_B_HMIRROR` (C), `B_VMIRROR` (BGDScript) / `BGC_B_VMIRROR` (C), `B_TRANSLUCENT` (BGDScript) / `BGC_B_TRANSLUCENT` (C), `B_ABLEND` (BGDScript) / `BGC_B_ABLEND` (C), `B_SBLEND` (BGDScript) / `BGC_B_SBLEND` (C), `B_NOCOLORKEY` (BGDScript) / `BGC_B_NOCOLORKEY` (C), `B_CLEAR` (BGDScript) / `BGC_B_CLEAR` (C) del gráfico principal y del de fondo |
| `follow` | `bgc_gfx_state.scroll_extra[n].follows` | Número de otro *scroll* del que copiar la posición; -1 es ninguno |
| `alpha`, `color_r`, `color_g`, `color_b`, `blendmode1`, `custom_blendmode1`, `shader1`, `shader_params1` | `bgc_gfx_state.scroll_extra[n].alpha`, `bgc_gfx_state.scroll_extra[n].color_r`, `bgc_gfx_state.scroll_extra[n].color_g`, `bgc_gfx_state.scroll_extra[n].color_b`, `bgc_gfx_state.scroll_extra[n].blend_mode1`, `bgc_gfx_state.scroll_extra[n].custom_blend_mode1`, `bgc_gfx_state.scroll_extra[n].shader1`, `bgc_gfx_state.scroll_extra[n].shader_params1` | Dibujo del gráfico principal |
| `alpha2`, `color_r2`, `color_g2`, `color_b2`, `blendmode2`, `custom_blendmode2`, `shader2`, `shader_params2` | `bgc_gfx_state.scroll_extra[n].alpha2`, `bgc_gfx_state.scroll_extra[n].color_r2`, `bgc_gfx_state.scroll_extra[n].color_g2`, `bgc_gfx_state.scroll_extra[n].color_b2`, `bgc_gfx_state.scroll_extra[n].blend_mode2`, `bgc_gfx_state.scroll_extra[n].custom_blend_mode2`, `bgc_gfx_state.scroll_extra[n].shader2`, `bgc_gfx_state.scroll_extra[n].shader_params2` | Dibujo del gráfico de fondo |

### mouse

| BGDScript | C | Contenido |
|---|---|---|
| `x`, `y` | `bgc_input_get_state()->mouse.x`, `bgc_input_get_state()->mouse.y` | Posición en coordenadas de pantalla; 99999 hasta que el ratón se mueve sobre la ventana |
| `left`, `middle`, `right`, `x1`, `x2` | `bgc_input_get_state()->mouse.left`, `bgc_input_get_state()->mouse.middle`, `bgc_input_get_state()->mouse.right`, `bgc_input_get_state()->mouse.x1`, `bgc_input_get_state()->mouse.x2` | 0 si está suelto; el número de clics mientras se mantiene |
| `wheelup`, `wheeldown`, `wheelleft`, `wheelright` | `bgc_input_get_state()->mouse.wheelup`, `bgc_input_get_state()->mouse.wheeldown`, `bgc_input_get_state()->mouse.wheelleft`, `bgc_input_get_state()->mouse.wheelright` | Pasos de la rueda en este *frame* |
| `file`, `graph` | `bgc_gfx_cursor.file`, `bgc_gfx_cursor.graph` | Gráfico del puntero |
| `z` (-512), `angle`, `size`, `size_x`, `size_y`, `flags`, `region`, `clip`, `center`, `alpha`, `color_r`, `color_g`, `color_b`, `blendmode`, `custom_blendmode`, `shader`, `shader_params` | `bgc_gfx_cursor.z`, `bgc_gfx_cursor.angle`, `bgc_gfx_cursor.size`, `bgc_gfx_cursor.size_x`, `bgc_gfx_cursor.size_y`, `bgc_gfx_cursor.flags`, `bgc_gfx_cursor.region`, `bgc_gfx_cursor.clip.x`, `bgc_gfx_cursor.clip.y`, `bgc_gfx_cursor.clip.w`, `bgc_gfx_cursor.clip.h`, `bgc_gfx_cursor.center.x, bgc_gfx_cursor.center.y`, `bgc_gfx_cursor.alpha`, `bgc_gfx_cursor.color_r`, `bgc_gfx_cursor.color_g`, `bgc_gfx_cursor.color_b`, `bgc_gfx_cursor.blendmode`, `bgc_gfx_cursor.custom_blendmode`, `bgc_gfx_cursor.shader`, `bgc_gfx_cursor.shader_params` | Cómo se dibuja el puntero, como las variables locales |

## Tipos

Tipos que declara `libmod_gfx`, para *arrays* de puntos y rectángulos y para el modo de mezcla a medida. En C los puntos son `bgc_point` (`int`) o parejas del tipo numérico, los rectángulos `bgc_irect` o cuatro números, y el modo de mezcla `bgc_custom_blendmode`.

| BGDScript | Campos |
|---|---|
| `G_POINT` | `int x, y` |
| `G_POINTW` | `int32 x, y` |
| `G_POINTF` | `float x, y` |
| `G_POINTD` | `double x, y` |
| `G_RECT` | `int x, y, w, h` |
| `G_RECTW` | `int32 x, y, w, h` |
| `G_RECTF` | `float x, y, w, h` |
| `G_RECTD` | `double x, y, w, h` |
| `G_CUSTOM_BLENDMODE` | `int src_rgb, dst_rgb, src_alpha, dst_alpha, equation_rgb, equation_alpha` |

## Constantes: vídeo

| BGDScript | C | Valor | Significado | Se usa con |
|---|---|---|---|---|
| `MODE_WINDOW` | `BGC_MODE_WINDOW` | 0 | Una ventana | `set_mode` |
| `MODE_FULLSCREEN` | `BGC_MODE_FULLSCREEN` | 512 | Pantalla completa | igual |
| `MODE_GRAB_INPUT`, `MODE_MODAL` | `BGC_MODE_GRAB_INPUT` | 4096 | Retener ratón y teclado en la ventana | igual |
| `MODE_FRAMELESS` | `BGC_MODE_FRAMELESS` | 8192 | Ventana sin bordes | igual |
| `MODE_WAITVSYNC`, `WAITVSYNC` | `BGC_MODE_WAITVSYNC` | 16384 | Esperar al sincronismo vertical | igual |
| `MODE_OPENGL`, `MODE_VULKAN` | `BGC_MODE_OPENGL`, `BGC_MODE_VULKAN` | 32768, 65536 | Forzar el *renderer*, al crear la ventana | igual |
| `SRA_PRESERVE`, `SRA_OVERSCAN`, `SRA_FIT` | `BGC_SRA_PRESERVE`, `BGC_SRA_OVERSCAN`, `BGC_SRA_FIT` | 0, 1, 2 | Bandas negras, recortar o estirar | `screen.scale_resolution_aspectratio` |
| `ORIENTATION_UNKNOWN`, `ORIENTATION_LANDSCAPE`, `ORIENTATION_LANDSCAPE_FLIPPED`, `ORIENTATION_PORTRAIT`, `ORIENTATION_PORTRAIT_FLIPPED` | `BGC_ORIENTATION_UNKNOWN`, `BGC_ORIENTATION_LANDSCAPE`, `BGC_ORIENTATION_LANDSCAPE_FLIPPED`, `BGC_ORIENTATION_PORTRAIT`, `BGC_ORIENTATION_PORTRAIT_FLIPPED` | 0 a 4 | Orientación del monitor | [pantalla](02-screen.md) |
| `C_SCREEN`, `C_SCROLL` | `BGC_C_SCREEN`, `BGC_C_SCROLL` | 0, 1 | Tipo de coordenadas | `ctype` |
| `C_0` a `C_63` | `1ULL << 0`, `1ULL << 63` | 1, 2, 4... | Bit de cada *scroll* | `cnumber` |
| `SCROLL_HWRAP`, `SCROLL_VWRAP` | `BGC_SCROLL_HWRAP`, `BGC_SCROLL_VWRAP` | 1, 2 | Repetir el gráfico principal | `scroll_start` |
| `SCROLL_BACK_HWRAP`, `SCROLL_BACK_VWRAP` | `BGC_SCROLL_BACK_HWRAP`, `BGC_SCROLL_BACK_VWRAP` | 4, 8 | Repetir el gráfico de fondo | igual |

Los 64 bits de *scroll*:

| BGDScript | C | BGDScript | C | BGDScript | C | BGDScript | C |
|---|---|---|---|---|---|---|---|
| `C_0` | `1ULL << 0` | `C_1` | `1ULL << 1` | `C_2` | `1ULL << 2` | `C_3` | `1ULL << 3` |
| `C_4` | `1ULL << 4` | `C_5` | `1ULL << 5` | `C_6` | `1ULL << 6` | `C_7` | `1ULL << 7` |
| `C_8` | `1ULL << 8` | `C_9` | `1ULL << 9` | `C_10` | `1ULL << 10` | `C_11` | `1ULL << 11` |
| `C_12` | `1ULL << 12` | `C_13` | `1ULL << 13` | `C_14` | `1ULL << 14` | `C_15` | `1ULL << 15` |
| `C_16` | `1ULL << 16` | `C_17` | `1ULL << 17` | `C_18` | `1ULL << 18` | `C_19` | `1ULL << 19` |
| `C_20` | `1ULL << 20` | `C_21` | `1ULL << 21` | `C_22` | `1ULL << 22` | `C_23` | `1ULL << 23` |
| `C_24` | `1ULL << 24` | `C_25` | `1ULL << 25` | `C_26` | `1ULL << 26` | `C_27` | `1ULL << 27` |
| `C_28` | `1ULL << 28` | `C_29` | `1ULL << 29` | `C_30` | `1ULL << 30` | `C_31` | `1ULL << 31` |
| `C_32` | `1ULL << 32` | `C_33` | `1ULL << 33` | `C_34` | `1ULL << 34` | `C_35` | `1ULL << 35` |
| `C_36` | `1ULL << 36` | `C_37` | `1ULL << 37` | `C_38` | `1ULL << 38` | `C_39` | `1ULL << 39` |
| `C_40` | `1ULL << 40` | `C_41` | `1ULL << 41` | `C_42` | `1ULL << 42` | `C_43` | `1ULL << 43` |
| `C_44` | `1ULL << 44` | `C_45` | `1ULL << 45` | `C_46` | `1ULL << 46` | `C_47` | `1ULL << 47` |
| `C_48` | `1ULL << 48` | `C_49` | `1ULL << 49` | `C_50` | `1ULL << 50` | `C_51` | `1ULL << 51` |
| `C_52` | `1ULL << 52` | `C_53` | `1ULL << 53` | `C_54` | `1ULL << 54` | `C_55` | `1ULL << 55` |
| `C_56` | `1ULL << 56` | `C_57` | `1ULL << 57` | `C_58` | `1ULL << 58` | `C_59` | `1ULL << 59` |
| `C_60` | `1ULL << 60` | `C_61` | `1ULL << 61` | `C_62` | `1ULL << 62` | `C_63` | `1ULL << 63` |

## Constantes: gráficos

| BGDScript | C | Valor | Significado | Se usa con |
|---|---|---|---|---|
| `B_HMIRROR`, `B_VMIRROR` | `BGC_B_HMIRROR`, `BGC_B_VMIRROR` | 1, 2 | Espejar | `flags` |
| `B_TRANSLUCENT` | `BGC_B_TRANSLUCENT` | 4 | Media opacidad | igual |
| `B_ABLEND`, `B_SBLEND` | `BGC_B_ABLEND`, `BGC_B_SBLEND` | 16, 32 | Sumar a, restar de lo que hay debajo | igual |
| `B_NOCOLORKEY` | `BGC_B_NOCOLORKEY` | 128 | Dibujar sin transparencia | igual |
| `B_CLEAR` | `BGC_B_CLEAR` | 1 | Mapa nuevo relleno de transparente | `map_new` |
| `POINT_UNDEFINED` | `BGC_POINT_UNDEFINED` | 134217727 | Usar el centro del gráfico | `center`, `cbox` |
| `CPOINT_UNDEFINED` | `BGC_CPOINT_UNDEFINED` | 32767 | Punto de control sin definir | puntos de control |
| `G_WIDTH`, `G_WIDE` | `BGC_G_WIDTH` | 0 | Ancho | `map_info` |
| `G_HEIGHT` | `BGC_G_HEIGHT` | 1 | Alto | igual |
| `G_CENTER_X`, `G_X_CENTER` | `BGC_G_CENTER_X`, `BGC_G_X_CENTER` | 2 | Centro x | `map_info`, `map_info_set` |
| `G_CENTER_Y`, `G_Y_CENTER` | `BGC_G_CENTER_Y`, `BGC_G_Y_CENTER` | 3 | Centro y | igual |
| `G_DEPTH` | `BGC_G_DEPTH` | 5 | Bits por píxel, 32 | `map_info` |
| `Q_NEAREST`, `Q_LINEAR`, `Q_BEST`, `Q_MIPMAP` | `BGC_Q_NEAREST`, `BGC_Q_LINEAR`, `BGC_Q_BEST`, `BGC_Q_MIPMAP` | 0 a 3 | Suavizado de los gráficos que se creen después | [pantalla](02-screen.md) |

## Constantes: mezcla

| BGDScript | C | Valor | Significado |
|---|---|---|---|
| `BLEND_CUSTOM` | `BGC_BLEND_CUSTOM` | -2 | Usar `custom_blendmode` |
| `BLEND_DISABLED` | `BGC_BLEND_DISABLED` | -1 | Sin fijar: el dibujo normal |
| `BLEND_NONE` | `BGC_BLEND_NONE` | 0 | Sustituir, sin transparencia |
| `BLEND_NORMAL` | `BGC_BLEND_NORMAL` | 1 | Transparencia por alfa |
| `BLEND_PREMULTIPLIED_ALPHA` | `BGC_BLEND_PREMULTIPLIED_ALPHA` | 2 | Para colores ya multiplicados por el alfa |
| `BLEND_MULTIPLY`, `BLEND_ADD`, `BLEND_SUBTRACT` | `BGC_BLEND_MULTIPLY`, `BGC_BLEND_ADD`, `BGC_BLEND_SUBTRACT` | 3, 4, 5 | Multiplicar, sumar, restar |
| `BLEND_MOD_ALPHA`, `BLEND_SET_ALPHA` | `BGC_BLEND_MOD_ALPHA`, `BGC_BLEND_SET_ALPHA` | 6, 7 | Modular, sustituir el alfa de lo que hay debajo |
| `BLEND_SET` | `BGC_BLEND_SET` | 8 | Sustituir |
| `BLEND_NORMAL_KEEP_ALPHA`, `BLEND_NORMAL_ADD_ALPHA`, `BLEND_NORMAL_FACTOR_ALPHA` | `BGC_BLEND_NORMAL_KEEP_ALPHA`, `BGC_BLEND_NORMAL_ADD_ALPHA`, `BGC_BLEND_NORMAL_FACTOR_ALPHA` | 9, 10, 11 | Normal, conservando, sumando o combinando el alfa de debajo |
| `BLEND_ALPHA_MASK` | `BGC_BLEND_ALPHA_MASK` | 12 | Usar el alfa como máscara |

`custom_blendmode` tiene `src_rgb`, `dst_rgb`, `src_alpha`, `dst_alpha`, que reciben los factores, y `equation_rgb`, `equation_alpha`, que reciben las ecuaciones. Los valores son los de OpenGL.

Factores de mezcla:

| BGDScript | C |
|---|---|
| `GL_ZERO` | `BGC_GL_ZERO` |
| `GL_ONE` | `BGC_GL_ONE` |
| `GL_SRC_COLOR` | `BGC_GL_SRC_COLOR` |
| `GL_ONE_MINUS_SRC_COLOR` | `BGC_GL_ONE_MINUS_SRC_COLOR` |
| `GL_SRC_ALPHA` | `BGC_GL_SRC_ALPHA` |
| `GL_ONE_MINUS_SRC_ALPHA` | `BGC_GL_ONE_MINUS_SRC_ALPHA` |
| `GL_DST_ALPHA` | `BGC_GL_DST_ALPHA` |
| `GL_ONE_MINUS_DST_ALPHA` | `BGC_GL_ONE_MINUS_DST_ALPHA` |
| `GL_DST_COLOR` | `BGC_GL_DST_COLOR` |
| `GL_ONE_MINUS_DST_COLOR` | `BGC_GL_ONE_MINUS_DST_COLOR` |
| `GL_SRC_ALPHA_SATURATE` | `BGC_GL_SRC_ALPHA_SATURATE` |
| `GL_CONSTANT_COLOR` | `BGC_GL_CONSTANT_COLOR` |
| `GL_ONE_MINUS_CONSTANT_COLOR` | `BGC_GL_ONE_MINUS_CONSTANT_COLOR` |
| `GL_CONSTANT_ALPHA` | `BGC_GL_CONSTANT_ALPHA` |
| `GL_ONE_MINUS_CONSTANT_ALPHA` | `BGC_GL_ONE_MINUS_CONSTANT_ALPHA` |

Ecuaciones:

| BGDScript | C |
|---|---|
| `GL_FUNC_ADD` | `BGC_GL_FUNC_ADD` |
| `GL_MIN` | `BGC_GL_MIN` |
| `GL_MAX` | `BGC_GL_MAX` |
| `GL_FUNC_SUBTRACT` | `BGC_GL_FUNC_SUBTRACT` |
| `GL_FUNC_REVERSE_SUBTRACT` | `BGC_GL_FUNC_REVERSE_SUBTRACT` |

## Constantes: texto y fuentes

| BGDScript | C | Valor | Significado | Se usa con |
|---|---|---|---|---|
| `ALL_TEXT` | `BGC_ALL_TEXT` | 0 | Todos los textos | `write_delete`, `write_move` y otras |
| `ALIGN_TOP_LEFT` | `BGC_ALIGN_TOP_LEFT` | 0 | Arriba a la izquierda del texto, en (x, y) | `write` |
| `ALIGN_TOP` | `BGC_ALIGN_TOP` | 1 | Arriba en el centro del texto, en (x, y) | `write` |
| `ALIGN_TOP_RIGHT` | `BGC_ALIGN_TOP_RIGHT` | 2 | Arriba a la derecha del texto, en (x, y) | `write` |
| `ALIGN_CENTER_LEFT` | `BGC_ALIGN_CENTER_LEFT` | 3 | Centro a la izquierda del texto, en (x, y) | `write` |
| `ALIGN_CENTER` | `BGC_ALIGN_CENTER` | 4 | Centro del texto, en (x, y) | `write` |
| `ALIGN_CENTER_RIGHT` | `BGC_ALIGN_CENTER_RIGHT` | 5 | Centro a la derecha del texto, en (x, y) | `write` |
| `ALIGN_BOTTOM_LEFT` | `BGC_ALIGN_BOTTOM_LEFT` | 6 | Abajo a la izquierda del texto, en (x, y) | `write` |
| `ALIGN_BOTTOM` | `BGC_ALIGN_BOTTOM` | 7 | Abajo en el centro del texto, en (x, y) | `write` |
| `ALIGN_BOTTOM_RIGHT` | `BGC_ALIGN_BOTTOM_RIGHT` | 8 | Abajo a la derecha del texto, en (x, y) | `write` |
| `TEXT_TEXT`, `TEXT_STRING`, `TEXT_INT`, `TEXT_QWORD`, `TEXT_INT32`, `TEXT_DWORD`, `TEXT_SHORT`, `TEXT_WORD`, `TEXT_SBYTE`, `TEXT_BYTE`, `TEXT_CHAR`, `TEXT_DOUBLE`, `TEXT_FLOAT`, `TEXT_POINTER`, `TEXT_CHARARRAY` | `BGC_TEXT_TEXT`, `BGC_TEXT_STRING`, `BGC_TEXT_INT`, `BGC_TEXT_QWORD`, `BGC_TEXT_INT32`, `BGC_TEXT_DWORD`, `BGC_TEXT_SHORT`, `BGC_TEXT_WORD`, `BGC_TEXT_SBYTE`, `BGC_TEXT_BYTE`, `BGC_TEXT_CHAR`, `BGC_TEXT_DOUBLE`, `BGC_TEXT_FLOAT`, `BGC_TEXT_POINTER`, `BGC_TEXT_CHARARRAY` | 1 a 15 | Tipo de la variable que se muestra | `write_value` |
| `CHARSET_ISO8859`, `CHARSET_CP850`, `CHARSET_UTF8` | `BGC_CHARSET_ISO8859`, `BGC_CHARSET_CP850`, `BGC_CHARSET_UTF8` | 0, 1, 2 | Juego de caracteres de una fuente | [fuentes](02-text.md) |
| `NFB_VARIABLEWIDTH`, `NFB_FIXEDWIDTH`, `NFB_FIXEDWIDTHCENTER` | `BGC_NFB_VARIABLEWIDTH`, `BGC_NFB_FIXEDWIDTH`, `BGC_NFB_FIXEDWIDTHCENTER` | 0, 1, 2 | Proporcional, fija, fija y centrada | fuentes recortadas de un gráfico |

## Constantes: colisiones y caminos

| BGDScript | C | Valor | Significado | Se usa con |
|---|---|---|---|---|
| `SHAPE_BOX`, `SHAPE_CIRCLE` | `BGC_SHAPE_BOX`, `BGC_SHAPE_CIRCLE` | 0, 1 | Forma de una caja | `cshape`, cajas de colisión |
| `GRAPH_SIZE`, `GRAPH_WIDTH`, `GRAPH_HEIGHT`, `GRAPH_MIN_SIZE`, `GRAPH_MAX_SIZE`, `GRAPH_AVERAGE_SIZE` | `BGC_BITMAP_CB_CIRCLE_GRAPH_SIZE`, `BGC_BITMAP_CB_CIRCLE_GRAPH_WIDTH`, `BGC_BITMAP_CB_CIRCLE_GRAPH_HEIGHT`, `BGC_BITMAP_CB_CIRCLE_GRAPH_MIN_SIZE`, `BGC_BITMAP_CB_CIRCLE_GRAPH_MAX_SIZE`, `BGC_BITMAP_CB_CIRCLE_GRAPH_AVERAGE_SIZE` | 0 a -5 | Tamaño tomado del gráfico | ancho o radio de una caja |
| `PF_DIAG` | `BGC_PF_DIAG` | 1 | Permitir diagonales | opciones de `path_find` |
| `PF_MANHATTAN`, `PF_EUCLIDEAN`, `PF_OCTILE`, `PF_CHEBYSHEV` | `BGC_PF_MANHATTAN`, `BGC_PF_EUCLIDEAN`, `BGC_PF_OCTILE`, `BGC_PF_CHEBYSHEV` | 0 a 3 | Estimación de la distancia | heurística de `path_find` |

## Constantes: vídeos y *shaders*

| BGDScript | C | Valor | Significado | Se usa con |
|---|---|---|---|---|
| `MEDIA_STATUS_ERROR`, `MEDIA_STATUS_STOPPED`, `MEDIA_STATUS_PLAYING`, `MEDIA_STATUS_PAUSED`, `MEDIA_STATUS_ENDED` | `BGC_MEDIA_STATUS_ERROR`, `BGC_MEDIA_STATUS_STOPPED`, `BGC_MEDIA_STATUS_PLAYING`, `BGC_MEDIA_STATUS_PAUSED`, `BGC_MEDIA_STATUS_ENDED` | -1 a 3 | Estado de un vídeo | `media_get_status` |
| `SHADER_LANGUAGE_NONE`, `SHADER_LANGUAGE_ARB_ASSEMBLY`, `SHADER_LANGUAGE_GLSL`, `SHADER_LANGUAGE_GLSLES`, `SHADER_LANGUAGE_HLSL`, `SHADER_LANGUAGE_CG` | `BGC_SHADER_LANGUAGE_NONE`, `BGC_SHADER_LANGUAGE_ARB_ASSEMBLY`, `BGC_SHADER_LANGUAGE_GLSL`, `BGC_SHADER_LANGUAGE_GLSLES`, `BGC_SHADER_LANGUAGE_HLSL`, `BGC_SHADER_LANGUAGE_CG` | 0 a 5 | Lenguaje de *shaders* del dispositivo | [*shaders*](02-shaders-video.md) |
| `SHADER_IMAGE` | `BGC_SHADER_IMAGE` | 0 | Un parámetro que es una imagen | parámetros de *shader* |
| `UNIFORM_INT`, `UNIFORM_INT_ARRAY`, `UNIFORM_INT2_ARRAY`, `UNIFORM_INT3_ARRAY`, `UNIFORM_INT4_ARRAY` | `BGC_UNIFORM_INT`, `BGC_UNIFORM_INT_ARRAY`, `BGC_UNIFORM_INT2_ARRAY`, `BGC_UNIFORM_INT3_ARRAY`, `BGC_UNIFORM_INT4_ARRAY` | 1 a 5 | Tipo de un parámetro | parámetros de *shader* |
| `UNIFORM_UINT`, `UNIFORM_UINT_ARRAY`, `UNIFORM_UINT2_ARRAY`, `UNIFORM_UINT3_ARRAY`, `UNIFORM_UINT4_ARRAY` | `BGC_UNIFORM_UINT`, `BGC_UNIFORM_UINT_ARRAY`, `BGC_UNIFORM_UINT2_ARRAY`, `BGC_UNIFORM_UINT3_ARRAY`, `BGC_UNIFORM_UINT4_ARRAY` | 6 a 10 | igual | igual |
| `UNIFORM_FLOAT`, `UNIFORM_FLOAT_ARRAY`, `UNIFORM_FLOAT2_ARRAY`, `UNIFORM_FLOAT3_ARRAY`, `UNIFORM_FLOAT4_ARRAY`, `UNIFORM_MATRIX` | `BGC_UNIFORM_FLOAT`, `BGC_UNIFORM_FLOAT_ARRAY`, `BGC_UNIFORM_FLOAT2_ARRAY`, `BGC_UNIFORM_FLOAT3_ARRAY`, `BGC_UNIFORM_FLOAT4_ARRAY`, `BGC_UNIFORM_MATRIX` | 11 a 16 | igual | igual |
