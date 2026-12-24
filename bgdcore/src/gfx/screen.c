#include <bgdcore/gfx.h>
#include "gfx_priv.h"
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




/* --------------------------------------------------------------------------- */

#if 0
/* Disabled: reduced a window capture to the logical size on the CPU, for renderers without render
 * targets. The logical-size texture is read directly now. */
/* The capture has the size of the window, with the game scaled into the viewport (bars or overscan included):
 * gives it back at the logical size of the screen. Both surfaces are 32 bits. Takes ownership of src. */
static SDL_Surface * capture_to_logical_size( SDL_Surface * src ) {
    int w = bgc_gfx_scr_width, h = bgc_gfx_scr_height, x, y;

    if ( !src || bgc_gfx_renderer_width < 1 || bgc_gfx_renderer_height < 1 ) return src;
    if ( src->w == w && src->h == h && bgc_gfx_renderer_offset_x == 0.0 && bgc_gfx_renderer_offset_y == 0.0 &&
         bgc_gfx_renderer_scaled_width == w && bgc_gfx_renderer_scaled_height == h ) return src;

    SDL_Surface * dst = SDL_CreateRGBSurfaceWithFormat( 0, w, h, 32, src->format->format );
    if ( !dst ) {
        SDL_FreeSurface( src );
        return NULL;
    }
    SDL_FillRect( dst, NULL, SDL_MapRGB( dst->format, 0, 0, 0 ) );

    /* capture pixels per window unit, and window units per logical pixel */
    double px = ( double ) src->w / bgc_gfx_renderer_width, py = ( double ) src->h / bgc_gfx_renderer_height;
    double sx = bgc_gfx_renderer_scaled_width / w, sy = bgc_gfx_renderer_scaled_height / h;

    for ( y = 0; y < h; y++ ) {
        int from_y = ( int ) floor( ( bgc_gfx_renderer_offset_y + ( y + 0.5 ) * sy ) * py );
        if ( from_y < 0 || from_y >= src->h ) continue;          /* cut off by overscan */
        Uint32 * in = ( Uint32 * )( ( Uint8 * ) src->pixels + from_y * src->pitch );
        Uint32 * out = ( Uint32 * )( ( Uint8 * ) dst->pixels + y * dst->pitch );
        for ( x = 0; x < w; x++ ) {
            int from_x = ( int ) floor( ( bgc_gfx_renderer_offset_x + ( x + 0.5 ) * sx ) * px );
            if ( from_x >= 0 && from_x < src->w ) out[ x ] = in[ from_x ];
        }
    }

    SDL_FreeSurface( src );
    return dst;
}
#endif

bgc_graph * bgc_gfx_g_get_screen( void ) {
    SDL_Surface * surface = NULL;
    bgc_graph * bitmap = NULL;
#ifdef BGC_GFX_SDL_RENDERER
    int rw = bgc_gfx_screen_texture ? bgc_gfx_scr_width : bgc_gfx_renderer_width;
    int rh = bgc_gfx_screen_texture ? bgc_gfx_scr_height : bgc_gfx_renderer_height;
    surface = SDL_CreateRGBSurface(0, rw, rh, bgc_gfx_gPixelFormat->BitsPerPixel, bgc_gfx_gPixelFormat->Rmask, bgc_gfx_gPixelFormat->Gmask, bgc_gfx_gPixelFormat->Bmask, 0 /* Force alpha to opaque */ );
    SDL_SetColorKey( surface, SDL_FALSE, 0 );

    if ( surface ) {
        SDL_Rect rect;

        rect.x = rect.y = 0;
        rect.w = rw;
        rect.h = rh;

        int r = SDL_RenderReadPixels( bgc_gfx_gRenderer,
                                      &rect,
                                      0, /* format */
                                      surface->pixels,
                                      surface->pitch );
    }
#endif
#ifdef BGC_GFX_SDL_GPU
    /* reading a texture target comes out upside down: read its image instead */
    surface = bgc_gfx_window_target ? GPU_CopySurfaceFromImage( bgc_gfx_gRenderer->image ) : GPU_CopySurfaceFromTarget( bgc_gfx_gRenderer );
    /* Convert for remove alpha channel */
    SDL_Surface * surfaceRGB = NULL;
    SDL_PixelFormat * fmt = SDL_AllocFormat( SDL_PIXELFORMAT_RGB888 );
    surfaceRGB = SDL_ConvertSurface( surface, fmt, 0 );
    SDL_FreeSurface( surface );
    SDL_FreeFormat( fmt );
    surface = surfaceRGB;
#if 0
    /* Disabled together with capture_to_logical_size */
    surface = bgc_gfx_window_target ? surfaceRGB : capture_to_logical_size( surfaceRGB );
#endif
#endif
    if ( surface ) {
        bitmap = bgc_gfx_bitmap_new( 0, 0, 0, surface );
        SDL_FreeSurface( surface );
        if ( bitmap ) {
            bitmap->code = bgc_gfx_bitmap_next_code();
            bgc_gfx_grlib_add_map( 0, bitmap );
            return bitmap ;
        }
    }
    return NULL;

}

/* --------------------------------------------------------------------------- */
