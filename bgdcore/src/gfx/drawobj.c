/*
 * Persistent drawing objects. Ported from libmod_gfx/m_draw.c (the part that is not glue). Copyright (C)
 * SplinterGU (Fenix/BennuGD) (Since 2006). zlib license, like the original. For lines, triangles and beziers the
 * relative points are `p - p1`: the persistent object draws the same as the primitive on a graphic. The multiple
 * types (POINTS/LINES/RECTANGLES) only exist with ENABLE_MULTIDRAW; their position is that of the first element.
 */
#include <bgdcore/gfx.h>
#include "gfx_priv.h"
#include <stdlib.h>
#include <string.h>

enum {
    D_POINT = 1, D_LINE, D_RECTANGLE, D_RECTANGLE_FILLED, D_CIRCLE, D_CIRCLE_FILLED, D_CURVE,
    D_ARC, D_ARC_FILLED, D_ELLIPSE, D_ELLIPSE_FILLED, D_SECTOR, D_SECTOR_FILLED, D_TRIANGLE, D_TRIANGLE_FILLED,
    D_RECTANGLE_ROUND, D_RECTANGLE_ROUND_FILLED, D_POLYGON, D_POLYGON_FILLED, D_POLYLINE,
    D_POINTS, D_LINES, D_RECTANGLES, D_RECTANGLES_FILLED
};

struct bgc_drawing {
    int type;
    int64_t x1, y1, w, h;
    int64_t x2, y2, x3, y3, x4, y4;     /* relativos a x1, y1 */
    int64_t level, radius;
    int64_t rx, ry, inner_radius, outer_radius, degrees, start_angle, end_angle, close_loop;
    float thickness;
    int64_t z;
    int preallocated;                   /* data es del llamador */
    int64_t data_size;
    void * data;                        /* vertices, o cache de puntos de circulo/bezier */
    int64_t blend_mode;
    bgc_custom_blendmode custom_blendmode;
    uint8_t color_r, color_g, color_b, color_a;
    int64_t id;                         /* objeto de render */
    bgc_drawing * prev, * next;
};

int64_t bgc_gfx_drawing_z = 0;

static bgc_drawing * drawings = NULL;

/* ---- hooks del render ------------------------------------------------------------------------------------ */

static int drawing_info( void * what, bgc_region * box, int64_t * z, int64_t * drawme ) {
    bgc_region clip = { 0 };
    int64_t t;
    bgc_drawing * d = ( bgc_drawing * ) what;

    if ( !d ) return 1;

    *drawme = 1;
    *z = d->z;

    if ( !box ) return 1;

    switch ( d->type ) {
        case D_ARC:
        case D_ARC_FILLED:
            clip.x = d->x1 - d->radius + 1;  clip.y = d->y1 - d->radius + 1;
            clip.x2 = d->x1 + d->radius - 1; clip.y2 = d->y1 + d->radius - 1;
            break;

        case D_ELLIPSE:
        case D_ELLIPSE_FILLED:
            clip.x = d->x1 - d->rx;  clip.y = d->y1 - d->ry;
            clip.x2 = d->x1 + d->rx; clip.y2 = d->y1 + d->ry;
            break;

        case D_SECTOR:
        case D_SECTOR_FILLED:
            clip.x = d->x1 - d->outer_radius + 1;  clip.y = d->y1 - d->outer_radius + 1;
            clip.x2 = d->x1 + d->outer_radius - 1; clip.y2 = d->y1 + d->outer_radius - 1;
            break;

        case D_TRIANGLE:
        case D_TRIANGLE_FILLED:
            clip.x = MIN( d->x1, MIN( d->x1 + d->x2, d->x1 + d->x3 ) );
            clip.y = MIN( d->y1, MIN( d->y1 + d->y2, d->y1 + d->y3 ) );
            clip.x2 = MAX( d->x1, MAX( d->x1 + d->x2, d->x1 + d->x3 ) );
            clip.y2 = MAX( d->y1, MAX( d->y1 + d->y2, d->y1 + d->y3 ) );
            break;

        case D_POLYGON:
        case D_POLYGON_FILLED:
        case D_POLYLINE:
            break;

#if ENABLE_MULTIDRAW
        case D_POINTS:
        case D_LINES:
        case D_RECTANGLES:
        case D_RECTANGLES_FILLED:
            clip.x = 0; clip.y = 0; clip.x2 = bgc_gfx_scr_width; clip.y2 = bgc_gfx_scr_height;
            break;
#endif

        case D_CIRCLE:
        case D_CIRCLE_FILLED:
            clip.x = d->x1 - d->radius;  clip.y = d->y1 - d->radius;
            clip.x2 = d->x1 + d->radius; clip.y2 = d->y1 + d->radius;
            break;

        case D_CURVE:
            clip.x = d->x1; clip.y = d->y1; clip.x2 = d->x1 + d->x4; clip.y2 = d->y1 + d->y4;
            break;

        case D_POINT:
            clip.x = clip.x2 = d->x1; clip.y = clip.y2 = d->y1;
            break;

        case D_LINE:
            clip.x = d->x1; clip.y = d->y1; clip.x2 = d->x1 + d->x2; clip.y2 = d->y1 + d->y2;
            break;

        default:
            clip.x = d->x1; clip.y = d->y1; clip.x2 = d->x1 + d->w - 1; clip.y2 = d->y1 + d->h - 1;
            break;
    }

    if ( clip.x > clip.x2 ) { t = clip.x; clip.x = clip.x2; clip.x2 = t; }
    if ( clip.y > clip.y2 ) { t = clip.y; clip.y = clip.y2; clip.y2 = t; }

    if ( clip.x != box->x || clip.y != box->y || clip.x2 != box->x2 || clip.y2 != box->y2 ) {
        *box = clip;
        return 0;
    }

    return 1;
}

static void drawing_draw( void * what, bgc_region * clip ) {
    bgc_drawing * d = ( bgc_drawing * ) what;
    if ( !d ) return;

    uint8_t old_r = bgc_gfx_drawing_color_r, old_g = bgc_gfx_drawing_color_g;
    uint8_t old_b = bgc_gfx_drawing_color_b, old_a = bgc_gfx_drawing_color_a;
    int64_t old_blend = bgc_gfx_drawing_blend_mode;
    bgc_custom_blendmode old_custom = bgc_gfx_drawing_custom_blendmode;
#ifdef BGC_GFX_SDL_GPU
    float old_thickness = bgc_gfx_drawing_thickness;
    bgc_gfx_drawing_thickness = d->thickness;
#endif

    bgc_gfx_drawing_color_r = d->color_r;
    bgc_gfx_drawing_color_g = d->color_g;
    bgc_gfx_drawing_color_b = d->color_b;
    bgc_gfx_drawing_color_a = d->color_a;
    bgc_gfx_drawing_blend_mode = d->blend_mode;
    bgc_gfx_drawing_custom_blendmode = d->custom_blendmode;

    bgc_gfx_shader_activate( NULL );     /* las figuras no heredan el shader de lo dibujado antes */

    switch ( d->type ) {
        case D_POINT:            bgc_gfx_draw_point( NULL, clip, d->x1, d->y1 ); break;
        case D_LINE:             bgc_gfx_draw_line( NULL, clip, d->x1, d->y1, d->x1 + d->x2, d->y1 + d->y2 ); break;
        case D_RECTANGLE:        bgc_gfx_draw_rectangle( NULL, clip, d->x1, d->y1, d->w, d->h ); break;
        case D_RECTANGLE_FILLED: bgc_gfx_draw_rectangle_filled( NULL, clip, d->x1, d->y1, d->w, d->h ); break;
        case D_CIRCLE:           bgc_gfx_draw_circle( NULL, clip, d->x1, d->y1, d->radius, &d->data_size, &d->data ); break;
        case D_CIRCLE_FILLED:    bgc_gfx_draw_circle_filled( NULL, clip, d->x1, d->y1, d->radius, &d->data_size, &d->data ); break;
        case D_CURVE:
            bgc_gfx_draw_bezier( NULL, clip, d->x1, d->y1, d->x1 + d->x2, d->y1 + d->y2, d->x1 + d->x3, d->y1 + d->y3,
                                 d->x1 + d->x4, d->y1 + d->y4, d->level, &d->data_size, &d->data );
            break;
#if ENABLE_MULTIDRAW
        case D_POINTS:            bgc_gfx_draw_points( NULL, clip, d->data_size, ( bgc_point * ) d->data ); break;
        case D_LINES:             bgc_gfx_draw_lines( NULL, clip, d->data_size, ( bgc_point * ) d->data ); break;
        case D_RECTANGLES:        bgc_gfx_draw_rectangles( NULL, clip, d->data_size, ( bgc_irect * ) d->data ); break;
        case D_RECTANGLES_FILLED: bgc_gfx_draw_rectangles_filled( NULL, clip, d->data_size, ( bgc_irect * ) d->data ); break;
#endif
#ifdef BGC_GFX_SDL_GPU
        case D_ARC:            bgc_gfx_draw_arc( NULL, clip, d->x1, d->y1, d->radius, d->start_angle, d->end_angle ); break;
        case D_ARC_FILLED:     bgc_gfx_draw_arc_filled( NULL, clip, d->x1, d->y1, d->radius, d->start_angle, d->end_angle ); break;
        case D_ELLIPSE:        bgc_gfx_draw_ellipse( NULL, clip, d->x1, d->y1, d->rx, d->ry, d->degrees ); break;
        case D_ELLIPSE_FILLED: bgc_gfx_draw_ellipse_filled( NULL, clip, d->x1, d->y1, d->rx, d->ry, d->degrees ); break;
        case D_SECTOR:         bgc_gfx_draw_sector( NULL, clip, d->x1, d->y1, d->inner_radius, d->outer_radius, d->start_angle, d->end_angle ); break;
        case D_SECTOR_FILLED:  bgc_gfx_draw_sector_filled( NULL, clip, d->x1, d->y1, d->inner_radius, d->outer_radius, d->start_angle, d->end_angle ); break;
        case D_TRIANGLE:
            bgc_gfx_draw_triangle( NULL, clip, d->x1, d->y1, d->x1 + d->x2, d->y1 + d->y2, d->x1 + d->x3, d->y1 + d->y3 );
            break;
        case D_TRIANGLE_FILLED:
            bgc_gfx_draw_triangle_filled( NULL, clip, d->x1, d->y1, d->x1 + d->x2, d->y1 + d->y2, d->x1 + d->x3, d->y1 + d->y3 );
            break;
        case D_RECTANGLE_ROUND:        bgc_gfx_draw_rectangle_round( NULL, clip, d->x1, d->y1, d->w, d->h, d->radius ); break;
        case D_RECTANGLE_ROUND_FILLED: bgc_gfx_draw_rectangle_round_filled( NULL, clip, d->x1, d->y1, d->w, d->h, d->radius ); break;
        case D_POLYGON:        bgc_gfx_draw_polygon( NULL, clip, d->data_size, ( float * ) d->data ); break;
        case D_POLYGON_FILLED: bgc_gfx_draw_polygon_filled( NULL, clip, d->data_size, ( float * ) d->data ); break;
        case D_POLYLINE:       bgc_gfx_draw_polyline( NULL, clip, d->data_size, ( float * ) d->data, d->close_loop ); break;
#endif
    }

#ifdef BGC_GFX_SDL_GPU
    bgc_gfx_drawing_thickness = old_thickness;
#endif
    bgc_gfx_drawing_custom_blendmode = old_custom;
    bgc_gfx_drawing_color_r = old_r;
    bgc_gfx_drawing_color_g = old_g;
    bgc_gfx_drawing_color_b = old_b;
    bgc_gfx_drawing_color_a = old_a;
    bgc_gfx_drawing_blend_mode = old_blend;
}

/* ---- creacion --------------------------------------------------------------------------------------------- */

/* Destroyed drawings are kept to be used again: a program that draws thousands of shapes per frame creates and destroys
   all of them every time */
static bgc_drawing * free_drawings = NULL;
static int free_count = 0;

static void drawing_free( bgc_drawing * d ) {
    if ( free_count >= BGC_OBJECTS_KEPT ) { free( d ); return; }
    d->next = free_drawings;
    free_drawings = d;
    free_count++;
}

static bgc_drawing * drawing_alloc( int type, int64_t x1, int64_t y1 ) {
    bgc_drawing * d = free_drawings;
    if ( d ) {
        free_drawings = d->next;
        free_count--;
        memset( d, 0, sizeof *d );
    } else if ( !( d = ( bgc_drawing * ) calloc( 1, sizeof *d ) ) ) return NULL;
    d->type = type;
    d->x1 = x1;
    d->y1 = y1;
    return d;
}

/* captura el estado de dibujo y registra el objeto; libera d si no se puede */
static bgc_drawing * drawing_register( bgc_drawing * d ) {
    if ( !d ) return NULL;

    d->color_r = bgc_gfx_drawing_color_r;
    d->color_g = bgc_gfx_drawing_color_g;
    d->color_b = bgc_gfx_drawing_color_b;
    d->color_a = bgc_gfx_drawing_color_a;
    d->blend_mode = bgc_gfx_drawing_blend_mode;
    d->custom_blendmode = bgc_gfx_drawing_custom_blendmode;   /* needed by BLEND_CUSTOM */
    d->z = bgc_gfx_drawing_z;
#ifdef BGC_GFX_SDL_GPU
    d->thickness = bgc_gfx_drawing_thickness;
#endif

    d->id = bgc_gfx_new_object( d->z, drawing_info, drawing_draw, d );
    if ( !d->id ) { drawing_free( d ); return NULL; }

    d->next = drawings;
    if ( drawings ) drawings->prev = d;
    drawings = d;
    return d;
}

bgc_drawing * bgc_gfx_drawing_point( int64_t x, int64_t y ) {
    return drawing_register( drawing_alloc( D_POINT, x, y ) );
}

bgc_drawing * bgc_gfx_drawing_line( int64_t x1, int64_t y1, int64_t x2, int64_t y2 ) {
    bgc_drawing * d = drawing_alloc( D_LINE, x1, y1 );
    if ( d ) { d->x2 = x2 - x1; d->y2 = y2 - y1; }
    return drawing_register( d );
}

static bgc_drawing * drawing_box( int type, int64_t x, int64_t y, int64_t w, int64_t h, int64_t radius ) {
    bgc_drawing * d = drawing_alloc( type, x, y );
    if ( d ) { d->w = w; d->h = h; d->radius = radius; }
    return drawing_register( d );
}

bgc_drawing * bgc_gfx_drawing_rectangle( int64_t x, int64_t y, int64_t w, int64_t h ) {
    return drawing_box( D_RECTANGLE, x, y, w, h, 0 );
}

bgc_drawing * bgc_gfx_drawing_rectangle_filled( int64_t x, int64_t y, int64_t w, int64_t h ) {
    return drawing_box( D_RECTANGLE_FILLED, x, y, w, h, 0 );
}

bgc_drawing * bgc_gfx_drawing_circle( int64_t x, int64_t y, int64_t radius ) {
    return drawing_box( D_CIRCLE, x, y, 0, 0, radius );
}

bgc_drawing * bgc_gfx_drawing_circle_filled( int64_t x, int64_t y, int64_t radius ) {
    return drawing_box( D_CIRCLE_FILLED, x, y, 0, 0, radius );
}

bgc_drawing * bgc_gfx_drawing_bezier( int64_t x1, int64_t y1, int64_t x2, int64_t y2, int64_t x3, int64_t y3,
                                      int64_t x4, int64_t y4, int64_t level ) {
    bgc_drawing * d = drawing_alloc( D_CURVE, x1, y1 );
    if ( d ) {
        d->x2 = x2 - x1; d->y2 = y2 - y1;
        d->x3 = x3 - x1; d->y3 = y3 - y1;
        d->x4 = x4 - x1; d->y4 = y4 - y1;
        d->level = level;
    }
    return drawing_register( d );
}

#if ENABLE_MULTIDRAW

static bgc_drawing * drawing_multi( int type, int64_t count, void * data, int64_t x, int64_t y ) {
    bgc_drawing * d = drawing_alloc( type, x, y );
    if ( d ) {
        d->data_size = count;
        d->data = data;
        d->preallocated = 1;
    }
    return drawing_register( d );
}

bgc_drawing * bgc_gfx_drawing_points( int64_t count, bgc_point * p ) {
    return drawing_multi( D_POINTS, count, p, count > 0 && p ? p->x : 0, count > 0 && p ? p->y : 0 );
}

bgc_drawing * bgc_gfx_drawing_lines( int64_t count, bgc_point * p ) {
    return drawing_multi( D_LINES, count, p, count > 0 && p ? p->x : 0, count > 0 && p ? p->y : 0 );
}

bgc_drawing * bgc_gfx_drawing_rectangles( int64_t count, bgc_irect * r ) {
    return drawing_multi( D_RECTANGLES, count, r, count > 0 && r ? r->x : 0, count > 0 && r ? r->y : 0 );
}

bgc_drawing * bgc_gfx_drawing_rectangles_filled( int64_t count, bgc_irect * r ) {
    return drawing_multi( D_RECTANGLES_FILLED, count, r, count > 0 && r ? r->x : 0, count > 0 && r ? r->y : 0 );
}

#endif

#ifdef BGC_GFX_SDL_GPU

static bgc_drawing * drawing_arc( int type, int64_t x, int64_t y, int64_t radius, int64_t start_angle, int64_t end_angle ) {
    bgc_drawing * d = drawing_alloc( type, x, y );
    if ( d ) { d->radius = radius; d->start_angle = start_angle; d->end_angle = end_angle; }
    return drawing_register( d );
}

bgc_drawing * bgc_gfx_drawing_arc( int64_t x, int64_t y, int64_t radius, int64_t start_angle, int64_t end_angle ) {
    return drawing_arc( D_ARC, x, y, radius, start_angle, end_angle );
}

bgc_drawing * bgc_gfx_drawing_arc_filled( int64_t x, int64_t y, int64_t radius, int64_t start_angle, int64_t end_angle ) {
    return drawing_arc( D_ARC_FILLED, x, y, radius, start_angle, end_angle );
}

static bgc_drawing * drawing_ellipse( int type, int64_t x, int64_t y, int64_t rx, int64_t ry, int64_t degrees ) {
    bgc_drawing * d = drawing_alloc( type, x, y );
    if ( d ) { d->rx = rx; d->ry = ry; d->degrees = degrees; }
    return drawing_register( d );
}

bgc_drawing * bgc_gfx_drawing_ellipse( int64_t x, int64_t y, int64_t rx, int64_t ry, int64_t degrees ) {
    return drawing_ellipse( D_ELLIPSE, x, y, rx, ry, degrees );
}

bgc_drawing * bgc_gfx_drawing_ellipse_filled( int64_t x, int64_t y, int64_t rx, int64_t ry, int64_t degrees ) {
    return drawing_ellipse( D_ELLIPSE_FILLED, x, y, rx, ry, degrees );
}

static bgc_drawing * drawing_sector( int type, int64_t x, int64_t y, int64_t inner, int64_t outer, int64_t start_angle, int64_t end_angle ) {
    bgc_drawing * d = drawing_alloc( type, x, y );
    if ( d ) { d->inner_radius = inner; d->outer_radius = outer; d->start_angle = start_angle; d->end_angle = end_angle; }
    return drawing_register( d );
}

bgc_drawing * bgc_gfx_drawing_sector( int64_t x, int64_t y, int64_t inner, int64_t outer, int64_t start_angle, int64_t end_angle ) {
    return drawing_sector( D_SECTOR, x, y, inner, outer, start_angle, end_angle );
}

bgc_drawing * bgc_gfx_drawing_sector_filled( int64_t x, int64_t y, int64_t inner, int64_t outer, int64_t start_angle, int64_t end_angle ) {
    return drawing_sector( D_SECTOR_FILLED, x, y, inner, outer, start_angle, end_angle );
}

static bgc_drawing * drawing_triangle( int type, int64_t x1, int64_t y1, int64_t x2, int64_t y2, int64_t x3, int64_t y3 ) {
    bgc_drawing * d = drawing_alloc( type, x1, y1 );
    if ( d ) {
        d->x2 = x2 - x1; d->y2 = y2 - y1;
        d->x3 = x3 - x1; d->y3 = y3 - y1;
    }
    return drawing_register( d );
}

bgc_drawing * bgc_gfx_drawing_triangle( int64_t x1, int64_t y1, int64_t x2, int64_t y2, int64_t x3, int64_t y3 ) {
    return drawing_triangle( D_TRIANGLE, x1, y1, x2, y2, x3, y3 );
}

bgc_drawing * bgc_gfx_drawing_triangle_filled( int64_t x1, int64_t y1, int64_t x2, int64_t y2, int64_t x3, int64_t y3 ) {
    return drawing_triangle( D_TRIANGLE_FILLED, x1, y1, x2, y2, x3, y3 );
}

bgc_drawing * bgc_gfx_drawing_rectangle_round( int64_t x, int64_t y, int64_t w, int64_t h, int64_t radius ) {
    return drawing_box( D_RECTANGLE_ROUND, x, y, w, h, radius );
}

bgc_drawing * bgc_gfx_drawing_rectangle_round_filled( int64_t x, int64_t y, int64_t w, int64_t h, int64_t radius ) {
    return drawing_box( D_RECTANGLE_ROUND_FILLED, x, y, w, h, radius );
}

static bgc_drawing * drawing_poly( int type, int64_t n, float * vertices, int64_t close_loop ) {
    bgc_drawing * d = drawing_alloc( type, 0, 0 );
    if ( d ) {
        d->data_size = n;
        d->data = vertices;
        d->preallocated = 1;
        d->close_loop = close_loop;
        if ( n > 0 && vertices ) { d->x1 = ( int64_t ) vertices[0]; d->y1 = ( int64_t ) vertices[1]; }
    }
    return drawing_register( d );
}

bgc_drawing * bgc_gfx_drawing_polygon( int64_t n, float * vertices ) {
    return drawing_poly( D_POLYGON, n, vertices, 0 );
}

bgc_drawing * bgc_gfx_drawing_polygon_filled( int64_t n, float * vertices ) {
    return drawing_poly( D_POLYGON_FILLED, n, vertices, 0 );
}

bgc_drawing * bgc_gfx_drawing_polyline( int64_t n, float * vertices, int64_t close_loop ) {
    return drawing_poly( D_POLYLINE, n, vertices, close_loop );
}

#endif

/* ---- operaciones ------------------------------------------------------------------------------------------ */

void bgc_gfx_drawing_destroy( bgc_drawing * d ) {
    if ( !d ) return;

    if ( d->next ) d->next->prev = d->prev;
    if ( d->prev ) d->prev->next = d->next;
    if ( drawings == d ) drawings = d->next;

    if ( !d->preallocated ) free( d->data );
    bgc_gfx_destroy_object( d->id );
    drawing_free( d );
}

void bgc_gfx_drawing_destroy_all( void ) {
    while ( drawings ) bgc_gfx_drawing_destroy( drawings );
}

void bgc_gfx_drawing_move( bgc_drawing * d, int64_t x, int64_t y ) {
    int64_t incx, incy, i;
    if ( !d ) return;

    incx = x - d->x1;
    incy = y - d->y1;
    d->x1 = x;
    d->y1 = y;

    switch ( d->type ) {
#ifdef BGC_GFX_SDL_RENDERER
        case D_CIRCLE:                          /* con SDL_Renderer el circulo se dibuja desde una cache de puntos */
        case D_CIRCLE_FILLED:
#endif
        case D_CURVE:
#if ENABLE_MULTIDRAW
        case D_POINTS:
        case D_LINES:
#endif
            if ( d->data ) {
                bgc_point * p = ( bgc_point * ) d->data;
                for ( i = 0; i < d->data_size; i++, p++ ) { p->x += incx; p->y += incy; }
            }
            break;

#if ENABLE_MULTIDRAW
        case D_RECTANGLES:
        case D_RECTANGLES_FILLED:
            if ( d->data ) {
                bgc_irect * p = ( bgc_irect * ) d->data;
                for ( i = 0; i < d->data_size; i++, p++ ) { p->x += incx; p->y += incy; }
            }
            break;
#endif

        case D_POLYGON:
        case D_POLYGON_FILLED:
        case D_POLYLINE:
            if ( d->data ) {
                float * p = ( float * ) d->data;
                for ( i = 0; i < d->data_size; i++, p += 2 ) { p[0] += ( float ) incx; p[1] += ( float ) incy; }
            }
            break;
    }
}

void bgc_gfx_drawing_get_position( const bgc_drawing * d, int64_t * x, int64_t * y, int64_t * z ) {
    if ( !d ) return;
    if ( x ) *x = d->x1;
    if ( y ) *y = d->y1;
    if ( z ) *z = d->z;
}

void bgc_gfx_drawing_set_z( bgc_drawing * d, int64_t z ) {
    if ( d ) d->z = z;
}

void bgc_gfx_drawing_set_color( bgc_drawing * d, uint8_t r, uint8_t g, uint8_t b, uint8_t a ) {
    if ( !d ) return;
    d->color_r = r;
    d->color_g = g;
    d->color_b = b;
    d->color_a = a;
}

void bgc_gfx_drawing_set_blend_mode( bgc_drawing * d, int64_t blend_mode ) {
    if ( d ) d->blend_mode = blend_mode;
}

void bgc_gfx_drawing_set_custom_blend( bgc_drawing * d, const bgc_custom_blendmode * custom ) {
    if ( !d || !custom ) return;
    d->blend_mode = BGC_BLEND_CUSTOM;
    d->custom_blendmode = *custom;
}

float bgc_gfx_drawing_set_thickness( bgc_drawing * d, float thickness ) {
    float old;
    if ( !d ) return 1.0f;
    old = d->thickness;
    d->thickness = thickness;
    return old;
}

float bgc_gfx_drawing_get_thickness( const bgc_drawing * d ) {
    return d ? d->thickness : 1.0f;
}
