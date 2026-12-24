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

#include <bgdcore/gfx.h>
#include "gfx_priv.h"
#include <stdlib.h>
#include <string.h>

/* --------------------------------------------------------------------------- */

int64_t bgc_gfx_drawing_blend_mode = 0;
bgc_custom_blendmode bgc_gfx_drawing_custom_blendmode = { 0 };

uint8_t bgc_gfx_drawing_color_r = 255;
uint8_t bgc_gfx_drawing_color_g = 255;
uint8_t bgc_gfx_drawing_color_b = 255;
uint8_t bgc_gfx_drawing_color_a = 255;

/* con SDL_Renderer el grosor se guarda pero no afecta al dibujo (como en BGD2) */
float bgc_gfx_drawing_thickness = 1.0f;

/* --------------------------------------------------------------------------- */

#ifdef BGC_GFX_SDL_RENDERER
    #define DRAW_PREPARE_RENDERER()    bgc_blendmode blend_mode = bgc_gfx_drawing_blend_mode; \
        if ( bgc_gfx_prepare_renderer( dest, clip, 0, &blend_mode ) ) return; \
        bgc_gfx_draw_set_blend( blend_mode, &bgc_gfx_drawing_custom_blendmode ); \
        SDL_SetRenderDrawColor( bgc_gfx_gRenderer, bgc_gfx_drawing_color_r, bgc_gfx_drawing_color_g, bgc_gfx_drawing_color_b, bgc_gfx_drawing_color_a )

    #define DRAW_RELEASE_RENDERER() if ( dest ) bgc_gfx_target_screen()
#endif
#ifdef BGC_GFX_SDL_GPU
    #define DRAW_PREPARE_RENDERER()    bgc_blendmode blend_mode = bgc_gfx_drawing_blend_mode; \
        if ( bgc_gfx_prepare_renderer( dest, clip, 0, &blend_mode ) ) return; \
        bgc_gfx_draw_set_blend( blend_mode, &bgc_gfx_drawing_custom_blendmode ); \
        GPU_SetLineThickness( bgc_gfx_drawing_thickness ); \
        SDL_Color color; \
        color.r = bgc_gfx_drawing_color_r; color.g = bgc_gfx_drawing_color_g; color.b = bgc_gfx_drawing_color_b; color.a = bgc_gfx_drawing_color_a; \
        GPU_Target * target = dest ? dest->tex->target : bgc_gfx_gRenderer;

    #define DRAW_RELEASE_RENDERER()
#endif

/* --------------------------------------------------------------------------- */

void bgc_gfx_draw_set_blend(
    bgc_blendmode blend_mode,
    bgc_custom_blendmode * custom_blendmode
) {
#ifdef BGC_GFX_SDL_RENDERER
    if ( blend_mode == BGC_BLEND_DISABLED || blend_mode == BGC_BLEND_NONE ) {
        SDL_SetRenderDrawBlendMode( bgc_gfx_gRenderer, SDL_BLENDMODE_NONE );
        return;
    }

    /* La mezcla normal de las figuras mezcla tambien el canal alfa (como SDL2_GPU: color semitransparente sobre opaco deja alfa < 255);
       SDL_BLENDMODE_BLEND conserva el alfa del destino (srcA + dstA*(1-srcA)). */
    if ( blend_mode == BGC_BLEND_NORMAL ) {
        /* el renderer por software no admite modos a medida: entonces se queda el normal de SDL */
        if ( SDL_SetRenderDrawBlendMode(
                bgc_gfx_gRenderer,
                SDL_ComposeCustomBlendMode(
                    SDL_BLENDFACTOR_SRC_ALPHA, SDL_BLENDFACTOR_ONE_MINUS_SRC_ALPHA, SDL_BLENDOPERATION_ADD,
                    SDL_BLENDFACTOR_SRC_ALPHA, SDL_BLENDFACTOR_ONE_MINUS_SRC_ALPHA, SDL_BLENDOPERATION_ADD
                )
            ) == 0 ) return;
    }

    if ( SDL_SetRenderDrawBlendMode(
            bgc_gfx_gRenderer,
            bgc_gfx_blend_get_sdl2_blend_mode( blend_mode, custom_blendmode )
        ) != 0 )
        SDL_SetRenderDrawBlendMode( bgc_gfx_gRenderer, bgc_gfx_blend_get_sdl2_fallback( blend_mode ) );
#endif

#ifdef BGC_GFX_SDL_GPU
    int custom;
    GPU_BlendPresetEnum b;

    if ( blend_mode == BGC_BLEND_DISABLED || blend_mode == BGC_BLEND_NONE ) {
        GPU_SetShapeBlending( GPU_FALSE );
        return;
    }

    GPU_SetShapeBlending( GPU_TRUE );

    b = bgc_gfx_blend_get_gpu_blend_mode(
        blend_mode,
        custom_blendmode,
        &custom
    );

    if ( custom ) {
        if ( blend_mode == BGC_BLEND_CUSTOM && custom_blendmode ) {
            GPU_SetShapeBlendFunction(
                custom_blendmode->src_rgb,
                custom_blendmode->dst_rgb,
                custom_blendmode->src_alpha,
                custom_blendmode->dst_alpha
            );
            GPU_SetShapeBlendEquation(
                custom_blendmode->eq_rgb,
                custom_blendmode->eq_alpha
            );
        } else if ( blend_mode == BGC_BLEND_ALPHA_MASK ) {
            GPU_SetShapeBlendFunction(
                GPU_FUNC_ZERO,
                GPU_FUNC_ONE,
                GPU_FUNC_ZERO,
                GPU_FUNC_ONE_MINUS_SRC_ALPHA
            );
            GPU_SetShapeBlendEquation( GPU_EQ_ADD, GPU_EQ_ADD );
        } else if ( blend_mode == BGC_BLEND_SUBTRACT ) {
            GPU_SetShapeBlendFunction( GPU_FUNC_SRC_ALPHA, GPU_FUNC_ONE, GPU_FUNC_ZERO, GPU_FUNC_ONE );
            GPU_SetShapeBlendEquation( GPU_EQ_REVERSE_SUBTRACT, GPU_EQ_ADD );
        }

        return;
    }

    GPU_SetShapeBlendMode( b );
#endif
}

/* --------------------------------------------------------------------------- */
/*
 *  FUNCTION : bgc_gfx_draw_point
 *
 *  Draw a point
 *
 *  PARAMS :
 *      dest            Destination bitmap or NULL for screen
 *      clip            Clipping region or NULL for the whole screen
 *      x, y            Coordinates of the point
 *
 *  RETURN VALUE :
 *      None
 *
 */

void bgc_gfx_draw_point( bgc_graph * dest, bgc_region * clip, int64_t x, int64_t y ) {

#ifdef BGC_GFX_SDL_RENDERER
    /* Color opaco sobre un grafico: se escribe en su RAM, como put_pixel (la textura se sube al usarla).
       Por el renderer, cada punto cambia dos veces de destino y vacia la cola: con muchos puntos es carisimo. */
    if ( dest && bgc_gfx_drawing_color_a == 255 &&
         ( bgc_gfx_drawing_blend_mode == BGC_BLEND_NORMAL || bgc_gfx_drawing_blend_mode == BGC_BLEND_NONE || bgc_gfx_drawing_blend_mode == BGC_BLEND_DISABLED ) ) {
        if ( bgc_gfx_create_image_for_graph( dest ) ) return;
        if ( x < 0 || y < 0 || x >= ( int64_t ) dest->width || y >= ( int64_t ) dest->height ) return;
        if ( clip && ( x < clip->x || y < clip->y || x > clip->x2 || y > clip->y2 ) ) return;
        bgc_gfx_bitmap_update_surface( dest );
        if ( !dest->surface ) return;
        *( uint32_t * ) ( ( uint8_t * ) dest->surface->pixels + y * dest->surface->pitch + x * 4 ) =
            SDL_MapRGBA( bgc_gfx_gPixelFormat, bgc_gfx_drawing_color_r, bgc_gfx_drawing_color_g, bgc_gfx_drawing_color_b, 255 );
        dest->texture_must_update = 1;
        return;
    }
#endif

    DRAW_PREPARE_RENDERER();

#ifdef BGC_GFX_SDL_RENDERER
    SDL_RenderDrawPoint( bgc_gfx_gRenderer, x, y );
#endif
#ifdef BGC_GFX_SDL_GPU
    GPU_Pixel( target, ( float ) x, ( float ) y, color );
#endif

    DRAW_RELEASE_RENDERER();

}

/* --------------------------------------------------------------------------- */
/*
 *  FUNCTION : bgc_gfx_draw_line
 *
 *  Draw a line
 *
 *  PARAMS :
 *      dest            Destination bitmap or NULL for screen
 *      clip            Clipping region or NULL for the whole screen
 *      x, y            Coordinates of the first point
 *      x2, y2          Coordinates of the second point
 *
 *  RETURN VALUE :
 *      None
 *
 */

#ifdef BGC_GFX_SDL_GPU
/* GPU_Line goes from pixel centre to pixel centre (it adds the half pixel itself), so its end pixels are only half covered
 * and whether they are lit depends on the driver: a line from 10 to 30 left pixel 30 unlit. The segment is moved so that
 * both ends fall between pixels: it starts half a pixel before (x1, y1) and ends half a pixel past (x2, y2) if it is the
 * last one, or half a pixel before if another segment starts there (the shared pixel is painted once). */
static void gpu_segment( GPU_Target * target, int64_t x1, int64_t y1, int64_t x2, int64_t y2, int last, SDL_Color color ) {
    float dx = ( float )( x2 - x1 ), dy = ( float )( y2 - y1 ), ax = dx < 0 ? -dx : dx, ay = dy < 0 ? -dy : dy;
    float major = ax > ay ? ax : ay;
    if ( major == 0.0f ) {
        if ( last ) GPU_RectangleFilled( target, ( float ) x1, ( float ) y1, ( float ) x1 + 1.0f, ( float ) y1 + 1.0f, color );
        return;
    }
    major = 0.5f / major;          /* half a pixel along the longer axis: no square root */
    dx *= major;
    dy *= major;
    GPU_Line( target, x1 - dx, y1 - dy, last ? x2 + dx : x2 - dx, last ? y2 + dy : y2 - dy, color );
}
#endif

void bgc_gfx_draw_line( bgc_graph * dest, bgc_region * clip, int64_t x, int64_t y, int64_t x2, int64_t y2 ) {

    DRAW_PREPARE_RENDERER();

#ifdef BGC_GFX_SDL_RENDERER
    SDL_RenderDrawLine( bgc_gfx_gRenderer, x, y, x2, y2 );
#endif
#ifdef BGC_GFX_SDL_GPU
    gpu_segment( target, x, y, x2, y2, 1, color );
#endif

    DRAW_RELEASE_RENDERER();

}

/* --------------------------------------------------------------------------- */
/*
 *  FUNCTION : bgc_gfx_draw_rectangle
 *
 *  Draw a rectangle (non-filled)
 *
 *  PARAMS :
 *      dest            Destination bitmap or NULL for screen
 *      clip            Clipping region or NULL for the whole screen
 *      x, y            Coordinates of the top-left pixel
 *      w               Width in pixels
 *      h               Height in pixels
 *
 *  RETURN VALUE :
 *      None
 *
 */

void bgc_gfx_draw_rectangle( bgc_graph * dest, bgc_region * clip, int64_t x, int64_t y, int64_t w, int64_t h ) {

    DRAW_PREPARE_RENDERER();

#ifdef BGC_GFX_SDL_RENDERER
    SDL_Rect rectangle;

    rectangle.x = x;
    rectangle.y = y;
    rectangle.w = w;
    rectangle.h = h;

    SDL_RenderDrawRect( bgc_gfx_gRenderer, &rectangle );
#endif
#ifdef BGC_GFX_SDL_GPU
    GPU_Rectangle( target, x, y, x + w, y + h, color );
#endif

    DRAW_RELEASE_RENDERER();

}

/* --------------------------------------------------------------------------- */
/*
 *  FUNCTION : bgc_gfx_draw_rectangle_filled
 *
 *  Draw a filled rectangle
 *
 *  PARAMS :
 *      dest            Destination bitmap or NULL for screen
 *      clip            Clipping region or NULL for the whole screen
 *      x, y            Coordinates of the top-left pixel
 *      w               Width in pixels
 *      h               Height in pixels
 *
 *  RETURN VALUE :
 *      None
 *
 */

void bgc_gfx_draw_rectangle_filled( bgc_graph * dest, bgc_region * clip, int64_t x, int64_t y, int64_t w, int64_t h ) {

    DRAW_PREPARE_RENDERER();

#ifdef BGC_GFX_SDL_RENDERER
    SDL_Rect rectangle;

    rectangle.x = x;
    rectangle.y = y;
    rectangle.w = w;
    rectangle.h = h;

    SDL_RenderFillRect( bgc_gfx_gRenderer, &rectangle );
#endif
#ifdef BGC_GFX_SDL_GPU
    GPU_RectangleFilled( target, x, y, x + w, y + h, color );
#endif

    DRAW_RELEASE_RENDERER();

}

/* --------------------------------------------------------------------------- */
/*
 *  FUNCTION : bgc_gfx_draw_lines
 *
 *  Draw multiple line
 *
 *  PARAMS :
 *      dest            Destination bitmap or NULL for screen
 *      clip            Clipping region or NULL for the whole screen
 *      count           Number of points
 *      points          Pointer to SDL_Point with points
 *
 *  RETURN VALUE :
 *      None
 *
 */

void bgc_gfx_draw_lines( bgc_graph * dest, bgc_region * clip, int64_t count, bgc_point * points ) {

    DRAW_PREPARE_RENDERER();

#ifdef BGC_GFX_SDL_RENDERER
    SDL_RenderDrawLines( bgc_gfx_gRenderer, ( const SDL_Point * ) points, count );
#endif
#ifdef BGC_GFX_SDL_GPU
    for ( int64_t n = 0; n + 1 < count; n++ )
        gpu_segment( target, points[n].x, points[n].y, points[n + 1].x, points[n + 1].y, n + 2 == count, color );
#endif

    DRAW_RELEASE_RENDERER();

}

#if defined(ENABLE_MULTIDRAW) || defined(BGC_GFX_SDL_RENDERER)
/* --------------------------------------------------------------------------- */
/*
 *  FUNCTION : bgc_gfx_draw_points
 *
 *  Draw multiple points
 *
 *  PARAMS :
 *      dest            Destination bitmap or NULL for screen
 *      clip            Clipping region or NULL for the whole screen
 *      count           Number of points
 *      points          Pointer to SDL_Point with points
 *
 *  RETURN VALUE :
 *      None
 *
 */

void bgc_gfx_draw_points( bgc_graph * dest, bgc_region * clip, int64_t count, bgc_point * points ) {

    DRAW_PREPARE_RENDERER();

#ifdef BGC_GFX_SDL_RENDERER
    SDL_RenderDrawPoints( bgc_gfx_gRenderer, ( const SDL_Point * ) points, count );
#endif
#ifdef BGC_GFX_SDL_GPU
    while( count-- ) {
        GPU_Pixel( target, ( float ) points->x, ( float ) points->y, color );
        points++;
    }
#endif

    DRAW_RELEASE_RENDERER();

}

/* --------------------------------------------------------------------------- */
/*
 *  FUNCTION : bgc_gfx_draw_rectangles
 *
 *  Draw multiple rectangles (non-filled)
 *
 *  PARAMS :
 *      dest            Destination bitmap or NULL for screen
 *      clip            Clipping region or NULL for the whole screen
 *      count           Number of rects
 *      rects           Pointer to SDL_Rect with rects
 *
 *  RETURN VALUE :
 *      None
 *
 */

void bgc_gfx_draw_rectangles( bgc_graph * dest, bgc_region * clip, int64_t count, bgc_irect * rects ) {

    DRAW_PREPARE_RENDERER();

#ifdef BGC_GFX_SDL_RENDERER
    SDL_RenderDrawRects( bgc_gfx_gRenderer, ( const SDL_Rect * ) rects, count );
#endif
#ifdef BGC_GFX_SDL_GPU
    while( count-- ) {
        GPU_Rectangle( target, rects->x, rects->y, rects->x + rects->w, rects->y + rects->h, color );
        rects++;
    }
#endif

    DRAW_RELEASE_RENDERER();

}

/* --------------------------------------------------------------------------- */
/*
 *  FUNCTION : bgc_gfx_draw_rectangles_filled
 *
 *  Draw multiple filled rectangles
 *
 *  PARAMS :
 *      dest            Destination bitmap or NULL for screen
 *      clip            Clipping region or NULL for the whole screen
 *      count           Number of rects
 *      rects           Pointer to SDL_Rect with rects
 *
 *  RETURN VALUE :
 *      None
 *
 */

void bgc_gfx_draw_rectangles_filled( bgc_graph * dest, bgc_region * clip, int64_t count, bgc_irect * rects ) {

    DRAW_PREPARE_RENDERER();

#ifdef BGC_GFX_SDL_RENDERER
    SDL_RenderFillRects( bgc_gfx_gRenderer, ( const SDL_Rect * ) rects, count );
#endif
#ifdef BGC_GFX_SDL_GPU
    while( count-- ) {
        GPU_RectangleFilled( target, rects->x, rects->y, rects->x + rects->w, rects->y + rects->h, color );
        rects++;
    }
#endif

    DRAW_RELEASE_RENDERER();

}
#endif
/* --------------------------------------------------------------------------- */

#define setPoint(_x,_y) { \
    points[count].x = _x; \
    points[count++].y = _y; \
}

/* --------------------------------------------------------------------------- */
/*
 *  FUNCTION : bgc_gfx_draw_circle
 *
 *  Draw a circle
 *
 *  PARAMS :
 *      dest            Destination bitmap or NULL for screen
 *      clip            Clipping region or NULL for the whole screen
 *      x, y            Coordinates of the center
 *      r               Radius, in pixels
 *
 *  RETURN VALUE :
 *      None
 *
 */

void bgc_gfx_draw_circle( bgc_graph * dest, bgc_region * clip, int64_t x, int64_t y, int64_t r, int64_t * cache_size, void ** cache ) {

#ifdef BGC_GFX_SDL_RENDERER
    SDL_Point * points;
    int free_on_exit = 1;
    int64_t count = 0;

    if ( !cache || !*cache ) {
        int64_t cx = 0, cy = r;
        int64_t df = 1 - r, de = 3, dse = -2 * r + 5;

        if ( r < 0 ) return;

        points = malloc( sizeof( SDL_Point ) * ( r * 8 + 8 ) );      /* con r = 0 tambien se escriben puntos */

        if ( !points ) return;

        do {
            setPoint( x - cx, y - cy );
            if ( cx ) setPoint( x + cx, y - cy );

            if ( cy ) {
                setPoint( x - cx, y + cy );
                if ( cx ) setPoint( x + cx, y + cy );
            }

            if ( cx != cy ) {
                setPoint( x - cy, y - cx );
                if ( cy ) setPoint( x + cy, y - cx );
            }

            if ( cx && cy != cx ) {
                setPoint( x - cy, y + cx );
                if ( cy ) setPoint( x + cy, y + cx );
            }

            cx++ ;
            if ( df < 0 ) df += de, de += 2, dse += 2 ;
            else df += dse, de += 2, dse += 4, cy-- ;
        } while ( cx <= cy ) ;

        if ( cache ) {
            * cache = points;
            if ( cache_size ) * cache_size = count;
            free_on_exit = 0;
        }

    } else {
        points = ( SDL_Point * ) * cache;
        count = * cache_size;
        free_on_exit = 0;
    }

    bgc_gfx_draw_points( dest, clip, count, ( bgc_point * ) points );

    if ( free_on_exit ) free( points );
#endif
#ifdef BGC_GFX_SDL_GPU
    DRAW_PREPARE_RENDERER();

    GPU_Circle( target, ( float ) x, ( float ) y, ( float ) r, color);

    DRAW_RELEASE_RENDERER();
#endif
}

/* --------------------------------------------------------------------------- */

#ifdef BGC_GFX_SDL_RENDERER
/* Tramos horizontales: cada pareja de puntos es (izquierda, derecha) de una fila. Se dibujan sueltos: unidos en una
   polilinea, las uniones cruzan la figura y con transparencia se ven (se pinta dos veces). */
static void draw_spans( bgc_graph * dest, bgc_region * clip, int64_t count, const SDL_Point * points ) {
    SDL_Rect rects[ 256 ];
    int n = 0;

    DRAW_PREPARE_RENDERER();

    for ( int64_t i = 0; i + 1 < count; i += 2 ) {
        rects[ n ].x = points[ i ].x;
        rects[ n ].y = points[ i ].y;
        rects[ n ].w = points[ i + 1 ].x - points[ i ].x + 1;
        rects[ n ].h = 1;
        if ( ++n == 256 ) SDL_RenderFillRects( bgc_gfx_gRenderer, rects, n ), n = 0;
    }
    if ( n ) SDL_RenderFillRects( bgc_gfx_gRenderer, rects, n );

    DRAW_RELEASE_RENDERER();
}
#endif

#ifdef BGC_GFX_SDL_RENDERER
static int _sort_circle_points(const void * a, const void * b ) {

    SDL_Point * _a = ( SDL_Point *) a;
    SDL_Point * _b = ( SDL_Point *) b;

    if ( _a->y != _b->y ) return _a->y - _b->y;
    if ( _a->x != _b->x ) {
        if ( _a->y & 1 ) return _b->x - _a->x;
        return _a->x - _b->x;
    }
    return 0;

}
#endif

/* --------------------------------------------------------------------------- */
/*
 *  FUNCTION : bgc_gfx_draw_circle_filled
 *
 *  Draw a filled circle
 *
 *  PARAMS :
 *      dest            Destination bitmap or NULL for screen
 *      clip            Clipping region or NULL for the whole screen
 *      x, y            Coordinates of the center
 *      r               Radius, in pixels
 *
 *  RETURN VALUE :
 *      None
 *
 */

void bgc_gfx_draw_circle_filled( bgc_graph * dest, bgc_region * clip, int64_t x, int64_t y, int64_t r, int64_t * cache_size, void ** cache ) {
#ifdef BGC_GFX_SDL_RENDERER
    SDL_Point * points;
    int free_on_exit = 1;
    int64_t count = 0;

    if ( !cache || !*cache ) {
        int64_t cx = 0, cy = r;
        int64_t df = 1 - r, de = 3, dse = -2 * r + 5;

        if ( r < 0 ) return;

        points = malloc( sizeof( SDL_Point ) * ( r * 8 + 8 ) );      /* con r = 0 tambien se escriben puntos */

        if ( !points ) return;

        do {
            if ( cx != cy ) {
                setPoint(x - cy, y - cx);
                setPoint(x - cy + cy * 2, y - cx);
                if ( cx ) {
                    setPoint(x - cy, y + cx);
                    setPoint(x - cy + cy * 2, y + cx);
                }
            }
            if ( df < 0 ) {
                df += de, de += 2, dse += 2 ;
            } else {
                df += dse, de += 2, dse += 4;
                setPoint(x - cx, y - cy);
                setPoint(x - cx + cx * 2, y - cy);
                if ( cy ) {
                    setPoint(x - cx, y + cy);
                    setPoint(x - cx + cx *2, y + cy);
                }
                cy-- ;
            }
            cx++ ;
        }
        while ( cx <= cy ) ;

        if ( cache ) {
            * cache = points;
            if ( cache_size ) * cache_size = count;
            free_on_exit = 0;
        }

    } else {
        points = ( SDL_Point * ) * cache;
        count = * cache_size;
        free_on_exit = 0;
    }

    draw_spans( dest, clip, count, points );

    if ( free_on_exit ) free( points );
#endif
#ifdef BGC_GFX_SDL_GPU
    DRAW_PREPARE_RENDERER();

    GPU_CircleFilled( target, ( float ) x, ( float ) y, ( float ) r, color);

    DRAW_RELEASE_RENDERER();
#endif
}

/* --------------------------------------------------------------------------- */
/*
 *  FUNCTION : bgc_gfx_draw_bezier
 *
 *  Draw a bezier curve
 *
 *  PARAMS :
 *      dest            Destination bitmap or NULL for screen
 *      clip            Clipping region or NULL for the whole screen
 *      params          Pointer to an integer array with the parameters:
 *
 *          x1, y1
 *          x2, y2
 *          x3, y3
 *          x4, y4      Curve points
 *          level       Curve smoothness (1 to 15, 15 is more)
 *
 *  RETURN VALUE :
 *      None
 *
 */

void bgc_gfx_draw_bezier( bgc_graph * dest, bgc_region * clip, int64_t x1, int64_t y1, int64_t x2, int64_t y2, int64_t x3, int64_t y3, int64_t x4, int64_t y4, int64_t level, int64_t * cache_size, void ** cache ) {

    SDL_Point * points;
    int free_on_exit = 1;
    int64_t count = 0;

    if ( !cache || !*cache ) {
        double x = ( double ) x1, y = ( double ) y1;
        double xp = x, yp = y;
        double delta;
        double dx, d2x, d3x;
        double dy, d2y, d3y;
        double a, b, c;
        int64_t i;
        int64_t n = 1;

        /* Compute number of iterations */

        if ( level < 1 ) level = 1;
        if ( level >= 15 ) level = 15;
        while ( level-- > 0 ) n *= 2;
        delta = 1.0f / ( double ) n;

        /* Compute finite differences */
        /* a, b, c are the coefficient of the polynom in target defining the parametric curve */
        /* The computation is done independently for x and y */

        a = ( double )( -x1 + 3 * x2 - 3 * x3 + x4 );
        b = ( double )( 3 * x1 - 6 * x2 + 3 * x3 );
        c = ( double )( -3 * x1 + 3 * x2 );

        d3x = 6 * a * delta * delta * delta;
        d2x = d3x + 2 * b * delta * delta;
        dx = a * delta * delta * delta + b * delta * delta + c * delta;

        a = ( double )( -y1 + 3 * y2 - 3 * y3 + y4 );
        b = ( double )( 3 * y1 - 6 * y2 + 3 * y3 );
        c = ( double )( -3 * y1 + 3 * y2 );

        d3y = 6 * a * delta * delta * delta;
        d2y = d3y + 2 * b * delta * delta;
        dy = a * delta * delta * delta + b * delta * delta + c * delta;

        points = malloc( sizeof( SDL_Point ) * ( n + 1 ) /* * 2 */ );
        if ( !points ) return;

        for ( i = 0; i < n; i++ ) {
            x += dx;
            dx += d2x;
            d2x += d3x;
            y += dy;
            dy += d2y;
            d2y += d3y;
            if (( int64_t )( xp ) != ( int64_t )( x ) || ( int64_t )( yp ) != ( int64_t )( y ) ) {
                if ( count == 0 ) setPoint( ( int64_t ) xp, ( int64_t ) yp );
                setPoint( ( int64_t ) x, ( int64_t ) y );
            }
            xp = x;
            yp = y;
        }

        if ( cache ) {
            * cache = points;
            if ( cache_size ) * cache_size = count;
            free_on_exit = 0;
        }

    } else {
        points = ( SDL_Point * ) * cache;
        count = * cache_size;
        free_on_exit = 0;
    }

    bgc_gfx_draw_lines( dest, clip, count, ( bgc_point * ) points );

    if ( free_on_exit ) free( points );

}

/* --------------------------------------------------------------------------- */

#ifdef BGC_GFX_SDL_GPU

/* --------------------------------------------------------------------------- */
/*
 *  FUNCTION : bgc_gfx_draw_arc
 *
 *  Draw a arc
 *
 *  PARAMS :
 *      dest            Destination bitmap or NULL for screen
 *      clip            Clipping region or NULL for the whole screen
 *      x, y            Coordinates of the top-left pixel
 *      r               Radius
 *      start_angle     Start angle
 *      end_angle       End angle
 *
 *  RETURN VALUE :
 *      None
 *
 */

void bgc_gfx_draw_arc( bgc_graph * dest, bgc_region * clip, int64_t x, int64_t y, int64_t r, int64_t start_angle, int64_t end_angle ) {

    DRAW_PREPARE_RENDERER();

    GPU_Arc( target, ( float ) x, ( float ) y, ( float ) r, start_angle / 1000.0, end_angle / 1000.0, color );

    DRAW_RELEASE_RENDERER();

}

/* --------------------------------------------------------------------------- */
/*
 *  FUNCTION : bgc_gfx_draw_arc_filled
 *
 *  Draw a filled arc
 *
 *  PARAMS :
 *      dest            Destination bitmap or NULL for screen
 *      clip            Clipping region or NULL for the whole screen
 *      x, y            Coordinates of the top-left pixel
 *      r               Radius
 *      start_angle     Start angle
 *      end_angle       End angle
 *
 *  RETURN VALUE :
 *      None
 *
 */

void bgc_gfx_draw_arc_filled( bgc_graph * dest, bgc_region * clip, int64_t x, int64_t y, int64_t r, int64_t start_angle, int64_t end_angle ) {

    DRAW_PREPARE_RENDERER();

    GPU_ArcFilled( target, ( float ) x, ( float ) y, ( float ) r, start_angle / 1000.0, end_angle / 1000.0, color );

    DRAW_RELEASE_RENDERER();

}

/* --------------------------------------------------------------------------- */
/*
 *  FUNCTION : bgc_gfx_draw_ellipse
 *
 *  Draw a ellipse
 *
 *  PARAMS :
 *      dest            Destination bitmap or NULL for screen
 *      clip            Clipping region or NULL for the whole screen
 *      x, y            Coordinates of the top-left pixel
 *      rx              X radius of ellipse
 *      ry              Y radius of ellipse
 *      degrees         The angle to rotate the ellipse
 *
 *  RETURN VALUE :
 *      None
 *
 */

void bgc_gfx_draw_ellipse( bgc_graph * dest, bgc_region * clip, int64_t x, int64_t y, int64_t rx, int64_t ry, int64_t degrees ) {

    DRAW_PREPARE_RENDERER();

    GPU_Ellipse( target, ( float ) x, ( float ) y, ( float ) rx, ( float ) ry, ( float ) degrees, color );

    DRAW_RELEASE_RENDERER();

}

/* --------------------------------------------------------------------------- */
/*
 *  FUNCTION : bgc_gfx_draw_ellipse_filled
 *
 *  Draw a filled ellipse
 *
 *  PARAMS :
 *      dest            Destination bitmap or NULL for screen
 *      clip            Clipping region or NULL for the whole screen
 *      x, y            Coordinates of the top-left pixel
 *      rx              X radius of ellipse
 *      ry              Y radius of ellipse
 *      degrees         The angle to rotate the ellipse
 *
 *  RETURN VALUE :
 *      None
 *
 */

void bgc_gfx_draw_ellipse_filled( bgc_graph * dest, bgc_region * clip, int64_t x, int64_t y, int64_t rx, int64_t ry, int64_t degrees ) {

    DRAW_PREPARE_RENDERER();

    GPU_EllipseFilled( target, ( float ) x, ( float ) y, ( float ) rx, ( float ) ry, ( float ) degrees, color );

    DRAW_RELEASE_RENDERER();

}

/* --------------------------------------------------------------------------- */
/*
 *  FUNCTION : bgc_gfx_draw_sector
 *
 *  Draw a sector
 *
 *  PARAMS :
 *      dest            Destination bitmap or NULL for screen
 *      clip            Clipping region or NULL for the whole screen
 *      x, y            Coordinates of the top-left pixel
 *      inner_radius    The inner radius of the ring
 *      outer_radius    The outer radius of the ring
 *      start_angle     The angle to start from, in degrees.  Measured clockwise from the positive x-axis.
 *      end_angle       The angle to end at, in degrees.  Measured clockwise from the positive x-axis.
 *
 *  RETURN VALUE :
 *      None
 *
 */

void bgc_gfx_draw_sector( bgc_graph * dest, bgc_region * clip, int64_t x, int64_t y, int64_t inner_radius, int64_t outer_radius, int64_t start_angle, int64_t end_angle ) {

    DRAW_PREPARE_RENDERER();

    GPU_Sector( target, ( float ) x, ( float ) y, ( float ) inner_radius, ( float ) outer_radius, start_angle / 1000.0, end_angle / 1000.0, color );

    DRAW_RELEASE_RENDERER();

}

/* --------------------------------------------------------------------------- */
/*
 *  FUNCTION : bgc_gfx_draw_sector_filled
 *
 *  Draw a filled sector
 *
 *  PARAMS :
 *      dest            Destination bitmap or NULL for screen
 *      clip            Clipping region or NULL for the whole screen
 *      x, y            Coordinates of the top-left pixel
 *      inner_radius    The inner radius of the ring
 *      outer_radius    The outer radius of the ring
 *      start_angle     The angle to start from, in degrees.  Measured clockwise from the positive x-axis.
 *      end_angle       The angle to end at, in degrees.  Measured clockwise from the positive x-axis.
 *
 *  RETURN VALUE :
 *      None
 *
 */

void bgc_gfx_draw_sector_filled( bgc_graph * dest, bgc_region * clip, int64_t x, int64_t y, int64_t inner_radius, int64_t outer_radius, int64_t start_angle, int64_t end_angle ) {

    DRAW_PREPARE_RENDERER();

    GPU_SectorFilled( target, ( float ) x, ( float ) y, ( float ) inner_radius, ( float ) outer_radius, start_angle / 1000.0, end_angle / 1000.0, color );

    DRAW_RELEASE_RENDERER();

}

/* --------------------------------------------------------------------------- */
/*
 *  FUNCTION : bgc_gfx_draw_triangle
 *
 *  Draw a triangle
 *
 *  PARAMS :
 *      dest            Destination bitmap or NULL for screen
 *      clip            Clipping region or NULL for the whole screen
 *      x, y            Coordinates of the top-left pixel
 *      inner_radius    The inner radius of the ring
 *      outer_radius    The outer radius of the ring
 *      start_angle     The angle to start from, in degrees.  Measured clockwise from the positive x-axis.
 *      end_angle       The angle to end at, in degrees.  Measured clockwise from the positive x-axis.
 *
 *  RETURN VALUE :
 *      None
 *
 */

void bgc_gfx_draw_triangle( bgc_graph * dest, bgc_region * clip, int64_t x, int64_t y, int64_t x2, int64_t y2, int64_t x3, int64_t y3 ) {

    DRAW_PREPARE_RENDERER();

    /* GPU_Tri draws hardware lines and, unlike GPU_Line, does not add the half pixel: without it they run between pixels */
    GPU_Tri( target, x + 0.5f, y + 0.5f, x2 + 0.5f, y2 + 0.5f, x3 + 0.5f, y3 + 0.5f, color );

    DRAW_RELEASE_RENDERER();

}

/* --------------------------------------------------------------------------- */
/*
 *  FUNCTION : bgc_gfx_draw_triangle_filled
 *
 *  Draw a filled triangle
 *
 *  PARAMS :
 *      dest            Destination bitmap or NULL for screen
 *      clip            Clipping region or NULL for the whole screen
 *      x, y            Coordinates of the top-left pixel
 *      inner_radius    The inner radius of the ring
 *      outer_radius    The outer radius of the ring
 *      start_angle     The angle to start from, in degrees.  Measured clockwise from the positive x-axis.
 *      end_angle       The angle to end at, in degrees.  Measured clockwise from the positive x-axis.
 *
 *  RETURN VALUE :
 *      None
 *
 */

void bgc_gfx_draw_triangle_filled( bgc_graph * dest, bgc_region * clip, int64_t x, int64_t y, int64_t x2, int64_t y2, int64_t x3, int64_t y3 ) {

    DRAW_PREPARE_RENDERER();

    /* same half pixel as the outline, or a gap is left between the two */
    GPU_TriFilled( target, x + 0.5f, y + 0.5f, x2 + 0.5f, y2 + 0.5f, x3 + 0.5f, y3 + 0.5f, color );

    DRAW_RELEASE_RENDERER();

}

/* --------------------------------------------------------------------------- */
/*
 *  FUNCTION : bgc_gfx_draw_rectangle_round
 *
 *  Draw a rectangle_round (non-filled)
 *
 *  PARAMS :
 *      dest            Destination bitmap or NULL for screen
 *      clip            Clipping region or NULL for the whole screen
 *      x, y            Coordinates of the top-left pixel
 *      w               Width in pixels
 *      h               Height in pixels
 *      r               The radius of the corners
 *
 *  RETURN VALUE :
 *      None
 *
 */

void bgc_gfx_draw_rectangle_round( bgc_graph * dest, bgc_region * clip, int64_t x, int64_t y, int64_t w, int64_t h, int64_t r ) {

    DRAW_PREPARE_RENDERER();

    GPU_RectangleRound( target, x, y, x + w, y + h, r, color );

    DRAW_RELEASE_RENDERER();

}

/* --------------------------------------------------------------------------- */
/*
 *  FUNCTION : bgc_gfx_draw_rectangle_round_filled
 *
 *  Draw a filled rectangle_round
 *
 *  PARAMS :
 *      dest            Destination bitmap or NULL for screen
 *      clip            Clipping region or NULL for the whole screen
 *      x, y            Coordinates of the top-left pixel
 *      w               Width in pixels
 *      h               Height in pixels
 *      r               The radius of the corners
 *
 *  RETURN VALUE :
 *      None
 *
 */

void bgc_gfx_draw_rectangle_round_filled( bgc_graph * dest, bgc_region * clip, int64_t x, int64_t y, int64_t w, int64_t h, int64_t r ) {

    DRAW_PREPARE_RENDERER();

    GPU_RectangleRoundFilled( target, x, y, x + w, y + h, r, color );

    DRAW_RELEASE_RENDERER();

}

/* --------------------------------------------------------------------------- */
/*
 *  FUNCTION : bgc_gfx_draw_polygon
 *
 *  Draw a polygon (non-filled)
 *
 *  PARAMS :
 *      dest            Destination bitmap or NULL for screen
 *      clip            Clipping region or NULL for the whole screen
 *      num_vertices    Number of vertices (x and y pairs)
 *      vertices        An array of vertex positions stored as interlaced x and y coords, e.g. {x1, y1, x2, y2, ...} *
 *
 *  RETURN VALUE :
 *      None
 *
 */

void bgc_gfx_draw_polygon( bgc_graph * dest, bgc_region * clip, int nun_vertices, float * vertices ) {

    DRAW_PREPARE_RENDERER();

    GPU_Polygon( target, nun_vertices, vertices, color );

    DRAW_RELEASE_RENDERER();

}

/* --------------------------------------------------------------------------- */
/*
 *  FUNCTION : bgc_gfx_draw_polygon_filled
 *
 *  Draw a filled polygon
 *
 *  PARAMS :
 *      dest            Destination bitmap or NULL for screen
 *      clip            Clipping region or NULL for the whole screen
 *      num_vertices    Number of vertices (x and y pairs)
 *      vertices        An array of vertex positions stored as interlaced x and y coords, e.g. {x1, y1, x2, y2, ...} *
 *  RETURN VALUE :
 *      None
 *
 */

void bgc_gfx_draw_polygon_filled( bgc_graph * dest, bgc_region * clip, int nun_vertices, float * vertices ) {

    DRAW_PREPARE_RENDERER();

    GPU_PolygonFilled( target, nun_vertices, vertices, color );

    DRAW_RELEASE_RENDERER();

}

/* --------------------------------------------------------------------------- */
/*
 *  FUNCTION : bgc_gfx_draw_polyline
 *
 *  Draw a polyline shape
 *
 *  PARAMS :
 *      dest            Destination bitmap or NULL for screen
 *      clip            Clipping region or NULL for the whole screen
 *      num_vertices    Number of vertices (x and y pairs)
 *      vertices        An array of vertex positions stored as interlaced x and y coords, e.g. {x1, y1, x2, y2, ...}
 *      close_loop      Make a closed polygon by drawing a line at the end back to the start point
 *
 *  RETURN VALUE :
 *      None
 *
 */

void bgc_gfx_draw_polyline( bgc_graph * dest, bgc_region * clip, int nun_vertices, float * vertices, int close_loop ) {

    DRAW_PREPARE_RENDERER();

    GPU_Polyline( target, nun_vertices, vertices, color, close_loop );

    DRAW_RELEASE_RENDERER();

}

/* --------------------------------------------------------------------------- */

#endif
