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

#include <bgdcore/gfx.h>
#include "gfx_priv.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
/* --------------------------------------------------------------------------- */

#include <SDL.h>

/* --------------------------------------------------------------------------- */
/* Instance ctype hook registry                                                */

#define MAX_INSTANCE_CTYPE_HOOKS 16

static bgc_instance_ctype_hook ctype_hooks[ MAX_INSTANCE_CTYPE_HOOKS ] = { NULL };

void bgc_gfx_register_instance_ctype_hook( int64_t ctype, bgc_instance_ctype_hook hook ) {
    if ( ctype >= 0 && ctype < MAX_INSTANCE_CTYPE_HOOKS )
        ctype_hooks[ ctype ] = hook;
}

/* --------------------------------------------------------------------------- */
/*
 *  FUNCTION : bgc_gfx_instance_graph
 *
 *  Returns the instance graphic or NULL if there is none
 *
 *  PARAMS :
 *      i           Pointer to the instance
 *
 *  RETURN VALUE :
 *      Pointer to the graphic or NULL if none
 */

bgc_graph * bgc_gfx_instance_graph( bgc_instance * i ) {
    int64_t * xgraph, c;

    if ( !i || !i->render ) return NULL;

    if (( xgraph = ( int64_t * ) ( intptr_t ) ((bgc_render *)(i)->render)->xgraph ) ) { // Get offset of XGRAPH table
        c = *xgraph++;  // Get number of graphs ids in XGRAPH table
        if ( c ) {
            // Normalize ANGLE
            int64_t a = ((bgc_render *)(i)->render)->angle % 360000;
            if ( a < 0 ) a += 360000;

            // Get graph id in XGRAPH table to draw
            c = xgraph[a * c / 360000];

            // If graph id value is negative, then graphic must be mirrored
            if ( c < 0 ) {
                c = -c;
                ((bgc_render *)(i)->render)->reserved.xgraph_flags = BGC_B_HMIRROR;
            } else {
                ((bgc_render *)(i)->render)->reserved.xgraph_flags = 0;
            }

            // Get bgc_graph * to draw
            return bgc_gfx_bitmap_get( ((bgc_render *)(i)->render)->file, c );
        }
    }

    // Get bgc_graph * to draw
    if (( c = ((bgc_render *)(i)->render)->graph ) ) {
        return bgc_gfx_bitmap_get( ((bgc_render *)(i)->render)->file, c );
    }

    return NULL; // No graph to draw
}

/* ---------------------------------------------------------------------- */

void bgc_gfx_instance_get_bbox( bgc_instance * i, bgc_graph * gr, bgc_region * dest ) {
    bgc_rect * map_clip = NULL, _map_clip;
    double x, y, scalex, scaley, centerx, centery;
    bgc_region *region;
    int64_t r;

    if ( !i || !i->render ) {
        dest->x = dest->y = dest->x2 = dest->y2 = 0;
        return;
    }

    r = ((bgc_render *)(i)->render)->region;
    if ( r > 0 && r < BGC_MAX_REGIONS ) region = &bgc_gfx_regions[ r ];
    else                            region = &bgc_gfx_regions[ 0 ];

    x = ((bgc_render *)(i)->render)->x;
    y = ((bgc_render *)(i)->render)->y;

    BGC_RESOLXY(i, x, y );

    scalex = ((bgc_render *)(i)->render)->size_x;
    scaley = ((bgc_render *)(i)->render)->size_y;
    if ( scalex == 100.0 && scaley == 100.0 ) scalex = scaley = ((bgc_render *)(i)->render)->size;

    _map_clip.w = ((bgc_render *)(i)->render)->clip.w;
    _map_clip.h = ((bgc_render *)(i)->render)->clip.h;

    if ( _map_clip.w && _map_clip.h ) {
        _map_clip.x = ((bgc_render *)(i)->render)->clip.x;
        _map_clip.y = ((bgc_render *)(i)->render)->clip.y;
        map_clip = &_map_clip;
    }

    centerx = ((bgc_render *)(i)->render)->center.x;
    centery = ((bgc_render *)(i)->render)->center.y;

    bgc_gfx_get_bbox( dest,
                 region,
                 x,
                 y,
                 ((bgc_render *)(i)->render)->flags ^ ((bgc_render *)(i)->render)->reserved.xgraph_flags,
                 ((bgc_render *)(i)->render)->xgraph ? 0 : ((bgc_render *)(i)->render)->angle,
                 scalex,
                 scaley,
                 centerx,
                 centery,
                 gr,
                 map_clip
               );
}

/* ---------------------------------------------------------------------- */

void bgc_gfx_draw_instance_at( bgc_instance * i, bgc_region * region, double x, double y, bgc_graph * dest ) {
    bgc_graph * map;
    int64_t flags;
    bgc_rect *map_clip = NULL, _map_clip;
    uint8_t alpha, color_r, color_g, color_b;
    double scalex, scaley, centerx, centery;

    if ( !i || !i->render ) return;

    alpha = ((bgc_render *)(i)->render)->alpha;

    if ( !( map = bgc_gfx_instance_graph( i ) ) ) return;

    color_r = ((bgc_render *)(i)->render)->color_r;
    color_g = ((bgc_render *)(i)->render)->color_g;
    color_b = ((bgc_render *)(i)->render)->color_b;

    flags = ( ((bgc_render *)(i)->render)->flags ^ ((bgc_render *)(i)->render)->reserved.xgraph_flags );

    scalex = ((bgc_render *)(i)->render)->size_x;
    scaley = ((bgc_render *)(i)->render)->size_y;
    if ( scalex == 100.0 && scaley == 100.0 ) scalex = scaley = ((bgc_render *)(i)->render)->size;

    centerx = ((bgc_render *)(i)->render)->center.x;
    centery = ((bgc_render *)(i)->render)->center.y;

    _map_clip.w = ((bgc_render *)(i)->render)->clip.w;
    _map_clip.h = ((bgc_render *)(i)->render)->clip.h;

    if ( _map_clip.w && _map_clip.h ) {
        _map_clip.x = ((bgc_render *)(i)->render)->clip.x;
        _map_clip.y = ((bgc_render *)(i)->render)->clip.y;
        map_clip = &_map_clip;
    }

    bgc_gfx_shader_activate( ( bgc_shader * ) ( uintptr_t ) ((bgc_render *)(i)->render)->shader );
    bgc_shader_parameters * shader_params = ( bgc_shader_parameters * ) ( uintptr_t ) ((bgc_render *)(i)->render)->shader_params;
    if ( shader_params ) bgc_gfx_shader_apply_parameters( shader_params );

    bgc_gfx_blit(    dest,
                region,
                x,
                y,
                flags,
                ((bgc_render *)(i)->render)->xgraph ? 0 : ((bgc_render *)(i)->render)->angle,
                scalex,
                scaley,
                centerx,
                centery,
                map,
                map_clip,
                alpha,
                color_r,
                color_g,
                color_b,
                ((bgc_render *)(i)->render)->blendmode,
                ( bgc_custom_blendmode * ) (&((bgc_render *)(i)->render)->custom_blendmode)
            );
}

/* --------------------------------------------------------------------------- */
/* Rutinas gráficas de alto nivel */

void bgc_gfx_draw_instance( void * what, bgc_region * clip ) {
    bgc_instance * i = ( void * ) what;
    bgc_graph * map, * map_dst = NULL;
    bgc_rect *map_clip = NULL, _map_clip;
    uint8_t alpha, color_r, color_g, color_b;
    double scalex, scaley, x, y, centerx, centery;
    int64_t flags, r, c;
    bgc_region region;

    alpha = ((bgc_render *)(i)->render)->alpha;

//    if ( !( map = ( bgc_graph * ) ( intptr_t ) LOCQWORD( libbggfx, i, GRAPHPTR ) ) ) return;
    if ( !( map = bgc_gfx_instance_graph( i ) ) ) return;

    // Get bgc_graph * target, if exists
    if (( c = ((bgc_render *)(i)->render)->render_graph ) ) {
        map_dst = bgc_gfx_bitmap_get( ((bgc_render *)(i)->render)->render_file, c );
    }

    flags = ( ((bgc_render *)(i)->render)->flags ^ ((bgc_render *)(i)->render)->reserved.xgraph_flags );

    color_r = ((bgc_render *)(i)->render)->color_r;
    color_g = ((bgc_render *)(i)->render)->color_g;
    color_b = ((bgc_render *)(i)->render)->color_b;

    scalex = ((bgc_render *)(i)->render)->size_x;
    scaley = ((bgc_render *)(i)->render)->size_y;
    if ( scalex == 100.0 && scaley == 100.0 ) scalex = scaley = ((bgc_render *)(i)->render)->size;

    centerx = ((bgc_render *)(i)->render)->center.x;
    centery = ((bgc_render *)(i)->render)->center.y;

    x = ((bgc_render *)(i)->render)->x;
    y = ((bgc_render *)(i)->render)->y;

    BGC_RESOLXY(i, x, y );

    r = ((bgc_render *)(i)->render)->region;
    if ( r > 0 && r < BGC_MAX_REGIONS ) {
        region = bgc_gfx_regions[ r ];
    } else if ( map_dst ) {
        region.x = region.y = 0;
        region.x2 = map_dst->width;
        region.y2 = map_dst->height;
    } else {
        region = bgc_gfx_regions[ 0 ];
    }

    if ( clip ) bgc_gfx_region_union( &region, clip );

    _map_clip.w = ((bgc_render *)(i)->render)->clip.w;
    _map_clip.h = ((bgc_render *)(i)->render)->clip.h;

    if ( _map_clip.w && _map_clip.h ) {
        _map_clip.x = ((bgc_render *)(i)->render)->clip.x;
        _map_clip.y = ((bgc_render *)(i)->render)->clip.y;
        map_clip = &_map_clip;
    }

    bgc_gfx_shader_activate( ( bgc_shader * ) ( uintptr_t ) ((bgc_render *)(i)->render)->shader );
    bgc_shader_parameters * shader_params = ( bgc_shader_parameters * ) ( uintptr_t ) ((bgc_render *)(i)->render)->shader_params;
    if ( shader_params ) bgc_gfx_shader_apply_parameters( shader_params );

    bgc_gfx_blit(    map_dst,
                &region,
                x,
                y,
                flags,
                ((bgc_render *)(i)->render)->xgraph ? 0 : ((bgc_render *)(i)->render)->angle,
                scalex,
                scaley,
                centerx,
                centery,
                map,
                map_clip,
                alpha,
                color_r,
                color_g,
                color_b,
                ((bgc_render *)(i)->render)->blendmode,
                ( bgc_custom_blendmode * ) (&((bgc_render *)(i)->render)->custom_blendmode)
            );

}

/* --------------------------------------------------------------------------- */
/*
 *  FUNCTION : bgc_gfx_draw_instance_info
 *
 *  Compares the internal position variables of the instance with its
 *  currents values, and returns 1 if there is any difference. Used
 *  to detect changes in a visible process's aspect or position.
 *
 *  PARAMS :
 *      i           Pointer to the instance
 *
 *  RETURN VALUE :
 *      1 if there is any change, 0 otherwise
 */

int bgc_gfx_draw_instance_info( void * what, bgc_region * region, int64_t * z, int64_t * drawme ) {
    bgc_instance * i = ( bgc_instance * ) what;

    if ( drawme ) * drawme = 0;

    /* Update z key from DOUBLE z (truncated to int64 for ordering) */
    * z = ( int64_t ) ((bgc_render *)(i)->render)->z;

    int64_t ctype = ((bgc_render *)(i)->render)->ctype;

    /* Non-screen ctypes: call registered hook (e.g. 3D entity sync) and skip 2D draw */
    if ( ctype != BGC_C_SCREEN ) {
        if ( ctype >= 0 && ctype < MAX_INSTANCE_CTYPE_HOOKS && ctype_hooks[ ctype ] )
            ctype_hooks[ ctype ]( i );
        /* drawme stays 0 — no 2D rendering for non-screen instances */
        return 1;
    }

    /* 2D path: need a graph to be visible */
    bgc_graph * graph = bgc_gfx_instance_graph( i );
    if ( !graph ) return 0;

    /* Si tiene grafico o xgraph o (ctype == 0 y esta corriendo o congelado) */
    if ( drawme && ( (i)->h->status & ( BGC_STATUS_RUNNING | BGC_STATUS_FROZEN ) ) ) * drawme = 1;

    return 1;
}
