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

#ifndef __SCROLL_H
#define __SCROLL_H

/* flags of bgc_gfx_scroll_start */
#define BGC_SCROLL_HWRAP        1       /* the graphic repeats horizontally */
#define BGC_SCROLL_VWRAP        2       /* ... vertically */
#define BGC_SCROLL_BACK_HWRAP   4       /* the background repeats horizontally */
#define BGC_SCROLL_BACK_VWRAP   8       /* ... vertically */

#include <bgdcore/export.h>
#include <bgdcore/instance.h>
#include <bgdcore/config.h>
#include <bgdcore/gfx/state_layout.h>

BGC_BEGIN_DECLS

/* --------------------------------------------------------------------------- */

#define BGC_C_SCROLL        1

#define BGC_MAX_SCROLLS     64

/* --------------------------------------------------------------------------- */

#ifndef __BGDC__

#ifdef _MSC_VER
#pragma pack(push, 1)
#endif

#ifdef __GNUC__
#define __PACKED __attribute__ ((packed))
#pragma pack(1)
#else
#define __PACKED
#define inline __inline
#endif

typedef struct _scrolldata {
    int64_t fileid;
    int64_t graphid;
    int64_t filebackid;
    int64_t backid;
    bgc_region * region;
    int64_t flags;

    double x0, y0;
    double posx0, posy0;
    double x1, y1;
    int64_t z;

    bgc_instance * camera;

    double ratio;
    double speed;
    bgc_region * region1;
    bgc_region * region2;

    int64_t destfile;
    int64_t destid;

    int64_t active;

    struct _scrolldata * follows;
} __PACKED bgc_scrolldata;

typedef struct _scroll_Extra_data {
    BGC_SCROLL_FIELDS(BGC_LAYOUT_AS_C)
} __PACKED bgc_scroll_extra_data;

#ifdef __GNUC__
#pragma pack()
#endif

#ifdef _MSC_VER
#pragma pack(pop)
#endif

/* --------------------------------------------------------------------------- */

BGC_API extern bgc_scrolldata bgc_gfx_scrolls[ BGC_MAX_SCROLLS ];

/* --------------------------------------------------------------------------- */

BGC_API void bgc_gfx_scroll_start( int64_t n, int64_t fileid, int64_t graphid, int64_t filebackid, int64_t backid, int64_t region, int64_t flags, int64_t destfile, int64_t destid );
BGC_API void bgc_gfx_scroll_stop( int64_t n );
BGC_API void bgc_gfx_scroll_update( int64_t n );
BGC_API void bgc_gfx_scroll_draw( int64_t n, bgc_region * clipping );
BGC_API void bgc_gfx_scroll_region( int64_t n, bgc_region * r );

/* --------------------------------------------------------------------------- */

#endif
BGC_END_DECLS

#endif
