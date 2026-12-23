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

#include <bgdcore/rterror.h>
#include <bgdcore/gfx.h>
#include "gfx_priv.h"
#include <stdio.h>
#include <stdlib.h>
#include <math.h>

/* --------------------------------------------------------------------------- */

/* Indicadores de bloqueo */
#define GRAPH_HWRAP BGC_SCROLL_HWRAP
#define GRAPH_VWRAP BGC_SCROLL_VWRAP
#define BACK_HWRAP BGC_SCROLL_BACK_HWRAP
#define BACK_VWRAP BGC_SCROLL_BACK_VWRAP

/* --------------------------------------------------------------------------- */

int64_t bgc_gfx_scrolls_objects[ BGC_MAX_SCROLLS ] = { 0 };
bgc_scrolldata bgc_gfx_scrolls[ BGC_MAX_SCROLLS ];

/* --------------------------------------------------------------------------- */

static void draw_scroll( void * what, bgc_region * clip );
static int info_scroll( void * what, bgc_region * clip, int64_t * z, int64_t * drawme );

/* --------------------------------------------------------------------------- */

void bgc_gfx_scroll_region( int64_t n, bgc_region * r ) {
    if ( n < 0 || n >= BGC_MAX_SCROLLS ) return;

    /* Corrected from x,y... to posx,posy... so out_region works fine */
    r->x  -= bgc_gfx_scrolls[n].posx0;
    r->y  -= bgc_gfx_scrolls[n].posy0;
    r->x2 -= bgc_gfx_scrolls[n].posx0;
    r->y2 -= bgc_gfx_scrolls[n].posy0;
}

/* --------------------------------------------------------------------------- */

void bgc_gfx_scroll_start( int64_t n, int64_t fileid, int64_t graphid, int64_t filebackid, int64_t backid, int64_t region, int64_t flags, int64_t destfile, int64_t destid ) {
    if ( n >= 0 && n < BGC_MAX_SCROLLS ) {
        if ( region < 0 || region >= BGC_MAX_REGIONS ) region = 0;

        bgc_gfx_scrolls[n].active       = 1;
        bgc_gfx_scrolls[n].fileid       = fileid;
        bgc_gfx_scrolls[n].graphid      = graphid;
        bgc_gfx_scrolls[n].filebackid   = filebackid;
        bgc_gfx_scrolls[n].backid       = backid;
        bgc_gfx_scrolls[n].region       = &bgc_gfx_regions[region];
        bgc_gfx_scrolls[n].flags        = flags;
        bgc_gfx_scrolls[n].destfile     = destfile;
        bgc_gfx_scrolls[n].destid       = destid;

        if ( bgc_gfx_scrolls_objects[n] ) bgc_gfx_destroy_object( bgc_gfx_scrolls_objects[n] );
        bgc_gfx_scrolls_objects[n] = ( int64_t ) bgc_gfx_new_object( 0, info_scroll, draw_scroll, ( void * ) ( intptr_t ) n );
    }
}

/* --------------------------------------------------------------------------- */

void bgc_gfx_scroll_stop( int64_t n ) {
    if ( n >= 0 && n < BGC_MAX_SCROLLS ) {
        if ( bgc_gfx_scrolls_objects[n] ) {
            bgc_gfx_destroy_object( bgc_gfx_scrolls_objects[n] );
            bgc_gfx_scrolls_objects[n] = 0;
            bgc_gfx_scrolls[n].active = 0;
        }
    }
}

/* --------------------------------------------------------------------------- */

void bgc_gfx_scroll_update( int64_t n ) {
    int64_t w, h;

    bgc_region bbox;
    bgc_graph * graph, * back;

    bgc_scroll_extra_data * data;

    if ( bgc__gfx_hold() ) return;

    if ( n < 0 || n >= BGC_MAX_SCROLLS ) return;

    if ( !bgc_gfx_scrolls[n].active || !bgc_gfx_scrolls[n].region || ( !bgc_gfx_scrolls[n].graphid && !bgc_gfx_scrolls[n].backid ) ) return;

    graph = bgc_gfx_scrolls[n].graphid ? bgc_gfx_bitmap_get( bgc_gfx_scrolls[n].fileid, bgc_gfx_scrolls[n].graphid ) : NULL;
    back  = bgc_gfx_scrolls[n].backid  ? bgc_gfx_bitmap_get( bgc_gfx_scrolls[n].filebackid, bgc_gfx_scrolls[n].backid )  : NULL;

    if ( !graph && !back ) return;

    data = &(bgc_gfx_state.scroll_extra )[n];

    w = bgc_gfx_scrolls[n].region->x2 - bgc_gfx_scrolls[n].region->x + 1;
    h = bgc_gfx_scrolls[n].region->y2 - bgc_gfx_scrolls[n].region->y + 1;

    bgc_gfx_scrolls[n].z       = data->z;
    bgc_gfx_scrolls[n].ratio   = data->ratio;
    bgc_gfx_scrolls[n].camera  = bgc_instance_get( data->camera );
    if ( bgc_gfx_scrolls[n].camera && !bgc_gfx_scrolls[n].camera->render ) bgc_gfx_scrolls[n].camera = NULL;
    bgc_gfx_scrolls[n].speed   = data->speed;

    if ( data->follows < 0 || data->follows >= BGC_MAX_SCROLLS )    bgc_gfx_scrolls[n].follows = 0;
    else                                                        bgc_gfx_scrolls[n].follows = &bgc_gfx_scrolls[data->follows];

    if ( data->region1 < 0 || data->region1 >= BGC_MAX_REGIONS )    bgc_gfx_scrolls[n].region1 = 0;
    else                                                        bgc_gfx_scrolls[n].region1 = &bgc_gfx_regions[data->region1];

    if ( data->region2 < 0 || data->region2 >= BGC_MAX_REGIONS )    bgc_gfx_scrolls[n].region2 = 0;
    else                                                        bgc_gfx_scrolls[n].region2 = &bgc_gfx_regions[data->region2];

    /* Actualiza las variables globales (perseguir la camara, etc) */

    if ( bgc_gfx_scrolls[n].follows ) {
        if ( bgc_gfx_scrolls[n].ratio ) {
            data->x0 = bgc_gfx_scrolls[n].follows->x0 * 100.0 / bgc_gfx_scrolls[n].ratio;
            data->y0 = bgc_gfx_scrolls[n].follows->y0 * 100.0 / bgc_gfx_scrolls[n].ratio;
        }
        else {
            data->x0 = bgc_gfx_scrolls[n].follows->x0;
            data->y0 = bgc_gfx_scrolls[n].follows->y0;
        }
    }

    if ( bgc_gfx_scrolls[n].camera ) {
        /* Mira a ver si entra dentro de la region 1 o 2 */

        double cx, cy, speed;

        speed = bgc_gfx_scrolls[n].speed;
        if ( bgc_gfx_scrolls[n].speed == 0.0 ) speed = 9999999;

        /* Update speed */

        bgc_graph * gr;

        if (( gr = bgc_gfx_instance_graph( bgc_gfx_scrolls[n].camera ) ) ) {
            bgc_gfx_instance_get_bbox( bgc_gfx_scrolls[n].camera, gr, &bbox );

            double x0, y0, x1, y1;

            x0 = bbox.x - data->x0;
            y0 = bbox.y - data->y0;
            x1 = bbox.x2 - data->x0;
            y1 = bbox.y2 - data->y0;

            if ( bgc_gfx_scrolls[n].region1 &&
                    (
                        x0 < bgc_gfx_scrolls[n].region1->x2 && y0 < bgc_gfx_scrolls[n].region1->y2 &&
                        x1 > bgc_gfx_scrolls[n].region1->x  && y1 > bgc_gfx_scrolls[n].region1->y
                    )
               ) {
                speed = 0.0;
            }
            else
                if ( bgc_gfx_scrolls[n].region2 ) {
                    if ( x0 > bgc_gfx_scrolls[n].region2->x2 ) speed = ( x0 - bgc_gfx_scrolls[n].region2->x2 );
                    if ( y0 > bgc_gfx_scrolls[n].region2->y2 ) speed = ( y0 - bgc_gfx_scrolls[n].region2->y2 );
                    if ( x1 < bgc_gfx_scrolls[n].region2->x  ) speed = ( bgc_gfx_scrolls[n].region2->x - x1  );
                    if ( y1 < bgc_gfx_scrolls[n].region2->y  ) speed = ( bgc_gfx_scrolls[n].region2->y - y1  );
                }
        }

        /* Forzar a que esté en el centro de la ventana */

        cx = ((bgc_render *)(bgc_gfx_scrolls[n].camera)->render)->x;
        cy = ((bgc_render *)(bgc_gfx_scrolls[n].camera)->render)->y;

        BGC_RESOLXY(bgc_gfx_scrolls[n].camera, cx, cy );

        cx -= w / 2.0;
        cy -= h / 2.0;

        if ( data->x0 < cx ) data->x0 = MIN( data->x0 + speed, cx );
        if ( data->y0 < cy ) data->y0 = MIN( data->y0 + speed, cy );
        if ( data->x0 > cx ) data->x0 = MAX( data->x0 - speed, cx );
        if ( data->y0 > cy ) data->y0 = MAX( data->y0 - speed, cy );
    }

    /* Scrolls no c�clicos y posici�n del background */

    if ( graph ) {
        if ( !( bgc_gfx_scrolls[n].flags & GRAPH_HWRAP ) ) data->x0 = MAX( 0, MIN( data->x0, ( int64_t )graph->width  - w ) );
        if ( !( bgc_gfx_scrolls[n].flags & GRAPH_VWRAP ) ) data->y0 = MAX( 0, MIN( data->y0, ( int64_t )graph->height - h ) );
    }

    if ( bgc_gfx_scrolls[n].ratio ) {
        data->x1 = data->x0 * 100.0 / bgc_gfx_scrolls[n].ratio;
        data->y1 = data->y0 * 100.0 / bgc_gfx_scrolls[n].ratio;
    }

    if ( back ) {
        if ( !( bgc_gfx_scrolls[n].flags & BACK_HWRAP ) ) data->x1 = MAX( 0, MIN( data->x1, ( int64_t )back->width  - w ) );
        if ( !( bgc_gfx_scrolls[n].flags & BACK_VWRAP ) ) data->y1 = MAX( 0, MIN( data->y1, ( int64_t )back->height - h ) );
    }

    /* Actualiza la posici�n del scroll seg�n las variables globales */

    bgc_gfx_scrolls[n].posx0 = data->x0;
    bgc_gfx_scrolls[n].posy0 = data->y0;
    if ( graph ) {
        bgc_gfx_scrolls[n].x0 = fmod( data->x0, ( int64_t ) graph->width );
        bgc_gfx_scrolls[n].y0 = fmod( data->y0, ( int64_t ) graph->height );
        if ( bgc_gfx_scrolls[n].x0 < 0.0 ) bgc_gfx_scrolls[n].x0 += graph->width;
        if ( bgc_gfx_scrolls[n].y0 < 0.0 ) bgc_gfx_scrolls[n].y0 += graph->height;
    }

    if ( back ) {
        bgc_gfx_scrolls[n].x1 = fmod( data->x1, ( int64_t ) back->width );
        bgc_gfx_scrolls[n].y1 = fmod( data->y1, ( int64_t ) back->height );
        if ( bgc_gfx_scrolls[n].x1 < 0.0 ) bgc_gfx_scrolls[n].x1 += back->width;
        if ( bgc_gfx_scrolls[n].y1 < 0.0 ) bgc_gfx_scrolls[n].y1 += back->height;
    }
}

/* --------------------------------------------------------------------------- */

static int compare_instances( const void * ptr1, const void * ptr2 ) {
    const bgc_instance * i1 = *( const bgc_instance ** )ptr1;
    const bgc_instance * i2 = *( const bgc_instance ** )ptr2;

    int64_t ret = (int64_t)((bgc_render *)(i2)->render)->z - (int64_t)((bgc_render *)(i1)->render)->z;

    return !ret ? (i1)->h->id - (i2)->h->id : ret;
}

/* --------------------------------------------------------------------------- */

void bgc_gfx_scroll_draw( int64_t n, bgc_region * clipping ) {
    double x, y, cx, cy;

    static bgc_instance ** proclist = 0;
    static int64_t proclist_reserved = 0;
    int64_t proclist_count;
    bgc_region r;

    bgc_graph * graph, * back, * dest = NULL;

    bgc_scroll_extra_data * data;
    bgc_instance * i;

    if ( n < 0 || n >= BGC_MAX_SCROLLS ) return;

    if ( !bgc_gfx_scrolls[n].active || !bgc_gfx_scrolls[n].region || ( !bgc_gfx_scrolls[n].graphid && !bgc_gfx_scrolls[n].backid ) ) return;

    graph = bgc_gfx_scrolls[n].graphid ? bgc_gfx_bitmap_get( bgc_gfx_scrolls[n].fileid, bgc_gfx_scrolls[n].graphid ) : NULL;
    back  = bgc_gfx_scrolls[n].backid  ? bgc_gfx_bitmap_get( bgc_gfx_scrolls[n].filebackid, bgc_gfx_scrolls[n].backid )  : NULL;

    if ( !graph && !back ) return;

    data = &(bgc_gfx_state.scroll_extra )[n];

    dest = bgc_gfx_scrolls[n].destid ? bgc_gfx_bitmap_get( bgc_gfx_scrolls[n].destfile, bgc_gfx_scrolls[n].destid ) : NULL;

    /* Dibuja el fondo */

    r = *bgc_gfx_scrolls[n].region;
    if ( !dest && clipping ) bgc_gfx_region_union( &r, clipping );

    /* Clear destination */
    if ( dest ) bgc_gfx_clear( dest );

    if ( back ) {
        if ( back->ncpoints > 0 && back->cpoints[0].x != BGC_CPOINT_UNDEFINED ) {
            cx = back->cpoints[0].x;
            cy = back->cpoints[0].y;
        }
        else {
            cx = back->width / 2.0;
            cy = back->height / 2.0;
        }

        bgc_gfx_shader_activate( ( bgc_shader * ) ( intptr_t ) data->shader2 );
        if ( data->shader_params2 ) bgc_gfx_shader_apply_parameters( ( bgc_shader_parameters * ) ( intptr_t ) data->shader_params2 );

        y = bgc_gfx_scrolls[n].region->y - bgc_gfx_scrolls[n].y1;
        while ( y < bgc_gfx_scrolls[n].region->y2 ) {
            x = bgc_gfx_scrolls[n].region->x - bgc_gfx_scrolls[n].x1;
            while ( x < bgc_gfx_scrolls[n].region->x2 ) {
                bgc_gfx_blit(    dest,
                            &r,
                            x + cx, y + cy,
                            data->flags2,
                            0,
                            100,
                            100,
                            BGC_POINT_UNDEFINED,
                            BGC_POINT_UNDEFINED,
                            back,
                            NULL,
                            data->alpha2,
                            data->color_r2,
                            data->color_g2,
                            data->color_b2,
                            data->blend_mode2,
                            &data->custom_blend_mode2
                        );
                x += back->width;
            }
            y += back->height;
        }
    }

    /* Dibuja el primer plano */

    if ( graph ) {
        if ( graph->ncpoints > 0 && graph->cpoints[0].x != BGC_CPOINT_UNDEFINED ) {
            cx = graph->cpoints[0].x;
            cy = graph->cpoints[0].y;
        }
        else {
            cx = graph->width / 2.0;
            cy = graph->height / 2.0;
        }

        bgc_gfx_shader_activate( ( bgc_shader * ) ( intptr_t ) data->shader1 );
        if ( data->shader_params1 ) bgc_gfx_shader_apply_parameters( ( bgc_shader_parameters * ) ( intptr_t ) data->shader_params1 );

        y = bgc_gfx_scrolls[n].region->y - bgc_gfx_scrolls[n].y0;
        while ( y < bgc_gfx_scrolls[n].region->y2 ) {
            x = bgc_gfx_scrolls[n].region->x - bgc_gfx_scrolls[n].x0;
            while ( x < bgc_gfx_scrolls[n].region->x2 ) {
                bgc_gfx_blit(    dest,
                            &r,
                            x + cx,
                            y + cy,
                            data->flags1,
                            0,
                            100,
                            100,
                            BGC_POINT_UNDEFINED,
                            BGC_POINT_UNDEFINED,
                            graph,
                            NULL,
                            data->alpha,
                            data->color_r,
                            data->color_g,
                            data->color_b,
                            data->blend_mode1,
                            &data->custom_blend_mode1
                        );
                x += graph->width;
            }
            y += graph->height;
        }
    }

    /* Crea una lista ordenada de instancias a dibujar */

    i = bgc_instance_first();
    proclist_count = 0;
    while ( i ) {
        if ( (i)->render && ((bgc_render *)(i)->render)->ctype == BGC_C_SCROLL &&
             ( (i)->h->status & ( BGC_STATUS_RUNNING | BGC_STATUS_FROZEN ) )
           ) {
            if ( ((bgc_render *)(i)->render)->cnumber && !( ((bgc_render *)(i)->render)->cnumber & ( ( int64_t ) 1 << n ) ) ) {
                i = bgc_instance_next( i );
                continue;
            }

            if ( proclist_count == proclist_reserved ) {
                proclist_reserved += 16;
                bgc_instance ** pl = ( bgc_instance ** ) realloc( proclist, sizeof( bgc_instance * ) * proclist_reserved );
                if ( !pl ) {
                    /* error de ejecucion del core: lo trata ONERROR (o es fatal al final del frame); sin memoria, este scroll se pinta
                       solo con los procesos ya reunidos */
                    bgc_rt_error_raise( BGC_ERR_OTHER, "scroll: no hay memoria para la lista de procesos" );
                    proclist_reserved -= 16;
                    break;
                }
                proclist = pl;
            }

            proclist[proclist_count++] = i;
        }
        i = bgc_instance_next( i );
    }

    if ( proclist_count ) {
        /* Ordena la listilla */
        qsort( proclist, proclist_count, sizeof( bgc_instance * ), compare_instances );

        int64_t nproc;

        /* Visualiza los procesos */
        for ( nproc = 0; nproc < proclist_count; nproc++ ) {
            x = ((bgc_render *)(proclist[nproc])->render)->x;
            y = ((bgc_render *)(proclist[nproc])->render)->y;
            BGC_RESOLXY(proclist[nproc], x, y );
            bgc_gfx_draw_instance_at( proclist[nproc], &r, x - bgc_gfx_scrolls[n].posx0 + bgc_gfx_scrolls[n].region->x, y - bgc_gfx_scrolls[n].posy0 + bgc_gfx_scrolls[n].region->y, dest );
        }
    }
}

/* --------------------------------------------------------------------------- */

static void draw_scroll( void * what, bgc_region * clip ) {
    bgc_gfx_scroll_draw( ( int64_t ) ( intptr_t ) what, clip );
}

/* --------------------------------------------------------------------------- */

static int info_scroll( void * what, bgc_region * clip, int64_t * z, int64_t * drawme ) {
    int64_t n = ( int64_t ) ( intptr_t ) what;
    * z = bgc_gfx_scrolls[n].z;
    * drawme = 1;
    if ( clip ) * clip = * bgc_gfx_scrolls[n].region;
    bgc_gfx_scroll_update( n );
    return 1;
}

/* --------------------------------------------------------------------------- */
