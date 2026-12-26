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

/* BGD3: los ficheros de bgdrtm son los de libbgdcore (mismo comportamiento, verificado en bgdcore/tests/test_diff). Asi los
 * recursos empaquetados (xfiles) y las rutas que registra el runtime los ven tambien los cargadores del core. `file` es un
 * bgc_file opaco. bgdc (compilador) sigue usando bgdapps/common/files.c. */

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <errno.h>

#include "files.h"
#include <bgdcore/file.h>

int opened_files = 0;

#ifdef __lv2ppu__
/* Modified: resolve relative filesystem paths against bgd_working_directory. */
extern char * bgd_working_directory;

int ps3_resolve_path( const char * path, char * buffer, size_t size ) {
    size_t base_len = 0;
    size_t path_len = strlen( path );
    size_t sep = 0;
    const char * base = bgd_working_directory;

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

file * file_open( const char * filename, char * mode ) {
    file * fp = ( file * ) bgc_file_open( filename, mode );
    opened_files = bgc_file_opened_count();
    return fp;
}

int file_read( file * fp, void * buffer, int len ) {
    return bgc_file_read( ( bgc_file * ) fp, buffer, len );
}

int file_readSint8( file * fp, int8_t  * buffer ) {
    return bgc_file_readSint8( ( bgc_file * ) fp, buffer );
}

int file_readUint8( file * fp, uint8_t  * buffer ) {
    return bgc_file_readUint8( ( bgc_file * ) fp, buffer );
}

int file_readSint16( file * fp, int16_t * buffer ) {
    return bgc_file_readSint16( ( bgc_file * ) fp, buffer );
}

int file_readUint16( file * fp, uint16_t * buffer ) {
    return bgc_file_readUint16( ( bgc_file * ) fp, buffer );
}

int file_readSint32( file * fp, int32_t * buffer ) {
    return bgc_file_readSint32( ( bgc_file * ) fp, buffer );
}

int file_readUint32( file * fp, uint32_t * buffer ) {
    return bgc_file_readUint32( ( bgc_file * ) fp, buffer );
}

int file_readSint64( file * fp, int64_t * buffer ) {
    return bgc_file_readSint64( ( bgc_file * ) fp, buffer );
}

int file_readUint64( file * fp, uint64_t * buffer ) {
    return bgc_file_readUint64( ( bgc_file * ) fp, buffer );
}

int file_readSint8A( file * fp, int8_t  * buffer, int n ) {
    return bgc_file_readSint8A( ( bgc_file * ) fp, buffer, n );
}

int file_readUint8A( file * fp, uint8_t  * buffer, int n ) {
    return bgc_file_readUint8A( ( bgc_file * ) fp, buffer, n );
}

int file_readSint16A( file * fp, int16_t * buffer, int n ) {
    return bgc_file_readSint16A( ( bgc_file * ) fp, buffer, n );
}

int file_readUint16A( file * fp, uint16_t * buffer, int n ) {
    return bgc_file_readUint16A( ( bgc_file * ) fp, buffer, n );
}

int file_readSint32A( file * fp, int32_t * buffer, int n ) {
    return bgc_file_readSint32A( ( bgc_file * ) fp, buffer, n );
}

int file_readUint32A( file * fp, uint32_t * buffer, int n ) {
    return bgc_file_readUint32A( ( bgc_file * ) fp, buffer, n );
}

int file_readSint64A( file * fp, int64_t * buffer, int n ) {
    return bgc_file_readSint64A( ( bgc_file * ) fp, buffer, n );
}

int file_readUint64A( file * fp, uint64_t * buffer, int n ) {
    return bgc_file_readUint64A( ( bgc_file * ) fp, buffer, n );
}

int file_write( file * fp, void * buffer, int len ) {
    return bgc_file_write( ( bgc_file * ) fp, buffer, len );
}

int file_writeSint8( file * fp, int8_t  * buffer ) {
    return bgc_file_writeSint8( ( bgc_file * ) fp, buffer );
}

int file_writeUint8( file * fp, uint8_t  * buffer ) {
    return bgc_file_writeUint8( ( bgc_file * ) fp, buffer );
}

int file_writeSint16( file * fp, int16_t * buffer ) {
    return bgc_file_writeSint16( ( bgc_file * ) fp, buffer );
}

int file_writeUint16( file * fp, uint16_t * buffer ) {
    return bgc_file_writeUint16( ( bgc_file * ) fp, buffer );
}

int file_writeSint32( file * fp, int32_t * buffer ) {
    return bgc_file_writeSint32( ( bgc_file * ) fp, buffer );
}

int file_writeUint32( file * fp, uint32_t * buffer ) {
    return bgc_file_writeUint32( ( bgc_file * ) fp, buffer );
}

int file_writeSint64( file * fp, int64_t * buffer ) {
    return bgc_file_writeSint64( ( bgc_file * ) fp, buffer );
}

int file_writeUint64( file * fp, uint64_t * buffer ) {
    return bgc_file_writeUint64( ( bgc_file * ) fp, buffer );
}

int file_writeSint8A( file * fp, int8_t  * buffer, int n ) {
    return bgc_file_writeSint8A( ( bgc_file * ) fp, buffer, n );
}

int file_writeUint8A( file * fp, uint8_t  * buffer, int n ) {
    return bgc_file_writeUint8A( ( bgc_file * ) fp, buffer, n );
}

int file_writeSint16A( file * fp, int16_t * buffer, int n ) {
    return bgc_file_writeSint16A( ( bgc_file * ) fp, buffer, n );
}

int file_writeUint16A( file * fp, uint16_t * buffer, int n ) {
    return bgc_file_writeUint16A( ( bgc_file * ) fp, buffer, n );
}

int file_writeSint32A( file * fp, int32_t * buffer, int n ) {
    return bgc_file_writeSint32A( ( bgc_file * ) fp, buffer, n );
}

int file_writeUint32A( file * fp, uint32_t * buffer, int n ) {
    return bgc_file_writeUint32A( ( bgc_file * ) fp, buffer, n );
}

int file_writeSint64A( file * fp, int64_t * buffer, int n ) {
    return bgc_file_writeSint64A( ( bgc_file * ) fp, buffer, n );
}

int file_writeUint64A( file * fp, uint64_t * buffer, int n ) {
    return bgc_file_writeUint64A( ( bgc_file * ) fp, buffer, n );
}

int file_qgets( file * fp, char * buffer, int len ) {
    return bgc_file_qgets( ( bgc_file * ) fp, buffer, len );
}

int file_qputs( file * fp, char * buffer ) {
    return bgc_file_qputs( ( bgc_file * ) fp, buffer );
}

int file_gets( file * fp, char * buffer, int len ) {
    return bgc_file_gets( ( bgc_file * ) fp, buffer, len );
}

int file_puts( file * fp, char * buffer ) {
    return bgc_file_puts( ( bgc_file * ) fp, buffer );
}

long file_size( file * fp ) {
    return bgc_file_size( ( bgc_file * ) fp );
}

long file_pos( file * fp ) {
    return bgc_file_pos( ( bgc_file * ) fp );
}

int file_flush( file * fp ) {
    return bgc_file_flush( ( bgc_file * ) fp );
}

int file_seek( file * fp, long pos, int where ) {
    return bgc_file_seek( ( bgc_file * ) fp, pos, where );
}

void file_rewind( file * fp ) {
    bgc_file_rewind( ( bgc_file * ) fp );
}

void file_addp( const char * path ) {
    bgc_file_addp( path );
}

void file_close( file * fp ) {
    bgc_file_close( ( bgc_file * ) fp );
    opened_files = bgc_file_opened_count();
}

int file_remove( const char * filename ) {
    return bgc_file_remove( filename );
}

int file_move( const char * source_file, const char * target_file ) {
    return bgc_file_move( source_file, target_file );
}

int file_exists( const char * filename ) {
    return bgc_file_exists( filename );
}

void file_add_xfile( file * fp, const char * stubname, long offset, char * name, int size ) {
    ( void ) bgc_file_add_xfile( ( bgc_file * ) fp, stubname, offset, name, size );
}

int file_eof( file * fp ) {
    return bgc_file_eof( ( bgc_file * ) fp );
}

void xfile_init( int maxfiles ) {
    bgc_xfile_init( maxfiles );
}

char * getfullpath( char *rel_path ) {
    return bgc_path_full( rel_path );
}

char * whereis( const char *filename ) {
    return bgc_path_whereis( filename );
}
