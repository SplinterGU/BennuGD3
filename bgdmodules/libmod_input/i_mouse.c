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

#include <SDL.h>

#ifdef __ANDROID__
#include "jni.h"
#include <android/log.h>
#define LOG_TAG "bgdi-native"
#endif

#include "bgddl.h"
#include "dlvaracc.h"

#include "bgd_gfx_link.h"
#include "libmod_input.h"

#include <string.h>
#include <bgdcore/input.h>
#include <bgdcore/gfx/cursor.h>

/* --------------------------------------------------------------------------- */


/* --------------------------------------------------------------------------- */

/*
 *  BGD3: el procesado de eventos es el de libbgdcore. Aqui se sincronizan los globales mouse.* en los dos sentidos (lo que
 *  escriba el programa se respeta: x/y solo cambian con movimiento, los botones solo con pulsaciones) y se le pasa la vista.
 */

static void mouse_cursor_sync( void );

void process_mouse_events() {
    bgc_input_state * st = bgc_input_mutable_state();

    bgc_input_set_view( 0, 0, bgc_gfx_renderer_offset_x, bgc_gfx_renderer_offset_y, bgc_gfx_renderer_scale_factor_width, bgc_gfx_renderer_scale_factor_height );

    st->mouse.x      = GLOINT64( libmod_input, MOUSEX );
    st->mouse.y      = GLOINT64( libmod_input, MOUSEY );
    st->mouse.left   = GLOQWORD( libmod_input, MOUSELEFT );
    st->mouse.middle = GLOQWORD( libmod_input, MOUSEMIDDLE );
    st->mouse.right  = GLOQWORD( libmod_input, MOUSERIGHT );
    st->mouse.x1     = GLOINT64( libmod_input, MOUSEX1 );
    st->mouse.x2     = GLOINT64( libmod_input, MOUSEX2 );

    bgc_input_mouse_process();

    GLOINT64( libmod_input, MOUSEX )          = st->mouse.x;
    GLOINT64( libmod_input, MOUSEY )          = st->mouse.y;
    GLOQWORD( libmod_input, MOUSELEFT )       = st->mouse.left;
    GLOQWORD( libmod_input, MOUSEMIDDLE )     = st->mouse.middle;
    GLOQWORD( libmod_input, MOUSERIGHT )      = st->mouse.right;
    GLOINT64( libmod_input, MOUSEX1 )         = st->mouse.x1;
    GLOINT64( libmod_input, MOUSEX2 )         = st->mouse.x2;
    GLOQWORD( libmod_input, MOUSEWHEELUP )    = st->mouse.wheelup;
    GLOQWORD( libmod_input, MOUSEWHEELDOWN )  = st->mouse.wheeldown;
    GLOQWORD( libmod_input, MOUSEWHEELRIGHT ) = st->mouse.wheelright;
    GLOQWORD( libmod_input, MOUSEWHEELLEFT )  = st->mouse.wheelleft;

    mouse_cursor_sync();
}

/* --------------------------------------------------------------------------- */
/*
 *  El cursor lo dibuja libbgdcore (gfx/cursor.h). Aqui se le pasan, en cada frame, los valores de la estructura global `mouse`.
 */
static void mouse_cursor_sync( void ) {
    bgc_cursor * c = &bgc_gfx_cursor;

    c->x = ( const int64_t * ) &GLOINT64( libmod_input, MOUSEX );        /* x/y en vivo: el programa puede escribirlos */
    c->y = ( const int64_t * ) &GLOINT64( libmod_input, MOUSEY );
    c->z = GLOINT64( libmod_input, MOUSEZ );
    c->file = GLOQWORD( libmod_input, MOUSEFILE );
    c->graph = GLOQWORD( libmod_input, MOUSEGRAPH );
    c->angle = GLOINT64( libmod_input, MOUSEANGLE );
    c->flags = GLOQWORD( libmod_input, MOUSEFLAGS );
    c->region = GLOINT64( libmod_input, MOUSEREGION );
    c->size = GLODOUBLE( libmod_input, MOUSESIZE );
    c->size_x = GLODOUBLE( libmod_input, MOUSESIZEX );
    c->size_y = GLODOUBLE( libmod_input, MOUSESIZEY );
    c->clip.x = GLOINT64( libmod_input, MOUSECLIPX );
    c->clip.y = GLOINT64( libmod_input, MOUSECLIPY );
    c->clip.w = GLOINT64( libmod_input, MOUSECLIPW );
    c->clip.h = GLOINT64( libmod_input, MOUSECLIPH );
    c->center.x = GLOINT64( libmod_input, MOUSECENTERX );
    c->center.y = GLOINT64( libmod_input, MOUSECENTERY );
    c->alpha = GLOBYTE( libmod_input, MOUSEALPHA );
    c->color_r = GLOBYTE( libmod_input, MOUSECOLOR_R );
    c->color_g = GLOBYTE( libmod_input, MOUSECOLOR_G );
    c->color_b = GLOBYTE( libmod_input, MOUSECOLOR_B );
    memcpy( &c->blendmode, GLOADDR( libmod_input, MOUSE_BLEND_MODE ), sizeof( c->blendmode ) );   /* las globales del DCB no estan alineadas */
    memcpy( &c->custom_blendmode, GLOADDR( libmod_input, MOUSE_CUSTOM_BLEND_MODE ), sizeof( c->custom_blendmode ) );
    memcpy( &c->shader, GLOADDR( libmod_input, MOUSE_SHADER_ID ), sizeof( c->shader ) );
    memcpy( &c->shader_params, GLOADDR( libmod_input, MOUSE_SHADER_PARAMS ), sizeof( c->shader_params ) );
}

/* --------------------------------------------------------------------------- */

void mouse_init() {
    bgc_input_mouse_init();
    bgc_gfx_cursor_register();
}
