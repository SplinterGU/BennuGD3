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
#include <SDL.h>
#include <stdlib.h>
#include <string.h>

// #define __DISABLE_PALETTES__

/* --------------------------------------------------------------------------- */

uint64_t * bgc_gfx_map_code_bmp = NULL;
int64_t bgc_gfx_map_code_allocated = 0;
int64_t bgc_gfx_map_code_last = 0;

/* --------------------------------------------------------------------------- */

void bgc_gfx_getRGBA_mask( int bpp, uint32_t * rmask, uint32_t * gmask, uint32_t * bmask, uint32_t * amask ) {
    if ( bpp == 32 ) {
        * rmask = 0x00ff0000;
        * gmask = 0x0000ff00;
        * bmask = 0x000000ff;
        * amask = 0xff000000;
    } else
    if ( bpp == 24 ) {
        * rmask = 0x00ff0000;
        * gmask = 0x0000ff00;
        * bmask = 0x000000ff;
        * amask = 0;
    } else
    if ( bpp == 16 ) {
        * rmask = 0xf800;
        * gmask = 0x07e0;
        * bmask = 0x001f;
        * amask = 0;
    } else {
        * rmask = 0;
        * gmask = 0;
        * bmask = 0;
        * amask = 0;
    }
}

/* --------------------------------------------------------------------------- */

bgc_surface * bgc_surface_new( int64_t width, int64_t height ) {
    SDL_PixelFormat * f = bgc_gfx_get_system_pixel_format();
    if ( width < 1 || height < 1 || !f ) return NULL;
    return SDL_CreateRGBSurface( 0, ( int ) width, ( int ) height, f->BitsPerPixel, f->Rmask, f->Gmask, f->Bmask, f->Amask );
}

void bgc_surface_free( bgc_surface * surface ) {
    SDL_FreeSurface( surface );
}

uint32_t bgc_surface_map_rgba( const bgc_surface * surface, uint8_t r, uint8_t g, uint8_t b, uint8_t a ) {
    return SDL_MapRGBA( surface->format, r, g, b, a );
}

bgc_graph * bgc_gfx_bitmap_new( int64_t code, int64_t width, int64_t height, SDL_Surface * surface ) {
    bgc_graph * gr;
    int64_t w = width, h = height;

    if ( surface ) {
        w = surface->w;
        h = surface->h;
    }

    if ( w < 1 || h < 1 ) return NULL;

    /* Create and fill the struct */

    if ( !( gr = ( bgc_graph * ) malloc( sizeof( bgc_graph ) ) ) ) return NULL; // no memory

    /* Access:
        SDL_TEXTUREACCESS_STATIC
        SDL_TEXTUREACCESS_STREAMING
        SDL_TEXTUREACCESS_TARGET
    */
    if ( surface ) {
#ifdef BGC_GFX_SDL_RENDERER
 #ifdef __DISABLE_PALETTES__
        if ( surface->format->format == bgc_gfx_gPixelFormat->format /*|| surface->format->format == SDL_PIXELFORMAT_RGB565*/ ) {
            gr->surface = SDL_ConvertSurface(surface, surface->format, 0);
        } else {
            gr->surface = SDL_ConvertSurfaceFormat(surface, bgc_gfx_gPixelFormat->format, 0);
        }
 #else
        //gr->surface = SDL_ConvertSurface(surface, surface->format, 0);
        gr->surface = SDL_ConvertSurfaceFormat(surface, bgc_gfx_gPixelFormat->format, 0); // Force 32bits textures
        // !!! NOTE: Change this for support several bpp, need changes in all get_pixel and RGB/RGBA system
        if ( !gr->surface ) {
            free( gr );
            return NULL;
        }
 #endif
#endif
#ifdef BGC_GFX_SDL_GPU
        /* Solo RAM: la textura la crea bgc_gfx_texture_sync en el primer uso, desde el hilo principal (las cargas pueden ir
           en un hilo). Si es mayor que la textura maxima, el blit la trocea desde aqui. */
        gr->surface = SDL_ConvertSurface(surface, surface->format, 0);
        if ( !gr->surface ) {
            free( gr );
            return NULL;
        }
        gr->tex = NULL;
#endif
    } else {
        gr->surface = NULL;
#ifdef BGC_GFX_SDL_GPU
        gr->tex = NULL;
        // If bitmap is largest that max texture size then return with error
        if ( bgc_gfx_gMaxTextureSize && ( width > bgc_gfx_gMaxTextureSize || height > bgc_gfx_gMaxTextureSize ) ) {
            free( gr );
            return NULL;
        }
#endif
    }

    gr->type = 0;

#ifdef BGC_GFX_SDL_RENDERER
    gr->tex = NULL;
    gr->texture_must_update = 0;
#endif

    gr->width = w;
    gr->height = h;

    gr->code = code;
    gr->name[ 0 ] = '\0';

    gr->ncpoints = 0;
    gr->cpoints = NULL;

    gr->ncboxes = 0;
    gr->cboxes = NULL;

    gr->nsegments = 0;
    gr->segments = NULL;

#ifdef BGC_GFX_SDL_RENDERER
    gr->dirty = 0;      /* la surface no se elimina al crear la textura: nace al dia */
#else
    gr->dirty = 1;      /* sin surface: la primera lectura la trae de la textura */
#endif

    return gr;
}

/* --------------------------------------------------------------------------- */

void bgc_gfx_bitmap_update_surface( bgc_graph * gr ) {
    if ( gr->tex && gr->dirty ) {
        if ( gr->surface ) {
            SDL_FreeSurface( gr->surface );
            gr->surface = NULL;
        }

#ifdef BGC_GFX_SDL_RENDERER
        SDL_Surface * surface = SDL_CreateRGBSurface(0, ( int64_t ) gr->width, ( int64_t ) gr->height, bgc_gfx_gPixelFormat->BitsPerPixel, bgc_gfx_gPixelFormat->Rmask, bgc_gfx_gPixelFormat->Gmask, bgc_gfx_gPixelFormat->Bmask, bgc_gfx_gPixelFormat->Amask );
        if ( !surface ) return;

        SDL_SetColorKey( surface, SDL_FALSE, 0 );

        /* se lee la propia textura: copiarla antes a otra aplicaba su mezcla, color y alpha del ultimo blit */
        SDL_SetRenderTarget( bgc_gfx_gRenderer, gr->tex );
        int r = SDL_RenderReadPixels( bgc_gfx_gRenderer, NULL, bgc_gfx_gPixelFormat->format, surface->pixels, surface->pitch );
        bgc_gfx_target_screen();

        if ( r != 0 ) {
            SDL_FreeSurface( surface );
            return;
        }
#endif
#ifdef BGC_GFX_SDL_GPU
        SDL_Surface * auxSurface = GPU_CopySurfaceFromImage( gr->tex );
        if ( !auxSurface ) return;
        SDL_PixelFormat * fmt = SDL_AllocFormat( bgc_gfx_gPixelFormat->format );
        if ( !fmt ) {
            SDL_FreeSurface( auxSurface );
            return;
        }
        SDL_Surface * surface = SDL_ConvertSurface( auxSurface, fmt, 0 );
        SDL_FreeSurface( auxSurface );
        SDL_FreeFormat( fmt );
        if ( !surface ) return;
#endif
        gr->surface = surface;
        gr->dirty = 0;
    }
}

/* --------------------------------------------------------------------------- */

bgc_graph * bgc_gfx_bitmap_clone( bgc_graph * map ) {
    bgc_graph * gr;

#ifdef BGC_GFX_SDL_GPU
    /* De textura a textura, sin pasar por RAM: la copia en RAM puede estar atrasada (draw_* no marca dirty).
     * Si la textura tiene relleno (hardware sin NPOT) GPU_CopyImage copiaria tambien el relleno: se pasa por RAM. */
    if ( map->tex && map->tex->texture_w == map->tex->base_w && map->tex->texture_h == map->tex->base_h ) {
        if ( !( gr = bgc_gfx_bitmap_new( 0, map->width, map->height, NULL ) ) ) return NULL;
        if ( !( gr->tex = GPU_CopyImage( map->tex ) ) ) {
            bgc_gfx_bitmap_destroy( gr );
            return NULL;
        }
        GPU_SetSnapMode( gr->tex, GPU_SNAP_NONE );
    } else {
        if ( map->tex ) map->dirty = 1;
#endif
        bgc_gfx_bitmap_update_surface( map );

        if ( !( gr = bgc_gfx_bitmap_new( 0, map->width, map->height, map->surface ) ) ) return NULL;
#ifdef BGC_GFX_SDL_GPU
    }
#endif

    if ( map->cpoints ) {
        gr->cpoints = malloc( sizeof( bgc_cpoint ) * map->ncpoints );
        if ( !gr->cpoints ) {
            bgc_gfx_bitmap_destroy( gr );
            return NULL;
        }
        memcpy( gr->cpoints, map->cpoints, sizeof( bgc_cpoint ) * map->ncpoints );
        gr->ncpoints = map->ncpoints;
    }

    if ( map->cboxes ) {
        gr->cboxes = malloc( sizeof( bgc_cbox ) * map->ncboxes );
        if ( !gr->cboxes ) {
            bgc_gfx_bitmap_destroy( gr );
            return NULL;
        }
        memcpy( gr->cboxes, map->cboxes, sizeof( bgc_cbox ) * map->ncboxes );
        gr->ncboxes = map->ncboxes;
    }

    memcpy( gr->name, map->name, sizeof( map->name ) );

    return gr;
}

/* --------------------------------------------------------------------------- */

void bgc_gfx_bitmap_add_cpoint( bgc_graph * map, int64_t x, int64_t y ) {
    map->cpoints = ( bgc_cpoint * ) realloc( map->cpoints, ( map->ncpoints + 1 ) * sizeof( bgc_cpoint ) );
    map->cpoints[ map->ncpoints ].x = x;
    map->cpoints[ map->ncpoints ].y = y;
    map->ncpoints++;
}

/* --------------------------------------------------------------------------- */
/*
 *  FUNCTION : bgc_gfx_bitmap_set_cpoint
 *
 *  Set a control point in a graphic
 *
 *  PARAMS :
 *      map             Pointer to the bitmap
 *      point           Control point index
 *      x               New X coordinate or BGC_CPOINT_UNDEFINED to unset
 *      y               New Y coordinate or BGC_CPOINT_UNDEFINED to unset
 *
 *  RETURN VALUE :
 *      None
 *
 */

void bgc_gfx_bitmap_set_cpoint( bgc_graph * map, uint64_t point, int64_t x, int64_t y ) {
    if ( map->ncpoints <= point ) {
        map->cpoints = ( bgc_cpoint * ) realloc( map->cpoints, ( point + 1 ) * sizeof( bgc_cpoint ) );
        uint64_t n;
        for ( n = map->ncpoints; n < point; n++ ) {
            map->cpoints[ n ].x = BGC_CPOINT_UNDEFINED;
            map->cpoints[ n ].y = BGC_CPOINT_UNDEFINED;
        }
        map->ncpoints = point + 1;
    }
    map->cpoints[ point ].x = x;
    map->cpoints[ point ].y = y;
}

/* --------------------------------------------------------------------------- */

#ifdef BGC_GFX_SDL_GPU
/* Con OpenGL, SDL_gpu acumula los dibujados en un buffer y los ejecuta mas tarde. Si un grafico se descarga despues
 * de usarse como origen y antes de ese vaciado (map_unload justo despues de map_put), el dibujado pendiente se pierde.
 * Por eso con OpenGL sus recursos de GPU se liberan al terminar el fotograma, cuando ya se dibujo entero. */
static GPU_Image ** gpu_free_queue = NULL;
static int gpu_free_count = 0, gpu_free_cap = 0;

static int gpu_is_opengl( void ) {
    GPU_Renderer * r = GPU_GetCurrentRenderer();
    GPU_RendererEnum id;
    if ( !r ) return 0;
    id = r->id.renderer;
    return ( id >= GPU_RENDERER_OPENGL_1_BASE && id <= GPU_RENDERER_OPENGL_4 ) ||
           ( id >= GPU_RENDERER_GLES_1 && id <= GPU_RENDERER_GLES_3 );
}

static void gpu_image_free_now( GPU_Image * tex ) {
    if ( tex && tex->target ) GPU_FreeTarget( tex->target );
    GPU_FreeImage( tex );
}

static void gpu_image_release( GPU_Image * tex ) {
    if ( !tex ) return;
    if ( !gpu_is_opengl() ) { gpu_image_free_now( tex ); return; }
    if ( gpu_free_count == gpu_free_cap ) {
        int cap = gpu_free_cap ? gpu_free_cap * 2 : 64;
        GPU_Image ** q = realloc( gpu_free_queue, cap * sizeof *q );
        if ( !q ) { gpu_image_free_now( tex ); return; }
        gpu_free_queue = q;
        gpu_free_cap = cap;
    }
    gpu_free_queue[ gpu_free_count++ ] = tex;
}

/* Libera lo pendiente: llamar cuando el fotograma ya se presento (GPU_Flip) y antes de cerrar el video. */
void bgc_gfx_bitmap_release_deferred( void ) {
    int i;
    for ( i = 0; i < gpu_free_count; i++ ) gpu_image_free_now( gpu_free_queue[i] );
    gpu_free_count = 0;
}
#endif

/* The textures of a graphic too big for one (see the blit): released here, the blit builds them again from the surface */
static void release_segments( bgc_graph * map ) {
    int i;
    if ( !map->segments ) return;
    for ( i = 0; i < map->nsegments; i++ ) {
#ifdef BGC_GFX_SDL_RENDERER
        SDL_DestroyTexture( map->segments[i].tex );
#endif
#ifdef BGC_GFX_SDL_GPU
        gpu_image_release( map->segments[i].tex );
#endif
    }
    free( map->segments );
    map->segments = NULL;
    map->nsegments = 0;
}

void bgc_gfx_bitmap_destroy( bgc_graph * map ) {
    if ( !map ) return;
    if ( map->cpoints ) free( map->cpoints );
    if ( map->cboxes ) free( map->cboxes );
    if ( map->code > 999 ) BGC_bit_clr( bgc_gfx_map_code_bmp, map->code - 1000 );

    /* Si esta en la libreria del sistema, se quita de ella: si no, bgc_gfx_bitmap_get() devolveria un puntero colgante */
    if ( bgc_gfx_syslib && map->code > 0 && map->code < bgc_gfx_syslib->map_reserved && bgc_gfx_syslib->maps[ map->code ] == map )
        bgc_gfx_syslib->maps[ map->code ] = NULL;

    if ( map->surface ) SDL_FreeSurface( map->surface );
#ifdef BGC_GFX_SDL_RENDERER
    if ( map->tex ) SDL_DestroyTexture( map->tex );
#endif
#ifdef BGC_GFX_SDL_GPU
    gpu_image_release( map->tex );
#endif
    release_segments( map );

    free( map );
}

/* --------------------------------------------------------------------------- */

/* see the warning in bitmap.h: this reads video memory */
bgc_surface * bgc_gfx_bitmap_lock( bgc_graph * map ) {
    if ( !map ) return NULL;
    SDL_PixelFormat * fmt = bgc_gfx_get_system_pixel_format();

#ifdef BGC_GFX_SDL_GPU
    /* a graphic not uploaded yet (just loaded, or too big for one texture) is its image in RAM */
    if ( map->tex || !map->surface ) {
        if ( !map->tex && bgc_gfx_create_image_for_graph( map ) ) return NULL;
        if ( !map->surface ) map->dirty = 1;
        bgc_gfx_bitmap_update_surface( map );      /* reads the texture back only if it is newer */
    }
#endif
#ifdef BGC_GFX_SDL_RENDERER
    if ( !map->surface ) {
        if ( map->tex ) map->dirty = 1;
        else if ( bgc_gfx_create_image_for_graph( map ) ) return NULL;
    }
    bgc_gfx_bitmap_update_surface( map );
#endif

    if ( !map->surface || !fmt ) return NULL;
#ifdef BGC_GFX_SDL_RENDERER
    if ( map->surface->format->BytesPerPixel == 1 ) return NULL;     /* paletted: converting it would lose the palette */
#endif
    if ( map->surface->format->format != fmt->format ) {
        SDL_Surface * s = SDL_ConvertSurface( map->surface, fmt, 0 );
        if ( !s ) return NULL;
        SDL_FreeSurface( map->surface );
        map->surface = s;
    }
    return map->surface;
}

void bgc_gfx_bitmap_unlock( bgc_graph * map ) {
    if ( !map || !map->surface ) return;
    release_segments( map );
#ifdef BGC_GFX_SDL_RENDERER
    map->texture_must_update = 1;       /* uploaded before the texture is used */
    map->dirty = 0;
#endif
#ifdef BGC_GFX_SDL_GPU
    if ( map->tex ) {
        GPU_UpdateImage( map->tex, NULL, map->surface, NULL );
        if ( map->tex->has_mipmaps ) GPU_GenerateMipmaps( map->tex );
        map->dirty = 0;
    }
#endif
}

/* --------------------------------------------------------------------------- */
/* Returns the code of a new system library graph (1000+). Searchs
   for free slots if the program creates too many system maps */

int64_t bgc_gfx_bitmap_next_code() {
    int n, nb, lim, ini;

    // Si tengo suficientes alocados, retorno el siguiente segun bgc_gfx_map_code_last
    if ( bgc_gfx_map_code_last < bgc_gfx_map_code_allocated ) {
        if ( !BGC_bit_tst( bgc_gfx_map_code_bmp, bgc_gfx_map_code_last ) ) {
            BGC_bit_set( bgc_gfx_map_code_bmp, bgc_gfx_map_code_last );
            return 1000 + bgc_gfx_map_code_last++;
        }
    }

    // Ya no tengo mas espacio, entonces busco alguno libre entre ~+64 desde el ultimo fijo y ~-64 del ultimo asignado

    ini = ( bgc_gfx_map_code_last < bgc_gfx_map_code_allocated ) ? ( bgc_gfx_map_code_last >> 6 ) : 0;
    lim = ( bgc_gfx_map_code_allocated >> 6 );

    while ( 1 ) {
        for ( n = ini; n < lim; n++ ) {
            if ( bgc_gfx_map_code_bmp[n] != ( uint64_t ) 0xFFFFFFFFFFFFFFFF ) { // Aca hay 1 libre, busco cual es
                for ( nb = 0; nb < 64; nb++ ) {
                    if ( !BGC_bit_tst( bgc_gfx_map_code_bmp + n, nb ) ) {
                        bgc_gfx_map_code_last = ( n << 6 ) + nb;
                        BGC_bit_set( bgc_gfx_map_code_bmp, bgc_gfx_map_code_last );
                        return 1000 + bgc_gfx_map_code_last++;
                    }
                }
            }
        }
        if ( !ini ) break;
        lim = ini;
        ini = 0;
    }

    bgc_gfx_map_code_last = bgc_gfx_map_code_allocated;

    // Increment space, no more slots availables
    // 256 new maps available for alloc

    uint64_t * mcb = ( uint64_t * ) realloc( bgc_gfx_map_code_bmp, sizeof( uint64_t ) * ( ( bgc_gfx_map_code_allocated + 256 ) >> 6 ) );

    if ( !mcb ) return -1;

    bgc_gfx_map_code_allocated += 256;
    bgc_gfx_map_code_bmp = mcb;

    memset( &bgc_gfx_map_code_bmp[( bgc_gfx_map_code_last >> 6 )], 0, sizeof( uint64_t ) * ( ( bgc_gfx_map_code_allocated - bgc_gfx_map_code_last ) >> 6 ) );

    // Devuelvo bgc_gfx_map_code_last e incremento en 1, ya que ahora tengo BLOCK_INCR mas que antes
    BGC_bit_set( bgc_gfx_map_code_bmp, bgc_gfx_map_code_last );
    return 1000 + bgc_gfx_map_code_last++;

}

/* --------------------------------------------------------------------------- */

static int compare_cbox( const void * a, const void * b ) {
    const bgc_cbox * A = ( const bgc_cbox * ) a;
    const bgc_cbox * B = ( const bgc_cbox * ) b;

    return A->code - B->code;
}

/* --------------------------------------------------------------------------- */

static int search_cbox( const void * k, const void * b ) {
    int64_t key = *( int64_t * ) k;
    bgc_cbox * B = ( bgc_cbox * ) b;

    return key - B->code;
}

/* --------------------------------------------------------------------------- */

static inline bgc_cbox * __bitmap_search_cbox( bgc_graph * map, int64_t code ) {
    if ( !map->cboxes ) return NULL;
    if ( !map->ncboxes ) return NULL;
    return bsearch( &code, map->cboxes, map->ncboxes, sizeof( bgc_cbox ), search_cbox );
}

/* --------------------------------------------------------------------------- */

void bgc_gfx_bitmap_set_cbox( bgc_graph * map, int64_t code, int64_t shape, int64_t x, int64_t y, int64_t width, int64_t height ) {
    bgc_cbox * p = __bitmap_search_cbox( map, code );
    if ( !p ) {
        map->cboxes = ( bgc_cbox * ) realloc( map->cboxes, ( map->ncboxes + 1 ) * sizeof( bgc_cbox ) );
        p = &map->cboxes[ map->ncboxes ];
        map->ncboxes++;
    }

    p->code     = code;
    p->shape    = shape;
    p->x        = x;
    p->y        = y;
    p->width    = width;
    p->height   = height;

    qsort( map->cboxes, map->ncboxes, sizeof( bgc_cbox ), compare_cbox );
}

/* --------------------------------------------------------------------------- */

bgc_cbox * bgc_gfx_bitmap_get_cbox( bgc_graph * map, int64_t code ) {
    return __bitmap_search_cbox( map, code );
}

/* --------------------------------------------------------------------------- */

void bgc_gfx_bitmap_remove_cbox( bgc_graph * map, int64_t code ) {
    bgc_cbox * p = __bitmap_search_cbox( map, code );
    if ( p ) {
        int count = ( map->ncboxes - ( p - map->cboxes + 1 ) );
        if ( count ) memmove( p, p + 1, sizeof( bgc_cbox ) * count );
        map->ncboxes--;
    }
}

/* --------------------------------------------------------------------------- */

bgc_cbox * bgc_gfx_bitmap_get_cbox_by_pos( bgc_graph * map, int64_t pos ) {
    if ( pos < 0 || pos >= map->ncboxes ) return NULL;
    return &map->cboxes[ pos ];
}

/* --------------------------------------------------------------------------- */
