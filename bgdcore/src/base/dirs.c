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

/*
 * libbgdcore - directories. Based on bgdapps/bgdrtm/dirs.c from BGD2, without the bgdrtm/xstrings dependencies;
 * bgc_* names and an opaque structure.
 */
#if defined(__linux__) && !defined(__ANDROID__) && !defined(_GNU_SOURCE)
#define _GNU_SOURCE                     /* statx: creation date */
#endif
#if !defined(_WIN32) && !defined(_XOPEN_SOURCE)
#define _XOPEN_SOURCE 700
#endif

#ifdef _WIN32
#include <windows.h>
#include <direct.h>
#else
#include <glob.h>
#include <unistd.h>
#endif
#include <sys/types.h>
#include <sys/stat.h>
#if defined(__linux__) && !defined(__ANDROID__)
#include <fcntl.h>                      /* AT_FDCWD */
#endif
#ifdef USE_OPENDIR
#include <dirent.h>
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>
#ifdef __ANDROID__
#include <SDL.h>
#endif

#include <bgdcore/dir.h>
#include <bgdcore/file.h>
#include "../internal.h"

#ifndef S_ISDIR
#define S_ISDIR(m) (((m) & S_IFMT) == S_IFDIR)
#endif

struct bgc_dir {
    char * path;
#ifdef _WIN32
    WIN32_FIND_DATA data;
    HANDLE handle;
    int eod;
#elif defined USE_OPENDIR
    DIR *hdir;
    char *dirname;
    char *pattern;
#else
    glob_t globd;
    int currFile;
    char *pattern;
#endif
#ifdef __ANDROID__
    char ** apk;          /* rutas halladas dentro del APK (NULL: se lee del disco) */
    int apk_count, apk_next;
#endif
    bgc_dir_info info;
};

static char * bgc__strdup( const char * s ) {
    size_t n = strlen( s ) + 1;
    char * d = ( char * ) malloc( n );
    if ( d ) memcpy( d, s, n );
    return d;
}

#if !defined(_WIN32)
/* copia acotada: trunca en lugar de desbordar */
static void bgc__copy( char * dst, size_t size, const char * src ) {
    size_t n = strlen( src );
    if ( n >= size ) n = size - 1;
    memcpy( dst, src, n );
    dst[n] = '\0';
}
#endif

/* ------------------------------------------------------------------------------------ */
/* Patrones simples: '*' y '?' (usado en el modo opendir) */

#if defined(USE_OPENDIR) || defined(__ANDROID__)
static int match( const char *pattern, const char *string, int ignore_case ) {
    while ( *pattern && *string ) {
        if ( *pattern == '*' ) {
            pattern++;
            while ( *string ) {
                if ( match( pattern, string, ignore_case ) ) return 1;
                string++;
            }
            return *pattern == '\0';
        } else if ( ( ( ignore_case && tolower( ( unsigned char ) *pattern ) != tolower( ( unsigned char ) *string ) ) ||
                      ( !ignore_case && *pattern != *string ) ) && *pattern != '?' ) {
            return 0;
        }
        pattern++;
        string++;
    }
    while ( *pattern == '*' ) pattern++;

    return ( ignore_case && tolower( ( unsigned char ) *pattern ) == tolower( ( unsigned char ) *string ) ) ||
           ( !ignore_case && *pattern == *string );
}
#endif

/* ------------------------------------------------------------------------------------ */

#ifdef __ANDROID__
/* Los ficheros de un APK no estan en el sistema de ficheros: android_apk.sh deja su lista en assets/bgd_files.txt
   (una ruta por linea) y aqui se buscan en ella cuando el disco no tiene nada. Las carpetas salen de las rutas. */
static int apk_search( bgc_dir * hDir ) {
    char want[ BGC_MAX_PATH ], * p, * pattern, * list, * line, * save = NULL;
    const char * folder = "", * src = hDir->path;
    SDL_RWops * rw;
    Sint64 size;

    while ( src[0] == '.' && ( src[1] == '/' || src[1] == '\\' ) ) src += 2;
    if ( *src == '/' ) return 0;
    bgc__copy( want, sizeof( want ), src );
    for ( p = want; *p; p++ ) if ( *p == '\\' ) *p = '/';
    pattern = want;
    if ( ( p = strrchr( want, '/' ) ) ) { *p = '\0'; folder = want; pattern = p + 1; }
    if ( !*pattern || !strcmp( pattern, "*.*" ) ) pattern = "*";

    if ( !( rw = SDL_RWFromFile( "bgd_files.txt", "rb" ) ) ) return 0;
    size = SDL_RWsize( rw );
    list = size > 0 ? malloc( ( size_t ) size + 1 ) : NULL;
    if ( list && SDL_RWread( rw, list, 1, ( size_t ) size ) != ( size_t ) size ) { free( list ); list = NULL; }
    SDL_RWclose( rw );
    if ( !list ) return 0;
    list[ size ] = '\0';

    for ( line = strtok_r( list, "\n", &save ); line; line = strtok_r( NULL, "\n", &save ) ) {
        size_t n = strlen( folder );
        char * name = line, * slash, ** grown;
        int i;
        if ( n ) {
            if ( strncasecmp( line, folder, n ) || line[n] != '/' ) continue;
            name = line + n + 1;
        }
        if ( ( slash = strchr( name, '/' ) ) ) *slash = '\0';          /* una subcarpeta */
        if ( !match( pattern, name, 1 ) ) continue;
        for ( i = 0; i < hDir->apk_count && strcmp( hDir->apk[i], line ); i++ );
        if ( i < hDir->apk_count ) continue;                            /* carpeta ya apuntada */
        if ( !( grown = realloc( hDir->apk, ( hDir->apk_count + 1 ) * sizeof( char * ) ) ) ) break;
        hDir->apk = grown;
        if ( !( hDir->apk[ hDir->apk_count ] = bgc__strdup( line ) ) ) break;
        hDir->apk_count++;
    }
    free( list );
    return hDir->apk_count > 0;
}
#endif

/* ------------------------------------------------------------------------------------ */

char * bgc_dir_path_convert( const char * dir )
{
    char *c, *p;

    p = bgc__strdup( dir );
    if ( !p ) return NULL;

    c = p;
    while ( *p ) {
        if ( *p == BGC_PATH_CHAR_ISEP ) *p = BGC_PATH_CHAR_SEP;
        p++;
    }
    return c;
}

/* ------------------------------------------------------------------------------------ */

/* PS3/PS4: la ruta relativa se resuelve contra el directorio de trabajo simulado (como en file.c). */
static char * local_path( const char * dir )
{
    char * c = bgc_dir_path_convert( dir );
#if defined(__lv2ppu__) || defined(__ORBIS__)
    char resolved[ BGC_MAX_PATH ];
    if ( c && bgc__ps3_resolve_path( c, resolved, sizeof( resolved ) ) ) {
        free( c );
        c = bgc__strdup( resolved );
    }
#endif
    return c;
}

/* ------------------------------------------------------------------------------------ */

char * bgc_dir_current( void )
{
    char * path = malloc( BGC_MAX_PATH + 1 );
    if ( !path ) return NULL;
    path[0] = '\0';
#if defined(__lv2ppu__) || defined(__ORBIS__)
    if ( bgc__ps3_resolve_path( "", path, BGC_MAX_PATH ) || *path ) {
        size_t n = strlen( path );
        while ( n > 1 && path[n - 1] == '/' ) path[--n] = '\0';
        return path;
    }
#endif
    if ( !getcwd( path, BGC_MAX_PATH ) ) path[0] = '\0';
    return path;
}

/* ------------------------------------------------------------------------------------ */

int bgc_dir_change( const char * dir )
{
    char *c = local_path( dir );
    if ( !c ) return -1;
#if defined(__lv2ppu__) || defined(__ORBIS__)
    struct stat st;
    int r = ( stat( c, &st ) == 0 && S_ISDIR( st.st_mode ) ) ? 0 : -1;
    if ( r == 0 ) bgc_file_set_working_directory( c );
#else
    int r = chdir( c );
#endif
    free( c );
    return r;
}

int bgc_dir_create( const char * dir )
{
    char *c = local_path( dir );
    if ( !c ) return -1;
#ifdef _WIN32
    int r = mkdir( c );
#else
    int r = mkdir( c, 0777 );
#endif
    free( c );
    return r;
}

int bgc_dir_delete( const char * dir )
{
    char *c = local_path( dir );
    if ( !c ) return -1;
    int r = rmdir( c );
    free( c );
    return r;
}

int bgc_dir_deletefile( const char * filename )
{
    char *c = local_path( filename );
    if ( !c ) return 0;
    int r = unlink( c );
    free( c );
    return ( r == -1 ) ? 0 : 1;
}

/* ------------------------------------------------------------------------------------ */

bgc_dir * bgc_dir_open( const char * path )
{
#ifndef _WIN32
    tzset();                            /* for the localtime_r() of bgc_dir_read */
#endif
    bgc_dir * hDir;

    if ( !path ) return NULL;
    hDir = calloc( 1, sizeof( bgc_dir ) );
    if ( !hDir ) return NULL;

    /* Conserva el patron/path original */
    hDir->path = bgc__strdup( path );

    if ( !hDir->path ) {
        free( hDir );
        return NULL;
    }

#if defined(__lv2ppu__) || defined(__ORBIS__)
    char resolved[ BGC_MAX_PATH ];

    if ( !bgc__ps3_resolve_path( path, resolved, sizeof( resolved ) ) ) {
        free( hDir->path );
        free( hDir );
        return NULL;
    }

    path = resolved;
#endif

#ifdef _WIN32
    hDir->handle = FindFirstFile( hDir->path, &hDir->data );
    hDir->eod = ( hDir->handle == INVALID_HANDLE_VALUE );

    /* FindFirstFile returns INVALID_HANDLE_VALUE on failure */
    if ( hDir->handle == INVALID_HANDLE_VALUE )
    {
        free( hDir->path );
        free( hDir );
        return NULL;
    }

#elif defined(USE_OPENDIR)
    hDir->dirname = bgc__strdup( path );
    if ( !hDir->dirname ) {
        free( hDir->path );
        free( hDir );
        return NULL;
    }

    char * fptr = hDir->dirname;
    while ( ( fptr = strchr( fptr, '\\' ) ) ) *fptr++ = '/';

    int is_dir = 0;

    if ( *hDir->dirname ) {
        struct stat s;
        is_dir = ( stat( hDir->dirname, &s ) == 0 && S_ISDIR( s.st_mode ) );
    }

    if ( is_dir || !*hDir->dirname ) {
        hDir->pattern = bgc__strdup( "*" );
    } else {
        fptr = strrchr( hDir->dirname, '/' );
        if ( fptr ) {
            if ( fptr == hDir->dirname ) {
                hDir->pattern = bgc__strdup( fptr + 1 );
                fptr[1] = '\0';
            } else {
                *fptr++ = '\0';
                hDir->pattern = bgc__strdup( fptr );
            }
        }
        else {
            hDir->pattern = bgc__strdup( hDir->dirname );
            hDir->dirname[0] = '.';
            hDir->dirname[1] = '\0';
        }
    }

    if ( !hDir->pattern ) {
        free( hDir->dirname );
        free( hDir->path );
        free( hDir );
        return NULL;
    }

    if ( !*hDir->dirname ) {
        free( hDir->dirname );
        hDir->dirname = bgc__strdup( "." );
        if ( !hDir->dirname ) {
            free( hDir->pattern );
            free( hDir->path );
            free( hDir );
            return NULL;
        }
    }

    /* Convert '*.*' to '*' */
    if ( strlen( hDir->pattern ) > 2 && !strcmp( hDir->pattern, "*.*" ) ) hDir->pattern[1] = '\0';

    hDir->hdir = opendir( hDir->dirname );
    if ( !hDir->hdir )
    {
#ifdef __ANDROID__
        if ( apk_search( hDir ) ) return hDir;
#endif
        free( hDir->dirname );
        free( hDir->pattern );
        free( hDir->path );
        free( hDir );
        return NULL;
    }
#else
    const char * ptr = hDir->path;
    char * fptr;
    int r;

    /* each letter expands to [xX] (4 characters), plus the NUL */
    hDir->pattern = malloc( strlen( path ) * 4 + 1 );
    if ( !hDir->pattern )
    {
        free ( hDir->path );
        free ( hDir );
        return NULL;
    }

    /* Clean the path creating a case-insensitive match pattern */

    fptr = hDir->pattern;
    while ( *ptr )
    {
        if ( *ptr == '\\' )
        {
            *fptr++ = '/';
        }
        else if ( *ptr >= 'a' && *ptr <= 'z' )
        {
            *fptr++ = '[';
            *fptr++ = *ptr;
            *fptr++ = ( char ) toupper( ( unsigned char ) *ptr );
            *fptr++ = ']';
        }
        else if ( *ptr >= 'A' && *ptr <= 'Z' )
        {
            *fptr++ = '[';
            *fptr++ = ( char ) tolower( ( unsigned char ) *ptr );
            *fptr++ = *ptr;
            *fptr++ = ']';
        }
        else
            *fptr++ = *ptr;
        ptr++;
    }
    *fptr = 0;

    /* Convert '*.*' to '*' */
    if ( fptr > hDir->pattern + 2 && fptr[ -1 ] == '*' && fptr[ -2 ] == '.' && fptr[ -3 ] == '*' ) fptr[ -2 ] = 0;

#ifdef GLOB_PERIOD
    r = glob( hDir->pattern, GLOB_ERR | GLOB_PERIOD | GLOB_NOSORT, NULL, &hDir->globd );
#else
    r = glob( hDir->pattern, GLOB_ERR | GLOB_NOSORT, NULL, &hDir->globd );
#endif

    if ( r )
    {
#ifdef __ANDROID__
        if ( apk_search( hDir ) ) return hDir;
#endif
        free( hDir->pattern );
        free( hDir->path );
        free( hDir );
        return NULL;
    }

    hDir->currFile = 0;
#endif

    return hDir;
}

/* ------------------------------------------------------------------------------------ */

void bgc_dir_close( bgc_dir * hDir )
{
    if ( !hDir ) return;

    free ( hDir->path );

#ifdef __ANDROID__
    if ( hDir->apk ) {
        while ( hDir->apk_count ) free( hDir->apk[ --hDir->apk_count ] );
        free( hDir->apk );
#ifdef USE_OPENDIR
        free( hDir->dirname );
#endif
        free( hDir->pattern );
        free( hDir );
        return;
    }
#endif

#ifdef _WIN32
    FindClose( hDir->handle );
#elif defined USE_OPENDIR
    closedir( hDir->hdir );
    free( hDir->dirname );
    free( hDir->pattern );
#else
    globfree( &hDir->globd );
    free( hDir->pattern );
#endif

    free ( hDir );
}

/* ------------------------------------------------------------------------------------ */

#ifdef _WIN32
static void filetime_to_tm( const FILETIME * ft, struct tm * out )
{
    SYSTEMTIME utc, time;
    FileTimeToSystemTime( ft, &utc );
    if ( !SystemTimeToTzSpecificLocalTime( NULL, &utc, &time ) ) time = utc;    /* local time, as on the other platforms */
    out->tm_sec    = time.wSecond;
    out->tm_min    = time.wMinute;
    out->tm_hour   = time.wHour;
    out->tm_mday   = time.wDay;
    out->tm_mon    = time.wMonth - 1;
    out->tm_year   = time.wYear - 1900;
    out->tm_wday   = time.wDayOfWeek;
    out->tm_yday   = time.wMonth;           /* (sic) BGD2 */
    out->tm_isdst  = -1;
}
#else
static void fill_stat( bgc_dir_info * info, const struct stat * s )
{
    info->attributes = ( ( S_ISDIR( s->st_mode )         ) ? BGC_DIR_ATTR_DIRECTORY : 0 ) |
                       ( ( info->filename[0] == '.'      ) ? BGC_DIR_ATTR_HIDDEN    : 0 ) |
                       ( ( !( s->st_mode & 0444 )        ) ? BGC_DIR_ATTR_READONLY  : 0 );
    info->size  = ( int64_t ) s->st_size;

    {   time_t t;                       /* localtime() checks the time zone file on every call; localtime_r() does not */
        t = s->st_mtime; localtime_r( &t, &info->mtime );
        t = s->st_atime; localtime_r( &t, &info->atime );
        t = s->st_ctime; localtime_r( &t, &info->ctime );
    }
}

/* stat() plus the creation date where the system and the file system give it; otherwise info->crtime stays zeroed */
static int stat_entry( const char * path, struct stat * s, bgc_dir_info * info )
{
#if defined(__linux__) && !defined(__ANDROID__) && defined(STATX_BTIME)
    struct statx x;
    if ( statx( AT_FDCWD, path, 0, STATX_BASIC_STATS | STATX_BTIME, &x ) == 0 ) {      /* one call instead of stat() */
        s->st_mode  = x.stx_mode;
        s->st_size  = x.stx_size;
        s->st_mtime = x.stx_mtime.tv_sec;
        s->st_atime = x.stx_atime.tv_sec;
        s->st_ctime = x.stx_ctime.tv_sec;
        if ( x.stx_mask & STATX_BTIME ) {
            time_t t = x.stx_btime.tv_sec;
            localtime_r( &t, &info->crtime );
        }
        return 0;
    }
#endif
    if ( stat( path, s ) != 0 ) return -1;
#if defined(__APPLE__)
    {   time_t t = s->st_birthtime;
        localtime_r( &t, &info->crtime );
    }
#else
    ( void ) info;
#endif
    return 0;
}
#endif

bgc_dir_info * bgc_dir_read( bgc_dir * hDir )
{
    if ( !hDir ) return NULL;

#ifdef __ANDROID__
    if ( hDir->apk ) {
        const char * entry, * slash, * name;
        SDL_RWops * rw;
        if ( hDir->apk_next == hDir->apk_count ) return NULL;
        entry = hDir->apk[ hDir->apk_next++ ];
        name = ( slash = strrchr( entry, '/' ) ) ? slash + 1 : entry;
        memset( &hDir->info, '\0', sizeof( hDir->info ) );
        bgc__copy( hDir->info.filename, sizeof( hDir->info.filename ), name );
        snprintf( hDir->info.path, sizeof( hDir->info.path ), "%.*s", ( int ) ( name - entry ), entry );
        hDir->info.attributes = BGC_DIR_ATTR_READONLY;
        if ( ( rw = SDL_RWFromFile( entry, "rb" ) ) ) {
            hDir->info.size = ( int64_t ) SDL_RWsize( rw );
            SDL_RWclose( rw );
        } else
            hDir->info.attributes |= BGC_DIR_ATTR_DIRECTORY;
        return &hDir->info;
    }
#endif

#ifdef _WIN32
    char realpath[BGC_MAX_PATH];
    char * ptr;

    if ( hDir->eod ) return NULL;

    /* Fill the FILEINFO struct */
    snprintf( realpath, sizeof( realpath ), "%s", hDir->path );
    ptr = realpath + strlen( realpath );
    while ( ptr >= realpath )
    {
        if ( *ptr == '\\' || *ptr == '/' )
        {
            ptr[ 1 ] = 0;
            break;
        }
        ptr--;
    }

    memset( &hDir->info, '\0', sizeof( hDir->info ) );

    strncat( realpath, hDir->data.cFileName, sizeof( realpath ) - strlen( realpath ) - 1 );
    ptr = NULL;
    GetFullPathName( realpath, BGC_MAX_PATH, hDir->info.path, &ptr );
    if ( ptr ) * ptr = '\0';

    snprintf( hDir->info.filename, sizeof( hDir->info.filename ), "%s", hDir->data.cFileName );

    hDir->info.attributes    = (( hDir->data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY ) ? BGC_DIR_ATTR_DIRECTORY : 0 ) |
                               (( hDir->data.dwFileAttributes & FILE_ATTRIBUTE_HIDDEN    ) ? BGC_DIR_ATTR_HIDDEN    : 0 ) |
                               (( hDir->data.dwFileAttributes & FILE_ATTRIBUTE_READONLY  ) ? BGC_DIR_ATTR_READONLY  : 0 );

    hDir->info.size          = ( int64_t )( ( ( uint64_t ) hDir->data.nFileSizeHigh << 32 ) | hDir->data.nFileSizeLow );

    filetime_to_tm( &hDir->data.ftCreationTime,   &hDir->info.crtime );
    filetime_to_tm( &hDir->data.ftLastWriteTime,  &hDir->info.mtime );
    filetime_to_tm( &hDir->data.ftLastAccessTime, &hDir->info.atime );

    /* Continue last search */
    if (!FindNextFile( hDir->handle, &hDir->data )) hDir->eod = 1;

#elif defined USE_OPENDIR
    struct stat s;
    struct dirent *entry;

    while( ( entry = readdir( hDir->hdir ) ) && !match( hDir->pattern, entry->d_name, 1 ) );

    if ( !entry ) return NULL;

    memset( &hDir->info, '\0', sizeof( hDir->info ) );
    memset( &s, 0, sizeof( s ) );

    bgc__copy( hDir->info.filename, sizeof( hDir->info.filename ), entry->d_name );

    /*
     * fullpath = directory containing the entry, absolute and with a trailing slash. The full path of the file is
     * fullpath + filename.
     */
    if ( hDir->dirname )
    {
        char path[BGC_MAX_PATH * 2], abs[BGC_MAX_PATH];
        size_t n;

        if ( !realpath( hDir->dirname, abs ) ) bgc__copy( abs, sizeof( abs ), hDir->dirname );
        n = strlen( abs );
        snprintf( hDir->info.path, sizeof( hDir->info.path ), "%s%s", abs, ( n && abs[n - 1] == '/' ) ? "" : "/" );

        snprintf( path, sizeof( path ), "%s/%s", hDir->dirname, entry->d_name );
        if ( stat_entry( path, &s, &hDir->info ) != 0 ) memset( &s, 0, sizeof( s ) );
    }

    fill_stat( &hDir->info, &s );

#else
    struct stat s;
    char cwd[BGC_MAX_PATH];
    const char * entry, * slash;

    if ( hDir->currFile == ( int ) hDir->globd.gl_pathc ) return NULL;

    memset( &hDir->info, '\0', sizeof( hDir->info ) );
    memset( &s, 0, sizeof( s ) );

    entry = hDir->globd.gl_pathv[ hDir->currFile ];
    if ( stat_entry( entry, &s, &hDir->info ) != 0 ) memset( &s, 0, sizeof( s ) );

    if ( !getcwd( cwd, sizeof( cwd ) ) ) cwd[0] = '\0';

    slash = strrchr( entry, '/' );
    if ( !slash )
    {
        bgc__copy( hDir->info.filename, sizeof( hDir->info.filename ), entry );
        bgc__copy( hDir->info.path, sizeof( hDir->info.path ), cwd );
    }
    else
    {
        bgc__copy( hDir->info.filename, sizeof( hDir->info.filename ), slash + 1 );
        if ( entry[0] == '/' )
        {
            size_t n = ( size_t )( slash - entry ) + 1;
            if ( n >= sizeof( hDir->info.path ) ) n = sizeof( hDir->info.path ) - 1;
            memcpy( hDir->info.path, entry, n );
            hDir->info.path[n] = '\0';
        }
        else
        {
            char full[BGC_MAX_PATH * 2];
            char * last;
            snprintf( full, sizeof( full ), "%s/%s", cwd, entry );
            last = strrchr( full, '/' );
            if ( last ) last[1] = '\0';
            bgc__copy( hDir->info.path, sizeof( hDir->info.path ), full );
        }
    }

    fill_stat( &hDir->info, &s );

    hDir->currFile++;

#endif

    return ( &hDir->info );
}

int bgc_dir_info_fullpath( const bgc_dir_info * info, char * out, size_t size ) {
    int n;
    if ( !out || !size ) return -1;
    out[0] = '\0';
    if ( !info ) return -1;
    n = snprintf( out, size, "%s%s", info->path, info->filename );
    return ( n < 0 || ( size_t ) n >= size ) ? -1 : 0;
}

const char * bgc_dir_path( const bgc_dir * dir ) { return dir ? dir->path : NULL; }
