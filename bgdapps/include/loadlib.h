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

#ifndef _LOADLIB_H
#define _LOADLIB_H

/* --------------------------------------------------------------------------- */

#ifdef _WIN32
#include <windows.h>
#include <winbase.h>
#else
#ifndef __SWITCH__
#define _GNU_SOURCE
#endif
#include <string.h>
#ifndef __STATIC__
#include <dlfcn.h>
#endif
#include <unistd.h>
#include <stdlib.h>

#define __stdcall
#define __dllexport
#define __dllimport
#endif

#include <stdio.h>
#include <libgen.h>
#include "bgddl.h"

/*******************************************************************************
 * COMMON                                                                      *
 *******************************************************************************/

static char * __dliberr = NULL;

/* --------------------------------------------------------------------------- */

static char * dliberror( void ) {
    return __dliberr;
}

/* --------------------------------------------------------------------------- */

#ifndef __STATIC__

/*******************************************************************************
 * MODULAR                                                                     *
 *******************************************************************************/

#ifdef _WIN32
#define dlclose(a)
#endif

/* --------------------------------------------------------------------------- */

typedef struct {
    char * fname;           /* modulo pedido: con el se componen los nombres de sus simbolos */
    char * file;            /* libreria que lo contiene si no es la suya (libbgdmod), o NULL */
    void * hnd;
} dlibhandle ;

/* --------------------------------------------------------------------------- */

static int dlibclose( void * _handle ) {
    dlibhandle * handle = ( dlibhandle * ) _handle;
    dlclose( handle->hnd );
    free( handle->file );
    free( handle->fname );
    free( handle );

    return 0;
}

/* --------------------------------------------------------------------------- */

static void * dlibopen_file( const char * fname ) {
    char *f;
    char *_fname = NULL;

#ifdef _WIN32
    void * hnd = LoadLibrary( fname );
#else
    void * hnd = dlopen( fname, RTLD_NOW | RTLD_GLOBAL );
#endif

    // Avoid unused warning in compiller
    (void) &dliberror;
    (void) &dlibclose;

    if ( !hnd ) {
        f = ( char * ) fname + strlen( fname );
        while ( f > fname && f[-1] != '\\' && f[-1] != '/' ) f-- ;

#ifdef __APPLE__
        _fname = malloc( strlen( fname ) + 32 );
#endif

        if ( strncmp( f, "lib", 3 ) ) {
#ifndef __APPLE__
            _fname = malloc( strlen( fname ) + 5 );
#endif
            if ( _fname ) {
                sprintf( _fname, "%.*slib%s", ( int ) ( f - fname ), fname, f );
#ifdef _WIN32
                hnd = LoadLibrary( _fname );
#else
                hnd = dlopen( _fname, RTLD_NOW | RTLD_GLOBAL );
#endif

#ifdef __APPLE__
                if ( !hnd ) {
                    sprintf( _fname, "@executable_path/%.*slib%s", ( int ) ( f - fname ), fname, f );
                    hnd = dlopen( _fname, RTLD_NOW | RTLD_GLOBAL );
                    if ( !hnd ) {
                        sprintf( _fname, "@rpath/%.*slib%s", ( int ) ( f - fname ), fname, f );
                        hnd = dlopen( _fname, RTLD_NOW | RTLD_GLOBAL );
                    }
                }
#endif
            }
        }
#ifdef __APPLE__
        else
        {
            if ( _fname ) {
                sprintf( _fname, "@executable_path/%s", fname );
                hnd = dlopen( _fname, RTLD_NOW | RTLD_GLOBAL );
                if ( !hnd ) {
                    sprintf( _fname, "@rpath/%s", fname );
                    hnd = dlopen( _fname, RTLD_NOW | RTLD_GLOBAL );
                }
            }
        }
#endif
    }

    if ( !hnd ) {
#ifdef _WIN32
        __dliberr = "Could not load library." ;
#else
        __dliberr = dlerror() ;
#endif
        if ( _fname ) free( _fname );
        return NULL;
    }

    {   /* ABI: policy declared by the library (libraries without bgd_abi are rejected) */
#ifdef _WIN32
        const bgd_abi_info * abi = ( const bgd_abi_info * ) GetProcAddress( ( HMODULE ) hnd, "bgd_abi" );
#else
        const bgd_abi_info * abi = ( const bgd_abi_info * ) dlsym( hnd, "bgd_abi" );
#endif
        const char * why = bgd_abi_check( abi );
        if ( why ) {
            static char abimsg[320];
            snprintf( abimsg, sizeof( abimsg ), "%s: %s", fname, why );
            __dliberr = abimsg;
            dlclose( hnd );
            if ( _fname ) free( _fname );
            return NULL;
        }
    }

    dlibhandle * dlib = (dlibhandle*) malloc( sizeof( dlibhandle ) );
    if ( !dlib ) {
        __dliberr = "Could not load library." ;
        dlclose( hnd );
        if ( _fname ) free( _fname );
        return NULL;
    }

    f = ( char * ) fname + strlen( fname );
    while ( f > fname && f[-1] != '\\' && f[-1] != '/' ) f-- ;
    dlib->fname = strdup( f );
    if ( !dlib->fname ) {
        __dliberr = "Could not load library." ;
        free( dlib );
        dlclose( hnd );
        if ( _fname ) free( _fname );
        return NULL;
    }

    dlib->hnd = hnd;
    dlib->file = NULL;

    if ( _fname ) free( _fname );

    return ( ( void * ) dlib );
}

/* --------------------------------------------------------------------------- */

/* Modulos que van dentro de libbgdmod (ver bgdmodules/unified). Si esa libreria no esta, se cargan sueltos. */
static int dlib_is_unified( const char * name ) {
    static const char * unified[] = { "mod_debug", "mod_gfx",
                                      "mod_input", "mod_misc", "mod_net", "mod_sound", NULL };
    const char ** u;
    size_t len;

    if ( !strncmp( name, "lib", 3 ) ) name += 3;
    len = strcspn( name, "." );

    for ( u = unified; *u; u++ )
        if ( strlen( *u ) == len && !strncmp( name, *u, len ) ) return 1;

    return 0;
}

static void * dlibopen( const char * fname ) {
    const char * base = fname + strlen( fname );
    while ( base > fname && base[-1] != '\\' && base[-1] != '/' ) base--;

    if ( dlib_is_unified( base ) ) {
        const char * ext = base + strcspn( base, "." );
        char * path = malloc( ( base - fname ) + sizeof( "libbgd3mod" ) + strlen( ext ) );
        if ( path ) {
            sprintf( path, "%.*slibbgd3mod%s", ( int ) ( base - fname ), fname, ext );
            dlibhandle * dlib = ( dlibhandle * ) dlibopen_file( path );
            free( path );
            if ( dlib ) {
                char * module = strdup( base );
                if ( module ) {
                    dlib->file = dlib->fname;
                    dlib->fname = module;
                    return ( void * ) dlib;
                }
                dlibclose( dlib );
            }
        }
    }

    /* import "mod_x" / "libmod_x" es un nombre logico: el fichero de BGD3 es libmod3_x (no se cargan los de BGD2) */
    const char * mod = !strncmp( base, "lib", 3 ) ? base + 3 : base;
    if ( !strncmp( mod, "mod_", 4 ) ) {
        char * path = malloc( ( base - fname ) + sizeof( "libmod3_" ) + strlen( mod + 4 ) );
        if ( !path ) return NULL;
        sprintf( path, "%.*slibmod3_%s", ( int ) ( base - fname ), fname, mod + 4 );
        dlibhandle * dlib = ( dlibhandle * ) dlibopen_file( path );
        free( path );
        if ( dlib ) {
            char * module = strdup( base );
            if ( !module ) { dlibclose( dlib ); return NULL; }
            dlib->file = dlib->fname;
            dlib->fname = module;
        }
        return ( void * ) dlib;
    }

    return dlibopen_file( fname );
}

/* --------------------------------------------------------------------------- */

static void * dlibaddr( void * _handle, const char * symbol ) {
    dlibhandle * handle = ( dlibhandle * ) _handle;

#ifdef _WIN32
    void * addr = GetProcAddress( (HMODULE)handle->hnd, symbol );
    if ( !addr ) {
        __dliberr = "Symbol not found." ;
        return NULL;
    }
#else
    void * addr = dlsym( handle->hnd, symbol ) ;
    if ( !addr ) {
        __dliberr = dlerror() ;
        return NULL;
    }

#ifndef TARGET_BEOS
    Dl_info dli;
    dladdr( addr, &dli );

    char * ptr = ( char * ) dli.dli_fname, * f = NULL;
/*
    printf( "dli_fname=%s\n", dli.dli_fname );
    printf( "dli_fbase=%p\n", dli.dli_fbase );
    printf( "dli_sname=%s\n", dli.dli_sname );
    printf( "dli_saddr=%p\n", dli.dli_saddr );
*/

    while ( *ptr ) {
        if ( *ptr == '/' || *ptr == '\\' ) f = ptr ;
        ptr++;
    }
    if ( f ) ptr = f + 1;

    const char * expected = handle->file ? handle->file : handle->fname;
    if ( strcmp( ptr, expected ) ) {
        if ( strncmp( ptr, "lib", 3 ) || strcmp( ptr + 3, expected ) ) {
            __dliberr = "Symbol not found." ;
            return NULL;
        }
    }
#endif
#endif

    return addr;
}

/* --------------------------------------------------------------------------- */

static void * _dlibaddr( void * _handle, const char * symbol ) {
    dlibhandle * handle = ( dlibhandle * ) _handle;
    char * ptr, * f;
    char * sym = (char*)malloc( strlen( handle->fname ) + strlen( symbol ) + 2 + 3 );
    if ( !sym ) {
        __dliberr = "Can't load symbol." ;
        return NULL;
    }

    strcpy( sym, "lib" );
    strcpy( &sym[3], handle->fname );
    ptr = ( char * ) &sym[3]; f = NULL;
    while ( *ptr ) {
        if ( *ptr == '.' ) f = ptr ;
        ptr++;
    }

    if ( f ) *f = '\0';
    strcat( &sym[3], "_" ); strcat( &sym[3], symbol );

    void * addr = dlibaddr( handle, &sym[3] );

    if ( !addr ) addr = dlibaddr( handle, sym );

    free( sym );
    return addr;
}

/* --------------------------------------------------------------------------- */

#else

/*******************************************************************************
 * STATIC VERSION                                                              *
 *******************************************************************************/

#include <fake_dl.h>

static int fake_dl_inited = 0;

/* --------------------------------------------------------------------------- */

#define _dlibaddr(a,b)  dlibaddr(a,b)

/* --------------------------------------------------------------------------- */

static int dlibclose( void * handle ) {
    return 0;
}

/* --------------------------------------------------------------------------- */

static void * dlibopen( const char * fname ) {
    __FAKE_DL * fdl = __fake_dl;
    char dlname[32], *p;

    if ( !fake_dl_inited ) {
        fake_dl_init();
        fake_dl_inited = 1;
    }

#if defined(__SWITCH__) || defined(__lv2ppu__)
    char *pp = strrchr( fname, '.' );
    strcpy( dlname, pp ? pp : fname );
#else
    strcpy( dlname, basename( ( char * ) fname ) );
#endif

    p = strrchr( dlname, '.' );
    if ( p ) *p = '\0' ;

    while( fdl->dlname ) {
        if ( !strcmp( dlname, fdl->dlname ) || ( strlen(fdl->dlname) > 3 && !strncmp(fdl->dlname, "lib", 3) && !strcmp( dlname, fdl->dlname + 3) ) ) return ( void * ) fdl;
        fdl++;
    }

    __dliberr = "Could not load library." ;

    return NULL;
}

/* --------------------------------------------------------------------------- */

static void * dlibaddr( void * handle, const char * symbol ) {
    __FAKE_DL * fdl = ( __FAKE_DL * ) handle;

    if ( !fdl ) return NULL;

    if ( !strcmp( symbol, "constants_def"             ) ) return ( fdl->constants_def );
    if ( !strcmp( symbol, "types_def"                 ) ) return ( fdl->types_def );
    if ( !strcmp( symbol, "globals_def"               ) ) return ( fdl->globals_def );
    if ( !strcmp( symbol, "locals_def"                ) ) return ( fdl->locals_def );
    if ( !strcmp( symbol, "globals_fixup"             ) ) return ( fdl->globals_fixup );
    if ( !strcmp( symbol, "locals_fixup"              ) ) return ( fdl->locals_fixup );
    if ( !strcmp( symbol, "functions_exports"         ) ) return ( fdl->functions_exports );
    if ( !strcmp( symbol, "module_initialize"         ) ) return ( fdl->module_initialize );
    if ( !strcmp( symbol, "module_finalize"           ) ) return ( fdl->module_finalize );
    if ( !strcmp( symbol, "instance_create_hook"      ) ) return ( fdl->instance_create_hook );
    if ( !strcmp( symbol, "instance_destroy_hook"     ) ) return ( fdl->instance_destroy_hook );
    if ( !strcmp( symbol, "instance_pre_execute_hook" ) ) return ( fdl->instance_pre_execute_hook );
    if ( !strcmp( symbol, "instance_pos_execute_hook" ) ) return ( fdl->instance_pos_execute_hook );
    if ( !strcmp( symbol, "process_exec_hook"         ) ) return ( fdl->process_exec_hook );
    if ( !strcmp( symbol, "handler_hooks"             ) ) return ( fdl->handler_hooks );
    if ( !strcmp( symbol, "modules_dependency"        ) ) return ( fdl->modules_dependency );

    return NULL;
}

/* --------------------------------------------------------------------------- */

#endif

/* --------------------------------------------------------------------------- */

#endif
