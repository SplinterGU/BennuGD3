/*
 * libbgdcore - compatibilidad para los envoltorios de modulos copiados tal cual a codigo C generado (`bgdc -t c`, ver docs/bgd3/NATIVE.md).
 * En el codigo nativo una cadena BGD es un `const char *` guardado en un int64_t: string_get es la conversion, string_new copia (contador 0)
 * y string_use / string_discard llevan el contador de referencias (bgdcore/nstring.h), con el mismo contrato que en el interprete.
 */
#ifndef BGDCORE_NATIVE_COMPAT_H
#define BGDCORE_NATIVE_COMPAT_H

#include <bgdcore/native.h>

typedef bgc_instance INSTANCE;

#define string_get( x )      bgdn_sg( ( const void * )( intptr_t )( x ) )
#define string_new( s )      ( ( int64_t )( intptr_t ) bgdn_str_dup( s ) )
#define string_discard( x )  bgdn_discard( x )
#define string_use( x )      bgdn_use( x )


/* API de cadenas del interprete sobre las funciones de texto del core (bgdcore/text.h): ids = punteros */
#include <bgdcore/text.h>
#define BGDN_S( p )  ( ( int64_t )( intptr_t )( p ) )                       /* cadena ya asignada por bgdcore/nstring.h */
#define BGDN_A( p )  BGDN_S( bgc_nstr_adopt( p ) )                           /* texto de malloc (bgdcore/text.h): se copia y se libera */
static inline int64_t string_substr( int64_t c, int first, int len )                 { return BGDN_A( bgc_text_substr( string_get( c ), first, len ) ); }
static inline int64_t string_find( int64_t a, int64_t b, int first )                 { return bgc_text_find( string_get( a ), string_get( b ), first ); }
static inline int64_t string_rfind( int64_t a, int64_t b, int first )                { return bgc_text_rfind( string_get( a ), string_get( b ), first ); }
static inline int64_t string_ucase( int64_t c )                                      { return BGDN_A( bgc_text_upper( string_get( c ) ) ); }
static inline int64_t string_lcase( int64_t c )                                      { return BGDN_A( bgc_text_lower( string_get( c ) ) ); }
static inline int64_t string_strip( int64_t c )                                      { return BGDN_A( bgc_text_strip( string_get( c ) ) ); }
static inline int64_t string_format( double n, int dec, char point, char thousands ) { return BGDN_A( bgc_text_format( n, dec, point, thousands ) ); }
static inline int64_t string_casecmp( int64_t a, int64_t b )                         { return bgc_text_casecmp( string_get( a ), string_get( b ) ); }
static inline int64_t string_pad( int64_t c, int total, int align )                  { return BGDN_A( bgc_text_pad( string_get( c ), total, align ) ); }
/* en BGD la cadena 0 ("") como primer argumento significa "seguir con la cadena anterior" */
static inline int64_t string_tok( int64_t c, int64_t delim ) {
    const char * str = string_get( c ), * r = ( str && *str ) ? bgc_text_tok( str, string_get( delim ) ) : bgc_text_tok( NULL, string_get( delim ) );
    return r ? BGDN_S( bgdn_str_dup( r ) ) : 0;
}
static inline int64_t string_itoa( int64_t n ) { return BGDN_S( bgdn_itoa( n ) ); }
static inline int64_t string_ftoa( double n )  { return BGDN_S( bgdn_ftoa( n ) ); }


/* ---- nombres de la capa bgdrtm (file_*, dir_*, list_*) = funciones de libbgdcore (generado de bgdapps/bgdrtm/{files_bgc,dirs,list}.c) ---- */
#include <bgdcore/file.h>
#include <bgdcore/dir.h>
#include <bgdcore/list.h>
typedef bgc_file file;
typedef bgc_dir __DIR_ST;
typedef bgc_dir_info __DIR_FILEINFO_ST;
typedef bgc_list List;
typedef void ( *FreeFunction )( void * );
#define dir_change bgc_dir_change
#define dir_close bgc_dir_close
#define dir_create bgc_dir_create
#define dir_current bgc_dir_current
#define dir_delete bgc_dir_delete
#define dir_deletefile bgc_dir_deletefile
#define dir_open bgc_dir_open
#define dir_path_convert bgc_dir_path_convert
#define dir_read bgc_dir_read
#define file_add_xfile bgc_file_add_xfile
#define file_addp bgc_file_addp
#define file_close bgc_file_close
#define file_eof bgc_file_eof
#define file_exists bgc_file_exists
#define file_flush bgc_file_flush
#define file_gets bgc_file_gets
#define file_move bgc_file_move
#define file_open bgc_file_open
#define file_pos bgc_file_pos
#define file_puts bgc_file_puts
#define file_qgets bgc_file_qgets
#define file_qputs bgc_file_qputs
#define file_read bgc_file_read
#define file_readSint16 bgc_file_readSint16
#define file_readSint16A bgc_file_readSint16A
#define file_readSint32 bgc_file_readSint32
#define file_readSint32A bgc_file_readSint32A
#define file_readSint64 bgc_file_readSint64
#define file_readSint64A bgc_file_readSint64A
#define file_readSint8 bgc_file_readSint8
#define file_readSint8A bgc_file_readSint8A
#define file_readUint16 bgc_file_readUint16
#define file_readUint16A bgc_file_readUint16A
#define file_readUint32 bgc_file_readUint32
#define file_readUint32A bgc_file_readUint32A
#define file_readUint64 bgc_file_readUint64
#define file_readUint64A bgc_file_readUint64A
#define file_readUint8 bgc_file_readUint8
#define file_readUint8A bgc_file_readUint8A
#define file_remove bgc_file_remove
#define file_rewind bgc_file_rewind
#define file_seek bgc_file_seek
#define file_size bgc_file_size
#define file_write bgc_file_write
#define file_writeSint16 bgc_file_writeSint16
#define file_writeSint16A bgc_file_writeSint16A
#define file_writeSint32 bgc_file_writeSint32
#define file_writeSint32A bgc_file_writeSint32A
#define file_writeSint64 bgc_file_writeSint64
#define file_writeSint64A bgc_file_writeSint64A
#define file_writeSint8 bgc_file_writeSint8
#define file_writeSint8A bgc_file_writeSint8A
#define file_writeUint16 bgc_file_writeUint16
#define file_writeUint16A bgc_file_writeUint16A
#define file_writeUint32 bgc_file_writeUint32
#define file_writeUint32A bgc_file_writeUint32A
#define file_writeUint64 bgc_file_writeUint64
#define file_writeUint64A bgc_file_writeUint64A
#define file_writeUint8 bgc_file_writeUint8
#define file_writeUint8A bgc_file_writeUint8A
#define list_create bgc_list_create
#define list_empty bgc_list_empty
#define list_free bgc_list_free
#define list_insertItem bgc_list_insertItem
#define list_removeItem bgc_list_removeItem
#define list_size bgc_list_size
#define list_walk bgc_list_walk
#define dir_path_convert bgc_dir_path_convert
#define system_paused ( bgc_system_paused() )

/* tipos de SDL que usan algunos modulos */
#include <stdint.h>
typedef uint8_t Uint8; typedef uint16_t Uint16; typedef uint32_t Uint32; typedef int32_t Sint32;

/* clasificacion de caracteres de BGD: tablas del core */
#include <bgdcore/xctype.h>
#define ISALPHA BGC_ISALPHA
#define ISSPACE BGC_ISSPACE
#define ISNUM BGC_ISNUM
#define ISXNUM BGC_ISXNUM
#define ISALNUM BGC_ISALNUM
#define ISWORDCHAR BGC_ISWORDCHAR
#define ISWORDFIRST BGC_ISWORDFIRST

/* EXEC: fork/exec/waitpid y los modos de spawn */
#ifndef _WIN32
#include <unistd.h>
#include <sys/wait.h>
#else
#include <process.h>
#endif

/* carpeta del ejecutable, con la barra final (en el interprete la fija el arranque) */
static inline const char * bgdn_appexepath( void ) {
    static char buf[4096]; ssize_t n;
    if ( buf[0] ) return buf;
#ifndef _WIN32
    if ( ( n = readlink( "/proc/self/exe", buf, sizeof buf - 2 ) ) > 0 ) {
        buf[n] = 0; char * sl = strrchr( buf, '/' ); if ( sl ) sl[1] = 0; else strcpy( buf, "./" );
    } else
#endif
        strcpy( buf, "./" );
    return buf;
}
#define appexepath ( ( char * ) bgdn_appexepath() )

/* STRING_DUMP: en nativo no hay tabla de cadenas que volcar */
static inline void bgdn_string_dump( int ( *pr )( const char *, ... ) ) { (void) pr; }   /* sin tabla de cadenas: no hace nada */
#define string_dump bgdn_string_dump


/* en el C generado `my` ya es el bgc_instance */
#define BGD_INSTANCE( x ) ( x )
/* en BGD string_concat modifica la cadena en sitio (aqui es `x = string_concat( x, ... )`): si la vieja
   no la usa nadie (contador 0, recien creada) se libera, para no perder una por cada trozo anadido */
static inline int64_t string_concat( int64_t a, const char * b ) {
    char * n = bgdn_strcat( string_get( a ), b );
    if ( bgc_nstr_valid( ( const void * )( intptr_t ) a ) && bgc_nstr_refs( ( const void * )( intptr_t ) a ) == 0 ) { bgdn_use( a ); bgdn_discard( a ); }
    return BGDN_S( n );
}

#ifndef MIN
#define MIN( a, b ) ( ( a ) < ( b ) ? ( a ) : ( b ) )
#endif
#ifndef MAX
#define MAX( a, b ) ( ( a ) > ( b ) ? ( a ) : ( b ) )
#endif
#define instance_get bgc_instance_get
#define instance_graph bgc_gfx_instance_graph

/* descriptor de tipo que bgdc deja en los globales para los parametros por variable (V++), mismo formato que en el DCB */
#ifndef MAX_TYPECHUNKS
#define MAX_TYPECHUNKS 8
#endif
typedef struct { uint8_t BaseType[MAX_TYPECHUNKS]; uint64_t Count[MAX_TYPECHUNKS]; uint64_t Members; } __attribute__((packed)) DCB_TYPEDEF;
enum { TYPE_UNDEFINED = 0, TYPE_INT, TYPE_QWORD, TYPE_INT32, TYPE_DWORD, TYPE_SHORT, TYPE_WORD, TYPE_SBYTE, TYPE_BYTE, TYPE_CHAR,
       TYPE_FLOAT, TYPE_DOUBLE, TYPE_STRING, TYPE_ARRAY, TYPE_STRUCT, TYPE_POINTER };

enum { DIR_FI_ATTR_NORMAL = 0, DIR_FI_ATTR_DIRECTORY = 1, DIR_FI_ATTR_HIDDEN = 2, DIR_FI_ATTR_READONLY = 4 };
static inline int64_t string_newa( const unsigned char * ptr, unsigned count ) { return BGDN_S( bgc_nstr_dupn( ( const char * ) ptr, count ) ); }

/* tablas de estructuras del DCB (varspaces): las emite bgdc en el C generado; las usan LOAD/SAVE/FREAD/FWRITE/SORT con tipos */
typedef struct { DCB_TYPEDEF Type; uint64_t ID; uint64_t Offset; uint64_t Varspace; } __attribute__((packed)) DCB_VAR;
typedef struct { uint64_t NVars; uint64_t OVars; } __attribute__((packed)) DCB_VARSPACE;
extern struct bgdn_dcbinfo { DCB_VARSPACE * varspace; DCB_VAR ** varspace_vars; } dcb;

/* COPY_STRUCT: copia de estructuras guiada por el tipo (port de copytypes). Las cadenas llevan contador: use/discard de cada campo cadena va aqui (TYPE_STRING) y en ningun otro sitio. */
static int64_t bgdn_copyvars( void * dst, void * src, DCB_VAR * var, int nvars );
static int64_t bgdn_copytype( void * dst, void * src, DCB_TYPEDEF * var ) {
    int64_t count = 1, result = 0, n = 0;
    for ( ;; ) {
        switch ( var->BaseType[n] ) {
            case TYPE_STRING:
                while ( count-- ) { bgdn_discard( *( bgdn_i64 * ) dst ); bgdn_use( *( bgdn_i64 * ) src ); *( bgdn_i64 * ) dst = *( bgdn_i64 * ) src; dst = ( bgdn_i64 * ) dst + 1; src = ( bgdn_i64 * ) src + 1; result += sizeof( int64_t ); }
                return result;
            case TYPE_DOUBLE: case TYPE_INT: case TYPE_QWORD: case TYPE_POINTER:
                memcpy( dst, src, sizeof( int64_t ) * count ); return sizeof( int64_t ) * count;
            case TYPE_FLOAT: case TYPE_INT32: case TYPE_DWORD:
                memcpy( dst, src, sizeof( int32_t ) * count ); return sizeof( int32_t ) * count;
            case TYPE_WORD: case TYPE_SHORT:
                memcpy( dst, src, sizeof( int16_t ) * count ); return sizeof( int16_t ) * count;
            case TYPE_BYTE: case TYPE_SBYTE: case TYPE_CHAR:
                memcpy( dst, src, count ); return count;
            case TYPE_ARRAY: count *= var->Count[n]; n++; continue;
            case TYPE_STRUCT:
                for ( ; count; count-- ) {
                    int64_t partial = bgdn_copyvars( dst, src, dcb.varspace_vars[var->Members], dcb.varspace[var->Members].NVars );
                    src = ( uint8_t * ) src + partial; dst = ( uint8_t * ) dst + partial; result += partial;
                }
                return result;
            default: fprintf( stderr, "ERROR: Runtime error - Could not copy datatype\n" ); exit( 1 );
        }
    }
}
static int64_t bgdn_copyvars( void * dst, void * src, DCB_VAR * var, int nvars ) {
    int64_t result = 0;
    for ( ; nvars > 0; nvars--, var++ ) {
        int64_t partial = bgdn_copytype( dst, src, &var->Type );
        src = ( uint8_t * ) src + partial; dst = ( uint8_t * ) dst + partial; result += partial;
    }
    return result;
}
static inline int64_t bgdn_copytypes( void * dst, void * src, DCB_TYPEDEF * var, int64_t nvars, int64_t reps ) {
    int64_t result = 0, partial; DCB_TYPEDEF * v0 = var; int64_t n0 = nvars;
    for ( ; reps > 0; reps-- ) {
        var = v0; nvars = n0;
        for ( ; nvars > 0; nvars--, var++ ) { partial = bgdn_copytype( dst, src, var ); result += partial; src = ( uint8_t * ) src + partial; dst = ( uint8_t * ) dst + partial; }
    }
    return result;
}
#endif
