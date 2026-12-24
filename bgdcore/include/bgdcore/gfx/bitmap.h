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

#ifndef __BITMAP_H
#define __BITMAP_H

#include <bgdcore/export.h>
#include <bgdcore/instance.h>
#include <bgdcore/config.h>

BGC_BEGIN_DECLS

#include <bgdcore/gfx/base.h>

/* --------------------------------------------------------------------------- */

// Access

#define BGC_BITMAP_SURFACE_ONLY         1
#define BGC_BITMAP_TEXTURE_STATIC       2           // SDL_TEXTUREACCESS_STATIC
#define BGC_BITMAP_TEXTURE_STREAMING    4           // SDL_TEXTUREACCESS_STREAMING
#define BGC_BITMAP_TEXTURE_TARGET       8           // SDL_TEXTUREACCESS_TARGET

#define BGC_CPOINT_UNDEFINED            0x7fff   /* It's enough if X is set to this value */
#define BGC_POINT_UNDEFINED             0x7ffffff

/* --------------------------------------------------------------------------- */

#define BGC_BITMAP_CB_SHAPE_BOX                     0
#define BGC_BITMAP_CB_SHAPE_CIRCLE                  1

#define BGC_BITMAP_CB_CIRCLE_GRAPH_SIZE             0
#define BGC_BITMAP_CB_CIRCLE_GRAPH_WIDTH            -1
#define BGC_BITMAP_CB_CIRCLE_GRAPH_HEIGHT           -2
#define BGC_BITMAP_CB_CIRCLE_GRAPH_MIN_SIZE         -3
#define BGC_BITMAP_CB_CIRCLE_GRAPH_MAX_SIZE         -4
#define BGC_BITMAP_CB_CIRCLE_GRAPH_AVERAGE_SIZE     -5

/* --------------------------------------------------------------------------- */

typedef bgc_point bgc_cpoint;

/* An image in RAM (see sdl_interop.h) */
typedef struct SDL_Surface bgc_surface;
/* The same image as a texture, in video memory */
#ifdef BGC_GFX_SDL_RENDERER
typedef struct SDL_Texture bgc_texture;
#endif
#ifdef BGC_GFX_SDL_GPU
typedef struct GPU_Image bgc_texture;
#endif

typedef struct {
        int64_t code;
        int64_t shape;  // BGC_BITMAP_CB_SHAPE_BOX | BGC_BITMAP_CB_SHAPE_CIRCLE
        int64_t x;
        int64_t y;
        int64_t width;  // > 0 value
                        // 0 image size (width and height) (for circle is image min)
                        // for BGC_BITMAP_CB_SHAPE_CIRCLE (radius):
                        //     -1 image width / 2
                        //     -2 image height / 2
                        //     -3 image min (width or height) / 2
                        //     -4 image max (width or height) / 2
                        //     -5 image average size (width + height) / 4
        int64_t height; // > 0 value
                        // 0 image size (width and height)
} bgc_cbox;

typedef struct {
    int64_t         code;           /* Identifier of the graphic (in the graphic library) */
    char            name[ 64 ];     /* Name of the graphic */

    uint64_t        width;          /* Width of a bitmap frame in pixels */
    uint64_t        height;         /* Height of a bitmap frame in pixels */

    uint64_t        ncpoints;       /* Number of control points */
    bgc_cpoint          * cpoints;      /* Pointer to the control points ([0] = center) */

    uint64_t        ncboxes;        /* Number of control boxes */
    bgc_cbox            * cboxes;

    int64_t         type;           /* surface/texture type */

    bgc_surface * surface;

#ifdef BGC_GFX_SDL_RENDERER
    bgc_texture * tex;
    int64_t         texture_must_update;
#endif
#ifdef BGC_GFX_SDL_GPU
    bgc_texture * tex;
#endif

    int64_t         nsegments;
    struct {
        int64_t         offx, offy;
        int64_t         width, height;
#ifdef BGC_GFX_SDL_RENDERER
        bgc_texture * tex;
#endif
#ifdef BGC_GFX_SDL_GPU
        bgc_texture * tex;
#endif
    } * segments;

    // used for get_pixel
    int dirty; // used for get_pixel

} bgc_graph;

/* --------------------------------------------------------------------------- */

BGC_API void bgc_gfx_getRGBA_mask( int bpp, uint32_t * rmask, uint32_t * gmask, uint32_t * bmask, uint32_t * amask );
BGC_API bgc_graph * bgc_gfx_bitmap_clone( bgc_graph * map );
BGC_API void bgc_gfx_bitmap_destroy( bgc_graph * map );
#ifdef BGC_GFX_SDL_GPU
BGC_API void bgc_gfx_bitmap_release_deferred( void );
#endif
BGC_API void bgc_gfx_bitmap_add_cpoint( bgc_graph * map, int64_t x, int64_t y );
BGC_API void bgc_gfx_bitmap_set_cpoint( bgc_graph * map, uint64_t point, int64_t x, int64_t y );
BGC_API int64_t bgc_gfx_bitmap_next_code(void);

BGC_API void bgc_gfx_bitmap_set_cbox( bgc_graph * map, int64_t code, int64_t shape, int64_t x, int64_t y, int64_t width, int64_t height );
BGC_API bgc_cbox * bgc_gfx_bitmap_get_cbox( bgc_graph * map, int64_t code );
BGC_API void bgc_gfx_bitmap_remove_cbox( bgc_graph * map, int64_t code );
BGC_API bgc_cbox * bgc_gfx_bitmap_get_cbox_by_pos( bgc_graph * map, int64_t pos );

BGC_API void bgc_gfx_bitmap_update_surface( bgc_graph * gr );

/* !!! WARNING: VERY SLOW. NEVER CALL THEM EVERY FRAME !!!
 * The pixels of a graphic live in video memory. Locking copies them back to RAM, which stops the CPU until the GPU has
 * finished everything it had pending, and unlocking uploads the whole image again. Use them to build or change an image once
 * (loading a level, generating a texture); to draw every frame use the draw, blit and put_pixel functions.
 *
 * lock returns the image of the graphic in RAM, 32 bits per pixel in the format of the engine (see bgc_surface_map_rgba), or
 * NULL (paletted graphic, or failure). Do not draw on the graphic until unlock, and do not keep the pointer after it.
 * Main thread only. */
BGC_API bgc_surface * bgc_gfx_bitmap_lock( bgc_graph * map );
BGC_API void bgc_gfx_bitmap_unlock( bgc_graph * map );

/* --------------------------------------------------------------------------- */

BGC_END_DECLS

#endif
