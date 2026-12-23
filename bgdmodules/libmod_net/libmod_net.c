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

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "bgddl.h"

#include <bgdcore/net.h>
#include "libmod_net.h"

#include "xstrings.h"

/* --------------------------------------------------------------------------- */

/* Red: enlace con el interprete; los sockets estan en libbgdcore (net.h). */

static int net_initialized = 0;

#define NET( n )    ( ( bgc_net * ) ( intptr_t ) params[ n ] )

/* --------------------------------------------------------------------------- */

int64_t libmod_net_open( INSTANCE *my, int64_t *params ) {
    char * addr = ( char * ) string_get( params[ 2 ] );
    void * r = ( void * ) bgc_net_open( params[ 0 ], params[ 1 ], *addr ? addr : NULL, params[ 3 ] );
    string_discard( params[ 2 ] );
    return ( int64_t )( intptr_t ) r;
}

int64_t libmod_net_status( INSTANCE *my, int64_t *params ) {
    return ( int64_t ) bgc_net_status( NET( 0 ) );
}

int64_t libmod_net_wait( INSTANCE *my, int64_t *params ) {
    return ( int64_t ) bgc_net_wait( ( bgc_list * )( intptr_t ) params[ 0 ], params[ 1 ], ( bgc_list * )( intptr_t ) params[ 2 ] );
}

int64_t libmod_net_send( INSTANCE *my, int64_t *params ) {
    return ( int64_t ) bgc_net_send( NET( 0 ), ( const void * )( intptr_t ) params[ 1 ], ( size_t ) params[ 2 ] );
}

int64_t libmod_net_recv( INSTANCE *my, int64_t *params ) {
    return ( int64_t ) bgc_net_recv( NET( 0 ), ( void * )( intptr_t ) params[ 1 ], ( size_t ) params[ 2 ] );
}

int64_t libmod_net_close( INSTANCE *my, int64_t *params ) {
    bgc_net_close( NET( 0 ) );
    return 0;
}

int64_t libmod_net_getavailablebytes( INSTANCE *my, int64_t *params ) {
    return ( int64_t ) bgc_net_available_bytes( NET( 0 ) );
}

int64_t libmod_net_getReceiveBufferSize( INSTANCE *my, int64_t *params ) {
    return ( int64_t ) bgc_net_receive_buffer_size( NET( 0 ) );
}

int64_t libmod_net_getremoteaddr( INSTANCE *my, int64_t *params ) {
    char ip[ 128 ];
    int64_t r = string_new( bgc_net_remote_addr( NET( 0 ), ip, sizeof( ip ) ) == 0 ? ip : "" );
    string_use( r );
    return r;
}

int64_t libmod_net_is_new_connection( INSTANCE *my, int64_t *params ) {
    return ( int64_t ) bgc_net_is_new_connection( NET( 0 ) );
}

int64_t libmod_net_is_message_incoming( INSTANCE *my, int64_t *params ) {
    return ( int64_t ) bgc_net_is_message_incoming( NET( 0 ) );
}

/* --------------------------------------------------------------------------- */
/* Module/Plugin Initialization Functions                                      */

void __bgdexport( libmod_net, module_initialize )() {
    if ( !net_initialized ) {
        bgc_net_init();
        net_initialized = 1;
    }
}

/* --------------------------------------------------------------------------- */

void __bgdexport( libmod_net, module_finalize )() {
    if ( net_initialized ) {
        bgc_net_exit();
        net_initialized = 0;
    }
}

/* --------------------------------------------------------------------------- */
/* exports                                                                     */
/* --------------------------------------------------------------------------- */

#include "libmod_net_exports.h"

/* --------------------------------------------------------------------------- */
