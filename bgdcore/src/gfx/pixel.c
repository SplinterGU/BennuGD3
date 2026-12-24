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

/* --------------------------------------------------------------------------- */
/*
 *  FUNCTION : bgc_gfx_get_pixel
 *
 *  Read a pixel from a bitmap
 *
 *  PARAMS :
 *      dest            Destination bitmap
 *      x, y            Pixel coordinates
 *
 *  RETURN VALUE :
 *      1, 8 or 16-bit integer with the pixel value
 *
 */
#if 0
int64_t bgc_gfx_get_pixel( bgc_graph * gr, int64_t x, int64_t y ) {
    if ( !gr ) return -1;

    if ( x < 0 || y < 0 ) return -1;

    if ( bgc_gfx_create_image_for_graph( gr ) ) return -1;

    if ( !gr->tex ) return -1;

#ifdef BGC_GFX_SDL_RENDERER
    if ( x >= ( int64_t ) gr->width || y >= ( int64_t ) gr->height ) return -1;
#endif
#ifdef BGC_GFX_SDL_GPU
    if ( x >= ( int64_t ) gr->tex->w || y >= ( int64_t ) gr->tex->h ) return -1;
#endif

#ifdef BGC_GFX_SDL_RENDERER
    SDL_Texture* auxTexture = SDL_CreateTexture( bgc_gfx_gRenderer, bgc_gfx_gPixelFormat->format, SDL_TEXTUREACCESS_TARGET, 1, 1 );
    SDL_SetRenderTarget( bgc_gfx_gRenderer, auxTexture );

    SDL_SetRenderDrawColor( bgc_gfx_gRenderer, 0, 0, 0, 0 );
    SDL_RenderClear( bgc_gfx_gRenderer );

    SDL_SetTextureBlendMode( auxTexture, SDL_BLENDMODE_NONE );

    SDL_Rect sourceRect = { x, y, 1, 1 };
    SDL_RenderCopy(bgc_gfx_gRenderer, gr->tex, &sourceRect, NULL);

    Uint32 pixelColor;

    SDL_RenderReadPixels( bgc_gfx_gRenderer, NULL, bgc_gfx_gPixelFormat->format, &pixelColor, sizeof( Uint32 ) );

    SDL_DestroyTexture( auxTexture );

    bgc_gfx_target_screen();

    return pixelColor;
#endif
#ifdef BGC_GFX_SDL_GPU
    if ( !gr->tex->target ) GPU_LoadTarget( gr->tex );
    SDL_Color c = GPU_GetPixel( gr->tex->target, ( Sint16 ) x, ( Sint16 ) y );
    return SDL_MapRGBA( bgc_gfx_gPixelFormat, c.r, c.g, c.b, c.a );
#endif
}
#else

int64_t bgc_gfx_get_pixel( bgc_graph * gr, int64_t x, int64_t y ) {

    if ( !gr ) return -1;

    if ( x < 0 || y < 0 ) return -1;

    if ( bgc_gfx_create_image_for_graph( gr ) ) return -1;

    if ( !gr->tex ) return -1;

    bgc_gfx_bitmap_update_surface( gr );

    if ( !gr->surface ) return -1;

    if ( x >= ( int64_t ) gr->surface->w ||
         y >= ( int64_t ) gr->surface->h ) return -1;

    uint32_t raw =
        *( uint32_t * ) ( ( uint8_t * ) gr->surface->pixels +
                          y * gr->surface->pitch +
                          x * 4 );

    uint8_t r, g, b, a;
    SDL_GetRGBA( raw, bgc_gfx_gPixelFormat, &r, &g, &b, &a );
    return ( int64_t ) BGC_BGDCOLOR( r, g, b, a );
}
#endif

/* --------------------------------------------------------------------------- */
/*
 *  FUNCTION : bgc_gfx_put_pixel
 *
 *  Paint a pixel with no clipping whatsoever, except by
 *  the bitmap's dimensions
 *
 *  PARAMS :
 *      dest            Destination bitmap
 *      x, y            Pixel coordinates
 *      color           1, 8 or 16-bit pixel value
 *
 *  RETURN VALUE :
 *      None
 *
 */

#if 0
void bgc_gfx_put_pixel( bgc_graph * gr, int64_t x, int64_t y, int64_t color ) {

    if ( !gr ) return;

    if ( x < 0 || y < 0 ) return;

    if ( bgc_gfx_create_image_for_graph( gr ) ) return;

#ifdef BGC_GFX_SDL_RENDERER
    if ( x >= ( int64_t ) gr->width || y >= ( int64_t ) gr->height ) return;
#endif
#ifdef BGC_GFX_SDL_GPU
    if ( x >= ( int64_t ) gr->tex->w || y >= ( int64_t ) gr->tex->h ) return;
#endif

#ifdef BGC_GFX_SDL_RENDERER
    SDL_Color c;
    SDL_SetRenderTarget( bgc_gfx_gRenderer, gr->tex );
    SDL_GetRGBA( color, bgc_gfx_gPixelFormat, &c.r, &c.g, &c.b, &c.a );
    SDL_SetRenderDrawColor( bgc_gfx_gRenderer, c.r, c.g, c.b, c.a );
    SDL_Rect rect = { x, y, 1, 1 };
    SDL_RenderFillRect( bgc_gfx_gRenderer, &rect );
    bgc_gfx_target_screen();
#endif
#ifdef BGC_GFX_SDL_GPU
    SDL_Color c;
    SDL_GetRGBA( color, bgc_gfx_gPixelFormat, &c.r, &c.g, &c.b, &c.a );
    GPU_Pixel( gr->tex->target, ( float ) x, ( float ) y, c );

    gr->dirty = 1;
#endif
}
#else
void bgc_gfx_put_pixel( bgc_graph * gr, int64_t x, int64_t y, int64_t color ) {

    if ( !gr ) return;

    if ( x < 0 || y < 0 ) return;

    if ( bgc_gfx_create_image_for_graph( gr ) ) return;

#ifdef BGC_GFX_SDL_RENDERER
    bgc_gfx_bitmap_update_surface( gr );        /* si se dibujo sobre la textura, bajarla antes de escribir en RAM */
    if ( !gr->surface ) return;
#endif

#ifdef BGC_GFX_SDL_RENDERER
    if ( x >= ( int64_t ) gr->width || y >= ( int64_t ) gr->height ) return;
#endif
#ifdef BGC_GFX_SDL_GPU
    if ( x >= ( int64_t ) gr->tex->w || y >= ( int64_t ) gr->tex->h ) return;
#endif

#ifdef BGC_GFX_SDL_RENDERER
    uint32_t raw = SDL_MapRGBA(
        bgc_gfx_gPixelFormat,
        BGC_BGDCOLOR_R( color ),
        BGC_BGDCOLOR_G( color ),
        BGC_BGDCOLOR_B( color ),
        BGC_BGDCOLOR_A( color )
    );

    *( uint32_t * ) ( ( uint8_t * ) gr->surface->pixels +
                      y * gr->surface->pitch +
                      x * 4 ) = raw;

    gr->texture_must_update = 1;
#endif
#ifdef BGC_GFX_SDL_GPU
    SDL_Color c;
    SDL_GetRGBA( color, bgc_gfx_gPixelFormat, &c.r, &c.g, &c.b, &c.a );
    /* escribir el color tal cual: GPU_Pixel es una figura y la mezcla activa lo multiplicaba por su alpha */
    GPU_SetShapeBlending( GPU_FALSE );
    GPU_Pixel( gr->tex->target, ( float ) x, ( float ) y, c );

    gr->dirty = 1;
#endif
}
#endif

/* --------------------------------------------------------------------------- */
