/*
 * libbgdcore - rutas y datos de la plataforma. Portado de libmod_misc (m_dir.c: DIR_GET_BASEPATH/DIR_GET_PREFPATH, m_sys.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#ifdef __APPLE__
#include <TargetConditionals.h>
#if TARGET_OS_MAC && !TARGET_OS_IPHONE
#include <limits.h>
#include <mach-o/dyld.h>
#include <unistd.h>
#endif
#endif
#ifdef __SWITCH__
#include <sys/stat.h>
#endif
#ifdef __SWITCH__
#include <unistd.h>
#include <switch.h>
#endif
#include <SDL.h>
#include <bgdcore/file.h>
#include <bgdcore/paths.h>
#ifdef __lv2ppu__
#include "ps3_savedata.h"
#endif

static char *dup_string( const char *s ) {
    size_t n = strlen( s ) + 1;
    char *r = ( char * ) malloc( n );
    if ( r ) memcpy( r, s, n );
    return r;
}

static char *dup_free_sdl( char *sdl_string ) {
    char *r = NULL;
    if ( sdl_string ) {
        r = dup_string( sdl_string );
        SDL_free( sdl_string );
    }
    return r;
}

char *bgc_path_base( void ) {
    char *p = dup_free_sdl( SDL_GetBasePath() );
#ifdef __SWITCH__
    if ( !p ) p = dup_string( "romfs:/" );
#endif
    return p;
}

char *bgc_path_pref( const char *organization, const char *application ) {
#ifdef __lv2ppu__
    return bgc_ps3_savedata_path( organization, application );  /* SDL2 has no folders on PS3 */
#else
    char *p = dup_free_sdl( SDL_GetPrefPath( organization, application ) );
#ifdef __SWITCH__
    if ( !p && application ) {
        size_t length = snprintf( NULL, 0, "sdmc:/switch/%s/", application ) + 1;
        p = ( char * ) malloc( length );
        if ( p ) {
            snprintf( p, length, "sdmc:/switch/%s/", application );
            if ( mkdir( p, 0666 ) == -1 && errno != EEXIST ) { free( p ); p = NULL; }
        }
    }
#endif
    return p;
#endif
}

char *bgc_system_preferred_language( void ) {
    SDL_Locale *locales = SDL_GetPreferredLocales();
    char *r = NULL;
    if ( locales && locales[0].language ) r = dup_string( locales[0].language );
    SDL_free( locales );
    return r;
}

void bgc_app_start( const char *argv0 ) {
#if defined( __SWITCH__ )
    (void) argv0;
    if ( R_SUCCEEDED( romfsInit() ) ) chdir( "romfs:/" );
#elif defined( __ORBIS__ )
    (void) argv0;   /* PS4: el paquete se monta en /app0 */
    bgc_file_set_working_directory( "/app0/" );
    bgc_file_addp( "/app0/" );
#elif defined( __lv2ppu__ )
    bgc_ps3_savedata_start( argv0 );
    const char *slash = argv0 ? strrchr( argv0, '/' ) : NULL;
    if ( slash ) {
        char *dir = dup_string( argv0 );
        if ( !dir ) return;
        dir[slash - argv0 + 1] = '\0';
        bgc_file_set_working_directory( dir );
        bgc_file_addp( dir );
        free( dir );
    }
#elif defined( __APPLE__ ) && TARGET_OS_MAC && !TARGET_OS_IPHONE
    (void) argv0;
    char executable[PATH_MAX];
    uint32_t size = sizeof executable;
    if ( _NSGetExecutablePath( executable, &size ) != 0 ) return;

    const char *slash = strrchr( executable, '/' );
    static const char bundle_dir[] = ".app/Contents/MacOS";
    if ( !slash || (size_t) ( slash - executable ) < sizeof bundle_dir - 1 ||
         memcmp( slash - ( sizeof bundle_dir - 1 ), bundle_dir, sizeof bundle_dir - 1 ) != 0 ) return;

    char *resources = bgc_path_base();
    if ( resources ) {
        chdir( resources );
        free( resources );
    }
#else
    (void) argv0;
#endif
}
