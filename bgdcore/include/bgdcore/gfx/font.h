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

#ifndef __FONT_H
#define __FONT_H

#include <bgdcore/export.h>
#include <bgdcore/instance.h>
#include <bgdcore/config.h>

BGC_BEGIN_DECLS

#include <bgdcore/gfx/bitmap.h>

/* -------------------------------------------------------------------------- */

#define BGC_MAX_FONTS       256
#define BGC_MAX_GLYPH       256

/* -------------------------------------------------------------------------- */

enum {
    BGC_NFB_VARIABLEWIDTH = 0,
    BGC_NFB_FIXEDWIDTH,
    BGC_NFB_FIXEDWIDTHCENTER
};

enum {
    BGC_CHARSET_ISO8859 = 0,
    BGC_CHARSET_CP850,
    BGC_CHARSET_UTF8
};

/* -------------------------------------------------------------------------- */

#ifndef __BGDC__

/* -------------------------------------------------------------------------- */

typedef struct _font {
    int64_t charset;
    bgc_graph * fontmap;

    struct _glyph {
        BGC_EXTENSION union {
            bgc_graph * glymap;
            bgc_rect fontsource; // Used if fontmap
        };
        int64_t xoffset;
        int64_t yoffset;
        int64_t xadvance;
        int64_t yadvance;
    } glyph[BGC_MAX_GLYPH];

    int64_t maxheight;
    int64_t maxwidth;
} bgc_font;

/* -------------------------------------------------------------------------- */

BGC_API extern bgc_font * bgc_gfx_fonts[BGC_MAX_FONTS];

/* -------------------------------------------------------------------------- */

BGC_API void bgc_gfx_font_destroy( int64_t fontid );
BGC_API bgc_font * bgc_gfx_font_get( int64_t id );
BGC_API int64_t bgc_gfx_font_new( int64_t charset );
#ifdef BGC_GFX_SDL_RENDERER
BGC_API int64_t bgc_gfx_font_new_from_bitmap( bgc_graph * map, bgc_region * clip, int64_t charset, int64_t width, int64_t height, int64_t first, int64_t last, int64_t options, const unsigned char * charmap, int64_t cell_width, int64_t cell_height, int64_t cell_margin_left, int64_t cell_margin_top, int64_t spacing );
#endif
#ifdef BGC_GFX_SDL_GPU
BGC_API int64_t bgc_gfx_font_new_from_bitmap( bgc_graph * map, bgc_surface * source, bgc_region * clip, int64_t charset, int64_t width, int64_t height, int64_t first, int64_t last, int64_t options, const unsigned char * charmap, int64_t cell_width, int64_t cell_height, int64_t cell_margin_left, int64_t cell_margin_top, int64_t spacing );
#endif
BGC_API int bgc_gfx_font_systemfont(void);
BGC_API void bgc_gfx_font_init(void);

/* -------------------------------------------------------------------------- */

#endif

BGC_END_DECLS

#endif
