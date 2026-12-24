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

#include <bgdcore/gfx.h>
#include "gfx_priv.h"
#include <stdlib.h>
#include <string.h>

/* --------------------------------------------------------------------------- */

static int64_t sequencer = 0;

/* Destroyed objects, kept to be used again */
static bgc_render_object * free_objects = NULL;
static int free_count = 0;

static void object_free( bgc_render_object * object ) {
    if ( free_count >= BGC_OBJECTS_KEPT ) { free( object ); return; }
    object->next = free_objects;
    free_objects = object;
    free_count++;
}

// descending order
bgc_render_container * bgc_gfx_sorted_object_list = NULL;
bgc_render_container * bgc_gfx_pivot_container = NULL; // used as random pivot, for reduce search iterations

/* --------------------------------------------------------------------------- */

bgc_render_container * bgc_gfx_search_container( int64_t key ) {
    bgc_render_container * ctr = NULL;

    if ( !bgc_gfx_sorted_object_list ) return NULL;

    if ( !bgc_gfx_pivot_container ) {
        for ( ctr = bgc_gfx_sorted_object_list; ctr && ctr->key > key; ctr = ctr->next );
    } else if ( bgc_gfx_pivot_container->key == key ) {
        return bgc_gfx_pivot_container;
    } else if ( bgc_gfx_pivot_container->key > key ) { // next
        for ( ctr = bgc_gfx_pivot_container; ctr && ctr->key > key; ctr = ctr->next );
    } else {
        for ( ctr = bgc_gfx_pivot_container; ctr && ctr->key < key; ctr = ctr->prev );
    }

    if ( ctr && ctr->key == key ) return bgc_gfx_pivot_container = ctr;

    return NULL;
}

/* --------------------------------------------------------------------------- */

bgc_render_container * bgc_gfx_get_container( int64_t key ) {
    bgc_render_container * ctr = NULL, * prev_ctr = NULL, * next_ctr = NULL, * new_ctr = NULL;

    if ( bgc_gfx_sorted_object_list ) {
        if ( !bgc_gfx_pivot_container ) {
            for ( ctr = bgc_gfx_sorted_object_list; ctr && ctr->key > key; ctr = ( prev_ctr = ctr )->next );
            next_ctr = ctr;
        } else if ( bgc_gfx_pivot_container->key == key ) {
            return bgc_gfx_pivot_container;
        } else if ( bgc_gfx_pivot_container->key > key ) { // next
            for ( ctr = bgc_gfx_pivot_container; ctr && ctr->key > key; ctr = ( prev_ctr = ctr )->next );
            next_ctr = ctr;
        } else {
            for ( ctr = bgc_gfx_pivot_container; ctr && ctr->key < key; ctr = ( next_ctr = ctr )->prev );
            prev_ctr = ctr;
        }
        if ( ctr && ctr->key == key ) return bgc_gfx_pivot_container = ctr;
    }

    new_ctr = ( bgc_render_container * ) malloc( sizeof( bgc_render_container ) );
    if ( !new_ctr ) return NULL;

    new_ctr->key = key;
    new_ctr->first_in_key = NULL;

    new_ctr->next = next_ctr;
    new_ctr->prev = prev_ctr;

    if ( next_ctr ) next_ctr->prev = new_ctr;
    if ( prev_ctr ) prev_ctr->next = new_ctr;

    if ( next_ctr == bgc_gfx_sorted_object_list ) bgc_gfx_sorted_object_list = new_ctr;

    bgc_gfx_pivot_container = new_ctr;

    return new_ctr;
}

/* --------------------------------------------------------------------------- */

void bgc_gfx_destroy_container( bgc_render_container * ctr ) {
    if ( bgc_gfx_pivot_container == ctr && bgc_gfx_pivot_container ) {
        if ( ctr->next ) bgc_gfx_pivot_container = ctr->next;
        else bgc_gfx_pivot_container = ctr->prev;
    }
    if ( ctr->next ) ctr->next->prev = ctr->prev;
    if ( ctr->prev ) ctr->prev->next = ctr->next;
    if ( ctr == bgc_gfx_sorted_object_list ) bgc_gfx_sorted_object_list = ctr->next ;
    free( ctr );
}

/* --------------------------------------------------------------------------- */
/*
 *  FUNCTION : bgc_gfx_new_object
 *
 *  Register a visible object with a Z coordinate to be drawn
 *  by an user-defined function.
 *
 *  If your DLL does some screen operations, you should register
 *  a draw-type hook or an object. Any access to the screen
 *  surface outside those are invalid.
 *
 *  PARAMS :
 *      z               Z value of the object to be drawn
 *      info            Pointer to the object information function
 *                      (fills bounding box, returns 1 if changed since last frame)
 *      draw            Pointer to the object drawing function
 *      what            User-defined parameter that will be passed to "draw"
 *
 *  RETURN VALUE :
 *      An integer ID that uniquely identifies the object,
 *    or 0 if not enough memory
 */

int64_t bgc_gfx_new_object( int64_t z, bgc_obj_info * info, bgc_obj_draw * draw, void * what ) {
    bgc_render_container * ctr ;
    bgc_render_object * object = free_objects;

    if ( object ) {
        free_objects = object->next;
        free_count--;
    } else if ( !( object = ( bgc_render_object * ) malloc( sizeof( bgc_render_object ) ) ) ) return 0;

    ctr = bgc_gfx_get_container( z );
    if ( !ctr ) {
        object_free( object );
        return 0;
    }

    object->z = z;
    object->info = info;
    object->draw = draw;
    object->what = what;
    object->ready = 0;
    object->seq = 0;
    object->prev = NULL;

    if ( ctr->first_in_key ) {
        ctr->first_in_key->prev = object;
        object->next = ctr->first_in_key;
    } else {
        object->next = NULL;
    }

    ctr->first_in_key = object;

    return ( int64_t ) ( intptr_t ) object;
}

/* --------------------------------------------------------------------------- */
/*
 *  FUNCTION : bgc_gfx_destroy_object
 *
 *  Unregister and remove a given object created by bgc_gfx_new_object from memory
 *
 *  PARAMS :
 *      id              ID returned by bgc_gfx_new_object
 *
 *  RETURN VALUE :
 *      None
 */

void bgc_gfx_destroy_object( int64_t id ) {
    bgc_render_container * ctr ;
    bgc_render_object * object = ( bgc_render_object * ) ( intptr_t ) id ;

    if ( !object ) return ;

    ctr = bgc_gfx_search_container( object->z );
    if ( !ctr ) return;

    if ( object->next ) object->next->prev = object->prev;
    if ( object->prev ) object->prev->next = object->next;
    if ( object == ctr->first_in_key ) ctr->first_in_key = object->next;
    if ( !ctr->first_in_key ) bgc_gfx_destroy_container( ctr );

    object_free( object );
}

/* --------------------------------------------------------------------------- */

void bgc_gfx_update_objects( void ) {
    bgc_render_container * ctr = NULL, * next_ctr, * fix_ctr;
    bgc_render_object * object, * next_object ;

    if ( !bgc_gfx_sorted_object_list ) return ;

    sequencer++;

    next_ctr = bgc_gfx_sorted_object_list;
    while ( ( ctr = next_ctr ) ) {
        /* Get Next Container */
        next_ctr = ctr->next ;

        int64_t key = ctr->key;

        next_object = ctr->first_in_key;
        while ( ctr && ( object = next_object ) ) {
            next_object = object->next ;
            if ( next_object ) {
                __builtin_prefetch( next_object->what );
                __builtin_prefetch( next_object->next, 1 );
            }

            if ( object->seq != sequencer ) {
                /* Mark object as already proceed */
                object->seq = sequencer;

                /* Update key & get_info */
                ( *object->info )( object->what, NULL, &object->z, &object->ready );

                /* Move to correct container */
                if ( object->z != key ) {
                    /* Remove from list */
                    if ( object->next ) object->next->prev = object->prev;
                    if ( object->prev ) object->prev->next = object->next;
                    if ( object == ctr->first_in_key ) ctr->first_in_key = object->next;

                    if ( !ctr->first_in_key ) {
                        bgc_gfx_destroy_container( ctr );
                        ctr = NULL;
                    }

                    /* Get new or exist container */
                    fix_ctr = bgc_gfx_get_container( object->z );
                    if ( !fix_ctr ) continue; /* Error */

                    /* Put new object first */
                    if ( fix_ctr->first_in_key ) fix_ctr->first_in_key->prev = object;

                    object->prev = NULL;
                    object->next = fix_ctr->first_in_key;

                    fix_ctr->first_in_key = object;
                }
            }
        }
    }
}

/* --------------------------------------------------------------------------- */

void bgc_gfx_draw_objects( void ) {
    bgc_render_container * ctr = NULL;
    bgc_render_object * object;

    ctr = bgc_gfx_sorted_object_list;
    while ( ctr ) {
        object = ctr->first_in_key;
        while ( object ) {
            if ( object->next ) {
                __builtin_prefetch( object->next->what );
                __builtin_prefetch( object->next->next );
            }
            if ( object->ready ) ( *object->draw )( object->what, NULL ) ;
            object = object->next ;
        }
        ctr = ctr->next ;
    }
}

/* --------------------------------------------------------------------------- */
