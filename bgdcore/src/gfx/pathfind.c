/*
 *  Copyright (C) SplinterGU (Fenix/BennuGD) (Since 2006)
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
/* Based on PathFinding.js (https://github.com/qiao/PathFinding.js)            */
/* --------------------------------------------------------------------------- */

#include <bgdcore/gfx.h>
#include "gfx_priv.h"
#include <stdlib.h>
#include <string.h>
#include <math.h>

/* --------------------------------------------------------------------------- */
/* Path find                                                                   */
/* --------------------------------------------------------------------------- */



/* --------------------------------------------------------------------------- */
/* Heuristic                                                                   */
/* --------------------------------------------------------------------------- */

/**
 * Manhattan distance.
 * @param {number} dx - Difference in x.
 * @param {number} dy - Difference in y.
 * @return {number} dx + dy
 */
static double manhattan(int dx, int dy) {
    return dx + dy;
}

/**
 * Euclidean distance.
 * @param {number} dx - Difference in x.
 * @param {number} dy - Difference in y.
 * @return {number} sqrt(dx * dx + dy * dy)
 */
static double euclidean(int dx, int dy) {
    return sqrt(dx * dx + dy * dy);
}

/**
 * Octile distance.
 * @param {number} dx - Difference in x.
 * @param {number} dy - Difference in y.
 * @return {number} sqrt(dx * dx + dy * dy) for grids
 */
static double octile(int dx, int dy) {
    double F = sqrt( 2.0f ) - 1.0f;
    return (dx < dy) ? F * dx + dy : F * dy + dx;
}

/**
 * Chebyshev distance.
 * @param {number} dx - Difference in x.
 * @param {number} dy - Difference in y.
 * @return {number} max(int dx, int dy)
 */
static double chebyshev(int dx, int dy) {
    return MAX( dx, dy);
}

/* --------------------------------------------------------------------------- */
/* Grid                                                                        */
/* --------------------------------------------------------------------------- */

bgc_grid * bgc_gfx_path_new( bgc_graph * gr ) {
    if ( !gr ) return NULL;
    SDL_Surface * surface;

#ifdef BGC_GFX_SDL_RENDERER
    bgc_gfx_bitmap_update_surface( gr );
    if ( !gr->surface || gr->surface->format->BitsPerPixel == 1 ) return NULL;
#endif
#ifdef BGC_GFX_SDL_GPU
    bgc_gfx_texture_sync( gr );
    if ( !gr->tex ) return NULL;
#endif

    bgc_grid * grid = ( bgc_grid * ) calloc( 1, sizeof( bgc_grid ) );
    if ( !grid ) return NULL;

#ifdef BGC_GFX_SDL_RENDERER
    surface = gr->surface;
#endif
#ifdef BGC_GFX_SDL_GPU
    surface = GPU_CopySurfaceFromImage( gr->tex );
    if ( !surface ) {
        free( grid );
        return NULL;
    }
#endif

    int w = grid->w = surface->w;
    int h = grid->h = surface->h;

    grid->cell = calloc( ( size_t ) w * h, sizeof( *grid->cell ) );
    grid->index = malloc( ( size_t ) w * h * sizeof( *grid->index ) );
    if ( !grid->cell || !grid->index ) {
        bgc_gfx_path_destroy( grid );
#ifdef BGC_GFX_SDL_GPU
        SDL_FreeSurface( surface );
#endif
        return NULL;
    }

    int x, y;

    switch ( surface->format->BitsPerPixel ) {
        case 8: {
            uint8_t * mem, * pmem = ( (uint8_t *) surface->pixels );
            int pos = 0;
            for ( y = 0; y < h; y++, pmem += surface->pitch )
                for ( mem = pmem, x = 0; x < w; x++ ) {
                    grid->cell[pos++] = *mem++ ? 0 : 1;
                }
            break;
        }

        case 16: {
            uint8_t * pmem = ( (uint8_t *) surface->pixels );
            uint16_t * mem;
            const uint16_t rgb = ~( uint16_t ) surface->format->Amask;
            int pos = 0;
            for ( y = 0; y < h; y++, pmem += surface->pitch )
                for ( mem = ( uint16_t * ) pmem, x = 0; x < w; x++ ) {
                    grid->cell[pos++] = ( *mem++ & rgb ) ? 0 : 1;
                }
            break;
        }

        case 24: {
            uint8_t * mem, * pmem = ( (uint8_t *) surface->pixels );
            int pos = 0;
            for ( y = 0; y < h; y++, pmem += surface->pitch )
                for ( mem = pmem, x = 0; x < w; x++ ) {
                    uint8_t r = *mem++ << surface->format->Rmask;
                    uint8_t g = *mem++ << surface->format->Gmask;
                    uint8_t b = *mem++ << surface->format->Bmask;
                    grid->cell[pos++] = (r | g | b) ? 0 : 1;
                }
            break;
        }

        case 32: {
            uint8_t * pmem = ( (uint8_t *) surface->pixels );
            uint32_t * mem;
            const uint32_t rgb = ~( uint32_t ) surface->format->Amask;
            int pos = 0;
            for ( y = 0; y < h; y++, pmem += surface->pitch )
                for ( mem = ( uint32_t * ) pmem, x = 0; x < w; x++ ) {
                    grid->cell[pos++] = ( *mem++ & rgb ) ? 0 : 1;
                }
            break;
        }
    }
#ifdef BGC_GFX_SDL_GPU
    SDL_FreeSurface( surface );
#endif
    return ( void * ) grid;
}

/* --------------------------------------------------------------------------- */

void bgc_gfx_path_destroy( bgc_grid * grid ) {
    if ( grid ) {
        free( grid->cell );
        free( grid->index );
        free( grid->nodes );
        free( grid->open[ 0 ].level );
        free( grid->open[ 1 ].level );
        free( grid );
    }
}

/* --------------------------------------------------------------------------- */
/* Nodes: only the cells that the search reaches have one, so a big map costs nothing where the search does not go */

#define CELL_WALKABLE   1
#define CELL_START      2       /* reached from the start */
#define CELL_END        4       /* reached from the end */
#define CELL_CLOSED     8

static int node_new( bgc_grid * grid, int x, int y, uint32_t * n ) {
    if ( grid->nnodes == grid->nodes_size ) {
        uint32_t size = grid->nodes_size ? grid->nodes_size * 2 : 1024;
        bgc_node * nodes = realloc( grid->nodes, size * sizeof( bgc_node ) );
        if ( !nodes ) return 0;
        grid->nodes = nodes;
        grid->nodes_size = size;
    }
    bgc_node * node = &grid->nodes[ *n = grid->nnodes++ ];
    memset( node, 0, sizeof( *node ) );
    node->x = x;
    node->y = y;
    grid->index[ x + ( size_t ) y * grid->w ] = *n;
    return 1;
}

/* Leaves the grid ready for another search */
static void nodes_release( bgc_grid * grid ) {
    uint32_t i;
    for ( i = 0; i < grid->nnodes; i++ ) grid->cell[ grid->nodes[ i ].x + ( size_t ) grid->nodes[ i ].y * grid->w ] &= CELL_WALKABLE;
    grid->nnodes = 0;
    grid->open[ 0 ].count = grid->open[ 1 ].count = 0;
}

/* --------------------------------------------------------------------------- */
/* Open nodes: one level for each different f, with its nodes by order of arrival. The lowest f is the last level: the
   next node is always at hand, and a new one goes in it or very near, because its f is close to that of its parent */

/* Position of the level f, or the one where it has to be inserted */
static uint32_t open_level( const bgc_path_open * open, int64_t f ) {
    uint32_t low = 0, high = open->count, near = 8;
    while ( high && near-- ) {
        if ( open->level[ high - 1 ].f >= f ) return open->level[ high - 1 ].f == f ? high - 1 : high;
        high--;
    }
    while ( low < high ) {
        uint32_t mid = ( low + high ) / 2;
        if ( open->level[ mid ].f > f ) low = mid + 1; else high = mid;
    }
    return low;
}

static int open_add( bgc_grid * grid, bgc_path_open * open, uint32_t n, int64_t f ) {
    uint32_t l = open_level( open, f );
    bgc_node * node = &grid->nodes[ n ];

    node->next = 0;
    if ( l < open->count && open->level[ l ].f == f ) {
        node->prev = open->level[ l ].last;
        grid->nodes[ node->prev - 1 ].next = n + 1;
        open->level[ l ].last = n + 1;
        return 1;
    }

    if ( open->count == open->size ) {
        uint32_t size = open->size ? open->size * 2 : 64;
        bgc_path_level * level = realloc( open->level, size * sizeof( *level ) );
        if ( !level ) return 0;
        open->level = level;
        open->size = size;
    }
    memmove( &open->level[ l + 1 ], &open->level[ l ], ( open->count - l ) * sizeof( *open->level ) );
    open->count++;
    open->level[ l ].f = f;
    open->level[ l ].first = open->level[ l ].last = n + 1;
    node->prev = 0;
    return 1;
}

static void open_remove( bgc_grid * grid, bgc_path_open * open, uint32_t l, uint32_t n ) {
    bgc_node * node = &grid->nodes[ n ];
    if ( node->prev ) grid->nodes[ node->prev - 1 ].next = node->next; else open->level[ l ].first = node->next;
    if ( node->next ) grid->nodes[ node->next - 1 ].prev = node->prev; else open->level[ l ].last = node->prev;
    if ( !open->level[ l ].first ) {
        open->count--;
        memmove( &open->level[ l ], &open->level[ l + 1 ], ( open->count - l ) * sizeof( *open->level ) );
    }
}

/* --------------------------------------------------------------------------- */

/* From the start to nodeA (parents of nodeA, reversed) and from nodeB to the end */
static int64_t * return_path_results( bgc_grid * grid, uint32_t nodeA, uint32_t nodeB ) {
    const bgc_node * nodes = grid->nodes;
    size_t countA = 0, countB = 0;
    uint32_t i;

    for ( i = nodeA + 1; i; i = nodes[ i - 1 ].parent ) countA++;
    for ( i = nodeB + 1; i; i = nodes[ i - 1 ].parent ) countB++;

    int64_t * results = malloc( ( countA + countB + 1 ) * 2 * sizeof( int64_t ) ), * p;
    if ( !results ) return NULL;

    p = results + countA * 2;
    for ( i = nodeA + 1; i; i = nodes[ i - 1 ].parent ) {
        *--p = nodes[ i - 1 ].y;
        *--p = nodes[ i - 1 ].x;
    }
    p = results + countA * 2;
    for ( i = nodeB + 1; i; i = nodes[ i - 1 ].parent ) {
        *p++ = nodes[ i - 1 ].x;
        *p++ = nodes[ i - 1 ].y;
    }
    *p++ = -1;
    *p++ = -1;

    return results;
}

/* --------------------------------------------------------------------------- */
/*                                                                             */
/* --------------------------------------------------------------------------- */

typedef struct {
    bgc_grid * grid;
    int weight;
    double ( * heuristic )( int dx, int dy );
    int64_t * results;
} search;

/* Looks at the cell (x,y) from a node whose g is `from_g`; (dx,dy) is the cell that the heuristic measures to.
   1: the search is over */
static inline int check_neighbor( search * s, uint32_t from, int64_t from_g, int x, int y, int dx, int dy, int iam ) {
    bgc_grid * grid = s->grid;

    if ( x < 0 || x >= grid->w || y < 0 || y >= grid->h ) return 0;

    size_t pos = x + ( size_t ) y * grid->w;
    int cell = grid->cell[ pos ];
    if ( !( cell & CELL_WALKABLE ) || ( cell & CELL_CLOSED ) ) return 0;

    bgc_path_open * open = &grid->open[ iam == CELL_END ];
    int64_t g = from_g + 1;     /* the same for a diagonal: g is an integer and sqrt(2) was always cut to 1 */
    bgc_node * node;
    uint32_t n;

    if ( !( cell & ( CELL_START | CELL_END ) ) ) {
        if ( !node_new( grid, x, y, &n ) ) return 1;
        grid->cell[ pos ] = cell | iam;
        node = &grid->nodes[ n ];
    } else {
        n = grid->index[ pos ];
        if ( !( cell & iam ) ) {
            s->results = iam == CELL_START ? return_path_results( grid, from, n ) : return_path_results( grid, n, from );
            return 1;
        }
        node = &grid->nodes[ n ];
        if ( g >= node->g ) return 0;
        open_remove( grid, open, open_level( open, node->g + node->h ), n );
    }

    node->g = g;
    if ( !node->h ) {
        int ax = abs( x - dx ), ay = abs( y - dy );
        node->h = s->heuristic == manhattan ? ( int64_t ) s->weight * ( ax + ay ) : ( int64_t ) ( s->weight * s->heuristic( ax, ay ) );
    }
    node->parent = from + 1;
    return !open_add( grid, open, n, node->g + node->h );
}

/* Closes the best open node of one side and looks around it. 1: the search is over */
static int advance( search * s, int options, int iam, int startX, int startY, int endX, int endY ) {
    bgc_grid * grid = s->grid;
    bgc_path_open * open = &grid->open[ iam == CELL_END ];
    int dx = iam == CELL_START ? endX : startX, dy = iam == CELL_START ? endY : startY;

    if ( !open->count ) return 1;

    uint32_t n = open->level[ open->count - 1 ].first - 1;
    open_remove( grid, open, open->count - 1, n );

    int x = grid->nodes[ n ].x, y = grid->nodes[ n ].y;
    int64_t g = grid->nodes[ n ].g;
    grid->cell[ x + ( size_t ) y * grid->w ] |= CELL_CLOSED;

    if ( check_neighbor( s, n, g, x, y - 1, dx, dy, iam ) ||
         check_neighbor( s, n, g, x + 1, y, dx, dy, iam ) ||
         check_neighbor( s, n, g, x, y + 1, dx, dy, iam ) ||
         check_neighbor( s, n, g, x - 1, y, dx, dy, iam ) ) return 1;

    if ( options & BGC_PF_DIAG )
        if ( check_neighbor( s, n, g, x - 1, y - 1, startX, startY, iam ) ||
             check_neighbor( s, n, g, x + 1, y - 1, startX, startY, iam ) ||
             check_neighbor( s, n, g, x + 1, y + 1, startX, startY, iam ) ||
             check_neighbor( s, n, g, x - 1, y + 1, startX, startY, iam ) ) return 1;

    return 0;
}

/* --------------------------------------------------------------------------- */
/* Bidirectional AStart finder                                                 */
/* --------------------------------------------------------------------------- */

int64_t * bgc_gfx_path_find_biastar( bgc_grid * grid, int startX, int startY, int endX, int endY, int options, int weight, double ( * heuristic )( int dx, int dy ) ) {
    if ( !grid ||
         startX < 0 || startX >= grid->w ||
         startY < 0 || startY >= grid->h ||
         endX   < 0 || endX   >= grid->w ||
         endY   < 0 || endY   >= grid->h )
        return NULL;

    search s = { grid, weight <= 1 ? 1 : weight, heuristic, NULL };
    uint32_t a, b;

    if ( node_new( grid, startX, startY, &a ) ) {
        grid->cell[ startX + ( size_t ) startY * grid->w ] |= CELL_START;
        if ( startX == endX && startY == endY ) b = a;
        else if ( !node_new( grid, endX, endY, &b ) ) {
            nodes_release( grid );
            return NULL;
        }
        size_t end = endX + ( size_t ) endY * grid->w;
        grid->cell[ end ] = ( grid->cell[ end ] & CELL_WALKABLE ) | CELL_END;

        if ( open_add( grid, &grid->open[ 0 ], a, 0 ) && open_add( grid, &grid->open[ 1 ], b, 0 ) )
            while ( grid->open[ 0 ].count && grid->open[ 1 ].count )
                if ( advance( &s, options, CELL_START, startX, startY, endX, endY ) ||
                     advance( &s, options, CELL_END, startX, startY, endX, endY ) ) break;
    }

    /* already there: a path of one point */
    if ( s.results && startX == endX && startY == endY ) s.results[ 2 ] = s.results[ 3 ] = -1;

    nodes_release( grid );
    return s.results;
}

/* --------------------------------------------------------------------------- */

int64_t * bgc_gfx_path_find( bgc_grid * grid, int startX, int startY, int endX, int endY, int options, int weight, int heuristic ) {

    double ( * heuristic_fn )( int dx, int dy );

    switch ( heuristic ) {
        default:
        case BGC_PF_MANHATTAN:
            if ( options & BGC_PF_DIAG )    heuristic_fn = octile; // If diagonals not manhattan allowed
            else                        heuristic_fn = manhattan;
            break;

        case BGC_PF_EUCLIDEAN:
            heuristic_fn = euclidean;
            break;

        case BGC_PF_OCTILE:
            heuristic_fn = octile;
            break;

        case BGC_PF_CHEBYSHEV:
            heuristic_fn = chebyshev;
            break;
    }

    return bgc_gfx_path_find_biastar( grid, startX, startY, endX, endY, options, weight, heuristic_fn );
}

/* --------------------------------------------------------------------------- */
