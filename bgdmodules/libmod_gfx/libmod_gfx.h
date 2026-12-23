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

/* --------------------------------------------------------------------------- */

#ifndef __LIBMOD_GFX_H
#define __LIBMOD_GFX_H

/* --------------------------------------------------------------------------- */

#include "bgddl.h"

#include "file_div.h"
#include "m_bgload.h"
#include "m_collision.h"
#include "m_fade.h"
#include "m_fnt.h"
#include "m_fpg.h"
#include "m_map.h"
#include "m_mathgfx.h"
#include "m_pathfind.h"
#include "m_rgba.h"
#include "m_screen.h"
#include "m_scroll.h"
#include "m_text.h"
#include "m_wm.h"
#include "m_draw.h"
#include "m_shaders.h"
#include "m_media.h"

/* --------------------------------------------------------------------------- */

#define G_WIDE          0
#define G_WIDTH         BGC_G_WIDTH
#define G_HEIGHT        BGC_G_HEIGHT
#define G_CENTER_X      BGC_G_CENTER_X
#define G_X_CENTER      BGC_G_X_CENTER
#define G_CENTER_Y      BGC_G_CENTER_Y
#define G_Y_CENTER      BGC_G_Y_CENTER
#define G_DEPTH         BGC_G_DEPTH

#define B_CLEAR         BGC_B_CLEAR

/* Texture quality */
enum {
    Q_NEAREST = 0,
    Q_LINEAR,
    Q_BEST,
#ifdef USE_SDL2_GPU
    Q_MIPMAP,
#endif
};

/* --------------------------------------------------------------------------- */

#if !defined(__BGDC__)

/* Locals */
enum {
    COLLISION_RESERVED_MODE = 0,
    COLLISION_RESERVED_TYPE_SCAN,
    COLLISION_RESERVED_ID_SCAN,
    COLLISION_RESERVED_CONTEXT,
    COLLISION_RESERVED_ID_SCROLL,
    COLLISION_RESERVED_IDX_CBOXA,
    COLLISION_RESERVED_IDX_CBOXB,
    PROCESS_ID,
    PROCESS_TYPE,
    STATUS,
    CTYPE,
    CNUMBER,
    COORDX,
    COORDY,
    ANGLE,
    GRAPHSIZE,
    GRAPHSIZEX,
    GRAPHSIZEY,
    FLAGS,
    REGIONID,
    RESOLUTION,
    XGRAPH,
    CLIPX,
    CLIPY,
    CLIPW,
    CLIPH,
    GRAPHCENTERX,
    GRAPHCENTERY,
    CSHAPE,
    CBOX_X,
    CBOX_Y,
    CBOX_WIDTH,
    CBOX_HEIGHT,
    COLLIDER_CBOX,
    COLLIDED_ID,
    COLLIDED_CBOX,
    PENETRATION_X,
    PENETRATION_Y,
    RENDER_GRAPHID,

    /* locals del render (antes libbggfx) */
    GFX_CTYPE,
    GFX_CNUMBER,
    GFX_CSUBTYPE,
    GFX_COORDX,
    GFX_COORDY,
    GFX_COORDZ,
    GFX_FILEID,
    GFX_GRAPHID,
    GFX_GRAPHSIZE,
    GFX_ANGLE,
    GFX_FLAGS,
    GFX_REGIONID,
    GFX_RESOLUTION,
    GFX_GRAPHSIZEX,
    GFX_GRAPHSIZEY,
    GFX_XGRAPH,
    GFX_OBJECTID,

    GFX_XGRAPH_FLAGS,
    GFX_STATUS,
    GFX_PROCESS_ID,
    GFX_RENDER_FILEID,
    GFX_RENDER_GRAPHID,
    GFX_CLIPX,
    GFX_CLIPY,
    GFX_CLIPW,
    GFX_CLIPH,
    GFX_GRAPHCENTERX,
    GFX_GRAPHCENTERY,
    GFX_ALPHA,
    GFX_COLORR,
    GFX_COLORG,
    GFX_COLORB,
    GFX_BLEND_MODE,
    GFX_CUSTOM_BLEND_MODE,
    GFX_SRC_RGB,
    GFX_DST_RGB,
    GFX_SRC_ALPHA,
    GFX_DST_ALPHA,
    GFX_EQUATION_RGB,
    GFX_EQUATION_ALPHA,
    GFX_SHADER_ID,
    GFX_SHADER_PARAMS
};

/* Globals */
enum {
    SCROLLS = 0,
    MOUSEX,
    MOUSEY,

    /* globales de gfx (antes libbggfx) */
    GFX_FULLSCREEN,
    GFX_SCALE_RESOLUTION,
    GFX_SCALE_RESOLUTION_ASPECTRATIO,

    GFX_FPS,
    GFX_SPEED_GAUGE,
    GFX_FRAME_TIME,
    GFX_FRAMES_COUNT,

    GFX_FADING,

    GFX_EXIT_STATUS,
    GFX_WINDOW_STATUS,
    GFX_FOCUS_STATUS,
    GFX_MOUSE_STATUS,

    GFX_TEXT_REGIONID,
    GFX_TEXT_Z,
    GFX_TEXT_FLAGS,
    GFX_TEXT_ALPHA,
    GFX_TEXT_COLORR,
    GFX_TEXT_COLORG,
    GFX_TEXT_COLORB,
    GFX_TEXT_BLEND_MODE,
    GFX_TEXT_CUSTOM_BLEND_MODE,
    GFX_TEXT_SRC_RGB,
    GFX_TEXT_DST_RGB,
    GFX_TEXT_SRC_ALPHA,
    GFX_TEXT_DST_ALPHA,
    GFX_TEXT_EQUATION_RGB,
    GFX_TEXT_EQUATION_ALPHA,
    GFX_TEXT_SHADER_ID,
    GFX_TEXT_SHADER_PARAMS,

    /* backgound */
    GFX_BACKGROUND_FILE,
    GFX_BACKGROUND_GRAPH,
    GFX_BACKGROUND_COLORR,
    GFX_BACKGROUND_COLORG,
    GFX_BACKGROUND_COLORB,
    GFX_BACKGROUND_FLAGS,
    GFX_BACKGROUND_ANGLE,
    GFX_BACKGROUND_SIZE,
    GFX_BACKGROUND_SIZEX,
    GFX_BACKGROUND_SIZEY,
    GFX_BACKGROUND_BLEND_MODE,
    GFX_BACKGROUND_CUSTOM_BLEND_MODE,
    GFX_BACKGROUND_SRC_RGB,
    GFX_BACKGROUND_DST_RGB,
    GFX_BACKGROUND_SRC_ALPHA,
    GFX_BACKGROUND_DST_ALPHA,
    GFX_BACKGROUND_EQUATION_RGB,
    GFX_BACKGROUND_EQUATION_ALPHA,
    GFX_BACKGROUND_SHADER_ID,
    GFX_BACKGROUND_SHADER_PARAMS,

    /*Scroll*/
    GFX_SCROLLS
};

#endif

/* --------------------------------------------------------------------------- */

extern DLVARFIXUP __bgdexport( libmod_gfx, locals_fixup )[];
extern DLVARFIXUP __bgdexport( libmod_gfx, globals_fixup )[];

extern void __bgdexport( libmod_gfx, process_exec_hook )( INSTANCE * r );
extern void __bgdexport( libmod_gfx, module_initialize )();
extern void __bgdexport( libmod_gfx, module_finalize )();

/* --------------------------------------------------------------------------- */

#endif
