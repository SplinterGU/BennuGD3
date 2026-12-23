# Appendix: constants and variables of `libmod_gfx`

## Local variables

Every process has its own. All can be written.

### What to draw and where

| Variable | Default | Contents |
|---|---|---|
| `x`, `y` | 0 | Position of the center of the graphic |
| `z` | 0 | Depth: the higher, the further back |
| `file`, `graph` | 0 | Library and code of the graphic; `graph` 0 draws nothing |
| `xgraph` | | Pointer to a list of graphics by angle: the count and then the codes; a negative code is mirrored |
| `ctype` | `C_SCREEN` | Coordinates of the screen, or of a scroll (`C_SCROLL`) |
| `cnumber` | 0 | Scrolls the process shows in, as bits `C_0`...; 0 is all |
| `csubtype` | 0 | Not used by the graphics module |
| `region` | 0 | Region it is clipped to; 0 is the screen |
| `resolution` | 0 | Units of `x` and `y`: if positive they are divided by it (100 means hundredths of a pixel), if negative multiplied by it |
| `clip` | 0,0,0,0 | Part of the graphic that is drawn (`x`, `y`, `w`, `h`); zeros draw all |
| `render_file`, `render_graph` | 0 | If `render_graph` is not 0, the process is drawn into that graphic |

### How it looks

| Variable | Default | Contents |
|---|---|---|
| `size` | 100 | Scale in percent |
| `size_x`, `size_y` | 100 | Scale of each axis; if both are 100, `size` is used |
| `angle` | 0 | Rotation in thousandths of a degree |
| `flags` | 0 | `B_*` bits |
| `center.x`, `center.y` | `POINT_UNDEFINED` | Point of the graphic placed at (`x`, `y`); undefined is its own center |
| `alpha` | 255 | Opacity |
| `color_r`, `color_g`, `color_b` | 255 | Tint |
| `blendmode` | `BLEND_DISABLED` | `BLEND_*` |
| `custom_blendmode` | | Factors used with `BLEND_CUSTOM` |
| `shader`, `shader_params` | `NULL` | [Shader](02-shaders-video.md) and its parameters |

### Collisions

| Variable | Default | Contents |
|---|---|---|
| `cshape` | `SHAPE_BOX` | Shape of the virtual box, used if the graphic has no boxes |
| `cbox.x`, `.y`, `.w`, `.h` | whole graphic | The virtual box |
| `collision_info.collided_id` | | Process of the last [collision](02-collision.md) found |
| `collision_info.collider_cbox`, `.collided_cbox` | | Box codes; -1 is the virtual box |
| `collision_info.penetration_x`, `.penetration_y` | | How much they overlap |

`_render_reserved_` and `__collision_reserved` are internal.

## Global variables

### screen, frame_info, fade_info, wm_info

| Variable | Contents |
|---|---|
| `screen.fullscreen` | 1 for full screen |
| `screen.scale_resolution` | `width * 10000 + height` of the window, set before `set_mode`; 0 is the display, -1 (default) does not scale |
| `screen.scale_resolution_aspectratio` | `SRA_*` |
| `frame_info.fps` | Frames drawn in the last second |
| `frame_info.speed_gauge` | Percentage of the requested speed |
| `frame_info.frame_time` | Seconds of the last frame |
| `frame_info.frames_count` | Frames so far |
| `fade_info.fading` | 1 while a fade lasts |
| `wm_info.exit_status` | 1 in the frame in which the user asks to close the window; the program decides what to do |
| `wm_info.window_status` | 0 if minimized |
| `wm_info.focus_status`, `.mouse_status` | 1 while the window has the keyboard focus, the mouse |

### text and background

`text` holds the style given to **new** texts: `z` (-512), `region`, `flags`, `alpha`, `color_r`, `color_g`, `color_b`, `blendmode`, `custom_blendmode`, `shader`, `shader_params`.

`background` is the image behind everything: `file`, `graph`, `flags`, `angle`, `size`, `size_x`, `size_y`, `color_r`, `color_g`, `color_b`, `blendmode`, `custom_blendmode`, `shader`, `shader_params`. They work as the local variables of the same name.

### scroll[0..63]

One element per [scroll](02-screen.md).

| Field | Contents |
|---|---|
| `x0`, `y0` | Position in the main graphic |
| `x1`, `y1` | Position in the back graphic |
| `z` | Depth, 512 by default |
| `camera` | Identifier of a process the scroll follows |
| `speed` | Maximum pixels per frame when following; 0 is no limit |
| `ratio` | If not 0, `x1 = x0 * 100 / ratio` |
| `region1` | The scroll does not move while the camera is inside this region |
| `region2` | The scroll moves fast enough to keep the camera inside this region |
| `flags1`, `flags2` | `B_*` of the main and the back graphic |
| `follow` | Number of another scroll to copy the position of; -1 is none |
| `alpha`, `color_r/g/b`, `blendmode1`, `custom_blendmode1`, `shader1`, `shader_params1` | Drawing of the main graphic |
| `alpha2`, `color_r2/g2/b2`, `blendmode2`, `custom_blendmode2`, `shader2`, `shader_params2` | Drawing of the back graphic |

### mouse

| Field | Contents |
|---|---|
| `x`, `y` | Position in screen coordinates; 99999 until the mouse moves over the window |
| `left`, `middle`, `right`, `x1`, `x2` | 0 if released; the number of clicks while held |
| `wheelup`, `wheeldown`, `wheelleft`, `wheelright` | Steps of the wheel in this frame |
| `file`, `graph` | Graphic of the pointer |
| `z` (-512), `angle`, `size`, `size_x`, `size_y`, `flags`, `region`, `clip`, `center`, `alpha`, `color_r/g/b`, `blendmode`, `custom_blendmode`, `shader`, `shader_params` | How the pointer is drawn, as the local variables |

## Constants: video

| Constant | Value | Meaning | Used with |
|---|---|---|---|
| `MODE_WINDOW` | 0 | A window | `set_mode` |
| `MODE_FULLSCREEN` | 512 | Full screen | same |
| `MODE_GRAB_INPUT`, `MODE_MODAL` | 4096 | Keep mouse and keyboard in the window | same |
| `MODE_FRAMELESS` | 8192 | Window without borders | same |
| `MODE_WAITVSYNC`, `WAITVSYNC` | 16384 | Wait for the vertical sync | same |
| `MODE_OPENGL`, `MODE_VULKAN` | 32768, 65536 | Force the renderer, when the window is created | same |
| `SRA_PRESERVE`, `SRA_OVERSCAN`, `SRA_FIT` | 0, 1, 2 | Black bars, crop or stretch | `screen.scale_resolution_aspectratio` |
| `ORIENTATION_UNKNOWN`, `_LANDSCAPE`, `_LANDSCAPE_FLIPPED`, `_PORTRAIT`, `_PORTRAIT_FLIPPED` | 0 to 4 | Orientation of the display | [screen](02-screen.md) |
| `C_SCREEN`, `C_SCROLL` | 0, 1 | Coordinate type | `ctype` |
| `C_0` to `C_63` | 1, 2, 4... | Bit of each scroll | `cnumber` |
| `SCROLL_HWRAP`, `SCROLL_VWRAP` | 1, 2 | Repeat the main graphic | `scroll_start` |
| `SCROLL_BACK_HWRAP`, `SCROLL_BACK_VWRAP` | 4, 8 | Repeat the back graphic | same |

## Constants: graphics

| Constant | Value | Meaning | Used with |
|---|---|---|---|
| `B_HMIRROR`, `B_VMIRROR` | 1, 2 | Mirror | `flags` |
| `B_TRANSLUCENT` | 4 | Half opacity | same |
| `B_ABLEND`, `B_SBLEND` | 16, 32 | Add to, subtract from what is below | same |
| `B_NOCOLORKEY` | 128 | Draw without transparency | same |
| `B_CLEAR` | 1 | New map filled with transparent | `map_new` |
| `POINT_UNDEFINED` | 134217727 | Use the center of the graphic | `center`, `cbox` |
| `CPOINT_UNDEFINED` | 32767 | Control point not set | control points |
| `G_WIDTH`, `G_WIDE` | 0 | Width | `map_info` |
| `G_HEIGHT` | 1 | Height | same |
| `G_CENTER_X`, `G_X_CENTER` | 2 | Center x | `map_info`, `map_info_set` |
| `G_CENTER_Y`, `G_Y_CENTER` | 3 | Center y | same |
| `G_DEPTH` | 5 | Bits per pixel, 32 | `map_info` |
| `Q_NEAREST`, `Q_LINEAR`, `Q_BEST`, `Q_MIPMAP` | 0 to 3 | Smoothing of the graphics created afterwards | [screen](02-screen.md) |

## Constants: blending

| Constant | Value | Meaning |
|---|---|---|
| `BLEND_CUSTOM` | -2 | Use `custom_blendmode` |
| `BLEND_DISABLED` | -1 | Not set: the normal drawing |
| `BLEND_NONE` | 0 | Replace, without transparency |
| `BLEND_NORMAL` | 1 | Transparency by alpha |
| `BLEND_PREMULTIPLIED_ALPHA` | 2 | For colors already multiplied by alpha |
| `BLEND_MULTIPLY`, `BLEND_ADD`, `BLEND_SUBTRACT` | 3, 4, 5 | Multiply, add, subtract |
| `BLEND_MOD_ALPHA`, `BLEND_SET_ALPHA` | 6, 7 | Modulate, replace the alpha of what is below |
| `BLEND_SET` | 8 | Replace |
| `BLEND_NORMAL_KEEP_ALPHA`, `_NORMAL_ADD_ALPHA`, `_NORMAL_FACTOR_ALPHA` | 9, 10, 11 | Normal, keeping, adding or combining the alpha below |
| `BLEND_ALPHA_MASK` | 12 | Use the alpha as a mask |

`custom_blendmode` has `src_rgb`, `dst_rgb`, `src_alpha`, `dst_alpha`, which take the factors, and `equation_rgb`, `equation_alpha`, which take the equations. The values are those of OpenGL.

* Factors: `GL_ZERO`, `GL_ONE`, `GL_SRC_COLOR`, `GL_DST_COLOR`, `GL_SRC_ALPHA`, `GL_DST_ALPHA`, `GL_CONSTANT_COLOR`, `GL_CONSTANT_ALPHA`, their `GL_ONE_MINUS_*` forms and `GL_SRC_ALPHA_SATURATE`.
* Equations: `GL_FUNC_ADD`, `GL_FUNC_SUBTRACT`, `GL_FUNC_REVERSE_SUBTRACT`, `GL_MIN`, `GL_MAX`.

## Constants: text and fonts

| Constant | Value | Meaning | Used with |
|---|---|---|---|
| `ALL_TEXT` | 0 | Every text | `write_delete`, `write_move` and others |
| `ALIGN_TOP_LEFT` to `ALIGN_BOTTOM_RIGHT` (`_TOP`, `_TOP_RIGHT`, `_CENTER_LEFT`, `_CENTER`, `_CENTER_RIGHT`, `_BOTTOM_LEFT`, `_BOTTOM`) | 0 to 8 | Point of the text placed at (x, y) | `write` |
| `TEXT_TEXT`, `_STRING`, `_INT`, `_QWORD`, `_INT32`, `_DWORD`, `_SHORT`, `_WORD`, `_SBYTE`, `_BYTE`, `_CHAR`, `_DOUBLE`, `_FLOAT`, `_POINTER`, `_CHARARRAY` | 1 to 15 | Type of the variable shown | `write_value` |
| `CHARSET_ISO8859`, `CHARSET_CP850`, `CHARSET_UTF8` | 0, 1, 2 | Character set of a font | [fonts](02-text.md) |
| `NFB_VARIABLEWIDTH`, `NFB_FIXEDWIDTH`, `NFB_FIXEDWIDTHCENTER` | 0, 1, 2 | Proportional, fixed, fixed and centered | fonts cut from a graphic |

## Constants: collisions and paths

| Constant | Value | Meaning | Used with |
|---|---|---|---|
| `SHAPE_BOX`, `SHAPE_CIRCLE` | 0, 1 | Shape of a box | `cshape`, collision boxes |
| `GRAPH_SIZE`, `_WIDTH`, `_HEIGHT`, `_MIN_SIZE`, `_MAX_SIZE`, `_AVERAGE_SIZE` | 0 to -5 | Size taken from the graphic | box width or radius |
| `PF_DIAG` | 1 | Allow diagonals | `path_find` options |
| `PF_MANHATTAN`, `_EUCLIDEAN`, `_OCTILE`, `_CHEBYSHEV` | 0 to 3 | Distance estimate | `path_find` heuristic |

## Constants: video files and shaders

| Constant | Value | Meaning | Used with |
|---|---|---|---|
| `MEDIA_STATUS_ERROR`, `_STOPPED`, `_PLAYING`, `_PAUSED`, `_ENDED` | -1 to 3 | State of a video | `media_get_status` |
| `SHADER_LANGUAGE_NONE`, `_ARB_ASSEMBLY`, `_GLSL`, `_GLSLES`, `_HLSL`, `_CG` | 0 to 5 | Shader language of the device | [shaders](02-shaders-video.md) |
| `SHADER_IMAGE` | 0 | A parameter that is an image | shader parameters |
| `UNIFORM_INT`, `_INT_ARRAY`, `_INT2_ARRAY`, `_INT3_ARRAY`, `_INT4_ARRAY` | 1 to 5 | Type of a parameter | shader parameters |
| `UNIFORM_UINT`, `_UINT_ARRAY`, `_UINT2_ARRAY`, `_UINT3_ARRAY`, `_UINT4_ARRAY` | 6 to 10 | same | same |
| `UNIFORM_FLOAT`, `_FLOAT_ARRAY`, `_FLOAT2_ARRAY`, `_FLOAT3_ARRAY`, `_FLOAT4_ARRAY`, `_MATRIX` | 11 to 16 | same | same |
