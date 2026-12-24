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
/*
 *  Funciones de dibujo del DCB. Son solo el enlace con los params[] del interprete: los objetos de dibujo
 *  (bgc_drawing) y las primitivas sobre un grafico estan en libbgdcore (gfx/drawobj.h y gfx/draw.h).
 *  Sin DRAWING_MAP se crea un objeto que persiste en pantalla y se devuelve su puntero; con DRAWING_MAP se dibuja una vez en el grafico.
 */
/* --------------------------------------------------------------------------- */

#include "arrange.h"
#include <stdlib.h>
#include <string.h>

#include "bgdrtm.h"
#include "bgddl.h"

#include "xstrings.h"

#include "bgd_gfx_link.h"
#include "libmod_gfx.h"

#include "dlvaracc.h"

/* --------------------------------------------------------------------------- */

static bgc_graph * drawing_graph = NULL;

#define DRAWING( p )    ( ( bgc_drawing * ) ( intptr_t ) ( p ) )
static inline int64_t NEW_OBJ( bgc_drawing * d ) { return d ? ( int64_t ) ( intptr_t ) d : -1; }

static void __get_rgba( int64_t color, uint8_t * r, uint8_t * g, uint8_t * b, uint8_t * a ) {
    *r = BGC_BGDCOLOR_R( color );
    *g = BGC_BGDCOLOR_G( color );
    *b = BGC_BGDCOLOR_B( color );
    *a = BGC_BGDCOLOR_A( color );
}

/* --------------------------------------------------------------------------- */
/* Estado de dibujo                                                            */
/* --------------------------------------------------------------------------- */

int64_t libmod_gfx_draw_drawing_color( INSTANCE * my, int64_t * params ) {
    __get_rgba( params[0], &bgc_gfx_drawing_color_r, &bgc_gfx_drawing_color_g, &bgc_gfx_drawing_color_b, &bgc_gfx_drawing_color_a ) ;
    return 1 ;
}

int64_t libmod_gfx_draw_drawing_rgba( INSTANCE * my, int64_t * params ) {
    bgc_gfx_drawing_color_r = params[0];
    bgc_gfx_drawing_color_g = params[1];
    bgc_gfx_drawing_color_b = params[2];
    bgc_gfx_drawing_color_a = params[3];
    return 1 ;
}

int64_t libmod_gfx_draw_drawing_color2( INSTANCE * my, int64_t * params ) {
    uint8_t r, g, b, a;
    if ( !params[0] ) return -1;
    __get_rgba( params[1], &r, &g, &b, &a ) ;
    bgc_gfx_drawing_set_color( DRAWING( params[0] ), r, g, b, a );
    return 1 ;
}

int64_t libmod_gfx_draw_drawing_rgba2( INSTANCE * my, int64_t * params ) {
    if ( !params[0] ) return -1;
    bgc_gfx_drawing_set_color( DRAWING( params[0] ), params[1], params[2], params[3], params[4] );
    return 1 ;
}

int64_t libmod_gfx_draw_drawing_blend_mode( INSTANCE * my, int64_t * params ) {
    bgc_gfx_drawing_blend_mode = params[0];
    return 1 ;
}

int64_t libmod_gfx_draw_drawing_blend_mode2( INSTANCE * my, int64_t * params ) {
    if ( !params[0] ) return -1;
    bgc_gfx_drawing_set_blend_mode( DRAWING( params[0] ), params[1] );
    return 1 ;
}

int64_t libmod_gfx_draw_drawing_blend_mode3( INSTANCE * my, int64_t * params ) {
    bgc_gfx_drawing_blend_mode = BGC_BLEND_CUSTOM;
    bgc_gfx_drawing_custom_blendmode.src_rgb    = params[0];
    bgc_gfx_drawing_custom_blendmode.dst_rgb    = params[1];
    bgc_gfx_drawing_custom_blendmode.src_alpha  = params[2];
    bgc_gfx_drawing_custom_blendmode.dst_alpha  = params[3];
    bgc_gfx_drawing_custom_blendmode.eq_rgb     = params[4];
    bgc_gfx_drawing_custom_blendmode.eq_alpha   = params[5];
    return 1 ;
}

int64_t libmod_gfx_draw_drawing_blend_mode4( INSTANCE * my, int64_t * params ) {
    bgc_custom_blendmode cb;
    if ( !params[0] ) return -1;
    cb.src_rgb    = params[1];
    cb.dst_rgb    = params[2];
    cb.src_alpha  = params[3];
    cb.dst_alpha  = params[4];
    cb.eq_rgb     = params[5];
    cb.eq_alpha   = params[6];
    bgc_gfx_drawing_set_custom_blend( DRAWING( params[0] ), &cb );
    return 1 ;
}

int64_t libmod_gfx_draw_drawing_z_get( INSTANCE * my, int64_t * params ) {
    return bgc_gfx_drawing_z;
}

int64_t libmod_gfx_draw_drawing_z( INSTANCE * my, int64_t * params ) {
    bgc_gfx_drawing_z = params[ 0 ];
    return 1 ;
}

int64_t libmod_gfx_draw_drawing_z2( INSTANCE * my, int64_t * params ) {
    if ( !params[0] ) return -1;
    bgc_gfx_drawing_set_z( DRAWING( params[0] ), params[1] );
    return 1 ;
}

int64_t libmod_gfx_draw_drawing_map( INSTANCE * my, int64_t * params ) {
    drawing_graph = bgc_gfx_bitmap_get( params[ 0 ], params[ 1 ] ) ;
    return 1 ;
}

int64_t libmod_gfx_draw_delete_drawing( INSTANCE * my, int64_t * params ) {
    if ( params[0] ) bgc_gfx_drawing_destroy( DRAWING( params[0] ) ); else bgc_gfx_drawing_destroy_all();
    return 1;
}

int64_t libmod_gfx_draw_move_drawing( INSTANCE * my, int64_t * params ) {
    bgc_gfx_drawing_move( DRAWING( params[0] ), params[ 1 ], params[ 2 ] );
    return 1;
}

int64_t libmod_gfx_draw_getcoords( INSTANCE * my, int64_t * params ) {
    int64_t x, y, z;
    if ( !params[0] ) return -1;
    bgc_gfx_drawing_get_position( DRAWING( params[0] ), &x, &y, &z );
    if ( params[1] ) *( int64_t * )( intptr_t )(params[1]) = x;
    if ( params[2] ) *( int64_t * )( intptr_t )(params[2]) = y;
    if ( params[3] ) *( int64_t * )( intptr_t )(params[3]) = z;
    return 1;
}

/* --------------------------------------------------------------------------- */
/* Primitivas: objeto persistente (sin DRAWING_MAP) o dibujo directo en el grafico */
/* --------------------------------------------------------------------------- */

#define P( n )  params[ n ]
#define PTR( n ) ( ( void * ) ( intptr_t ) params[ n ] )

#define DRAWFN( name, obj_call, draw_call ) \
int64_t libmod_gfx_draw_##name( INSTANCE * my, int64_t * params ) { \
    if ( !drawing_graph ) return NEW_OBJ( obj_call ); \
    draw_call; \
    return 1; \
}

DRAWFN( point,            bgc_gfx_drawing_point( P(0), P(1) ),                          bgc_gfx_draw_point( drawing_graph, 0, P(0), P(1) ) )
DRAWFN( line,             bgc_gfx_drawing_line( P(0), P(1), P(2), P(3) ),               bgc_gfx_draw_line( drawing_graph, 0, P(0), P(1), P(2), P(3) ) )
DRAWFN( rectangle,        bgc_gfx_drawing_rectangle( P(0), P(1), P(2), P(3) ),          bgc_gfx_draw_rectangle( drawing_graph, 0, P(0), P(1), P(2), P(3) ) )
DRAWFN( rectangle_filled, bgc_gfx_drawing_rectangle_filled( P(0), P(1), P(2), P(3) ),   bgc_gfx_draw_rectangle_filled( drawing_graph, 0, P(0), P(1), P(2), P(3) ) )
#if ENABLE_MULTIDRAW
DRAWFN( points,           bgc_gfx_drawing_points( P(0), PTR(1) ),                       bgc_gfx_draw_points( drawing_graph, 0, P(0), PTR(1) ) )
DRAWFN( lines,            bgc_gfx_drawing_lines( P(0), PTR(1) ),                        bgc_gfx_draw_lines( drawing_graph, 0, P(0), PTR(1) ) )
DRAWFN( rectangles,       bgc_gfx_drawing_rectangles( P(0), PTR(1) ),                   bgc_gfx_draw_rectangles( drawing_graph, 0, P(0), PTR(1) ) )
DRAWFN( rectangles_filled, bgc_gfx_drawing_rectangles_filled( P(0), PTR(1) ),           bgc_gfx_draw_rectangles_filled( drawing_graph, 0, P(0), PTR(1) ) )
#endif
DRAWFN( circle,           bgc_gfx_drawing_circle( P(0), P(1), P(2) ),                   bgc_gfx_draw_circle( drawing_graph, 0, P(0), P(1), P(2), NULL, NULL ) )
DRAWFN( circle_filled,    bgc_gfx_drawing_circle_filled( P(0), P(1), P(2) ),            bgc_gfx_draw_circle_filled( drawing_graph, 0, P(0), P(1), P(2), NULL, NULL ) )
DRAWFN( bezier,           bgc_gfx_drawing_bezier( P(0), P(1), P(2), P(3), P(4), P(5), P(6), P(7), P(8) ),
                          bgc_gfx_draw_bezier( drawing_graph, 0, P(0), P(1), P(2), P(3), P(4), P(5), P(6), P(7), P(8), NULL, NULL ) )

#ifdef USE_SDL2_GPU

DRAWFN( arc,              bgc_gfx_drawing_arc( P(0), P(1), P(2), P(3), P(4) ),          bgc_gfx_draw_arc( drawing_graph, 0, P(0), P(1), P(2), P(3), P(4) ) )
DRAWFN( arc_filled,       bgc_gfx_drawing_arc_filled( P(0), P(1), P(2), P(3), P(4) ),   bgc_gfx_draw_arc_filled( drawing_graph, 0, P(0), P(1), P(2), P(3), P(4) ) )
DRAWFN( ellipse,          bgc_gfx_drawing_ellipse( P(0), P(1), P(2), P(3), P(4) ),      bgc_gfx_draw_ellipse( drawing_graph, 0, P(0), P(1), P(2), P(3), P(4) ) )
DRAWFN( ellipse_filled,   bgc_gfx_drawing_ellipse_filled( P(0), P(1), P(2), P(3), P(4) ), bgc_gfx_draw_ellipse_filled( drawing_graph, 0, P(0), P(1), P(2), P(3), P(4) ) )
DRAWFN( sector,           bgc_gfx_drawing_sector( P(0), P(1), P(2), P(3), P(4), P(5) ), bgc_gfx_draw_sector( drawing_graph, 0, P(0), P(1), P(2), P(3), P(4), P(5) ) )
DRAWFN( sector_filled,    bgc_gfx_drawing_sector_filled( P(0), P(1), P(2), P(3), P(4), P(5) ), bgc_gfx_draw_sector_filled( drawing_graph, 0, P(0), P(1), P(2), P(3), P(4), P(5) ) )
DRAWFN( triangle,         bgc_gfx_drawing_triangle( P(0), P(1), P(2), P(3), P(4), P(5) ), bgc_gfx_draw_triangle( drawing_graph, 0, P(0), P(1), P(2), P(3), P(4), P(5) ) )
DRAWFN( triangle_filled,  bgc_gfx_drawing_triangle_filled( P(0), P(1), P(2), P(3), P(4), P(5) ), bgc_gfx_draw_triangle_filled( drawing_graph, 0, P(0), P(1), P(2), P(3), P(4), P(5) ) )
DRAWFN( rectangle_round,  bgc_gfx_drawing_rectangle_round( P(0), P(1), P(2), P(3), P(4) ), bgc_gfx_draw_rectangle_round( drawing_graph, 0, P(0), P(1), P(2), P(3), P(4) ) )
DRAWFN( rectangle_round_filled, bgc_gfx_drawing_rectangle_round_filled( P(0), P(1), P(2), P(3), P(4) ), bgc_gfx_draw_rectangle_round_filled( drawing_graph, 0, P(0), P(1), P(2), P(3), P(4) ) )
DRAWFN( polygon,          bgc_gfx_drawing_polygon( P(0), PTR(1) ),                      bgc_gfx_draw_polygon( drawing_graph, 0, P(0), PTR(1) ) )
DRAWFN( polygon_filled,   bgc_gfx_drawing_polygon_filled( P(0), PTR(1) ),               bgc_gfx_draw_polygon_filled( drawing_graph, 0, P(0), PTR(1) ) )
DRAWFN( polyline,         bgc_gfx_drawing_polyline( P(0), PTR(1), P(2) ),               bgc_gfx_draw_polyline( drawing_graph, 0, P(0), PTR(1), P(2) ) )

/* a float returned in the 64-bit slot, with the remaining bytes set to zero */
static int64_t float_slot( float f ) {
    int64_t r = 0;
    *_STACK_FPTR( float, &r ) = f;       /* low half of the slot, also on big endian */
    return r;
}

int64_t libmod_gfx_draw_set_thickness( INSTANCE * my, int64_t * params ) {
    float old = bgc_gfx_drawing_thickness;
    bgc_gfx_drawing_thickness = *_STACK_FPTR( float, &params[0] );
    return float_slot( old );
}

int64_t libmod_gfx_draw_set_thickness2( INSTANCE * my, int64_t * params ) {
    float old = 1.0f;
    if ( params[0] ) old = bgc_gfx_drawing_set_thickness( DRAWING( params[0] ), *_STACK_FPTR( float, &params[1] ) );
    return float_slot( old );
}

int64_t libmod_gfx_draw_get_thickness( INSTANCE * my, int64_t * params ) {
    return float_slot( bgc_gfx_drawing_thickness );
}

int64_t libmod_gfx_draw_get_thickness2( INSTANCE * my, int64_t * params ) {
    float val = 1.0f;
    if ( params[0] ) val = bgc_gfx_drawing_get_thickness( DRAWING( params[0] ) );
    return float_slot( val );
}

#endif

/* --------------------------------------------------------------------------- */

#undef DRWFN_COLOR
#define DRWFN_COLOR(fn,params_color) \
int64_t libmod_gfx_draw_##fn##_color( INSTANCE * my, int64_t * params ) { \
     \
    uint8_t old_drawing_color_r = bgc_gfx_drawing_color_r; \
    uint8_t old_drawing_color_g = bgc_gfx_drawing_color_g; \
    uint8_t old_drawing_color_b = bgc_gfx_drawing_color_b; \
    uint8_t old_drawing_color_a = bgc_gfx_drawing_color_a; \
 \
    __get_rgba( params[params_color], &bgc_gfx_drawing_color_r, &bgc_gfx_drawing_color_g, &bgc_gfx_drawing_color_b, &bgc_gfx_drawing_color_a ); \
 \
    int64_t result = libmod_gfx_draw_##fn( my, params ); \
 \
    bgc_gfx_drawing_color_r = old_drawing_color_r; \
    bgc_gfx_drawing_color_g = old_drawing_color_g; \
    bgc_gfx_drawing_color_b = old_drawing_color_b; \
    bgc_gfx_drawing_color_a = old_drawing_color_a; \
 \
    return result ; \
}

/* ----------------------------------------------------------------- */

DRWFN_COLOR(point,2)
DRWFN_COLOR(line,4)
DRWFN_COLOR(rectangle,4)
DRWFN_COLOR(rectangle_filled,4)
#if ENABLE_MULTIDRAW
DRWFN_COLOR(points,2)
DRWFN_COLOR(lines,2)
DRWFN_COLOR(rectangles,2)
DRWFN_COLOR(rectangles_filled,2)
#endif
DRWFN_COLOR(circle,3)
DRWFN_COLOR(circle_filled,3)
DRWFN_COLOR(bezier,9)

#ifdef USE_SDL2_GPU
DRWFN_COLOR(arc,5)
DRWFN_COLOR(arc_filled,5)
DRWFN_COLOR(ellipse,5)
DRWFN_COLOR(ellipse_filled,5)
DRWFN_COLOR(sector,6)
DRWFN_COLOR(sector_filled,6)
DRWFN_COLOR(triangle,6)
DRWFN_COLOR(triangle_filled,6)
DRWFN_COLOR(rectangle_round,5)
DRWFN_COLOR(rectangle_round_filled,5)
DRWFN_COLOR(polygon,2)
DRWFN_COLOR(polygon_filled,2)
DRWFN_COLOR(polyline,3)
#endif

/* ----------------------------------------------------------------- */
