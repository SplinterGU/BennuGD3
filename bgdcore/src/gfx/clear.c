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
/*
 *  FUNCTION : bgc_gfx_clear
 *
 *  Clear a bitmap (paint all pixels as 0 [transparent])
 *
 *  PARAMS :
 *      dest            Bitmap to clear
 *
 *  RETURN VALUE :
 *      None
 *
 */

void bgc_gfx_clear( bgc_graph * dest ) {
    if ( !dest ) return;
    if ( bgc_gfx_create_image_for_graph( dest ) ) return;

#ifdef BGC_GFX_SDL_RENDERER
    SDL_SetRenderTarget( bgc_gfx_gRenderer, dest->tex );
    SDL_SetRenderDrawColor( bgc_gfx_gRenderer, 0, 0, 0, 0 );
    SDL_RenderClear( bgc_gfx_gRenderer );
    bgc_gfx_target_screen();
    dest->texture_must_update = 0;      /* se borra entero: lo pendiente en RAM ya no vale */
    dest->dirty = 1;
#endif
#ifdef BGC_GFX_SDL_GPU
    GPU_Clear( dest->tex->target );
    dest->dirty = 1;
#endif
}

/* --------------------------------------------------------------------------- */
/*
 *  FUNCTION : bgc_gfx_clear_as
 *
 *  Clear a bitmap (paint all pixels as the given color)
 *
 *  PARAMS :
 *      dest            Bitmap to clear
 *      color           32bit color value
 *
 *  RETURN VALUE :
 *      None
 *
 */

void bgc_gfx_clear_as( bgc_graph * dest, int color ) {

    if ( !dest ) return;
    if ( bgc_gfx_create_image_for_graph( dest ) ) return;

    uint8_t r = BGC_BGDCOLOR_R( color );
    uint8_t g = BGC_BGDCOLOR_G( color );
    uint8_t b = BGC_BGDCOLOR_B( color );
    uint8_t a = BGC_BGDCOLOR_A( color );

#ifdef BGC_GFX_SDL_RENDERER
    SDL_SetRenderTarget( bgc_gfx_gRenderer, dest->tex );
    SDL_SetRenderDrawColor( bgc_gfx_gRenderer, r, g, b, a );
    SDL_Rect eraseRect = { 0, 0, dest->width, dest->height };
    SDL_SetRenderDrawBlendMode( bgc_gfx_gRenderer, SDL_BLENDMODE_NONE );
    SDL_RenderFillRect( bgc_gfx_gRenderer, &eraseRect );
    bgc_gfx_target_screen();
    dest->texture_must_update = 0;      /* se pinta entero: lo pendiente en RAM ya no vale */
    dest->dirty = 1;
#endif

#ifdef BGC_GFX_SDL_GPU
    GPU_ClearRGBA( dest->tex->target, r, g, b, a );
    dest->dirty = 1;
#endif
}

/* --------------------------------------------------------------------------- */
/*
 *  FUNCTION : bgc_gfx_clear_region_as
 *
 *  Clear a region bitmap (paint all pixels as 0 [transparent])
 *
 *  PARAMS :
 *      dest            Bitmap to clear
 *      region          Region to clear or NULL for the whole screen
 *      color           32-bit color value
 *
 *  RETURN VALUE :
 *      None
 *
 */

void bgc_gfx_clear_region_as( bgc_graph * dest, bgc_region * region, int color ) {
    int x, y, w, h;

    if ( !dest ) return;

    if ( !region ) {
        x = 0;
        y = 0;
        w = dest->width;
        h = dest->height;
    } else {
        int rx1 = MIN( region->x, region->x2 );
        int ry1 = MIN( region->y, region->y2 );
        int rx2 = MAX( region->x, region->x2 );
        int ry2 = MAX( region->y, region->y2 );

        x = MAX( rx1, 0 );
        y = MAX( ry1, 0 );

        w = MIN( rx2 + 1, dest->width ) - x;
        h = MIN( ry2 + 1, dest->height ) - y;
    }

    if ( x > dest->width || y > dest->height ) return;
    if ( w < 0 || h < 0 ) return;

    if ( bgc_gfx_create_image_for_graph( dest ) ) return;

    uint8_t r = BGC_BGDCOLOR_R( color );
    uint8_t g = BGC_BGDCOLOR_G( color );
    uint8_t b = BGC_BGDCOLOR_B( color );
    uint8_t a = BGC_BGDCOLOR_A( color );

#ifdef BGC_GFX_SDL_RENDERER
    bgc_gfx_texture_sync( dest );            /* solo se pinta una region: lo demas tiene que estar al dia */
    SDL_SetRenderTarget( bgc_gfx_gRenderer, dest->tex );
    SDL_SetRenderDrawColor( bgc_gfx_gRenderer, r, g, b, a );
    SDL_Rect eraseRect = { x, y, w, h };
    SDL_SetRenderDrawBlendMode( bgc_gfx_gRenderer, SDL_BLENDMODE_NONE );
    SDL_RenderFillRect( bgc_gfx_gRenderer, &eraseRect );
    bgc_gfx_target_screen();
    dest->dirty = 1;
#endif
#ifdef BGC_GFX_SDL_GPU
    GPU_SetClip( dest->tex->target, x, y, w, h );
    GPU_ClearRGBA( dest->tex->target, r, g, b, a );
    GPU_UnsetClip( dest->tex->target );
    dest->dirty = 1;
#endif
}

/* --------------------------------------------------------------------------- */
/*
 *  FUNCTION : bgc_gfx_clear_region
 *
 *  Clear a region bitmap (paint all pixels as 0 [transparent])
 *
 *  PARAMS :
 *      dest            Bitmap to clear
 *      region          Region to clear or NULL for the whole screen
 *
 *  RETURN VALUE :
 *      None
 *
 */

void bgc_gfx_clear_region( bgc_graph * dest, bgc_region * region ) {
    bgc_gfx_clear_region_as( dest, region, 0 );
}

/* --------------------------------------------------------------------------- */
