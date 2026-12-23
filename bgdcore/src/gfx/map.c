/*
 *  Operaciones sobre graficos. Portado de libmod_gfx/m_map.c (la parte que no es glue).
 *
 *  Copyright (C) SplinterGU (Fenix/BennuGD) (Since 2006)
 *  Licencia zlib, como el original.
 */
#include <bgdcore/bgdcore.h>
#include "gfx_priv.h"
#include <stdio.h>

#ifdef BGC_WITH_IMAGE
#include <SDL_image.h>
#endif

int bgc_gfx_map_block_copy( int64_t dest_file, int64_t dest_graph, int64_t dest_x, int64_t dest_y,
                            int64_t file, int64_t graph, int64_t x, int64_t y, int64_t w, int64_t h, int64_t flags,
                            uint8_t r, uint8_t g, uint8_t b, uint8_t alpha, int64_t blend_mode,
                            bgc_custom_blendmode * custom_blendmode ) {
    bgc_graph * dest, * orig;
    bgc_region clip;
    int64_t centerx, centery;

    if ( !( dest = bgc_gfx_bitmap_get( dest_file, dest_graph ) ) ) return 0;
    if ( !( orig = bgc_gfx_bitmap_get( file, graph ) ) ) return 0;

    if ( orig->ncpoints > 0 && orig->cpoints[0].x != BGC_CPOINT_UNDEFINED ) {
        centerx = orig->cpoints[0].x;
        centery = orig->cpoints[0].y;
    } else {
        centery = orig->height / 2;
        centerx = orig->width / 2;
    }

    if ( flags & BGC_B_HMIRROR ) centerx = orig->width - 1 - centerx;
    if ( flags & BGC_B_VMIRROR ) centery = orig->height - 1 - centery;

    if ( w <= 0 || h <= 0 ) return 0;

    clip.x  = dest_x;
    clip.y  = dest_y;
    clip.x2 = dest_x + w - 1;
    clip.y2 = dest_y + h - 1;

    bgc_gfx_shader_deactivate();

    bgc_gfx_blit( dest, &clip, dest_x - x + centerx, dest_y - y + centery, flags, 0, 100.0, 100.0,
                  BGC_POINT_UNDEFINED, BGC_POINT_UNDEFINED, orig, NULL, alpha, r, g, b, blend_mode, custom_blendmode );
    return 1;
}

int64_t bgc_gfx_load_image( const char * filename ) {
    int64_t code;

    if ( !filename ) return 0;
    if ( ( code = bgc_gfx_load_map( filename ) ) ) return code;

#ifdef BGC_WITH_IMAGE
    {
        bgc_file * fp;
        SDL_RWops * rw;
        SDL_Surface * surface;
        bgc_graph * gr;

        if ( !( fp = bgc_file_open( filename, "rb0" ) ) ) return 0;
        rw = bgc_file_rwops( fp );        /* `size` and `type` of the RWops must be set */
        if ( !rw ) {
            bgc_file_close( fp );
            return 0;
        }

        surface = IMG_Load_RW( rw, 1 );   /* cierra el RWops y el fichero, tambien si falla */
        if ( !surface ) {
            printf( "Unable to load image %s! SDL_image Error: %s\n", filename, IMG_GetError() );
            return 0;
        }

        gr = bgc_gfx_bitmap_new( 0, 0, 0, surface );
        SDL_FreeSurface( surface );
        if ( !gr ) return 0;

        gr->code = bgc_gfx_bitmap_next_code();
        bgc_gfx_grlib_add_map( 0, gr );
        return gr->code;
    }
#else
    return 0;
#endif
}

int64_t bgc_gfx_map_save( bgc_graph * gr, const char * filename ) {
    if ( !gr || !filename ) return -1;

#ifdef BGC_GFX_SDL_RENDERER
    if ( !gr->tex ) {
        if ( !gr->surface || bgc_gfx_create_image_for_graph( gr ) ) return -1;
    }
#ifdef BGC_WITH_IMAGE
    {
        int64_t r;
        SDL_Surface * surface;

        bgc_gfx_texture_sync( gr );         /* se guarda lo que hay en la textura */

        surface = SDL_CreateRGBSurface( 0, gr->width, gr->height, bgc_gfx_gPixelFormat->BitsPerPixel,
                                                      bgc_gfx_gPixelFormat->Rmask, bgc_gfx_gPixelFormat->Gmask,
                                                      bgc_gfx_gPixelFormat->Bmask, bgc_gfx_gPixelFormat->Amask );
        if ( !surface ) return -1;

        SDL_SetRenderTarget( bgc_gfx_gRenderer, gr->tex );
        SDL_FillRect( surface, NULL, 0 );
        SDL_RenderReadPixels( bgc_gfx_gRenderer, NULL, bgc_gfx_gPixelFormat->format, surface->pixels, surface->pitch );
        SDL_SetRenderTarget( bgc_gfx_gRenderer, NULL );

        r = ( int64_t ) IMG_SavePNG( surface, filename );
        SDL_FreeSurface( surface );
        return r;
    }
#else
    return -1;
#endif
#endif

#ifdef BGC_GFX_SDL_GPU
    bgc_gfx_texture_sync( gr );
    if ( !gr->tex ) return -1;
    return ( int64_t ) GPU_SaveImage( gr->tex, filename, GPU_FILE_AUTO );
#endif
}

int64_t bgc_gfx_set_texture_quality( int64_t quality ) {
    /* 1 = applied, 0 = unknown value or refused */
#ifdef BGC_GFX_SDL_RENDERER
    if ( quality != BGC_Q_NEAREST && quality != BGC_Q_LINEAR && quality != BGC_Q_BEST ) return 0;
    switch ( quality ) {
        case BGC_Q_LINEAR:  return SDL_SetHint( SDL_HINT_RENDER_SCALE_QUALITY, "linear" );
        case BGC_Q_BEST:    return SDL_SetHint( SDL_HINT_RENDER_SCALE_QUALITY, "best" );
        default:            return SDL_SetHint( SDL_HINT_RENDER_SCALE_QUALITY, "nearest" );
    }
#endif
#ifdef BGC_GFX_SDL_GPU
    if ( quality != BGC_Q_NEAREST && quality != BGC_Q_LINEAR && quality != BGC_Q_BEST && quality != BGC_Q_MIPMAP ) return 0;
    switch ( quality ) {
        case BGC_Q_LINEAR:
        case BGC_Q_BEST:    bgc_gfx_filter_mode = GPU_FILTER_LINEAR; break;
        case BGC_Q_MIPMAP:  bgc_gfx_filter_mode = GPU_FILTER_LINEAR_MIPMAP; break;
        default:            bgc_gfx_filter_mode = GPU_FILTER_NEAREST; break;
    }
    return 1;
#endif
}

#ifdef BGC_GFX_SDL_RENDERER
static int palette_check( bgc_graph * gr, int first, int count, const void * colors ) {
    if ( !gr || !gr->surface || !colors || first < 0 || count < 0 || first > 256 || count > 256 - first ) return -1;
    if ( gr->surface->format->BitsPerPixel != 8 || !gr->surface->format->palette ) return -2;
    return 0;
}
#endif

/* Note: all images are converted to 32 bits, so in practice these two return -2. */
int bgc_gfx_map_set_palette( bgc_graph * gr, int first, int count, const bgc_color * colors ) {
#ifdef BGC_GFX_SDL_RENDERER
    SDL_Palette * palette;
    int r = palette_check( gr, first, count, colors );
    if ( r ) return r;

    if ( !( palette = SDL_AllocPalette( 256 ) ) ) return -1;
    SDL_SetPaletteColors( palette, gr->surface->format->palette->colors, 0, gr->surface->format->palette->ncolors );
    SDL_SetPaletteColors( palette, ( const SDL_Color * ) colors, first, count );
    SDL_SetSurfacePalette( gr->surface, palette );
    SDL_FreePalette( palette );

    gr->texture_must_update = 1;
#else
    ( void ) gr; ( void ) first; ( void ) count; ( void ) colors;
#endif
    return 0;
}

int bgc_gfx_map_get_palette( bgc_graph * gr, int first, int count, bgc_color * colors ) {
#ifdef BGC_GFX_SDL_RENDERER
    int i, r = palette_check( gr, first, count, colors );
    if ( r ) return r;
    for ( i = 0; i < count; i++ ) ( ( SDL_Color * ) colors )[i] = gr->surface->format->palette->colors[ first + i ];
#else
    ( void ) gr; ( void ) first; ( void ) count; ( void ) colors;
#endif
    return 0;
}

int bgc_gfx_map_put( bgc_graph * dest, bgc_graph * orig, int64_t x, int64_t y ) {
    if ( !dest || !orig ) return 0;
    bgc_gfx_shader_deactivate();
    bgc_gfx_blit( dest, NULL, ( double ) x, ( double ) y, 0, 0, 100.0, 100.0, BGC_POINT_UNDEFINED, BGC_POINT_UNDEFINED, orig, NULL,
                  255, 255, 255, 255, BGC_BLEND_DISABLED, NULL );
    return 1;
}

void bgc_gfx_graphic_center( bgc_graph * gr, int64_t * x, int64_t * y ) {
    int defined;
    if ( !gr ) return;
    defined = gr->ncpoints > 0;
    if ( x ) *x = ( defined && gr->cpoints[0].x != BGC_CPOINT_UNDEFINED ) ? gr->cpoints[0].x : ( int64_t )( gr->width / 2 );
    if ( y ) *y = ( defined && gr->cpoints[0].y != BGC_CPOINT_UNDEFINED ) ? gr->cpoints[0].y : ( int64_t )( gr->height / 2 );
}
