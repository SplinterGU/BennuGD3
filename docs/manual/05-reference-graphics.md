# Appendix: constants and variables of `libmod_gfx`

## Local variables

Every process has its own. All can be written.

In C, `me` is the `bgc_instance *` of the process, `r` is `bgc_gfx_instance_render(me)` (a `bgc_render *`) and `c` is `(bgc_collider *)me->collider`.

### What to draw and where

| BGDScript | C | Default | Contents |
|---|---|---|---|
| `x`, `y` | `r->x`, `r->y` | 0 | Position of the center of the graphic |
| `z` | `r->z` | 0 | Depth: the higher, the further back |
| `file`, `graph` | `r->file`, `r->graph` | 0 | Library and code of the graphic; `graph` 0 draws nothing |
| `xgraph` | `r->xgraph` | | Pointer to a list of graphics by angle: the count and then the codes; a negative code is mirrored |
| `ctype` | `r->ctype` | `C_SCREEN` (BGDScript) / `BGC_C_SCREEN` (C) | Coordinates of the screen, or of a scroll (`C_SCROLL` (BGDScript) / `BGC_C_SCROLL` (C)) |
| `cnumber` | `r->cnumber` | 0 | Scrolls the process shows in, as bits `C_0` (BGDScript) / `1ULL << 0` (C)...; 0 is all |
| `csubtype` | `r->csubtype` | 0 | Not used by the graphics module |
| `region` | `r->region` | 0 | Region it is clipped to; 0 is the screen |
| `resolution` | `r->resolution` | 0 | Units of `x` and `y`: if positive they are divided by it (100 means hundredths of a pixel), if negative multiplied by it |
| `clip` | `r->clip.x, r->clip.y, r->clip.w, r->clip.h` | 0,0,0,0 | Part of the graphic that is drawn (`x`, `y`, `w`, `h`); zeros draw all |
| `render_file`, `render_graph` | `r->render_file`, `r->render_graph` | 0 | If `render_graph` is not 0, the process is drawn into that graphic |

### How it looks

| BGDScript | C | Default | Contents |
|---|---|---|---|
| `size` | `r->size` | 100 | Scale in percent |
| `size_x`, `size_y` | `r->size_x`, `r->size_y` | 100 | Scale of each axis; if both are 100, `size` is used |
| `angle` | `r->angle` | 0 | Rotation in thousandths of a degree |
| `flags` | `r->flags` | 0 | `B_HMIRROR` (BGDScript) / `BGC_B_HMIRROR` (C), `B_VMIRROR` (BGDScript) / `BGC_B_VMIRROR` (C), `B_TRANSLUCENT` (BGDScript) / `BGC_B_TRANSLUCENT` (C), `B_ABLEND` (BGDScript) / `BGC_B_ABLEND` (C), `B_SBLEND` (BGDScript) / `BGC_B_SBLEND` (C), `B_NOCOLORKEY` (BGDScript) / `BGC_B_NOCOLORKEY` (C), `B_CLEAR` (BGDScript) / `BGC_B_CLEAR` (C) bits |
| `center.x`, `center.y` | `r->center.x`, `r->center.y` | `POINT_UNDEFINED` (BGDScript) / `BGC_POINT_UNDEFINED` (C) | Point of the graphic placed at (`x`, `y`); undefined is its own center |
| `alpha` | `r->alpha` | 255 | Opacity |
| `color_r`, `color_g`, `color_b` | `r->color_r`, `r->color_g`, `r->color_b` | 255 | Tint |
| `blendmode` | `r->blendmode` | `BLEND_DISABLED` (BGDScript) / `BGC_BLEND_DISABLED` (C) | `BLEND_CUSTOM` (BGDScript) / `BGC_BLEND_CUSTOM` (C), `BLEND_DISABLED` (BGDScript) / `BGC_BLEND_DISABLED` (C), `BLEND_NONE` (BGDScript) / `BGC_BLEND_NONE` (C), `BLEND_NORMAL` (BGDScript) / `BGC_BLEND_NORMAL` (C), `BLEND_PREMULTIPLIED_ALPHA` (BGDScript) / `BGC_BLEND_PREMULTIPLIED_ALPHA` (C), `BLEND_MULTIPLY` (BGDScript) / `BGC_BLEND_MULTIPLY` (C), `BLEND_ADD` (BGDScript) / `BGC_BLEND_ADD` (C), `BLEND_SUBTRACT` (BGDScript) / `BGC_BLEND_SUBTRACT` (C), `BLEND_MOD_ALPHA` (BGDScript) / `BGC_BLEND_MOD_ALPHA` (C), `BLEND_SET_ALPHA` (BGDScript) / `BGC_BLEND_SET_ALPHA` (C), `BLEND_SET` (BGDScript) / `BGC_BLEND_SET` (C), `BLEND_NORMAL_KEEP_ALPHA` (BGDScript) / `BGC_BLEND_NORMAL_KEEP_ALPHA` (C), `BLEND_NORMAL_ADD_ALPHA` (BGDScript) / `BGC_BLEND_NORMAL_ADD_ALPHA` (C), `BLEND_NORMAL_FACTOR_ALPHA` (BGDScript) / `BGC_BLEND_NORMAL_FACTOR_ALPHA` (C), `BLEND_ALPHA_MASK` (BGDScript) / `BGC_BLEND_ALPHA_MASK` (C) |
| `custom_blendmode` | `r->custom_blendmode` | | Factors used with `BLEND_CUSTOM` (BGDScript) / `BGC_BLEND_CUSTOM` (C) |
| `shader`, `shader_params` | `r->shader`, `r->shader_params` | `NULL` | [Shader](02-shaders-video.md) and its parameters |

### Collisions

| BGDScript | C | Default | Contents |
|---|---|---|---|
| `cshape` | `c->shape` | `SHAPE_BOX` (BGDScript) / `BGC_SHAPE_BOX` (C) | Shape of the virtual box, used if the graphic has no boxes |
| `cbox.x`, `.y`, `.w`, `.h` | `c->cbox_x`, `c->cbox_y`, `c->cbox_width`, `c->cbox_height` | whole graphic | The virtual box |
| `collision_info.collided_id` | `c->collided_id` | | Process of the last [collision](02-collision.md) found |
| `collision_info.collider_cbox`, `.collided_cbox` | `c->collider_cbox`, `c->collided_cbox` | | Box codes; -1 is the virtual box |
| `collision_info.penetration_x`, `.penetration_y` | `c->penetration_x`, `c->penetration_y` | | How much they overlap |

`_render_reserved_` and `__collision_reserved` are internal: the engine keeps in them `object_id` and `xgraph_flags`, and `mode`, `type_scan`, `id_scan`, `context`, `id_scroll`, `idx_cboxA` and `idx_cboxB`.

## Global variables

### screen, frame_info, fade_info, wm_info

| BGDScript | C | Contents |
|---|---|---|
| `screen.fullscreen` | `bgc_gfx_state.screen.fullscreen` | 1 for full screen |
| `screen.scale_resolution` | `bgc_gfx_state.screen.scale_resolution` | `width * 10000 + height` of the window, set before `set_mode`; 0 is the display, -1 (default) does not scale |
| `screen.scale_resolution_aspectratio` | `bgc_gfx_state.screen.scale_resolution_aspectratio` | `SRA_PRESERVE` (BGDScript) / `BGC_SRA_PRESERVE` (C), `SRA_OVERSCAN` (BGDScript) / `BGC_SRA_OVERSCAN` (C), `SRA_FIT` (BGDScript) / `BGC_SRA_FIT` (C) |
| `frame_info.fps` | `bgc_gfx_state.frame_info.fps` | Frames drawn in the last second |
| `frame_info.speed_gauge` | `bgc_gfx_state.frame_info.speed_gauge` | Percentage of the requested speed |
| `frame_info.frame_time` | `bgc_gfx_state.frame_info.frame_time` | Seconds of the last frame |
| `frame_info.frames_count` | `bgc_gfx_state.frame_info.frames_count` | Frames so far |
| `fade_info.fading` | `bgc_gfx_state.fade_info.fading` | 1 while a fade lasts |
| `wm_info.exit_status` | `bgc_gfx_state.wm_info.exit_status` | 1 in the frame in which the user asks to close the window; the program decides what to do |
| `wm_info.window_status` | `bgc_gfx_state.wm_info.window_status` | 0 if minimized |
| `wm_info.focus_status`, `.mouse_status` | `bgc_gfx_state.wm_info.focus_status`, `bgc_gfx_state.wm_info.mouse_status` | 1 while the window has the keyboard focus, the mouse |

### text and background

`text` holds the style given to **new** texts: `z` (-512), `region`, `flags`, `alpha`, `color_r`, `color_g`, `color_b`, `blendmode`, `custom_blendmode`, `shader`, `shader_params`.

`background` is the image behind everything: `file`, `graph`, `flags`, `angle`, `size`, `size_x`, `size_y`, `color_r`, `color_g`, `color_b`, `blendmode`, `custom_blendmode`, `shader`, `shader_params`. They work as the local variables of the same name.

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

One element per [scroll](02-screen.md).

| BGDScript | C | Contents |
|---|---|---|
| `x0`, `y0` | `bgc_gfx_state.scroll_extra[n].x0`, `bgc_gfx_state.scroll_extra[n].y0` | Position in the main graphic |
| `x1`, `y1` | `bgc_gfx_state.scroll_extra[n].x1`, `bgc_gfx_state.scroll_extra[n].y1` | Position in the back graphic |
| `z` | `bgc_gfx_state.scroll_extra[n].z` | Depth, 512 by default |
| `camera` | `bgc_gfx_state.scroll_extra[n].camera` | Identifier of a process the scroll follows |
| `speed` | `bgc_gfx_state.scroll_extra[n].speed` | Maximum pixels per frame when following; 0 is no limit |
| `ratio` | `bgc_gfx_state.scroll_extra[n].ratio` | If not 0, `x1 = x0 * 100 / ratio` |
| `region1` | `bgc_gfx_state.scroll_extra[n].region1` | The scroll does not move while the camera is inside this region |
| `region2` | `bgc_gfx_state.scroll_extra[n].region2` | The scroll moves fast enough to keep the camera inside this region |
| `flags1`, `flags2` | `bgc_gfx_state.scroll_extra[n].flags1`, `bgc_gfx_state.scroll_extra[n].flags2` | `B_HMIRROR` (BGDScript) / `BGC_B_HMIRROR` (C), `B_VMIRROR` (BGDScript) / `BGC_B_VMIRROR` (C), `B_TRANSLUCENT` (BGDScript) / `BGC_B_TRANSLUCENT` (C), `B_ABLEND` (BGDScript) / `BGC_B_ABLEND` (C), `B_SBLEND` (BGDScript) / `BGC_B_SBLEND` (C), `B_NOCOLORKEY` (BGDScript) / `BGC_B_NOCOLORKEY` (C), `B_CLEAR` (BGDScript) / `BGC_B_CLEAR` (C) of the main and the back graphic |
| `follow` | `bgc_gfx_state.scroll_extra[n].follows` | Number of another scroll to copy the position of; -1 is none |
| `alpha`, `color_r`, `color_g`, `color_b`, `blendmode1`, `custom_blendmode1`, `shader1`, `shader_params1` | `bgc_gfx_state.scroll_extra[n].alpha`, `bgc_gfx_state.scroll_extra[n].color_r`, `bgc_gfx_state.scroll_extra[n].color_g`, `bgc_gfx_state.scroll_extra[n].color_b`, `bgc_gfx_state.scroll_extra[n].blend_mode1`, `bgc_gfx_state.scroll_extra[n].custom_blend_mode1`, `bgc_gfx_state.scroll_extra[n].shader1`, `bgc_gfx_state.scroll_extra[n].shader_params1` | Drawing of the main graphic |
| `alpha2`, `color_r2`, `color_g2`, `color_b2`, `blendmode2`, `custom_blendmode2`, `shader2`, `shader_params2` | `bgc_gfx_state.scroll_extra[n].alpha2`, `bgc_gfx_state.scroll_extra[n].color_r2`, `bgc_gfx_state.scroll_extra[n].color_g2`, `bgc_gfx_state.scroll_extra[n].color_b2`, `bgc_gfx_state.scroll_extra[n].blend_mode2`, `bgc_gfx_state.scroll_extra[n].custom_blend_mode2`, `bgc_gfx_state.scroll_extra[n].shader2`, `bgc_gfx_state.scroll_extra[n].shader_params2` | Drawing of the back graphic |

### mouse

| BGDScript | C | Contents |
|---|---|---|
| `x`, `y` | `bgc_input_get_state()->mouse.x`, `bgc_input_get_state()->mouse.y` | Position in screen coordinates; 99999 until the mouse moves over the window |
| `left`, `middle`, `right`, `x1`, `x2` | `bgc_input_get_state()->mouse.left`, `bgc_input_get_state()->mouse.middle`, `bgc_input_get_state()->mouse.right`, `bgc_input_get_state()->mouse.x1`, `bgc_input_get_state()->mouse.x2` | 0 if released; the number of clicks while held |
| `wheelup`, `wheeldown`, `wheelleft`, `wheelright` | `bgc_input_get_state()->mouse.wheelup`, `bgc_input_get_state()->mouse.wheeldown`, `bgc_input_get_state()->mouse.wheelleft`, `bgc_input_get_state()->mouse.wheelright` | Steps of the wheel in this frame |
| `file`, `graph` | `bgc_gfx_cursor.file`, `bgc_gfx_cursor.graph` | Graphic of the pointer |
| `z` (-512), `angle`, `size`, `size_x`, `size_y`, `flags`, `region`, `clip`, `center`, `alpha`, `color_r`, `color_g`, `color_b`, `blendmode`, `custom_blendmode`, `shader`, `shader_params` | `bgc_gfx_cursor.z`, `bgc_gfx_cursor.angle`, `bgc_gfx_cursor.size`, `bgc_gfx_cursor.size_x`, `bgc_gfx_cursor.size_y`, `bgc_gfx_cursor.flags`, `bgc_gfx_cursor.region`, `bgc_gfx_cursor.clip.x`, `bgc_gfx_cursor.clip.y`, `bgc_gfx_cursor.clip.w`, `bgc_gfx_cursor.clip.h`, `bgc_gfx_cursor.center.x, bgc_gfx_cursor.center.y`, `bgc_gfx_cursor.alpha`, `bgc_gfx_cursor.color_r`, `bgc_gfx_cursor.color_g`, `bgc_gfx_cursor.color_b`, `bgc_gfx_cursor.blendmode`, `bgc_gfx_cursor.custom_blendmode`, `bgc_gfx_cursor.shader`, `bgc_gfx_cursor.shader_params` | How the pointer is drawn, as the local variables |

## Types

Types that `libmod_gfx` declares, for arrays of points and rectangles and for the custom blend mode. In C the points are `bgc_point` (`int`) or pairs of the number type, the rectangles `bgc_irect` or four numbers, and the blend mode `bgc_custom_blendmode`.

| BGDScript | Fields |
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

## Constants: video

| BGDScript | C | Value | Meaning | Used with |
|---|---|---|---|---|
| `MODE_WINDOW` | `BGC_MODE_WINDOW` | 0 | A window | `set_mode` |
| `MODE_FULLSCREEN` | `BGC_MODE_FULLSCREEN` | 512 | Full screen | same |
| `MODE_GRAB_INPUT`, `MODE_MODAL` | `BGC_MODE_GRAB_INPUT` | 4096 | Keep mouse and keyboard in the window | same |
| `MODE_FRAMELESS` | `BGC_MODE_FRAMELESS` | 8192 | Window without borders | same |
| `MODE_WAITVSYNC`, `WAITVSYNC` | `BGC_MODE_WAITVSYNC` | 16384 | Wait for the vertical sync | same |
| `MODE_OPENGL`, `MODE_VULKAN` | `BGC_MODE_OPENGL`, `BGC_MODE_VULKAN` | 32768, 65536 | Force the renderer, when the window is created | same |
| `SRA_PRESERVE`, `SRA_OVERSCAN`, `SRA_FIT` | `BGC_SRA_PRESERVE`, `BGC_SRA_OVERSCAN`, `BGC_SRA_FIT` | 0, 1, 2 | Black bars, crop or stretch | `screen.scale_resolution_aspectratio` |
| `ORIENTATION_UNKNOWN`, `ORIENTATION_LANDSCAPE`, `ORIENTATION_LANDSCAPE_FLIPPED`, `ORIENTATION_PORTRAIT`, `ORIENTATION_PORTRAIT_FLIPPED` | `BGC_ORIENTATION_UNKNOWN`, `BGC_ORIENTATION_LANDSCAPE`, `BGC_ORIENTATION_LANDSCAPE_FLIPPED`, `BGC_ORIENTATION_PORTRAIT`, `BGC_ORIENTATION_PORTRAIT_FLIPPED` | 0 to 4 | Orientation of the display | [screen](02-screen.md) |
| `C_SCREEN`, `C_SCROLL` | `BGC_C_SCREEN`, `BGC_C_SCROLL` | 0, 1 | Coordinate type | `ctype` |
| `C_0` to `C_63` | `1ULL << 0`, `1ULL << 63` | 1, 2, 4... | Bit of each scroll | `cnumber` |
| `SCROLL_HWRAP`, `SCROLL_VWRAP` | `BGC_SCROLL_HWRAP`, `BGC_SCROLL_VWRAP` | 1, 2 | Repeat the main graphic | `scroll_start` |
| `SCROLL_BACK_HWRAP`, `SCROLL_BACK_VWRAP` | `BGC_SCROLL_BACK_HWRAP`, `BGC_SCROLL_BACK_VWRAP` | 4, 8 | Repeat the back graphic | same |

The 64 scroll bits:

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

## Constants: graphics

| BGDScript | C | Value | Meaning | Used with |
|---|---|---|---|---|
| `B_HMIRROR`, `B_VMIRROR` | `BGC_B_HMIRROR`, `BGC_B_VMIRROR` | 1, 2 | Mirror | `flags` |
| `B_TRANSLUCENT` | `BGC_B_TRANSLUCENT` | 4 | Half opacity | same |
| `B_ABLEND`, `B_SBLEND` | `BGC_B_ABLEND`, `BGC_B_SBLEND` | 16, 32 | Add to, subtract from what is below | same |
| `B_NOCOLORKEY` | `BGC_B_NOCOLORKEY` | 128 | Draw without transparency | same |
| `B_CLEAR` | `BGC_B_CLEAR` | 1 | New map filled with transparent | `map_new` |
| `POINT_UNDEFINED` | `BGC_POINT_UNDEFINED` | 134217727 | Use the center of the graphic | `center`, `cbox` |
| `CPOINT_UNDEFINED` | `BGC_CPOINT_UNDEFINED` | 32767 | Control point not set | control points |
| `G_WIDTH`, `G_WIDE` | `BGC_G_WIDTH` | 0 | Width | `map_info` |
| `G_HEIGHT` | `BGC_G_HEIGHT` | 1 | Height | same |
| `G_CENTER_X`, `G_X_CENTER` | `BGC_G_CENTER_X`, `BGC_G_X_CENTER` | 2 | Center x | `map_info`, `map_info_set` |
| `G_CENTER_Y`, `G_Y_CENTER` | `BGC_G_CENTER_Y`, `BGC_G_Y_CENTER` | 3 | Center y | same |
| `G_DEPTH` | `BGC_G_DEPTH` | 5 | Bits per pixel, 32 | `map_info` |
| `Q_NEAREST`, `Q_LINEAR`, `Q_BEST`, `Q_MIPMAP` | `BGC_Q_NEAREST`, `BGC_Q_LINEAR`, `BGC_Q_BEST`, `BGC_Q_MIPMAP` | 0 to 3 | Smoothing of the graphics created afterwards | [screen](02-screen.md) |

## Constants: blending

| BGDScript | C | Value | Meaning |
|---|---|---|---|
| `BLEND_CUSTOM` | `BGC_BLEND_CUSTOM` | -2 | Use `custom_blendmode` |
| `BLEND_DISABLED` | `BGC_BLEND_DISABLED` | -1 | Not set: the normal drawing |
| `BLEND_NONE` | `BGC_BLEND_NONE` | 0 | Replace, without transparency |
| `BLEND_NORMAL` | `BGC_BLEND_NORMAL` | 1 | Transparency by alpha |
| `BLEND_PREMULTIPLIED_ALPHA` | `BGC_BLEND_PREMULTIPLIED_ALPHA` | 2 | For colors already multiplied by alpha |
| `BLEND_MULTIPLY`, `BLEND_ADD`, `BLEND_SUBTRACT` | `BGC_BLEND_MULTIPLY`, `BGC_BLEND_ADD`, `BGC_BLEND_SUBTRACT` | 3, 4, 5 | Multiply, add, subtract |
| `BLEND_MOD_ALPHA`, `BLEND_SET_ALPHA` | `BGC_BLEND_MOD_ALPHA`, `BGC_BLEND_SET_ALPHA` | 6, 7 | Modulate, replace the alpha of what is below |
| `BLEND_SET` | `BGC_BLEND_SET` | 8 | Replace |
| `BLEND_NORMAL_KEEP_ALPHA`, `BLEND_NORMAL_ADD_ALPHA`, `BLEND_NORMAL_FACTOR_ALPHA` | `BGC_BLEND_NORMAL_KEEP_ALPHA`, `BGC_BLEND_NORMAL_ADD_ALPHA`, `BGC_BLEND_NORMAL_FACTOR_ALPHA` | 9, 10, 11 | Normal, keeping, adding or combining the alpha below |
| `BLEND_ALPHA_MASK` | `BGC_BLEND_ALPHA_MASK` | 12 | Use the alpha as a mask |

`custom_blendmode` has `src_rgb`, `dst_rgb`, `src_alpha`, `dst_alpha`, which take the factors, and `equation_rgb`, `equation_alpha`, which take the equations. The values are those of OpenGL.

Blend factors:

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

Equations:

| BGDScript | C |
|---|---|
| `GL_FUNC_ADD` | `BGC_GL_FUNC_ADD` |
| `GL_MIN` | `BGC_GL_MIN` |
| `GL_MAX` | `BGC_GL_MAX` |
| `GL_FUNC_SUBTRACT` | `BGC_GL_FUNC_SUBTRACT` |
| `GL_FUNC_REVERSE_SUBTRACT` | `BGC_GL_FUNC_REVERSE_SUBTRACT` |

## Constants: text and fonts

| BGDScript | C | Value | Meaning | Used with |
|---|---|---|---|---|
| `ALL_TEXT` | `BGC_ALL_TEXT` | 0 | Every text | `write_delete`, `write_move` and others |
| `ALIGN_TOP_LEFT` | `BGC_ALIGN_TOP_LEFT` | 0 | Top left of the text, at (x, y) | `write` |
| `ALIGN_TOP` | `BGC_ALIGN_TOP` | 1 | Top center of the text, at (x, y) | `write` |
| `ALIGN_TOP_RIGHT` | `BGC_ALIGN_TOP_RIGHT` | 2 | Top right of the text, at (x, y) | `write` |
| `ALIGN_CENTER_LEFT` | `BGC_ALIGN_CENTER_LEFT` | 3 | Center left of the text, at (x, y) | `write` |
| `ALIGN_CENTER` | `BGC_ALIGN_CENTER` | 4 | Center of the text, at (x, y) | `write` |
| `ALIGN_CENTER_RIGHT` | `BGC_ALIGN_CENTER_RIGHT` | 5 | Center right of the text, at (x, y) | `write` |
| `ALIGN_BOTTOM_LEFT` | `BGC_ALIGN_BOTTOM_LEFT` | 6 | Bottom left of the text, at (x, y) | `write` |
| `ALIGN_BOTTOM` | `BGC_ALIGN_BOTTOM` | 7 | Bottom center of the text, at (x, y) | `write` |
| `ALIGN_BOTTOM_RIGHT` | `BGC_ALIGN_BOTTOM_RIGHT` | 8 | Bottom right of the text, at (x, y) | `write` |
| `TEXT_TEXT`, `TEXT_STRING`, `TEXT_INT`, `TEXT_QWORD`, `TEXT_INT32`, `TEXT_DWORD`, `TEXT_SHORT`, `TEXT_WORD`, `TEXT_SBYTE`, `TEXT_BYTE`, `TEXT_CHAR`, `TEXT_DOUBLE`, `TEXT_FLOAT`, `TEXT_POINTER`, `TEXT_CHARARRAY` | `BGC_TEXT_TEXT`, `BGC_TEXT_STRING`, `BGC_TEXT_INT`, `BGC_TEXT_QWORD`, `BGC_TEXT_INT32`, `BGC_TEXT_DWORD`, `BGC_TEXT_SHORT`, `BGC_TEXT_WORD`, `BGC_TEXT_SBYTE`, `BGC_TEXT_BYTE`, `BGC_TEXT_CHAR`, `BGC_TEXT_DOUBLE`, `BGC_TEXT_FLOAT`, `BGC_TEXT_POINTER`, `BGC_TEXT_CHARARRAY` | 1 to 15 | Type of the variable shown | `write_value` |
| `CHARSET_ISO8859`, `CHARSET_CP850`, `CHARSET_UTF8` | `BGC_CHARSET_ISO8859`, `BGC_CHARSET_CP850`, `BGC_CHARSET_UTF8` | 0, 1, 2 | Character set of a font | [fonts](02-text.md) |
| `NFB_VARIABLEWIDTH`, `NFB_FIXEDWIDTH`, `NFB_FIXEDWIDTHCENTER` | `BGC_NFB_VARIABLEWIDTH`, `BGC_NFB_FIXEDWIDTH`, `BGC_NFB_FIXEDWIDTHCENTER` | 0, 1, 2 | Proportional, fixed, fixed and centered | fonts cut from a graphic |

## Constants: collisions and paths

| BGDScript | C | Value | Meaning | Used with |
|---|---|---|---|---|
| `SHAPE_BOX`, `SHAPE_CIRCLE` | `BGC_SHAPE_BOX`, `BGC_SHAPE_CIRCLE` | 0, 1 | Shape of a box | `cshape`, collision boxes |
| `GRAPH_SIZE`, `GRAPH_WIDTH`, `GRAPH_HEIGHT`, `GRAPH_MIN_SIZE`, `GRAPH_MAX_SIZE`, `GRAPH_AVERAGE_SIZE` | `BGC_BITMAP_CB_CIRCLE_GRAPH_SIZE`, `BGC_BITMAP_CB_CIRCLE_GRAPH_WIDTH`, `BGC_BITMAP_CB_CIRCLE_GRAPH_HEIGHT`, `BGC_BITMAP_CB_CIRCLE_GRAPH_MIN_SIZE`, `BGC_BITMAP_CB_CIRCLE_GRAPH_MAX_SIZE`, `BGC_BITMAP_CB_CIRCLE_GRAPH_AVERAGE_SIZE` | 0 to -5 | Size taken from the graphic | box width or radius |
| `PF_DIAG` | `BGC_PF_DIAG` | 1 | Allow diagonals | `path_find` options |
| `PF_MANHATTAN`, `PF_EUCLIDEAN`, `PF_OCTILE`, `PF_CHEBYSHEV` | `BGC_PF_MANHATTAN`, `BGC_PF_EUCLIDEAN`, `BGC_PF_OCTILE`, `BGC_PF_CHEBYSHEV` | 0 to 3 | Distance estimate | `path_find` heuristic |

## Constants: video files and shaders

| BGDScript | C | Value | Meaning | Used with |
|---|---|---|---|---|
| `MEDIA_STATUS_ERROR`, `MEDIA_STATUS_STOPPED`, `MEDIA_STATUS_PLAYING`, `MEDIA_STATUS_PAUSED`, `MEDIA_STATUS_ENDED` | `BGC_MEDIA_STATUS_ERROR`, `BGC_MEDIA_STATUS_STOPPED`, `BGC_MEDIA_STATUS_PLAYING`, `BGC_MEDIA_STATUS_PAUSED`, `BGC_MEDIA_STATUS_ENDED` | -1 to 3 | State of a video | `media_get_status` |
| `SHADER_LANGUAGE_NONE`, `SHADER_LANGUAGE_ARB_ASSEMBLY`, `SHADER_LANGUAGE_GLSL`, `SHADER_LANGUAGE_GLSLES`, `SHADER_LANGUAGE_HLSL`, `SHADER_LANGUAGE_CG` | `BGC_SHADER_LANGUAGE_NONE`, `BGC_SHADER_LANGUAGE_ARB_ASSEMBLY`, `BGC_SHADER_LANGUAGE_GLSL`, `BGC_SHADER_LANGUAGE_GLSLES`, `BGC_SHADER_LANGUAGE_HLSL`, `BGC_SHADER_LANGUAGE_CG` | 0 to 5 | Shader language of the device | [shaders](02-shaders-video.md) |
| `SHADER_IMAGE` | `BGC_SHADER_IMAGE` | 0 | A parameter that is an image | shader parameters |
| `UNIFORM_INT`, `UNIFORM_INT_ARRAY`, `UNIFORM_INT2_ARRAY`, `UNIFORM_INT3_ARRAY`, `UNIFORM_INT4_ARRAY` | `BGC_UNIFORM_INT`, `BGC_UNIFORM_INT_ARRAY`, `BGC_UNIFORM_INT2_ARRAY`, `BGC_UNIFORM_INT3_ARRAY`, `BGC_UNIFORM_INT4_ARRAY` | 1 to 5 | Type of a parameter | shader parameters |
| `UNIFORM_UINT`, `UNIFORM_UINT_ARRAY`, `UNIFORM_UINT2_ARRAY`, `UNIFORM_UINT3_ARRAY`, `UNIFORM_UINT4_ARRAY` | `BGC_UNIFORM_UINT`, `BGC_UNIFORM_UINT_ARRAY`, `BGC_UNIFORM_UINT2_ARRAY`, `BGC_UNIFORM_UINT3_ARRAY`, `BGC_UNIFORM_UINT4_ARRAY` | 6 to 10 | same | same |
| `UNIFORM_FLOAT`, `UNIFORM_FLOAT_ARRAY`, `UNIFORM_FLOAT2_ARRAY`, `UNIFORM_FLOAT3_ARRAY`, `UNIFORM_FLOAT4_ARRAY`, `UNIFORM_MATRIX` | `BGC_UNIFORM_FLOAT`, `BGC_UNIFORM_FLOAT_ARRAY`, `BGC_UNIFORM_FLOAT2_ARRAY`, `BGC_UNIFORM_FLOAT3_ARRAY`, `BGC_UNIFORM_FLOAT4_ARRAY`, `BGC_UNIFORM_MATRIX` | 11 to 16 | same | same |
