/*
 *  Copyright (C) SplinterGU (Fenix/BennuGD) (Since 2006)
 *  Copyright (C) 2002-2006 Fenix Team (Fenix)
 *  Copyright (C) 1999-2002 José Luis Cebrián Pagüe (Fenix)
 *
 *  This file is part of Bennu Game Development
 *
 *  This software is provided 'as-is', without any express or implied
 *  warranty. In no event will the authors be held liable for any damages
 *  arising from the use of this software.
 *
 *  Permission is granted to anyone to use this software for any purpose,
 *  including commercial applications, and to alter it and redistribute it
 *  freely, subject to the following restrictions:
 *
 *     1. The origin of this software must not be misrepresented; you must not
 *     claim that you wrote the original software. If you use this software
 *     in a product, an acknowledgment in the product documentation would be
 *     appreciated but is not required.
 *
 *     2. Altered source versions must be plainly marked as such, and must not be
 *     misrepresented as being the original software.
 *
 *     3. This notice may not be removed or altered from any source
 *     distribution.
 *
 */

#ifndef __G_VIDEO_H
#define __G_VIDEO_H

#include <bgdcore/export.h>
#include <bgdcore/instance.h>
#include <bgdcore/config.h>

BGC_BEGIN_DECLS



/* --------------------------------------------------------------------------- */
/* Graph Mode */
#define BGC_MODE_WINDOW         0x0000
#define BGC_MODE_FULLSCREEN     0x0200
#define BGC_MODE_GRAB_INPUT     0x1000
#define BGC_MODE_FRAMELESS      0x2000
#define BGC_MODE_WAITVSYNC      0x4000
#define BGC_MODE_OPENGL         0x8000      /* forzar OpenGL (sin paso a Vulkan). Solo cuenta al crear la ventana */
#define BGC_MODE_VULKAN         0x10000     /* forzar Vulkan (sin paso a OpenGL). Sin ninguno: automatico, Vulkan y luego OpenGL */

/* Scale resolution orientation */
#define BGC_SRO_NORMAL          0
#define BGC_SRO_LEFT            1
#define BGC_SRO_DOWN            2
#define BGC_SRO_RIGHT           3

/* Scale resolution aspectratio */
#define BGC_SRA_PRESERVE        0
#define BGC_SRA_OVERSCAN        1
#define BGC_SRA_FIT             2

/* --------------------------------------------------------------------------- */

#ifndef __BGDC__

BGC_API extern char * bgc_gfx_apptitle;

BGC_API extern int64_t bgc_gfx_scr_width;
BGC_API extern int64_t bgc_gfx_scr_height;

BGC_API extern int64_t bgc_gfx_scr_initialized;

BGC_API extern int64_t bgc_gfx_fullscreen;
BGC_API extern int64_t bgc_gfx_grab_input;
BGC_API extern int64_t bgc_gfx_frameless;

BGC_API extern int64_t bgc_gfx_waitvsync;

BGC_API extern int64_t bgc_gfx_scale_resolution;

BGC_API extern int64_t bgc_gfx_scale_resolution_aspectratio;
#if 0
BGC_API extern int64_t scale_resolution_orientation;
#endif

BGC_API extern int bgc_gfx_renderer_width;
BGC_API extern int bgc_gfx_renderer_height;

BGC_API extern double bgc_gfx_renderer_scale_factor_width;
BGC_API extern double bgc_gfx_renderer_scale_factor_height;
BGC_API extern double bgc_gfx_renderer_offset_x;
BGC_API extern double bgc_gfx_renderer_offset_y;
BGC_API extern double bgc_gfx_renderer_scaled_width;
BGC_API extern double bgc_gfx_renderer_scaled_height;

BGC_API extern int64_t bgc_gfx_gMaxTextureSize;


/* --------------------------------------------------------------------------- */

BGC_API void bgc_gfx_video_init(void);
BGC_API void bgc_gfx_video_exit(void);
#if 0
BGC_API int gr_init( int width, int height );
#endif
BGC_API void bgc_gfx_set_caption( char * title );
BGC_API int bgc_gfx_set_icon( bgc_graph * map );
BGC_API int bgc_gfx_set_mode( int width, int height, int depth );
BGC_API const char * bgc_gfx_get_renderer( void );   /* "vulkan", "opengl" o "" si aun no hay ventana */

/* --------------------------------------------------------------------------- */

#endif
BGC_END_DECLS

#endif
