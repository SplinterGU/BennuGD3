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
 * libbgdcore - files: stdio + gzip (zlib) + files packed inside a stub ("xfile"/pkg). Based on
 * bgdapps/common/files.c from BGD2; bgc_* names, opaque structure, no SDL, and the PS3 working directory handled
 * by the API.
 */
#if !defined(_WIN32) && !defined(_XOPEN_SOURCE)
#define _XOPEN_SOURCE 700     /* realpath(), strdup... con -std=c99 estricto */
#endif

#ifdef _WIN32
#include <windows.h>
#endif

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdint.h>
#include <errno.h>
#include <sys/types.h>
#include <sys/stat.h>
#ifndef _WIN32
#include <unistd.h>
#endif
#include <zlib.h>

#include <bgdcore/endian.h>
#include <bgdcore/file.h>
#include "../internal.h"

#ifndef S_ISREG
#define S_ISREG(m) (((m) & S_IFMT) == S_IFREG)
#endif


/*
 * E/S del "fichero normal" (BGC_F_FILE): stdio, o SDL_RWops cuando se compila con BGC_FILE_USE_SDL_RWOPS (Android: unica
 * forma de leer los assets del APK). BGD2 lo hacia con macros que redefinian fopen/fread/... y dejaban fflush() y
 * fseek() con semanticas distintas; aqui las dos variantes tienen la misma: fseek 0/-1, feof como stdio, fflush sin efecto.
 */
#ifdef BGC_FILE_USE_SDL_RWOPS
#include <SDL.h>
typedef struct { SDL_RWops * rw; int eof; } bgc_io;

static bgc_io * io_open( const char * name, const char * mode ) {
    bgc_io * f;
    SDL_RWops * rw = SDL_RWFromFile( name, mode );
    if ( !rw ) return NULL;
    f = ( bgc_io * ) calloc( 1, sizeof( bgc_io ) );
    if ( !f ) { SDL_RWclose( rw ); return NULL; }
    f->rw = rw;
    return f;
}
static void   io_close( bgc_io * f ) { SDL_RWclose( f->rw ); free( f ); }
static size_t io_read( void * p, size_t n, bgc_io * f ) {
    size_t r = SDL_RWread( f->rw, p, 1, n );
    if ( r < n ) f->eof = 1;
    return r;
}
static size_t io_write( const void * p, size_t n, bgc_io * f ) { return SDL_RWwrite( f->rw, p, 1, n ); }
static int    io_seek( bgc_io * f, long pos, int where ) {
    int w = ( where == SEEK_SET ) ? RW_SEEK_SET : ( where == SEEK_CUR ) ? RW_SEEK_CUR : RW_SEEK_END;
    f->eof = 0;
    return SDL_RWseek( f->rw, pos, w ) < 0 ? -1 : 0;
}
static long   io_tell( bgc_io * f ) { return ( long ) SDL_RWtell( f->rw ); }
static void   io_rewind( bgc_io * f ) { SDL_RWseek( f->rw, 0, RW_SEEK_SET ); f->eof = 0; }
static int    io_eof( bgc_io * f ) { return f->eof; }
static int    io_flush( bgc_io * f ) { ( void ) f; return 0; }
static char * io_gets( char * s, int size, bgc_io * f ) {
    int i = 0;
    while ( i < size - 1 ) {
        char c;
        if ( SDL_RWread( f->rw, &c, 1, 1 ) != 1 ) { f->eof = 1; break; }
        s[i++] = c;
        if ( c == '\n' ) break;
    }
    if ( i == 0 ) return NULL;
    s[i] = '\0';
    return s;
}
#else
typedef FILE bgc_io;
#define io_open(n, m)         fopen( n, m )
#define io_close(f)           fclose( f )
#define io_read(p, n, f)      fread( p, 1, n, f )
#define io_write(p, n, f)     fwrite( p, 1, n, f )
#define io_seek(f, pos, w)    fseek( f, pos, w )
#define io_tell(f)            ftell( f )
#define io_rewind(f)          rewind( f )
#define io_eof(f)             feof( f )
#define io_flush(f)           fflush( f )
#define io_gets(s, n, f)      fgets( s, n, f )
#endif

#define BGC_F_XFILE  1
#define BGC_F_FILE   2
#define BGC_F_GZFILE 3

typedef struct {
    char * stubname;
    char * name;
    long offset;
    int  size;
} bgc_xfile;

struct bgc_file {
    int     type;

    bgc_io * fp;
    gzFile  gz;

    bgc_xfile * xf;
    int     error;
    char    name[BGC_MAX_PATH];
    long    pos;
    int     eof;
};

static char * bgc__strdup( const char * s ) {
    size_t n = strlen( s ) + 1;
    char * d = ( char * ) malloc( n );
    if ( d ) memcpy( d, s, n );
    return d;
}

#if defined(__lv2ppu__) || defined(__ORBIS__)
/* PS3: las rutas relativas se resuelven contra el directorio de trabajo. */
static char * g_working_directory = NULL;

int bgc__ps3_resolve_path( const char * path, char * buffer, size_t size ) {
    size_t base_len = 0;
    size_t path_len = strlen( path );
    size_t sep = 0;
    const char * base = g_working_directory;

    if ( path[0] != '/' && path[0] != '\\' && base && *base ) {
        base_len = strlen( base );
        sep = ( base[base_len - 1] != '/' && base[base_len - 1] != '\\' );
    }

    if ( base_len >= size || sep >= size - base_len ||
         path_len >= size - base_len - sep ) {
        errno = ENAMETOOLONG;
        return 0;
    }

    if ( base_len ) memcpy( buffer, base, base_len );
    if ( sep ) buffer[base_len] = '/';
    memcpy( buffer + base_len + sep, path, path_len + 1 );

    for ( char * p = buffer; *p; p++ ) {
        if ( *p == '\\' ) *p = '/';
    }
    return 1;
}
#endif

void bgc_file_set_working_directory( const char * dir ) {
#if defined(__lv2ppu__) || defined(__ORBIS__)
    free( g_working_directory );
    g_working_directory = dir ? bgc__strdup( dir ) : NULL;
#else
    (void) dir;     /* solo PS3 lo necesita */
#endif
}

#define MAX_POSSIBLE_PATHS  128

static int g_opened_files = 0;

int bgc_file_opened_count( void ) { return g_opened_files; }

static char * possible_paths[MAX_POSSIBLE_PATHS] = { NULL };


static bgc_xfile * x_file = NULL;
static int max_x_files = 0;
static int x_files_count = 0;

/* Add new file to PATH */

void bgc_xfile_init( int maxfiles ) {
    int i;
    for ( i = 0; i < x_files_count; i++ ) {          /* reset: may be called more than once */
        free( x_file[i].stubname );
        free( x_file[i].name );
    }
    free( x_file );
    x_files_count = 0;
    x_file = ( bgc_xfile * ) calloc( ( size_t ) maxfiles, sizeof( bgc_xfile ) );
    max_x_files = maxfiles;
}

int bgc_file_add_xfile( bgc_file * fp, const char * stubname, long offset, const char * name, int size ) {
    char * ptr;

    /* the type of `fp` does not matter (bgdi opens the DCB in gz mode) */
    if ( !fp || x_files_count >= max_x_files || !x_file ) return -1;

    x_file[x_files_count].stubname = bgc__strdup( stubname );
    x_file[x_files_count].offset = offset;
    x_file[x_files_count].size = size;
    x_file[x_files_count].name = bgc__strdup( name );
    if ( !x_file[x_files_count].stubname || !x_file[x_files_count].name ) {
        free( x_file[x_files_count].stubname ); free( x_file[x_files_count].name );
        x_file[x_files_count].stubname = x_file[x_files_count].name = NULL;
        return -1;
    }

    ptr = x_file[x_files_count].name;
    while ( *ptr ) {
        if ( *ptr == '\\' ) *ptr = '/'; /* Unix style */
        ptr++;
    }

    x_files_count++;
    return 0;
}

/* Read a datablock from file */

int bgc_file_read( bgc_file * fp, void * buffer, int len ) {
    if ( !fp || !len ) return 0;

    if ( fp->type == BGC_F_XFILE ) {
        int result;

        if (( len + fp->pos ) > ( fp->xf->offset + fp->xf->size ) ) {
            fp->eof = 1;
            len = fp->xf->size + fp->xf->offset - fp->pos;
        }

        gzseek( fp->gz, fp->pos, SEEK_SET );
        result = gzread( fp->gz, buffer, len );
        fp->error = ( result < len );
        if ( result < 0 ) result = 0;
        fp->pos = gztell( fp->gz );
        return result;
    }

    if ( fp->type == BGC_F_GZFILE ) {
        int result = gzread( fp->gz, buffer, len );
        fp->error = ( result < len );
        if ( result < 0 ) result = 0;
        return result;
    }
    return ( int ) io_read( buffer, ( size_t ) len, fp->fp );
}

/* Save a unquoted string to a file */

int bgc_file_qputs( bgc_file * fp, const char * buffer ) {
    char dest[1024], * optr;
    const char * ptr;

    ptr = buffer;
    optr = dest;
    while ( *ptr ) {
        if ( optr - dest >= 1019 ) {
            *optr++ = '\\';
            *optr++ = '\n';
            *optr   = 0;
            bgc_file_write( fp, dest, optr - dest );
            optr = dest;
        }
        if ( *ptr == '\n' ) {
            *optr++ = '\\';
            *optr++ = 'n';
            ptr++;
            continue;
        }
        if ( *ptr == '\\' ) {
            *optr++ = '\\';
            *optr++ = *ptr++;
            continue;
        }
        *optr++ = *ptr++;
    }
    *optr++ = '\n';
    return bgc_file_write( fp, dest, optr - dest );
}

/* Load a string from a file and unquoted it */

int bgc_file_qgets( bgc_file * fp, char * buffer, int len ) {
    char * ptr, * result = NULL;

    if ( fp->type == BGC_F_XFILE ) {
        ptr = result = buffer;

        if ( fp->pos - fp->xf->offset + len - 1 > fp->xf->size ) {
            len = fp->xf->size - ( fp->pos - fp->xf->offset ) - 1;
            fp->eof = 1;
        }

        gzseek( fp->gz, fp->pos, SEEK_SET );
        result = gzgets( fp->gz, buffer, len ) ;
        fp->pos = gztell( fp->gz );
    }
    else if ( fp->type == BGC_F_GZFILE ) {
        result = gzgets( fp->gz, buffer, len );
    }
    else {
        result = io_gets( buffer, len, fp->fp );
    }

    if ( result == NULL ) {
        buffer[0] = 0;
        return 0;
    }

    ptr = buffer;
    while ( *ptr ) {
        if ( *ptr == '\\' ) {
            if ( ptr[1] == 'n' ) ptr[1] = '\n';
            memmove( ptr, ptr + 1, strlen( ptr + 1 ) + 1 ); /* BGD2: strcpy con solapamiento (UB) */
            ptr++;
            continue;
        }
        if ( *ptr == '\n' ) {
            *ptr = 0;
            break;
        }
        ptr++;
    }

    return strlen( buffer );
}

/* Save a string to file */

int bgc_file_puts( bgc_file * fp, const char * buffer ) {
    return bgc_file_write( fp, buffer, strlen( buffer ) );
}

/* Load a string from a file and unquoted it */

int bgc_file_gets( bgc_file * fp, char * buffer, int len ) {
    char * result = NULL;

    if ( fp->type == BGC_F_XFILE ) {
        result = buffer;

        if ( fp->pos - fp->xf->offset + len - 1 > fp->xf->size ) {
            len = fp->xf->size - ( fp->pos - fp->xf->offset ) - 1;
            fp->eof = 1;
        }

        gzseek( fp->gz, fp->pos, SEEK_SET );
        result = gzgets( fp->gz, buffer, len );
        fp->pos = gztell( fp->gz );
    }
    else if ( fp->type == BGC_F_GZFILE ) {
        result = gzgets( fp->gz, buffer, len );
    }
    else {
        result = io_gets( buffer, len, fp->fp );
    }

    if ( result == NULL ) {
        buffer[0] = 0;
        return 0;
    }

    return strlen( buffer );
}

/* Save an int data to a binary file */

int bgc_file_writeSint8( bgc_file * fp, const int8_t * buffer ) {
    return bgc_file_write( fp, buffer, sizeof( uint8_t ) );
}

int bgc_file_writeUint8( bgc_file * fp, const uint8_t * buffer ) {
    return bgc_file_write( fp, buffer, sizeof( uint8_t ) );
}

int bgc_file_writeSint16( bgc_file * fp, const int16_t * buffer ) {
#if BGC_BYTEORDER == BGC_LIL_ENDIAN
    return bgc_file_write( fp, buffer, sizeof( int16_t ) );
#else
    {   /* big-endian: byte by byte, returning the TOTAL number of bytes, as on little-endian */
        int i, r = 0;
        for ( i = 1; i >= 0; i-- ) r += bgc_file_write( fp, ( const uint8_t * )buffer + i, 1 );
        return r;
    }
#endif
}

int bgc_file_writeUint16( bgc_file * fp, const uint16_t * buffer ) {
    return bgc_file_writeSint16( fp, ( int16_t * ) buffer );
}

int bgc_file_writeSint32( bgc_file * fp, const int32_t * buffer ) {
#if BGC_BYTEORDER == BGC_LIL_ENDIAN
    return bgc_file_write( fp, buffer, sizeof( int32_t ) );
#else
    {   /* big-endian: byte by byte, returning the TOTAL number of bytes, as on little-endian */
        int i, r = 0;
        for ( i = 3; i >= 0; i-- ) r += bgc_file_write( fp, ( const uint8_t * )buffer + i, 1 );
        return r;
    }
#endif
}

int bgc_file_writeUint32( bgc_file * fp, const uint32_t * buffer ) {
    return bgc_file_writeSint32( fp, ( int32_t * )buffer );
}

int bgc_file_writeSint64( bgc_file * fp, const int64_t * buffer ) {
#if BGC_BYTEORDER == BGC_LIL_ENDIAN
    return bgc_file_write( fp, buffer, sizeof( int64_t ) );
#else
    {   /* big-endian: byte by byte, returning the TOTAL number of bytes, as on little-endian */
        int i, r = 0;
        for ( i = 7; i >= 0; i-- ) r += bgc_file_write( fp, ( const uint8_t * )buffer + i, 1 );
        return r;
    }
#endif
}

int bgc_file_writeUint64( bgc_file * fp, const uint64_t * buffer ) {
    return bgc_file_writeSint64( fp, ( int64_t * )buffer );
}

/* Save an array to a binary file */

int bgc_file_writeSint8A( bgc_file * fp, const int8_t * buffer, int n ) {
    return bgc_file_write( fp, buffer, n );
}

int bgc_file_writeUint8A( bgc_file * fp, const uint8_t * buffer, int n ) {
    return bgc_file_write( fp, buffer, n );
}

int bgc_file_writeSint16A( bgc_file * fp, const int16_t * buffer, int n ) {
#if BGC_BYTEORDER == BGC_LIL_ENDIAN
    return bgc_file_write( fp, buffer, n << 1 ) >> 1;
#else
    int i;
    for ( i = 0; i < n; i++ )
        if ( !bgc_file_writeSint16( fp, ( int16_t * )buffer++ ) ) break;
    return i;
#endif
}

int bgc_file_writeUint16A( bgc_file * fp, const uint16_t * buffer, int n ) {
    return bgc_file_writeSint16A( fp, ( int16_t * )buffer, n );
}

int bgc_file_writeSint32A( bgc_file * fp, const int32_t * buffer, int n ) {
#if BGC_BYTEORDER == BGC_LIL_ENDIAN
    return bgc_file_write( fp, buffer, n << 2 ) >> 2;
#else
    int i;
    for ( i = 0; i < n; i++ )
        if ( !bgc_file_writeSint32( fp, ( int32_t * )buffer++ ) ) break;
    return i;
#endif
}

int bgc_file_writeUint32A( bgc_file * fp, const uint32_t * buffer, int n ) {
    return bgc_file_writeSint32A( fp, ( int32_t * )buffer, n );
}

int bgc_file_writeSint64A( bgc_file * fp, const int64_t * buffer, int n ) {
#if BGC_BYTEORDER == BGC_LIL_ENDIAN
    return bgc_file_write( fp, buffer, n << 3 ) >> 3;
#else
    int i;
    for ( i = 0; i < n; i++ )
        if ( !bgc_file_writeSint64( fp, ( int64_t * )buffer++ ) ) break;
    return i;
#endif
}

int bgc_file_writeUint64A( bgc_file * fp, const uint64_t * buffer, int n ) {
    return bgc_file_writeSint64A( fp, ( int64_t * )buffer, n );
}

/* Read an int data from a binary file */

int bgc_file_readSint8( bgc_file * fp, int8_t * buffer ) {
    return bgc_file_read( fp, buffer, sizeof( int8_t ) );
}

int bgc_file_readUint8( bgc_file * fp, uint8_t * buffer ) {
    return bgc_file_read( fp, buffer, sizeof( int8_t ) );
}

int bgc_file_readSint16( bgc_file * fp, int16_t * buffer ) {
#if BGC_BYTEORDER == BGC_LIL_ENDIAN
    return bgc_file_read( fp, buffer, sizeof( int16_t ) );
#else
    {   /* big-endian: byte by byte, returning the TOTAL number of bytes, as on little-endian */
        int i, r = 0;
        for ( i = 1; i >= 0; i-- ) r += bgc_file_read( fp, ( uint8_t * )buffer + i, 1 );
        return r;
    }
#endif
}

int bgc_file_readUint16( bgc_file * fp, uint16_t * buffer ) {
    return bgc_file_readSint16( fp, (int16_t *)buffer );
}

int bgc_file_readSint32( bgc_file * fp, int32_t * buffer ) {
#if BGC_BYTEORDER == BGC_LIL_ENDIAN
    return bgc_file_read( fp, buffer, sizeof( int32_t ) );
#else
    {   /* big-endian: byte by byte, returning the TOTAL number of bytes, as on little-endian */
        int i, r = 0;
        for ( i = 3; i >= 0; i-- ) r += bgc_file_read( fp, ( uint8_t * )buffer + i, 1 );
        return r;
    }
#endif
}

int bgc_file_readUint32( bgc_file * fp, uint32_t * buffer ) {
    return bgc_file_readSint32( fp, ( int32_t * )buffer );
}

int bgc_file_readSint64( bgc_file * fp, int64_t * buffer ) {
#if BGC_BYTEORDER == BGC_LIL_ENDIAN
    return bgc_file_read( fp, buffer, sizeof( int64_t ) );
#else
    {   /* big-endian: byte by byte, returning the TOTAL number of bytes, as on little-endian */
        int i, r = 0;
        for ( i = 7; i >= 0; i-- ) r += bgc_file_read( fp, ( uint8_t * )buffer + i, 1 );
        return r;
    }
#endif
}

int bgc_file_readUint64( bgc_file * fp, uint64_t * buffer ) {
    return bgc_file_readSint64( fp, ( int64_t * )buffer );
}

/* Read an array from a binary file */

int bgc_file_readSint8A( bgc_file * fp, int8_t * buffer, int n ) {
    return bgc_file_read( fp, buffer, n );
}

int bgc_file_readUint8A( bgc_file * fp, uint8_t * buffer, int n ) {
    return bgc_file_read( fp, buffer, n );
}

int bgc_file_readSint16A( bgc_file * fp, int16_t * buffer, int n ) {
#if BGC_BYTEORDER == BGC_LIL_ENDIAN
    return bgc_file_read( fp, buffer, n << 1 ) >> 1;
#else
    int i;
    for ( i = 0; i < n; i++ )
        if ( !bgc_file_readSint16( fp, ( int16_t * )buffer++ ) ) break;
    return i;
#endif
}

int bgc_file_readUint16A( bgc_file * fp, uint16_t * buffer, int n ) {
    return bgc_file_readSint16A( fp, ( int16_t * )buffer, n );
}

int bgc_file_readSint32A( bgc_file * fp, int32_t * buffer, int n ) {
#if BGC_BYTEORDER == BGC_LIL_ENDIAN
    return bgc_file_read( fp, buffer, n << 2 ) >> 2;
#else
    int i;
    for ( i = 0; i < n; i++ )
        if ( !bgc_file_readSint32( fp, ( int32_t * )buffer++ ) ) break;
    return i;
#endif
}

int bgc_file_readUint32A( bgc_file * fp, uint32_t * buffer, int n ) {
    return bgc_file_readSint32A( fp, ( int32_t * )buffer, n );
}

int bgc_file_readSint64A( bgc_file * fp, int64_t * buffer, int n ) {
#if BGC_BYTEORDER == BGC_LIL_ENDIAN
    return bgc_file_read( fp, buffer, n << 3 ) >> 3;
#else
    int i;
    for ( i = 0; i < n; i++ )
        if ( !bgc_file_readSint64( fp, ( int64_t * )buffer++ ) ) break;
    return i;
#endif
}

int bgc_file_readUint64A( bgc_file * fp, uint64_t * buffer, int n ) {
    return bgc_file_readSint64A( fp, ( int64_t * )buffer, n );
}

/* Write a datablock to a file */

int bgc_file_write( bgc_file * fp, const void * buffer, int len ) {
    if ( fp->type == BGC_F_XFILE ) return 0; // this don't must happen

    if ( fp->type == BGC_F_GZFILE ) {
        int result = gzwrite( fp->gz, buffer, len );
        fp->error = ( result < len );
        if ( result < 0 ) result = 0;
        return result;
    }

    return ( int ) io_write( buffer, ( size_t ) len, fp->fp );
}

/* Return file size */

long bgc_file_size( bgc_file * fp ) {
    long pos, size;

    if ( !fp ) return 0;

    if ( fp->type == BGC_F_XFILE ) return fp->xf->size;

    pos = bgc_file_pos( fp );
    bgc_file_seek(fp, 0, SEEK_END );
    size = bgc_file_pos( fp );

    bgc_file_seek(fp, pos, SEEK_SET );

    return size;
}

/* Get current file pointer position */

long bgc_file_pos( bgc_file * fp ) {
    if ( fp->type == BGC_F_XFILE ) return fp->pos - fp->xf->offset;

    if ( fp->type == BGC_F_GZFILE ) return gztell( fp->gz );

    return io_tell( fp->fp );
}

int bgc_file_flush( bgc_file * fp ) {
    if ( fp->type == BGC_F_XFILE ) return 0;

    if ( fp->type == BGC_F_GZFILE ) return 0;

    return io_flush( fp->fp );
}

/* Set current file pointer position */

int bgc_file_seek( bgc_file * fp, long pos, int where ) {
    if ( !fp ) return -1;
    if ( fp->type == BGC_F_XFILE ) {
        if ( where == SEEK_END )        pos = fp->xf->size - pos + 1;
        else if ( where == SEEK_CUR )   pos += ( fp->pos - fp->xf->offset );

        if ( fp->xf->size < pos ) pos = fp->xf->size;

        if ( pos < 0 ) pos = 0;

        fp->pos = pos + fp->xf->offset;
        return pos;
    }

    if ( fp->type == BGC_F_GZFILE ) {
        if ( !fp->gz ) return -1;
        if ( where == SEEK_END ) {
            char buffer[1024];
            while ( !bgc_file_eof( fp ) ) bgc_file_read( fp, buffer, sizeof(buffer) );
            fp->error = 0;
            pos += bgc_file_pos( fp );
            if ( pos < 0 ) pos = 0;
            where = SEEK_SET;
        }
        return gzseek( fp->gz, pos, where );
    }

    if ( !fp->fp ) return -1;
    return io_seek( fp->fp, pos, where );
}

void bgc_file_rewind( bgc_file * fp ) {
    fp->error = 0;

    switch ( fp->type ) {
        case BGC_F_XFILE:
            fp->pos = fp->xf->offset;
            break;

        case BGC_F_GZFILE:
            gzrewind( fp->gz );
            break;

        default:
            io_rewind( fp->fp );
    }
}

/* Open file */

static int open_raw( bgc_file * f, const char * filename, const char * mode ) {
    char    _mode[8];
    size_t  n = 0;
    const char * m;

#if defined(__lv2ppu__) || defined(__ORBIS__)
    char resolved[BGC_MAX_PATH];
    if ( !bgc__ps3_resolve_path( filename, resolved, sizeof( resolved ) ) ) return 0;
    filename = resolved;
#endif

    /* mode without the '0' characters ('0' asks for a file without gzip), bounded to the buffer */
    for ( m = mode; *m; m++ ) {
        if ( *m == '0' ) continue;
        if ( n >= sizeof( _mode ) - 1 ) return 0;
        _mode[n++] = *m;
    }
    _mode[n] = '\0';

    if ( !strchr( mode, '0' ) ) {
        f->type = BGC_F_GZFILE;
        f->gz = gzopen( filename, mode );
        f->eof  = 0;
        if ( f->gz ) return 1;
    }

    f->eof  = 0;
    f->type = BGC_F_FILE;
    f->fp = io_open( filename, _mode );
    if ( f->fp ) return 1;
    return 0;
}

bgc_file * bgc_file_open( const char * filename, const char * mode ) {
    char here [BGC_MAX_PATH];

    const char * name = NULL;
    const char * p;
    char c;
    int i;

    bgc_file * f;

    if ( !filename || !mode ) return NULL;
    if ( strlen( filename ) >= sizeof( f->name ) ) return NULL;       /* name must fit in name[] */

    f = ( bgc_file * ) calloc( 1, sizeof( bgc_file ) );
    if ( !f ) return NULL;

    {   char * d = f->name;
        while ( *filename ) {
            *d++ = *filename++;
            if ( d[-1] == '\\' ) d[-1] = '/'; /* Unix style */
        }
        *d = '\0';
    }

    filename = f->name;

    if ( open_raw( f, filename, mode ) ) {
        g_opened_files++;
        return f;
    }

    /* if real file don't exists in disk */
    if (  strchr( mode, 'r' ) &&  strchr( mode, 'b' ) &&  /* Only read-only files */
         !strchr( mode, '+' ) && !strchr( mode, 'w' ) )
    {
        for ( i = 0; i < x_files_count; i++ ) {
            if ( !strcmp( filename, x_file[i].name ) ) {
                f->eof  = 0;
                f->pos  = x_file[i].offset;
                f->type = BGC_F_XFILE;
                f->xf   = &x_file[i];
#if defined(__lv2ppu__) || defined(__ORBIS__)
                {
                    char resolved[BGC_MAX_PATH];
                    if ( !bgc__ps3_resolve_path( x_file[i].stubname, resolved, sizeof( resolved ) ) ) {
                        free( f );
                        return NULL;
                    }
                    f->gz = gzopen( resolved, "rb" );
                    if ( !f->gz ) {
                        free( f );
                        return NULL;
                    }
                }
#else
                f->gz = gzopen( x_file[i].stubname, "rb" );
#endif

                g_opened_files++;
                return f;
            }
        }
    }

    /* Calculate basename. */

    name = filename;
    for ( p = name; ( c = *p ); p++ ) {
        if ( c == '\\' || c == '/' ) {
            name = p + 1;
        }
    }

    /* 1. Legacy fallback: search the basename in extension directories. */
    if ( strchr( name, '.' ) ) {
        if ( snprintf( here, sizeof( here ), "%s%s%s", strrchr( name, '.' ) + 1, BGC_PATH_SEP, name ) < ( int ) sizeof( here ) &&
             open_raw( f, here, mode ) ) {
            g_opened_files++;
            return f;
        }
    }

    /* 2. Legacy fallback: search the basename in every search path. */
    for ( i = 0; possible_paths[i]; i++ ) {
        if ( snprintf( here, sizeof( here ), "%s%s", possible_paths[i], name ) < ( int ) sizeof( here ) &&
             open_raw( f, here, mode ) ) {
            g_opened_files++;
            return f;
        }
    }

    free( f );
    return NULL;
}

/* Close file */

void bgc_file_close( bgc_file * fp ) {
    if ( fp == NULL ) return;
    if ( fp->type == BGC_F_FILE ) io_close( fp->fp );
    if ( fp->type == BGC_F_GZFILE || fp->type == BGC_F_XFILE ) gzclose( fp->gz );

    g_opened_files--;
    free( fp );
}

/* Add a new dir to PATH */

void bgc_file_addp( const char * path ) {
    char truepath[BGC_MAX_PATH];
    size_t len;
    int n;

    if ( !path || !*path ) return;
    len = strlen( path );
    if ( len + 2 > sizeof( truepath ) ) return;                       /* BGD2: strcpy sin limite */

    memcpy( truepath, path, len + 1 );

    for ( n = 0; truepath[n]; n++ ) if ( truepath[n] == '\\' ) truepath[n] = '/';
    if ( truepath[len - 1] != '/' ) { truepath[len] = '/'; truepath[len + 1] = '\0'; }

    for ( n = 0; n < MAX_POSSIBLE_PATHS - 2 && possible_paths[n]; n++ );

    possible_paths[n] = bgc__strdup( truepath );
    possible_paths[n+1] = NULL;
}

/* --- */

int bgc_file_remove( const char * filename ) {
    return ( remove( filename ) );
}

/* --- */

int bgc_file_move( const char * source_file, const char * target_file ) {
    return ( rename( source_file, target_file ) );
}

/* Check for file exists */

int bgc_file_exists( const char * filename ) {
    bgc_file * fp;

    fp = bgc_file_open( filename, "rb" );
    if ( fp )
    {
        bgc_file_close( fp );
        return 1;
    }
    return 0;
}

/* Check for file end is reached */

int bgc_file_eof( bgc_file * fp ) {
    if ( fp->type == BGC_F_XFILE ) {
        return fp->eof ? 1 : 0;
    }

    if ( fp->type == BGC_F_GZFILE ) {
        if ( fp->error ) return 1;
        return gzeof( fp->gz ) ? 1 : 0;
    }

    return io_eof( fp->fp ) ? 1 : 0;
}

/* ------------------------------------------------------------------------------------ */

char * bgc_path_full( const char *rel_path ) {
    char fullpath[ BGC_MAX_PATH ] = "";
#ifdef _WIN32
    char * fpath = NULL;
    DWORD sz = GetFullPathName( rel_path, sizeof( fullpath ), fullpath, NULL );
    if ( sz > sizeof( fullpath ) ) {
        fpath = malloc( sz + 1 );
        if ( fpath ) {
            if ( GetFullPathName( rel_path, sz, fpath, NULL ) ) return fpath;
            free( fpath );
        }
        return NULL;
    }
    if ( sz ) return strdup( fullpath );
    return NULL;
#else
    /* check realpath(): on failure the buffer holds only a partial prefix */
    if ( !realpath( rel_path, fullpath ) ) return NULL;
    return bgc__strdup( fullpath );
#endif
}

/* ------------------------------------------------------------------------------------ */

#ifdef _WIN32
    #define ENV_PATH_SEP    ';'
#else
    #define ENV_PATH_SEP    ':'
#endif

char * bgc_path_whereis( const char *filename ) {
    const char * env = getenv( "PATH" );
    char * path, * pact, * p, * result = NULL;
    char fullname[ BGC_MAX_PATH ];

    if ( !env || !filename ) return NULL;
    path = bgc__strdup( env );               /* do not modify the environment string */
    if ( !path ) return NULL;
    pact = path;

    while ( *pact ) {
        struct stat st;
        size_t dl;

        if ( ( p = strchr( pact, ENV_PATH_SEP ) ) ) *p = '\0';
        dl = strlen( pact );
        if ( dl && snprintf( fullname, sizeof( fullname ), "%s%s%s", pact,
                    ( pact[ dl - 1 ] == ENV_PATH_SEP ) ? "" : BGC_PATH_SEP, filename ) < ( int ) sizeof( fullname ) &&
             !stat( fullname, &st ) && S_ISREG( st.st_mode ) ) {
            result = bgc__strdup( pact );
            break;
        }

        if ( !p ) break;
        pact = p + 1;
    }

    free( path );
    return result;
}

/* ------------------------------------------------------------------------------------ */
