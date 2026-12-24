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

#ifndef __FRAME_H
#define __FRAME_H

#include <bgdcore/export.h>
#include <bgdcore/instance.h>
#include <bgdcore/config.h>

BGC_BEGIN_DECLS

/* --------------------------------------------------------------------------- */

BGC_API extern uint64_t bgc_gfx_frames_count ;
BGC_API extern int64_t bgc_gfx_last_frame_ticks ;
#if 0
BGC_API extern int64_t next_frame_ticks ;
#endif
BGC_API extern double bgc_gfx_frame_ms ;
BGC_API extern int64_t bgc_gfx_max_jump ;
#if 0
BGC_API extern int64_t current_jump ;
#endif
BGC_API extern int64_t bgc_gfx_jump ;
BGC_API extern int64_t bgc_gfx_FPS_count ;
BGC_API extern int64_t bgc_gfx_FPS_init ;

/* --------------------------------------------------------------------------- */

BGC_API void bgc_gfx_frame_init(void);
BGC_API void bgc_gfx_frame_exit(void);

BGC_API void bgc_gfx_set_fps( int64_t fps, int64_t bgc_gfx_jump );
BGC_API void bgc_gfx_wait_frame(void);
BGC_API void bgc_gfx_draw_frame(void);

//extern void gr_refresh_palette();

/* --------------------------------------------------------------------------- */

BGC_END_DECLS

#endif
