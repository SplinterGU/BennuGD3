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

#include <stdlib.h>

#include "bgdrtm.h"
#include "bgddl.h"

#include "xstrings.h"

#include "bgd_gfx_link.h"
#include "libmod_gfx.h"

#include "file_div.h"
#include <bgdcore/gfx/glyph.h>

/* --------------------------------------------------------------------------- */
/** LOAD_FNT (STRING FILENAME)
 *  Load a .FNT font from disk (returns the font ID)
 */

int64_t libmod_gfx_load_fnt( INSTANCE * my, int64_t * params ) {
    int64_t r = gr_font_load( ( char * )string_get( params[0] ) );
    string_discard( params[0] ) ;
    return r ;
}

// /* --------------------------------------------------------------------------- */
// /* --------------------------------------------------------------------------- */
// /* --------------------------------------------------------------------------- */
//
// /* --------------------------------------------------------------------------- */
// /** LOAD_BDF (STRING FILENAME)
//  *  Load a .BDF font from disk (returns the font ID)
//  */
//
// int64_t libmod_gfx_load_bdf( INSTANCE * my, int64_t * params )
// {
//     int r = gr_load_bdf( ( char * )string_get( params[0] ) ) ;
//     string_discard( params[0] ) ;
//     return r ;
// }
//
/* --------------------------------------------------------------------------- */
/** UNLOAD_FNT (FONT)
 *  Destroys a font in memory
 */

int64_t libmod_gfx_unload_fnt( INSTANCE * my, int64_t * params ) {
    if ( params[0] <= 0 || !bgc_gfx_font_get( params[0] ) ) return 0;
    bgc_gfx_font_destroy( params[0] );
    return 1;
}

/* --------------------------------------------------------------------------- */
/** FNT_NEW ()
 *  Create a new font in memory (returns the font ID)
 */

int64_t libmod_gfx_fnt_new( INSTANCE * my, int64_t * params ) {
    return bgc_gfx_font_new( BGC_CHARSET_ISO8859 );
}

/* --------------------------------------------------------------------------- */
/** FNT_NEW (CHARSET)
 *  Create a new font in memory (returns the font ID)
 */

int64_t libmod_gfx_fnt_new_charset( INSTANCE * my, int64_t * params ) {
    return bgc_gfx_font_new( params[0] );
}

/* --------------------------------------------------------------------------- */
/** FNT_NEW (FILE, GRAPH, CHARSET, WIDTH, HEIGHT, FIRST, LAST, FLAGS)
 *  Create a new font in memory (returns the font ID)
 */

int64_t libmod_gfx_fnt_new_from_bitmap( INSTANCE * my, int64_t * params ) {
    bgc_graph * bmp = bgc_gfx_bitmap_get( params[0], params[1] ) ;
    if ( !bmp ) return -1;
#ifdef USE_SDL2
    return bgc_gfx_font_new_from_bitmap( bmp, NULL, params[2], params[3], params[4], params[5], params[6], params[7], NULL, 0, 0, 0, 0, 0 );
#endif
#ifdef USE_SDL2_GPU
    return bgc_gfx_font_new_from_bitmap( bmp, NULL, NULL, params[2], params[3], params[4], params[5], params[6], params[7], NULL, 0, 0, 0, 0, 0 );
#endif
}

/* --------------------------------------------------------------------------- */
/** FNT_NEW (FILE, GRAPH, CHARSET, WIDTH, HEIGHT, FIRST, LAST, FLAGS, CHARMAP)
 *  Create a new font in memory (returns the font ID)
 */

int64_t libmod_gfx_fnt_new_from_bitmap2( INSTANCE * my, int64_t * params ) {
    bgc_graph * bmp = bgc_gfx_bitmap_get( params[0], params[1] ) ;
    if ( !bmp ) return -1;
#ifdef USE_SDL2
    int64_t ret = bgc_gfx_font_new_from_bitmap( bmp, NULL, params[2], params[3], params[4], params[5], params[6], params[7], string_get( params[8] ), 0, 0, 0, 0, 0 );
#endif
#ifdef USE_SDL2_GPU
    int64_t ret = bgc_gfx_font_new_from_bitmap( bmp, NULL, NULL, params[2], params[3], params[4], params[5], params[6], params[7], string_get( params[8] ), 0, 0, 0, 0, 0 );
#endif
    string_discard( params[8] );
    return ret;
}

/* --------------------------------------------------------------------------- */
/** FNT_NEW (FILE, GRAPH, CHARSET, WIDTH, HEIGHT, FIRST, LAST, FLAGS)
 *  Create a new font in memory (returns the font ID)
 */

int64_t libmod_gfx_fnt_new_from_bitmap3( INSTANCE * my, int64_t * params ) {
    bgc_graph * bmp = bgc_gfx_bitmap_get( params[0], params[1] ) ;
    if ( !bmp ) return -1;
    bgc_region r = { params[2], params[3], params[4] ? params[2] + params[4] - 1 : 0, params[5] ? params[3] + params[5] - 1 : 0 };
#ifdef USE_SDL2
    return bgc_gfx_font_new_from_bitmap( bmp, &r, params[6], params[7], params[8], params[9], params[10], params[11], NULL, 0, 0, 0, 0, 0 );
#endif
#ifdef USE_SDL2_GPU
    return bgc_gfx_font_new_from_bitmap( bmp, NULL, &r, params[6], params[7], params[8], params[9], params[10], params[11], NULL, 0, 0, 0, 0, 0 );
#endif
}

/* --------------------------------------------------------------------------- */
/** FNT_NEW (FILE, GRAPH, CHARSET, WIDTH, HEIGHT, FIRST, LAST, FLAGS, CHARMAP)
 *  Create a new font in memory (returns the font ID)
 */

int64_t libmod_gfx_fnt_new_from_bitmap4( INSTANCE * my, int64_t * params ) {
    bgc_graph * bmp = bgc_gfx_bitmap_get( params[0], params[1] ) ;
    if ( !bmp ) return -1;
    bgc_region r = { params[2], params[3], params[4] ? params[2] + params[4] - 1 : 0, params[5] ? params[3] + params[5] - 1 : 0 };
#ifdef USE_SDL2
    int64_t ret = bgc_gfx_font_new_from_bitmap( bmp, &r, params[6], params[7], params[8], params[9], params[10], params[11], string_get( params[12] ), 0, 0, 0, 0, 0 );
#endif
#ifdef USE_SDL2_GPU
    int64_t ret = bgc_gfx_font_new_from_bitmap( bmp, NULL, &r, params[6], params[7], params[8], params[9], params[10], params[11], string_get( params[12] ), 0, 0, 0, 0, 0 );
#endif
    string_discard( params[12] );
    return ret;
}

/* --------------------------------------------------------------------------- */
/** FNT_NEW (FILE, GRAPH, CHARSET, WIDTH, HEIGHT, FIRST, LAST, FLAGS)
 *  Create a new font in memory (returns the font ID)
 */

int64_t libmod_gfx_fnt_new_from_bitmap5( INSTANCE * my, int64_t * params ) {
    bgc_graph * bmp = bgc_gfx_bitmap_get( params[0], params[1] ) ;
    if ( !bmp ) return -1;
#ifdef USE_SDL2
    return bgc_gfx_font_new_from_bitmap( bmp, NULL, params[2], params[3], params[4], params[5], params[6], params[7], NULL, params[8], params[9], params[10], params[11], params[12] );
#endif
#ifdef USE_SDL2_GPU
    return bgc_gfx_font_new_from_bitmap( bmp, NULL, NULL, params[2], params[3], params[4], params[5], params[6], params[7], NULL, params[8], params[9], params[10], params[11], params[12] );
#endif
}

/* --------------------------------------------------------------------------- */
/** FNT_NEW (FILE, GRAPH, CHARSET, WIDTH, HEIGHT, FIRST, LAST, FLAGS, CHARMAP)
 *  Create a new font in memory (returns the font ID)
 */

int64_t libmod_gfx_fnt_new_from_bitmap6( INSTANCE * my, int64_t * params ) {
    bgc_graph * bmp = bgc_gfx_bitmap_get( params[0], params[1] ) ;
    if ( !bmp ) return -1;
#ifdef USE_SDL2
    int64_t ret = bgc_gfx_font_new_from_bitmap( bmp, NULL, params[2], params[3], params[4], params[5], params[6], params[7], string_get( params[8] ), params[9], params[10], params[11], params[12], params[13] );
#endif
#ifdef USE_SDL2_GPU
    int64_t ret = bgc_gfx_font_new_from_bitmap( bmp, NULL, NULL, params[2], params[3], params[4], params[5], params[6], params[7], string_get( params[8] ), params[9], params[10], params[11], params[12], params[13] );
#endif
    string_discard( params[8] );
    return ret;
}

/* --------------------------------------------------------------------------- */
/** FNT_NEW (FILE, GRAPH, CHARSET, WIDTH, HEIGHT, FIRST, LAST, FLAGS)
 *  Create a new font in memory (returns the font ID)
 */

int64_t libmod_gfx_fnt_new_from_bitmap7( INSTANCE * my, int64_t * params ) {
    bgc_graph * bmp = bgc_gfx_bitmap_get( params[0], params[1] ) ;
    if ( !bmp ) return -1;
    bgc_region r = { params[2], params[3], params[4] ? params[2] + params[4] - 1 : 0, params[5] ? params[3] + params[5] - 1 : 0 };
#ifdef USE_SDL2
    return bgc_gfx_font_new_from_bitmap( bmp, &r, params[6], params[7], params[8], params[9], params[10], params[11], NULL, params[12], params[13], params[14], params[15], params[16] );
#endif
#ifdef USE_SDL2_GPU
    return bgc_gfx_font_new_from_bitmap( bmp, NULL, &r, params[6], params[7], params[8], params[9], params[10], params[11], NULL, params[12], params[13], params[14], params[15], params[16] );
#endif
}

/* --------------------------------------------------------------------------- */
/** FNT_NEW (FILE, GRAPH, CHARSET, WIDTH, HEIGHT, FIRST, LAST, FLAGS, CHARMAP)
 *  Create a new font in memory (returns the font ID)
 */

int64_t libmod_gfx_fnt_new_from_bitmap8( INSTANCE * my, int64_t * params ) {
    bgc_graph * bmp = bgc_gfx_bitmap_get( params[0], params[1] ) ;
    if ( !bmp ) return -1;
    bgc_region r = { params[2], params[3], params[4] ? params[2] + params[4] - 1 : 0, params[5] ? params[3] + params[5] - 1 : 0 };
#ifdef USE_SDL2
    int64_t ret = bgc_gfx_font_new_from_bitmap( bmp, &r, params[6], params[7], params[8], params[9], params[10], params[11], string_get( params[12] ), params[13], params[14], params[15], params[16], params[17] );
#endif
#ifdef USE_SDL2_GPU
    int64_t ret = bgc_gfx_font_new_from_bitmap( bmp, NULL, &r, params[6], params[7], params[8], params[9], params[10], params[11], string_get( params[12] ), params[13], params[14], params[15], params[16], params[17] );
#endif
    string_discard( params[12] );
    return ret;
}

/* --------------------------------------------------------------------------- */
/** GET_GLYPH (FONT, GLYPH)
 *  Create a system map as a copy of one of the font glyphs (returns the map ID)
 */

int64_t libmod_gfx_get_glyph( INSTANCE * my, int64_t * params ) {
    return bgc_gfx_font_glyph_get( params[0], params[1] );
}

/* --------------------------------------------------------------------------- */
/** SET_GLYPH (FONT, GLYPH, LIBRARY, GRAPHIC)
 *  Change one of the font's glyphs
 */

int64_t libmod_gfx_set_glyph( INSTANCE * my, int64_t * params ) {
    bgc_graph * map = bgc_gfx_bitmap_get( params[2], params[3] );
    if ( !map ) return 0;
    return bgc_gfx_font_glyph_set( params[0], params[1], map );
}

// /* --------------------------------------------------------------------------- */
// /** SAVE_FNT (FONT, STRING FILENAME)
//  *  Saves a font to disk
//  */
//
// int64_t libmod_gfx_save_fnt( INSTANCE * my, int64_t * params )
// {
//     int r = gr_font_save( params[0], ( char * )string_get( params[1] ) ) ;
//     string_discard( params[1] ) ;
//     return r ;
// }
//
