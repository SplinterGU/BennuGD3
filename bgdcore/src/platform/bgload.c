/*
 *  Carga en segundo plano. Portado de libbgload/bgload.c.
 *
 *  Copyright (C) SplinterGU (Fenix/BennuGD) (Since 2006)
 *  Licencia zlib, como el original.
 */
#include <bgdcore/bgload.h>
#include <SDL.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    char * path;
    int64_t * result;
    bgc_load_fn fn;
} load_job;

static SDL_mutex * load_lock;     /* los cargadores comparten tablas de librerias: las cargas en hilo, de una en una */

static int SDLCALL load_thread( void * data ) {
    load_job * job = ( load_job * ) data;
    if ( load_lock ) SDL_LockMutex( load_lock );
    *job->result = job->fn( job->path );
    if ( load_lock ) SDL_UnlockMutex( load_lock );
    free( job->path );
    free( job );
    return 0;
}

int bgc_load_async( bgc_load_fn fn, const char * path, int64_t * result ) {
    load_job * job;
    SDL_Thread * thread;
    size_t len;

    if ( !result ) return -1;
    if ( !fn || !path || !( job = ( load_job * ) malloc( sizeof *job ) ) ) {
        *result = -1;
        return -1;
    }

#ifdef __EMSCRIPTEN__
    free( job );
    *result = fn( path );   /* the web build has no threads: the load is done now */
    return 0;
#endif

    len = strlen( path ) + 1;
    if ( !( job->path = ( char * ) malloc( len ) ) ) {
        free( job );
        *result = -1;
        return -1;
    }
    memcpy( job->path, path, len );
    job->fn = fn;
    job->result = result;
    *result = BGC_LOAD_WAITING;

    if ( !load_lock ) load_lock = SDL_CreateMutex();    /* solo lo crea el hilo principal */

    thread = SDL_CreateThread( load_thread, "bgc_load", job );
    if ( !thread ) {                          /* no thread: release the data and do not stay in the waiting state */
        free( job->path );
        free( job );
        *result = -1;
        return -1;
    }
    SDL_DetachThread( thread );               /* release the thread resources when it ends */
    return 0;
}
