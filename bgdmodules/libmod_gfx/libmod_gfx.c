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

#include <stdlib.h>

#include "bgdrtm.h"
#include "bgddl.h"

#include "bgd_gfx_link.h"
#include "libmod_gfx.h"

#include "fmath.h"
#include "bgload.h"

#include "file_div.h"
#include "m_pathfind.h"

#include "dlvaracc.h"

/* --------------------------------------------------------------------------- */

DLVARFIXUP __bgdexport( libmod_gfx, locals_fixup )[] = {
    /* Nombre de variable local, offset al dato, tama�o del elemento, cantidad de elementos */
    { "__collision_reserved.mode"       , NULL, -1, -1 },
    { "__collision_reserved.type_scan"  , NULL, -1, -1 },
    { "__collision_reserved.id_scan"    , NULL, -1, -1 },
    { "__collision_reserved.context"    , NULL, -1, -1 },
    { "__collision_reserved.id_scroll"  , NULL, -1, -1 },
    { "__collision_reserved.idx_cboxA"  , NULL, -1, -1 },
    { "__collision_reserved.idx_cboxB"  , NULL, -1, -1 },

    { "id"                              , NULL, -1, -1 },
    { "reserved.process_type"           , NULL, -1, -1 },
    { "reserved.status"                 , NULL, -1, -1 },

    { "ctype"                           , NULL, -1, -1 },
    { "cnumber"                         , NULL, -1, -1 },

    { "x"                               , NULL, -1, -1 },
    { "y"                               , NULL, -1, -1 },

    { "angle"                           , NULL, -1, -1 },
    { "size"                            , NULL, -1, -1 },
    { "size_x"                          , NULL, -1, -1 },
    { "size_y"                          , NULL, -1, -1 },
    { "flags"                           , NULL, -1, -1 },

    { "region"                          , NULL, -1, -1 },
    { "resolution"                      , NULL, -1, -1 },
    { "xgraph"                          , NULL, -1, -1 },

    { "clip.x"                          , NULL, -1, -1 },
    { "clip.y"                          , NULL, -1, -1 },
    { "clip.w"                          , NULL, -1, -1 },
    { "clip.h"                          , NULL, -1, -1 },

    { "center.x"                        , NULL, -1, -1 },
    { "center.y"                        , NULL, -1, -1 },

    { "cshape"                          , NULL, -1, -1 },
    { "cbox.x"                          , NULL, -1, -1 },
    { "cbox.y"                          , NULL, -1, -1 },
    { "cbox.w"                          , NULL, -1, -1 },
    { "cbox.h"                          , NULL, -1, -1 },

    { "collision_info.collider_cbox"    , NULL, -1, -1 },
    { "collision_info.collided_id"      , NULL, -1, -1 },
    { "collision_info.collided_cbox"    , NULL, -1, -1 },
    { "collision_info.penetration_x"    , NULL, -1, -1 },
    { "collision_info.penetration_y"    , NULL, -1, -1 },

    { "render_graph"                    , NULL, -1, -1 },

    /* render (antes libbggfx) */
    { "ctype"                                           , NULL, -1, -1 },
    { "cnumber"                                         , NULL, -1, -1 },
    { "csubtype"                                        , NULL, -1, -1 },
    { "x"                                               , NULL, -1, -1 },
    { "y"                                               , NULL, -1, -1 },
    { "z"                                               , NULL, -1, -1 },
    { "file"                                            , NULL, -1, -1 },
    { "graph"                                           , NULL, -1, -1 },
    { "size"                                            , NULL, -1, -1 },
    { "angle"                                           , NULL, -1, -1 },
    { "flags"                                           , NULL, -1, -1 },
    { "region"                                          , NULL, -1, -1 },
    { "resolution"                                      , NULL, -1, -1 },
    { "size_x"                                          , NULL, -1, -1 },
    { "size_y"                                          , NULL, -1, -1 },
    { "xgraph"                                          , NULL, -1, -1 },
    { "_render_reserved_.object_id"                     , NULL, -1, -1 },
//  { "_render_reserved_.graph_ptr"                     , NULL, -1, -1 },
    { "_render_reserved_.xgraph_flags"                  , NULL, -1, -1 },
    { "reserved.status"                                 , NULL, -1, -1 },
    { "id"                                              , NULL, -1, -1 },
    { "render_file"                                     , NULL, -1, -1 },
    { "render_graph"                                    , NULL, -1, -1 },
    { "clip.x"                                          , NULL, -1, -1 },
    { "clip.y"                                          , NULL, -1, -1 },
    { "clip.w"                                          , NULL, -1, -1 },
    { "clip.h"                                          , NULL, -1, -1 },
    { "center.x"                                        , NULL, -1, -1 },
    { "center.y"                                        , NULL, -1, -1 },
    { "alpha"                                           , NULL, -1, -1 },
    { "color_r"                                         , NULL, -1, -1 },
    { "color_g"                                         , NULL, -1, -1 },
    { "color_b"                                         , NULL, -1, -1 },
    { "blendmode"                                       , NULL, -1, -1 },
    { "custom_blendmode"                                , NULL, -1, -1 },
    { "custom_blendmode.src_rgb"                        , NULL, -1, -1 },
    { "custom_blendmode.dst_rgb"                        , NULL, -1, -1 },
    { "custom_blendmode.src_alpha"                      , NULL, -1, -1 },
    { "custom_blendmode.dst_alpha"                      , NULL, -1, -1 },
    { "custom_blendmode.equation_rgb"                   , NULL, -1, -1 },
    { "custom_blendmode.equation_alpha"                 , NULL, -1, -1 },
    { "shader"                                          , NULL, -1, -1 },
    { "shader_params"                                   , NULL, -1, -1 },

    { NULL                              , NULL, -1, -1 }
};

/* --------------------------------------------------------------------------- */

DLVARFIXUP __bgdexport( libmod_gfx, globals_fixup )[] = {
    /* Nombre de variable global, puntero al dato, tama�o del elemento, cantidad de elementos */
    { "scroll"                          , NULL, -1, -1 },
    { "mouse.x"                         , NULL, -1, -1 },
    { "mouse.y"                         , NULL, -1, -1 },

    /* estado de gfx (antes libbggfx) */
    /* Nombre de variable global, puntero al dato, tama�o del elemento, cantidad de elementos */
    { "screen.fullscreen"                               , NULL, -1, -1 },
    { "screen.scale_resolution"                         , NULL, -1, -1 },
    { "screen.scale_resolution_aspectratio"             , NULL, -1, -1 },

    { "frame_info.fps"                                  , NULL, -1, -1 },
    { "frame_info.speed_gauge"                          , NULL, -1, -1 },
    { "frame_info.frame_time"                           , NULL, -1, -1 },
    { "frame_info.frames_count"                         , NULL, -1, -1 },

    { "fade_info.fading"                                , NULL, -1, -1 },

    { "wm_info.exit_status"                             , NULL, -1, -1 },
    { "wm_info.window_status"                           , NULL, -1, -1 },
    { "wm_info.focus_status"                            , NULL, -1, -1 },
    { "wm_info.mouse_status"                            , NULL, -1, -1 },

    { "text.region"                                     , NULL, -1, -1 },
    { "text.z"                                          , NULL, -1, -1 },
    { "text.flags"                                      , NULL, -1, -1 },
    { "text.alpha"                                      , NULL, -1, -1 },
    { "text.color_r"                                    , NULL, -1, -1 },
    { "text.color_g"                                    , NULL, -1, -1 },
    { "text.color_b"                                    , NULL, -1, -1 },
    { "text.blendmode"                                  , NULL, -1, -1 },
    { "text.custom_blendmode"                           , NULL, -1, -1 },
    { "text.custom_blendmode.src_rgb"                   , NULL, -1, -1 },
    { "text.custom_blendmode.dst_rgb"                   , NULL, -1, -1 },
    { "text.custom_blendmode.src_alpha"                 , NULL, -1, -1 },
    { "text.custom_blendmode.dst_alpha"                 , NULL, -1, -1 },
    { "text.custom_blendmode.equation_rgb"              , NULL, -1, -1 },
    { "text.custom_blendmode.equation_alpha"            , NULL, -1, -1 },
    { "text.shader"                                     , NULL, -1, -1 },
    { "text.shader_params"                              , NULL, -1, -1 },

    /* backgound */
    { "background.file"                                 , NULL, -1, -1 },
    { "background.graph"                                , NULL, -1, -1 },
    { "background.color_r"                              , NULL, -1, -1 },
    { "background.color_g"                              , NULL, -1, -1 },
    { "background.color_b"                              , NULL, -1, -1 },
    { "background.flags"                                , NULL, -1, -1 },
    { "background.angle"                                , NULL, -1, -1 },
    { "background.size"                                 , NULL, -1, -1 },
    { "background.size_x"                               , NULL, -1, -1 },
    { "background.size_y"                               , NULL, -1, -1 },
    { "background.blendmode"                            , NULL, -1, -1 },
    { "background.custom_blendmode"                     , NULL, -1, -1 },
    { "background.custom_blendmode.src_rgb"             , NULL, -1, -1 },
    { "background.custom_blendmode.dst_rgb"             , NULL, -1, -1 },
    { "background.custom_blendmode.src_alpha"           , NULL, -1, -1 },
    { "background.custom_blendmode.dst_alpha"           , NULL, -1, -1 },
    { "background.custom_blendmode.equation_rgb"        , NULL, -1, -1 },
    { "background.custom_blendmode.equation_alpha"      , NULL, -1, -1 },
    { "background.shader"                               , NULL, -1, -1 },
    { "background.shader_params"                        , NULL, -1, -1 },

    { "scroll"                                          , NULL, -1, -1 },

    { NULL                              , NULL, -1, -1 }
};

/* --------------------------------------------------------------------------- */

void __bgdexport( libmod_gfx, instance_create_hook )( INSTANCE * r ) {
    /* a BGD2 .dcb that only imports mod_input has no collision locals: the block would be written over the process data (offset 0) */
    if ( libmod_gfx_locals_fixup[COLLISION_RESERVED_MODE].size > 0 )
        bgc_instance_attach_collider( BGD_INSTANCE( r ), ( bgc_collider * ) &LOCQWORD( libmod_gfx, r, COLLISION_RESERVED_MODE ) );
    bgc_instance_attach_render( BGD_INSTANCE( r ), ( bgc_render * ) &LOCQWORD( libmod_gfx, r, GFX_CTYPE ) );
}

/* --------------------------------------------------------------------------- */

void __bgdexport( libmod_gfx, instance_destroy_hook )( INSTANCE * r ) {
    bgc_instance_attach_collider( BGD_INSTANCE( r ), NULL );
    bgc_instance_detach_render( BGD_INSTANCE( r ) );
}

/* --------------------------------------------------------------------------- */

void __bgdexport( libmod_gfx, process_exec_hook )( INSTANCE * r ) {
    bgc_gfx_collision_reset( BGD_INSTANCE( r ) );
}

/* --------------------------------------------------------------------------- */
/* exports                                                                     */
/* --------------------------------------------------------------------------- */

/* --------------------------------------------------------------------------- */
/* Funciones de inicializacion del modulo/plugin                               */

/* write_var / write sobre cadenas: el core no conoce las cadenas del interprete */
static const char * bgd_string( int64_t id ) { return ( const char * ) string_get( id ); }

/* congelar scroll, fundidos y video: PAUSE o la consola del depurador, como en BGD2 */
static int bgd_hold( void ) { return system_paused || debugger_show_console; }

static void hk_wait_frame() { bgc_gfx_wait_frame(); }
static void hk_draw_frame() { bgc_gfx_draw_frame(); }
static void hk_wm_events()  { bgc_gfx_wm_events(); }
static void hk_events()     { bgc_platform_pump(); }

/* Mayor prioridad se ejecuta antes */
HOOK __bgdexport( libmod_gfx, handler_hooks )[] = {
    { 9500, hk_wait_frame },
    { 9000, hk_draw_frame },
    { 5000, hk_events     },
    { 4700, hk_wm_events  },
    {    0, NULL          }
};

void __bgdexport( libmod_gfx, module_initialize )() {
    /* enlace con el motor grafico del core (antes libsdlhandler y libbggfx) */
    bgc_set_auto_hooks( 0 );
    bgc_ctype_init();
    bgc_gfx_set_string_resolver( bgd_string );
    bgc_gfx_set_hold_callback( bgd_hold );
    bgc_gfx_set_app_title( appname );                           /* titulo de ventana por defecto */
    bgc_gfx_set_verbose( 1 );                                   /* always report the renderer */
    bgc_gfx_state_bind( &GLOQWORD( libmod_gfx, GFX_FULLSCREEN ) );   /* primer global del bloque (screen.fullscreen) */
    if ( bgc_platform_init() != 0 ) fprintf( stderr, "libmod_gfx: %s\n", bgc_last_error() );
    if ( bgc_gfx_init() != 0 ) fprintf( stderr, "libmod_gfx: %s\n", bgc_last_error() );

    #include "m_map_initialize.h"
}

/* --------------------------------------------------------------------------- */

void __bgdexport( libmod_gfx, module_finalize )() {
    #include "m_map_finalize.h"
    bgc_gfx_shutdown();
    bgc_gfx_state_bind( NULL );
    bgc_platform_shutdown();
}

/* --------------------------------------------------------------------------- */

#include "libmod_gfx_exports.h"

/* --------------------------------------------------------------------------- */
