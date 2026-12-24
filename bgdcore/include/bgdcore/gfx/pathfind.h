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

#ifndef __G_PATHFIND_H
#define __G_PATHFIND_H

#include <bgdcore/export.h>
#include <bgdcore/instance.h>
#include <bgdcore/config.h>

BGC_BEGIN_DECLS

/* --------------------------------------------------------------------------- */

typedef struct _node {
    int64_t g, h;
    int x, y;
    uint32_t parent;            /* node it was reached from, plus 1 (0, none) */
    uint32_t next, prev;        /* open nodes with the same f, plus 1 (0, none) */
} bgc_node;

typedef struct {
    int64_t f;
    uint32_t first, last;       /* nodes plus 1, by order of arrival */
} bgc_path_level;

typedef struct {
    bgc_path_level * level;     /* from the highest f to the lowest */
    uint32_t count, size;
} bgc_path_open;

typedef struct {
    int w, h;
    uint8_t * cell;             /* w * h, bit 0: a path can go through it; the others belong to the search */
    uint32_t * index;           /* w * h, node of the cell; only valid if the search has reached it */
    bgc_node * nodes;           /* only the cells reached */
    uint32_t nnodes, nodes_size;
    bgc_path_open open[ 2 ];    /* from the start, from the end */
} bgc_grid;

/* --------------------------------------------------------------------------- */

#define BGC_PF_DIAG     1

/* --------------------------------------------------------------------------- */

enum {
    BGC_PF_MANHATTAN = 0,
    BGC_PF_EUCLIDEAN,
    BGC_PF_OCTILE,
    BGC_PF_CHEBYSHEV
};

/* --------------------------------------------------------------------------- */

BGC_API bgc_grid * bgc_gfx_path_new( bgc_graph * gr );
BGC_API int64_t * bgc_gfx_path_find( bgc_grid * grid, int startX, int startY, int endX, int endY, int options, int weight, int heuristic );
BGC_API void bgc_gfx_path_destroy( bgc_grid * grid );

/* --------------------------------------------------------------------------- */

BGC_END_DECLS

#endif
