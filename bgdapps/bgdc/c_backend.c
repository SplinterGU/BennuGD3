/*
 * c_backend.c - salida C de bgdc (`bgd3c -t c prog.prg`): traduce el codigo intermedio (MN_*) de cada proceso a C.
 * Diseno y alcance: docs/bgd3/NATIVE.md. SPIKE: solo cubre el subconjunto necesario para los primeros programas
 * (globales, aritmetica/comparaciones de enteros de 64 bits y DOUBLE, saltos, cadenas basicas y llamadas a funciones de
 * modulo con plantilla .bgdn). Lo demas produce un error claro y no genera nada.
 *
 * El C generado no incluye ni el intérprete ni los mnemonicos: la pila se simula en compilacion (una variable C por nivel).
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <inttypes.h>
#include <ctype.h>

#include "bgdc.h"
#include "dcb.h"
#define SYSPROCS_ONLY_DECLARE
#include "sysprocs.h"
#include "pslang.h"
#include "segment.h"
#include "varspace.h"
#include "typedef.h"
#include "identifiers.h"
#include "procdef.h"
#include "c_project.h"
#ifdef _WIN32
#include <stdlib.h>
#else
#include <limits.h>
#endif

extern unsigned char * string_mem;
extern int64_t * string_offset;
extern int64_t string_count;

extern int bgdc_onerror_used;          /* token.c */

static int cb_errors = 0;
#define CB_ERROR(...) do { fprintf( stderr, "bgd3c -t c: " __VA_ARGS__ ); fputc( '\n', stderr ); cb_errors++; } while ( 0 )

/* ----------------------------------------------------------------------- */
/* Manifiestos .bgdn                                                       */
/* ----------------------------------------------------------------------- */

typedef struct { char * name, * sig, * tpl; } bgdn_entry;
typedef struct { char * name, * text; } bgdn_helper;

typedef struct { char * module; char * kind; int64_t prio; char * text; } bgdn_block;   /* ciclo de vida de un modulo */
static bgdn_block  * blocks = NULL;    static int n_blocks = 0;
static bgdn_entry  * entries = NULL;   static int n_entries = 0;
static bgdn_helper * helpers = NULL;   static int n_helpers = 0;
static char       ** includes = NULL;  static int n_includes = 0;
static char       ** include_guard = NULL;    /* condicion de preprocesador de @include[plataformas] (NULL = siempre) */
static char       ** used_helpers = NULL; static int n_used_helpers = 0;

/* Directivas de construccion (@source, @lib...): ver docs/bgd3/MODULOS_USUARIO.md */
typedef struct { char * module, * kind, * value, * plats; int neg; } bgdn_dir;
static bgdn_dir * dirs = NULL; static int n_dirs = 0;
static char     ** loaded_files = NULL; static int n_loaded = 0;      /* rutas ya leidas: un .bgdn no se carga dos veces */

static char * dupn( const char * s, size_t n ) { char * p = malloc( n + 1 ); memcpy( p, s, n ); p[n] = 0; return p; }


static char * dupn( const char * s, size_t n );

/* Ruta absoluta de un fichero (o la misma si no se puede resolver). */
static char * abs_path( const char * p ) {
#ifdef _WIN32
    char buf[4096];
    if ( _fullpath( buf, p, sizeof buf ) ) return dupn( buf, strlen( buf ) );
#else
    char buf[PATH_MAX];
    if ( realpath( p, buf ) ) return dupn( buf, strlen( buf ) );
#endif
    return dupn( p, strlen( p ) );
}

static int is_abs_path( const char * p ) { return p[0] == '/' || p[0] == '\\' || ( isalpha( (unsigned char) p[0] ) && p[1] == ':' ); }

/* Expande la lista de plataformas de `[...]`: alias unix = linux,macos,android,ios; posix = unix,switch,ps3. */
static const char * known_plats[] = { "linux", "windows", "macos", "ios", "android", "switch", "ps3", "bsd", "web", NULL };
static char * expand_plats( const char * list, size_t n, int * neg, int * err ) {
    char tmp[256] = ""; *neg = 0; *err = 0;
    char buf[256]; if ( n >= sizeof buf ) { *err = 1; return NULL; }
    memcpy( buf, list, n ); buf[n] = 0;
    char * save = NULL;
    for ( char * t = strtok_r( buf, ", \t", &save ); t; t = strtok_r( NULL, ", \t", &save ) ) {
        if ( t[0] == '!' ) { *neg = 1; t++; }
        const char * add = NULL;
        if ( !strcmp( t, "unix" ) )       add = "linux,macos,ios,android,bsd,";
        else if ( !strcmp( t, "posix" ) ) add = "linux,macos,ios,android,bsd,switch,ps3,";
        else if ( !strcmp( t, "mingw" ) || !strcmp( t, "win32" ) || !strcmp( t, "win" ) ) add = "windows,";
        else if ( !strcmp( t, "mac" ) || !strcmp( t, "osx" ) || !strcmp( t, "darwin" ) ) add = "macos,";
        else { for ( int k = 0; known_plats[k]; k++ ) if ( !strcmp( t, known_plats[k] ) ) { add = NULL; strncat( tmp, t, sizeof tmp - strlen( tmp ) - 2 ); strcat( tmp, "," ); goto next; } *err = 1; return NULL; }
        strncat( tmp, add, sizeof tmp - strlen( tmp ) - 1 );
    next:;
    }
    size_t l = strlen( tmp ); if ( l ) tmp[l - 1] = 0;
    return dupn( tmp, strlen( tmp ) );
}

/* Sustituye ${DIR} por el directorio del .bgdn y, para las directivas que son rutas, hace absolutas las relativas. */
static char * dir_value( const char * kind, const char * v, const char * basedir ) {
    char out[8192]; out[0] = 0;
    for ( const char * p = v; *p; ) {
        if ( !strncmp( p, "${DIR}", 6 ) ) { strncat( out, basedir, sizeof out - strlen( out ) - 1 ); p += 6; }
        else { size_t l = strlen( out ); if ( l + 1 < sizeof out ) { out[l] = *p; out[l + 1] = 0; } p++; }
    }
    static const char * pathkinds[] = { "source", "includedir", "libdir", "staticlib", "frameworkdir", NULL };
    int ispath = 0; for ( int k = 0; pathkinds[k]; k++ ) if ( !strcmp( kind, pathkinds[k] ) ) ispath = 1;
    if ( ispath && !is_abs_path( out ) ) { char full[8192]; snprintf( full, sizeof full, "%s/%s", basedir, out ); return dupn( full, strlen( full ) ); }
    return dupn( out, strlen( out ) );
}

static const char * dir_kinds[] = { "source", "includedir", "libdir", "lib", "staticlib", "define", "cflags", "ldflags", "pkgconfig", "framework", "frameworkdir", NULL };

/* `@tipo[plataformas] valor`: devuelve 1 si la linea era una directiva de construccion (valida o no). */
static int parse_directive( const char * line, const char * modname, const char * basedir, const char * path ) {
    if ( line[0] != '@' ) return 0;
    size_t kl = 0; while ( isalpha( (unsigned char) line[1 + kl] ) ) kl++;
    int k; for ( k = 0; dir_kinds[k]; k++ ) if ( strlen( dir_kinds[k] ) == kl && !strncmp( line + 1, dir_kinds[k], kl ) ) break;
    if ( !dir_kinds[k] ) return 0;
    const char * p = line + 1 + kl, * plist = NULL; size_t pl = 0;
    if ( *p == '[' ) { const char * e = strchr( p, ']' ); if ( !e ) { fprintf( stderr, "bgd3c -t c: %s: missing ']' in the directive '%s'\n", path, line ); cb_errors++; return 1; } plist = p + 1; pl = e - plist; p = e + 1; }
    else if ( *p && *p != ' ' && *p != '\t' ) return 0;
    while ( *p == ' ' || *p == '\t' ) p++;
    char val[8192]; snprintf( val, sizeof val, "%s", p );
    for ( char * c = val; *c; c++ ) if ( *c == '#' && c > val && ( c[-1] == ' ' || c[-1] == '\t' ) ) { *c = 0; break; }      /* comentario al final: " # ..." */
    { size_t vl = strlen( val ); while ( vl && ( val[vl - 1] == ' ' || val[vl - 1] == '\t' ) ) val[--vl] = 0; }
    p = val;
    if ( !*p ) { fprintf( stderr, "bgd3c -t c: %s: the @%s directive needs a value\n", path, dir_kinds[k] ); cb_errors++; return 1; }
    int neg = 0, err = 0; char * plats = NULL;
    if ( plist ) { plats = expand_plats( plist, pl, &neg, &err ); if ( err ) { fprintf( stderr, "bgd3c -t c: %s: unknown platform in '%s' (linux windows macos ios android switch ps3 bsd web unix posix)\n", path, line ); cb_errors++; return 1; } }
    dirs = realloc( dirs, ( n_dirs + 1 ) * sizeof *dirs );
    dirs[n_dirs].module = dupn( modname, strlen( modname ) ); dirs[n_dirs].kind = dupn( dir_kinds[k], strlen( dir_kinds[k] ) );
    dirs[n_dirs].value = dir_value( dir_kinds[k], p, basedir ); dirs[n_dirs].plats = plats; dirs[n_dirs].neg = neg; n_dirs++;
    return 1;
}

static void bgdn_load_file( const char * path, const char * modname ) {
    FILE * f = fopen( path, "rb" );
    if ( !f ) return;
    char * fullp = abs_path( path );
    for ( int i = 0; i < n_loaded; i++ ) if ( !strcmp( loaded_files[i], fullp ) ) { free( fullp ); fclose( f ); return; }
    loaded_files = realloc( loaded_files, ( n_loaded + 1 ) * sizeof *loaded_files ); loaded_files[n_loaded++] = fullp;
    char * basedir = dupn( fullp, strlen( fullp ) ); { char * sl = strrchr( basedir, '/' ); char * bs = strrchr( basedir, '\\' ); if ( bs > sl ) sl = bs; if ( sl ) *sl = 0; }
    char line[4096];
    char * hname = NULL; char * htext = NULL; size_t hlen = 0;
    char * bkind = NULL; int64_t bprio = 0;             /* bloque de ciclo de vida abierto (@init ... @end) */
    while ( fgets( line, sizeof line, f ) ) {
        size_t l = strlen( line );
        if ( bkind ) {
            if ( !strncmp( line, "@end", 4 ) ) {
                blocks = realloc( blocks, ( n_blocks + 1 ) * sizeof *blocks );
                blocks[n_blocks].module = dupn( modname, strlen( modname ) ); blocks[n_blocks].kind = bkind; blocks[n_blocks].prio = bprio;
                blocks[n_blocks].text = htext ? htext : dupn( "", 0 ); n_blocks++;
                bkind = NULL; htext = NULL; hlen = 0;
            } else { htext = realloc( htext, hlen + l + 1 ); memcpy( htext + hlen, line, l + 1 ); hlen += l; }
            continue;
        }
        if ( hname ) {
            if ( !strncmp( line, "@end", 4 ) ) {
                helpers = realloc( helpers, ( n_helpers + 1 ) * sizeof *helpers );
                helpers[n_helpers].name = hname; helpers[n_helpers].text = htext ? htext : dupn( "", 0 ); n_helpers++;
                hname = NULL; htext = NULL; hlen = 0;
            } else {
                htext = realloc( htext, hlen + l + 1 ); memcpy( htext + hlen, line, l + 1 ); hlen += l;
            }
            continue;
        }
        while ( l && ( line[l - 1] == '\n' || line[l - 1] == '\r' ) ) line[--l] = 0;
        if ( !l || line[0] == '#' ) continue;
        {
            static const char * kinds[] = { "@init", "@fini", "@oncreate", "@ondestroy", "@onexec" };
            int found = 0;
            for ( unsigned k = 0; k < sizeof kinds / sizeof *kinds; k++ )
                if ( !strncmp( line, kinds[k], strlen( kinds[k] ) ) && ( strchr( " \r\n", line[strlen( kinds[k] )] ) ) ) {
                    bkind = dupn( kinds[k] + 1, strlen( kinds[k] ) - 1 ); found = 1; break;
                }
            if ( found ) continue;
            if ( !strncmp( line, "@hook ", 6 ) ) {      /* @hook prioridad expresion C */
                char * e; int64_t pr = strtoll( line + 6, &e, 10 );
                blocks = realloc( blocks, ( n_blocks + 1 ) * sizeof *blocks );
                blocks[n_blocks].module = dupn( modname, strlen( modname ) ); blocks[n_blocks].kind = dupn( "hook", 4 ); blocks[n_blocks].prio = pr;
                while ( *e == ' ' ) e++;
                blocks[n_blocks].text = dupn( e, strlen( e ) ); n_blocks++;
                continue;
            }
        }
        if ( parse_directive( line, modname, basedir, path ) ) continue;
        if ( !strncmp( line, "@helper ", 8 ) ) { hname = dupn( line + 8, strcspn( line + 8, " \t#" ) ); continue; }
        if ( !strncmp( line, "@include ", 9 ) || !strncmp( line, "@include[", 9 ) ) {
            const char * hdr = line + 9; char * guard = NULL;
            if ( line[8] == '[' ) {       /* @include[windows] <winsock2.h> */
                const char * e = strchr( line, ']' ); int neg = 0, err = 0;
                if ( !e ) { fprintf( stderr, "bgd3c -t c: %s: missing ']' in '%s'\n", path, line ); cb_errors++; continue; }
                char * pl = expand_plats( line + 9, e - line - 9, &neg, &err );
                if ( err ) { fprintf( stderr, "bgd3c -t c: %s: unknown platform in '%s'\n", path, line ); cb_errors++; continue; }
                hdr = e + 1; while ( *hdr == ' ' || *hdr == '\t' ) hdr++;
                char g[1024] = ""; char * save = NULL;
                for ( char * t = strtok_r( pl, ",", &save ); t; t = strtok_r( NULL, ",", &save ) ) {
                    const char * c = !strcmp( t, "windows" ) ? "defined(_WIN32)" : !strcmp( t, "linux" ) ? "(defined(__linux__) && !defined(__ANDROID__))" : !strcmp( t, "android" ) ? "defined(__ANDROID__)"
                                   : ( !strcmp( t, "macos" ) || !strcmp( t, "ios" ) ) ? "defined(__APPLE__)" : !strcmp( t, "switch" ) ? "defined(__SWITCH__)" : !strcmp( t, "web" ) ? "defined(__EMSCRIPTEN__)" : !strcmp( t, "ps3" ) ? "(defined(__PPU__) || defined(__lv2ppu__))" : !strcmp( t, "ps4" ) ? "defined(__ORBIS__)"
                                   : "(defined(__FreeBSD__) || defined(__OpenBSD__) || defined(__NetBSD__))";
                    if ( g[0] ) strcat( g, " || " ); strncat( g, c, sizeof g - strlen( g ) - 1 );
                }
                char g2[1100]; snprintf( g2, sizeof g2, neg ? "!( %s )" : "%s", g ); guard = dupn( g2, strlen( g2 ) ); free( pl );
            }
            int dup = 0;
            for ( int i = 0; i < n_includes; i++ ) if ( !strcmp( includes[i], hdr ) && ( ( !guard && !include_guard[i] ) || ( guard && include_guard[i] && !strcmp( guard, include_guard[i] ) ) ) ) dup = 1;
            if ( !dup ) {
                includes = realloc( includes, ( n_includes + 1 ) * sizeof *includes ); include_guard = realloc( include_guard, ( n_includes + 1 ) * sizeof *include_guard );
                include_guard[n_includes] = guard; includes[n_includes++] = dupn( hdr, strlen( hdr ) );
            }
            continue;
        }
        if ( line[0] == '@' ) continue;
        /* NOMBRE FIRMA : plantilla */
        char * colon = strstr( line, " : " );
        if ( !colon ) continue;
        char name[128], sig[128];
        if ( sscanf( line, "%127s %127s", name, sig ) != 2 ) continue;
        char * tpl = colon + 3;
        char * hash = strstr( tpl, "   #" ); if ( hash ) *hash = 0;      /* comentario al final de la linea */
        entries = realloc( entries, ( n_entries + 1 ) * sizeof *entries );
        entries[n_entries].name = dupn( name, strlen( name ) );
        entries[n_entries].sig  = dupn( !strcmp( sig, "-" ) ? "" : sig, strlen( sig ) );
        entries[n_entries].tpl  = dupn( tpl, strlen( tpl ) );
        n_entries++;
    }
    fclose( f ); free( basedir );
}

/* Carga los .bgdn de los modulos. Donde se buscan, por orden:
     1. BGDN_PATH (directorios separados por ':'), si esta definida: sustituye a la ruta por defecto;
     2. la carpeta `bgdn/` junto a bgdc (la copia el build y la instalacion).
   En cada directorio vale tanto la disposicion plana (`libmod_x.bgdn`, `libmod_x.wrap.bgdn`) como la de fuentes (`libmod_x/libmod_x.bgdn`). */
extern char * appexepath;
static void bgdn_load_dir( const char * d ) {
    char path[4096];
    const char * mods[] = { "libmod_gfx", "libmod_misc", "libmod_sound", "libmod_input", "libmod_net", "libmod_debug", "libmod_example", "libmod_ads", "libmod_iap" };
    for ( unsigned i = 0; i < sizeof mods / sizeof *mods; i++ ) {
        snprintf( path, sizeof path, "%s/%s/%s.bgdn", d, mods[i], mods[i] ); bgdn_load_file( path, mods[i] );
        snprintf( path, sizeof path, "%s/%s.bgdn", d, mods[i] );             bgdn_load_file( path, mods[i] );
        snprintf( path, sizeof path, "%s/%s/%s.wrap.bgdn", d, mods[i], mods[i] ); bgdn_load_file( path, mods[i] );
        snprintf( path, sizeof path, "%s/%s.wrap.bgdn", d, mods[i] );        bgdn_load_file( path, mods[i] );
    }
}
static void bgdn_load_all( void ) {
    const char * env = getenv( "BGDN_PATH" );
    if ( env && *env ) {
        char * copy = dupn( env, strlen( env ) ), * save = NULL;
        for ( char * d = strtok_r( copy, ":", &save ); d; d = strtok_r( NULL, ":", &save ) ) bgdn_load_dir( d );
        free( copy );
    } else {
        char dir[4096];
        snprintf( dir, sizeof dir, "%sbgdn", appexepath ? appexepath : "./" );
        bgdn_load_dir( dir );
    }
}

static bgdn_entry * bgdn_find( const char * name, const char * sig ) {
    /* La ultima definicion gana: las lineas a mano sustituyen a las generadas. Las @pending no cuentan. */
    for ( int i = n_entries - 1; i >= 0; i-- )
        if ( !strcasecmp( entries[i].name, name ) && !strcmp( entries[i].sig, sig ) && strncmp( entries[i].tpl, "@pending", 8 ) ) return &entries[i];
    return NULL;
}

static bgdn_entry * bgdn_find_pending( const char * name, const char * sig ) {
    for ( int i = 0; i < n_entries; i++ )
        if ( !strcasecmp( entries[i].name, name ) && !strcmp( entries[i].sig, sig ) ) return &entries[i];
    return NULL;
}

static int has_word( const char * text, const char * w ) {
    size_t l = strlen( w );
    for ( const char * p = text; ( p = strstr( p, w ) ); p++ ) {
        int before = p > text && ( isalnum( (unsigned char) p[-1] ) || p[-1] == '_' );
        int after  = isalnum( (unsigned char) p[l] ) || p[l] == '_';
        if ( !before && !after ) return 1;
    }
    return 0;
}

/* Marca como usados los helpers que menciona `tpl`; los que un helper necesita van antes que el. */
static void use_helpers( const char * tpl ) {
    for ( int i = 0; i < n_helpers; i++ ) {
        if ( !has_word( tpl, helpers[i].name ) ) continue;
        int dup = 0;
        for ( int j = 0; j < n_used_helpers; j++ ) if ( !strcmp( used_helpers[j], helpers[i].name ) ) dup = 1;
        if ( dup ) continue;
        used_helpers = realloc( used_helpers, ( n_used_helpers + 1 ) * sizeof *used_helpers );
        used_helpers[n_used_helpers++] = helpers[i].name;      /* se marca antes de recorrer: evita bucles; el orden de salida se arregla abajo */
        use_helpers( helpers[i].text );
    }
}

static char * emit_emitted, * emit_isused;
static char * resolve_tokens( const char * text, const char * hname );
static void emit_helper( FILE * out, int j ) {
    if ( emit_emitted[j] ) return;
    emit_emitted[j] = 1;
    for ( int k = 0; k < n_helpers; k++ ) if ( k != j && emit_isused[k] && !emit_emitted[k] && has_word( helpers[j].text, helpers[k].name ) ) emit_helper( out, k );
    char * rt = resolve_tokens( helpers[j].text, helpers[j].name ); fprintf( out, "%s\n", rt ); free( rt );
}


/* ----------------------------------------------------------------------- */
/* Generador                                                               */
/* ----------------------------------------------------------------------- */

static FILE * out;

/* Tipo de C y modo de lectura segun el sufijo de tipo del mnemonico */
typedef struct { const char * ctype; int is_double; int is_float; } ctinfo;
static int typeinfo( int64_t op, ctinfo * t ) {
    int64_t ty = op & 0x7000, uns = op & MN_UNSIGNED;
    t->is_double = t->is_float = 0;
    switch ( ty ) {
        case MN_QWORD:  t->ctype = uns ? "bgdn_u64" : "bgdn_i64"; return 1;
        case MN_DWORD:  t->ctype = uns ? "bgdn_u32" : "bgdn_i32"; return 1;
        case MN_WORD:   t->ctype = uns ? "bgdn_u16" : "bgdn_i16"; return 1;
        case MN_BYTE:   t->ctype = uns ? "uint8_t"  : "int8_t";  return 1;
        case MN_DOUBLE: t->ctype = "double"; t->is_double = 1;   return 1;
        case MN_FLOAT:  t->ctype = "float";  t->is_float = 1;    return 1;
        default: return 0;
    }
}

static int is_target( int64_t * targets, int n, int64_t pc ) { return pc >= 0 && pc < n && targets[pc]; }

/* Traduce el codigo de un proceso. Cada mnemonico sigue la semantica de bgdapps/bgdrtm/interpreter.c; la pila del interprete se
   simula en compilacion (sN = nivel N de la pila). */

/* clase de tipo de un mnemonico */
enum { K_NONE, K_INT, K_DBL, K_FLT, K_STR };
typedef struct { const char * c; int kind; } tyinfo;
static tyinfo ty( int64_t op ) {
    int uns = ( op & MN_UNSIGNED ) != 0;
    switch ( op & 0x7000 ) {
        case MN_QWORD:  return ( tyinfo ) { uns ? "bgdn_u64" : "bgdn_i64", K_INT };
        case MN_DWORD:  return ( tyinfo ) { uns ? "bgdn_u32" : "bgdn_i32", K_INT };
        case MN_WORD:   return ( tyinfo ) { uns ? "bgdn_u16" : "bgdn_i16", K_INT };
        case MN_BYTE:   return ( tyinfo ) { uns ? "uint8_t"  : "int8_t",  K_INT };
        case MN_DOUBLE: return ( tyinfo ) { "double", K_DBL };
        case MN_FLOAT:  return ( tyinfo ) { "float",  K_FLT };
        case MN_STRING: return ( tyinfo ) { "int64_t", K_STR };
    }
    return ( tyinfo ) { "int64_t", K_NONE };
}
/* lectura de un hueco como su tipo, y escritura de un valor de ese tipo en un hueco */
static const char * rd( int k, char * b, int sl ) {
    if ( k == K_DBL ) sprintf( b, "bgdn_dbl( s%d )", sl ); else if ( k == K_FLT ) sprintf( b, "bgdn_f( s%d )", sl ); else sprintf( b, "s%d", sl ); return b;
}
static const char * wr( int k, char * b, const char * expr ) {
    if ( k == K_DBL ) sprintf( b, "bgdn_bits( %s )", expr ); else if ( k == K_FLT ) sprintf( b, "bgdn_fb( %s )", expr ); else sprintf( b, "%s", expr ); return b;
}

extern VARSPACE ** dcb_orig_varspace;
extern int64_t dcb_varspaces;
extern void dcb_settype( DCB_TYPEDEF * d, TYPEDEF * t );

/* Los datos iniciales (globales, locales, privadas, publicas) estan en el orden de bytes del DCB (little endian). El interprete los
   gira al cargar segun los tipos (dcbr.c, arrange_varspace_data); aqui se emite ademas la version ya girada para big endian (PS3). */
static void swap_scalar( uint8_t * p, int size ) {
    for ( int i = 0; i < size / 2; i++ ) { uint8_t t = p[i]; p[i] = p[size - 1 - i]; p[size - 1 - i] = t; }
}

static void swap_vars( uint8_t * data, int64_t len, VARSPACE * v, int64_t base ) {
    if ( !v ) return;
    for ( int64_t n = 0; n < v->count; n++ ) {
        TYPEDEF t = v->vars[n].type;
        int64_t ofs = base + v->vars[n].offset, count = 1;
        int i = 0;
        while ( i < MAX_TYPECHUNKS - 1 && t.chunk[i].type == TYPE_ARRAY ) count *= t.chunk[i++].count;
        int size = 0;
        switch ( t.chunk[i].type ) {
            case TYPE_QWORD: case TYPE_INT: case TYPE_DOUBLE: case TYPE_POINTER: case TYPE_STRING: size = 8; break;
            case TYPE_DWORD: case TYPE_INT32: case TYPE_FLOAT: size = 4; break;
            case TYPE_WORD: case TYPE_SHORT: size = 2; break;
            case TYPE_STRUCT: {
                int64_t each = typedef_size( t ) / ( count ? count : 1 );
                for ( int64_t m = 0; m < count; m++ ) swap_vars( data, len, t.varspace, ofs + m * each );
                break;
            }
            default: break;
        }
        for ( int64_t m = 0; size && m < count; m++ )
            if ( ofs >= 0 && ofs + ( m + 1 ) * size <= len ) swap_scalar( data + ofs + m * size, size );
    }
}

/* "decl[n] = { ... };" con la version big endian si cambia algo */
static void emit_init_block( FILE * out, const char * decl, const uint8_t * le, int64_t len, VARSPACE * a, VARSPACE * b, int64_t bofs ) {
    int64_t n = len > 0 ? len : 1;
    uint8_t * be = calloc( n, 1 );
    if ( !be ) { fprintf( stderr, "bgd3c: out of memory\n" ); exit( 1 ); }
    if ( len > 0 ) memcpy( be, le, len );
    swap_vars( be, len, a, 0 );
    swap_vars( be, len, b, bofs );
    int differs = len > 0 && memcmp( le, be, len );
    for ( int v = differs ? 1 : 0; v >= 0; v-- ) {
        const uint8_t * d = v ? be : le;
        if ( differs ) fputs( v ? "#if defined( __BYTE_ORDER__ ) && __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__\n" : "#else\n", out );
        fprintf( out, "%s[%" PRId64 "] = {", decl, n );
        for ( int64_t i = 0; i < len; i++ ) fprintf( out, "%s%d,", ( i % 24 ) ? "" : "\n    ", d[i] );
        fputs( "\n};\n", out );
    }
    if ( differs ) fputs( "#endif\n", out );
    fputc( '\n', out );
    free( be );
}

/* Tablas de estructuras (como los varspaces del DCB) para las funciones que reciben variables con tipo (V++). */
static void emit_varspaces( FILE * f ) {
    fprintf( f, "#include <bgdcore/native_compat.h>\n" );
    for ( int64_t i = 0; i < dcb_varspaces; i++ ) {         /* dcb_settype puede registrar mas varspaces: el bucle crece */
        VARSPACE * v = dcb_orig_varspace[i];
        fprintf( f, "static DCB_VAR bgdn_vsv_%" PRId64 "[%" PRId64 "] = {\n", i, v->count > 0 ? v->count : 1 );
        for ( int64_t n = 0; n < v->count; n++ ) {
            DCB_TYPEDEF t; dcb_settype( &t, &v->vars[n].type );
            fprintf( f, "    { { {" );
            for ( int k = 0; k < MAX_TYPECHUNKS; k++ ) fprintf( f, "%d,", t.BaseType[k] );
            fprintf( f, "}, {" );
            for ( int k = 0; k < MAX_TYPECHUNKS; k++ ) fprintf( f, "%" PRIu64 ",", t.Count[k] );
            fprintf( f, "}, %" PRIu64 "ull }, %" PRId64 ", %" PRId64 ", 0 },\n", t.Members, (int64_t) v->vars[n].code, (int64_t) v->vars[n].offset );
        }
        fprintf( f, "};\n" );
    }
    fprintf( f, "static DCB_VARSPACE bgdn_vs[%" PRId64 "] = {", dcb_varspaces > 0 ? dcb_varspaces : 1 );
    for ( int64_t i = 0; i < dcb_varspaces; i++ ) fprintf( f, "{%" PRId64 ",0},", dcb_orig_varspace[i]->count );
    fprintf( f, "{0,0}};\nstatic DCB_VAR * bgdn_vsvt[%" PRId64 "] = {", dcb_varspaces > 0 ? dcb_varspaces : 1 );
    for ( int64_t i = 0; i < dcb_varspaces; i++ ) fprintf( f, "bgdn_vsv_%" PRId64 ",", i );
    fprintf( f, "0};\nstruct bgdn_dcbinfo dcb = { bgdn_vs, bgdn_vsvt };\n\n" );
}

static int64_t pri_size( PROCDEF * p ) { return p->pridata ? p->pridata->current : 0; }
static int64_t pub_ofs( PROCDEF * p )  { return ( pri_size( p ) + 7 ) & ~(int64_t) 7; }
static int64_t pub_size( PROCDEF * p ) { return p->pubdata ? p->pubdata->current : 0; }
static int64_t blk_size( PROCDEF * p ) { return pub_size( p ) > 0 ? pub_ofs( p ) + pub_size( p ) : pri_size( p ); }

/* Width in bits of parameter k when it is narrower than the 8-byte argument slot; 0 otherwise */
static int param_bits( PROCDEF * p, int k ) {
    if ( !p->privars || k >= p->privars->count ) return 0;
    switch ( typedef_base( p->privars->vars[k].type ) ) {
        case TYPE_BYTE: case TYPE_SBYTE: case TYPE_CHAR:   return 8;
        case TYPE_WORD: case TYPE_SHORT:                   return 16;
        case TYPE_DWORD: case TYPE_INT32: case TYPE_FLOAT: return 32;
        default:                                           return 0;
    }
}

static void gen_proc( int pn, PROCDEF * p ) {
    int64_t * code = p->code.data; int n = p->code.current;
    char * targets = calloc( n + 1, 1 );
    int * depth = malloc( ( n + 1 ) * sizeof( int ) );
    const char * pname = identifier_name( p->identifier );
    for ( int i = 0; i <= n; i++ ) depth[i] = -1;

    /* 1. destinos de salto */
    int has_ncall = 0, has_err = p->errorcode > 0 && p->errorcode < n;
    for ( int i = 0; i < n; ) {
        int64_t op = code[i], base = op & 0x7F;
        if ( base == ( MN_ERRHNDLR & 0x7F ) || base == ( MN_ERRACT & 0x7F ) || base == ( MN_RESUME & 0x7F ) ) {
            has_err = 1;
            if ( base == ( MN_ERRHNDLR & 0x7F ) && code[i + 1] > 0 && code[i + 1] < n ) { targets[code[i + 1]] = 1; }
        }
        if ( base == ( MN_NCALL & 0x7F ) ) { has_ncall = 1; if ( code[i + 1] >= 0 && code[i + 1] <= n ) targets[code[i + 1]] = 1; }
        if ( base == ( MN_JUMP & 0x7F ) || base == ( MN_JFALSE & 0x7F ) || base == ( MN_JTRUE & 0x7F ) || base == ( MN_JTFALSE & 0x7F )
             || base == ( MN_JTTRUE & 0x7F ) || base == ( MN_JNOCASE & 0x7F ) || base == ( MN_CLONE & 0x7F ) )
            if ( code[i + 1] >= 0 && code[i + 1] <= n ) targets[code[i + 1]] = 1;
        i += 1 + MN_PARAMS( op );
    }

    if ( p->exitcode > 0 && p->exitcode < n ) { targets[p->exitcode] = 1; depth[p->exitcode] = 0; }     /* ONEXIT */
    if ( p->errorcode > 0 && p->errorcode < n ) { targets[p->errorcode] = 1; depth[p->errorcode] = 0; }  /* ONERROR */
    /* siguiente marca de sentencia (MN_STMT) a partir de cada instruccion, para el punto de reanudacion de IGNORE */
    int * nextstmt = NULL;
    if ( has_err ) {
        nextstmt = malloc( ( n + 1 ) * sizeof( int ) );
        int nx = -1;
        char * isop = calloc( n + 1, 1 );
        for ( int i = 0; i < n; i += 1 + MN_PARAMS( code[i] ) ) isop[i] = 1;
        for ( int i = n; i >= 0; i-- ) { nextstmt[i] = nx; if ( i < n && isop[i] && ( code[i] & 0x7F ) == ( MN_STMT & 0x7F ) && ( code[i] & 0x80 ) == 0 ) nx = i; }
        free( isop );
    }
    FILE * real_out = out; out = tmpfile();
    int d = 0, hi = 0;
    depth[0] = 0;
    enum { MAXSAFE = 256 };
    char safe[MAXSAFE] = { 0 };          /* stack slots that hold the address of a variable (never null) */
    for ( int i = 0; i < n; ) {
        int64_t op = code[i], arg = code[i + 1];
        int len = 1 + MN_PARAMS( op );
        if ( depth[i] >= 0 ) d = depth[i]; else depth[i] = d;
        if ( d > hi ) hi = d;
        if ( getenv( "BGDN_TRACE" ) ) fprintf( stderr, "[%d] op=0x%" PRIX64 " d=%d\n", i, op, d );
        if ( targets[i] ) { fprintf( out, "L%d:;\n", i ); memset( safe, 0, sizeof safe ); }
        tyinfo t = ty( op ); char b1[160], b2[160], b3[160];
        #define IS(mn) ( ( op & 0x7F ) == ( ( mn ) & 0x7F ) )
        #define PUSH(fmt, ...) do { fprintf( out, "    s%d = " fmt ";\n", d, ##__VA_ARGS__ ); d++; } while ( 0 )
        #define EMIT(...) fprintf( out, "    " __VA_ARGS__ )
        #define BAD(what) CB_ERROR( what " no soportado aun (proceso %d %s, offset %d, mnemonico 0x%" PRIX64 ")", pn, pname, i, op )
        #define A (d - 2)
        #define B (d - 1)
        /* Null pointer check before reading or writing through the address in slot `sl`: only in programs that use ONERROR, and not for
           the address of a variable. The statement to resume at (IGNORE) is set on the failing path, from the position in the code */
#ifdef BGD3_NULL_CHECK
        #define NEEDS_NULLCHK(sl) ( bgdc_onerror_used && !( ( sl ) >= 0 && ( sl ) < MAXSAFE && safe[sl] ) )
#else
        #define NEEDS_NULLCHK(sl) ( (void)safe, 0 )
#endif
        #define NULLCHK(sl) do { if ( NEEDS_NULLCHK( sl ) ) { \
                EMIT( "if ( BGDN_NULL( s%d ) ) {", ( sl ) ); \
                if ( has_err && nextstmt[i] >= 0 ) fprintf( out, " ( (bgdn_pd *)me->user )->stmt = &&Lst_%d;", nextstmt[i] ); \
                else if ( has_err ) fprintf( out, " ( (bgdn_pd *)me->user )->stmt = &&Lst_end;" ); \
                fprintf( out, " bgdn_null( me, \"%s\" ); }\n", pname ); \
            } } while ( 0 )
        /* after something that can stop the process (see bgdn_stopped): leave as the interpreter does; a paused one goes on from here
           when it is resumed */
        #define STOPCHK() do { \
                EMIT( "if ( bgdn_stopped( me ) ) {\n" ); \
                if ( d <= 16 ) { \
                    EMIT( "    if ( me->h->status & BGC_STATUS_KILLED ) return BGC_END;\n" ); \
                    for ( int k = 0; k < d; k++ ) EMIT( "    ( (bgdn_pd *)me->user )->sv[%d] = s%d;\n", k, k ); \
                    EMIT( "    FRAME( 0 );\n" ); \
                    for ( int k = 0; k < d; k++ ) EMIT( "    s%d = ( (bgdn_pd *)me->user )->sv[%d];\n", k, k ); \
                } else EMIT( "    if ( me->h->status & BGC_STATUS_KILLED ) return BGC_END;\n" );   /* too deep to save: a paused one goes on */ \
                EMIT( "}\n" ); \
            } while ( 0 )
        #define SETTLE_DEPTH(t) do { if ( ( t ) >= 0 && ( t ) <= n && depth[t] < 0 ) depth[t] = d; } while ( 0 )

        if ( IS( MN_NOP ) || IS( MN_DEBUG ) ) {
        } else if ( IS( MN_STMT ) ) {
            if ( has_err ) {
                fprintf( out, "Lst_%d:;\n", i );
                if ( nextstmt[i] >= 0 ) EMIT( "( (bgdn_pd *)me->user )->stmt = &&Lst_%d;\n", nextstmt[i] );
                else                        EMIT( "( (bgdn_pd *)me->user )->stmt = &&Lst_end;\n" );
            }
        } else if ( IS( MN_ERRHNDLR ) ) {
            if ( arg < 0 ) EMIT( "( (bgdn_pd *)me->user )->errmode = 0;\n" );
            else           EMIT( "{ bgdn_pd * pd = (bgdn_pd *)me->user; pd->errmode = 1; pd->errh = &&L%" PRId64 "; }\n", arg );
        } else if ( IS( MN_ERRACT ) ) {
            static const int mode[] = { 0, 2, 3, 4 };
            EMIT( "( (bgdn_pd *)me->user )->errmode = %d;\n", arg >= 0 && arg < 4 ? mode[arg] : 0 );
        } else if ( IS( MN_RESUME ) ) {
            if ( arg == 0 ) EMIT( "{ bgdn_pd * pd = (bgdn_pd *)me->user; pd->errdepth = 0; if ( pd->errres ) goto *pd->errres; }\n" );
            else            EMIT( "return BGC_END;\n" );
        } else if ( IS( MN_SENTENCE ) ) {
            if ( arg >= 0 && arg < p->sentence_count ) fprintf( out, "    /* linea %" PRId64 " */\n", p->sentences[arg].line );
        } else if ( IS( MN_PUSH ) ) {
            if ( t.kind == K_STR ) PUSH( "(int64_t)(intptr_t)bgdn_str[%" PRId64 "]", arg );
            else                   PUSH( "INT64_C(%" PRId64 ")", arg );
        } else if ( IS( MN_POP ) ) {
            if ( t.kind == K_STR ) EMIT( "bgdn_discard( s%d );\n", B );
            d--;
        } else if ( IS( MN_DUP ) ) {
            PUSH( "s%d", d - 1 );
        } else if ( IS( MN_TYPE ) ) {
            PUSH( "INT64_C(%" PRId64 ")", arg );
        } else if ( IS( MN_GLOBAL ) || IS( MN_LOCAL ) || IS( MN_PRIVATE ) ) {
            PUSH( "(int64_t)(intptr_t)( %s + %" PRId64 " )", IS( MN_GLOBAL ) ? "bgdn_glo" : IS( MN_LOCAL ) ? "loc" : "pri", arg );
        } else if ( IS( MN_PUBLIC ) ) {
            PUSH( "(int64_t)(intptr_t)( BGDN_PUB( me ) + %" PRId64 " )", arg );
        } else if ( IS( MN_REMOTE_PUBLIC ) ) {
            EMIT( "s%d = (int64_t)(intptr_t)( bgdn_remote_pub( me, \"%s\", s%d ) + %" PRId64 " );\n", B, pname, B, arg );
        } else if ( IS( MN_GET_PUBLIC ) || IS( MN_GET_REMOTE_PUBLIC ) ) {
            int rem = IS( MN_GET_REMOTE_PUBLIC ); char ptr[200], v[260];
            if ( rem ) snprintf( ptr, sizeof ptr, "bgdn_remote_pub( me, \"%s\", s%d ) + %" PRId64, pname, B, arg );
            else       snprintf( ptr, sizeof ptr, "BGDN_PUB( me ) + %" PRId64, arg );
            if ( t.kind == K_DBL )      snprintf( v, sizeof v, "bgdn_ld8( %s )", ptr );
            else if ( t.kind == K_FLT ) snprintf( v, sizeof v, "bgdn_ldf( %s )", ptr );
            else if ( t.kind == K_STR ) snprintf( v, sizeof v, "*(bgdn_i64 *)( %s )", ptr );
            else                        snprintf( v, sizeof v, "*(%s *)( %s )", t.c, ptr );
            if ( rem ) EMIT( "s%d = %s;\n", B, v ); else PUSH( "%s", v );
            if ( t.kind == K_STR ) EMIT( "bgdn_use( s%d );\n", d - 1 );
        } else if ( IS( MN_REMOTE ) ) {
            EMIT( "s%d = (int64_t)(intptr_t)( bgdn_remote( me, \"%s\", s%d ) + %" PRId64 " );\n", B, pname, B, arg );
        } else if ( IS( MN_GET_GLOBAL ) || IS( MN_GET_LOCAL ) || IS( MN_GET_PRIV ) || IS( MN_GET_REMOTE ) ) {
            int rem = IS( MN_GET_REMOTE ); char ptr[200];
            if ( rem ) snprintf( ptr, sizeof ptr, "bgdn_remote( me, \"%s\", s%d ) + %" PRId64, pname, B, arg );
            else       snprintf( ptr, sizeof ptr, "%s + %" PRId64, IS( MN_GET_GLOBAL ) ? "bgdn_glo" : IS( MN_GET_LOCAL ) ? "loc" : "pri", arg );
            const char * val;
            char v[260];
            if ( t.kind == K_DBL )      { snprintf( v, sizeof v, "bgdn_ld8( %s )", ptr ); val = v; }
            else if ( t.kind == K_FLT ) { snprintf( v, sizeof v, "bgdn_ldf( %s )", ptr ); val = v; }
            else if ( t.kind == K_STR ) { snprintf( v, sizeof v, "*(bgdn_i64 *)( %s )", ptr ); val = v; }
            else                        { snprintf( v, sizeof v, "*(%s *)( %s )", t.c, ptr ); val = v; }
            if ( rem ) EMIT( "s%d = %s;\n", B, val ); else PUSH( "%s", val );
            if ( t.kind == K_STR ) EMIT( "bgdn_use( s%d );\n", d - 1 );
        } else if ( IS( MN_PTR ) ) {
            NULLCHK( B );
            if ( t.kind == K_DBL )      EMIT( "s%d = bgdn_ld8( (const void *)(intptr_t)s%d );\n", B, B );
            else if ( t.kind == K_FLT ) EMIT( "s%d = bgdn_ldf( (const void *)(intptr_t)s%d );\n", B, B );
            else if ( t.kind == K_STR ) EMIT( "s%d = *(bgdn_i64 *)(intptr_t)s%d; bgdn_use( s%d );\n", B, B, B );
            else                        EMIT( "s%d = *(%s *)(intptr_t)s%d;\n", B, t.c, B );
        } else if ( IS( MN_INDEX ) ) {
            EMIT( "s%d += INT64_C(%" PRId64 ");\n", B, arg );
        } else if ( IS( MN_ARRAY ) ) {
            d--; EMIT( "s%d += INT64_C(%" PRId64 ") * s%d;\n", B - 0, arg, d );
        } else if ( IS( MN_LETNP ) || IS( MN_LET ) ) {
            int keep = IS( MN_LET );      /* LET deja la direccion en la pila; LETNP no deja nada */
            const char * addr_s = "(intptr_t)";
            NULLCHK( A );
            if ( t.kind == K_STR )      EMIT( "{ bgdn_i64 * dp = (bgdn_i64 *)(intptr_t)s%d; bgdn_discard( *dp ); *dp = s%d; }\n", A, B );
            else if ( t.kind == K_DBL ) EMIT( "bgdn_st8( (void *)(intptr_t)s%d, s%d );\n", A, B );
            else if ( t.kind == K_FLT ) EMIT( "bgdn_stf( (void *)(intptr_t)s%d, s%d );\n", A, B );
            else                        EMIT( "*(%s *)%ss%d = (%s)s%d;\n", t.c, addr_s, A, t.c, B );
            d -= keep ? 1 : 2;
        } else if ( IS( MN_VARADD ) || IS( MN_VARSUB ) || IS( MN_VARMUL ) || IS( MN_VAROR ) || IS( MN_VARXOR ) || IS( MN_VARAND )
                    || IS( MN_VARROR ) || IS( MN_VARROL ) || IS( MN_VARDIV ) || IS( MN_VARMOD ) ) {
            const char * o = IS( MN_VARADD ) ? "+" : IS( MN_VARSUB ) ? "-" : IS( MN_VARMUL ) ? "*" : IS( MN_VAROR ) ? "|" : IS( MN_VARXOR ) ? "^"
                           : IS( MN_VARAND ) ? "&" : IS( MN_VARROR ) ? ">>" : IS( MN_VARROL ) ? "<<" : IS( MN_VARDIV ) ? "/" : "%";
            if ( NEEDS_NULLCHK( A ) && t.kind == K_INT && ( *o == '/' || *o == '%' ) )        /* same order as the interpreter: divider first */
                EMIT( "if ( !(%s)s%d ) bgdn_error( me, \"%s\", \"Division by zero\" );\n", t.c, B, pname );
            NULLCHK( A );
            if ( t.kind == K_STR ) {
                if ( !IS( MN_VARADD ) ) BAD( "string operation" );
                else EMIT( "{ bgdn_i64 * sp = (bgdn_i64 *)(intptr_t)s%d; int64_t o1 = *sp, o2 = s%d; *sp = (int64_t)(intptr_t)bgdn_strcat( bgdn_sg( (const void *)(intptr_t)o1 ), bgdn_sg( (const void *)(intptr_t)o2 ) ); bgdn_use( *sp ); bgdn_discard( o1 ); bgdn_discard( o2 ); }\n", A, B );
            } else if ( t.kind == K_DBL || t.kind == K_FLT ) {
                const char * T = t.kind == K_DBL ? "double" : "float"; const char * L = t.kind == K_DBL ? "bgdn_dbl" : "bgdn_f";
                if ( *o == '%' ) EMIT( "{ %s * vp = (%s *)(intptr_t)s%d; *vp = (%s) fmod( *vp, %s( s%d ) ); }\n", T, T, A, T, L, B );
                else if ( *o == '<' || *o == '>' || *o == '|' || *o == '^' || *o == '&' ) BAD( "bit operator on floating point" );
                else EMIT( "{ %s * vp = (%s *)(intptr_t)s%d; %s tmp; memcpy( &tmp, vp, sizeof tmp ); tmp %s= %s( s%d ); memcpy( vp, &tmp, sizeof tmp ); }\n", T, T, A, T, o, L, B );
            } else {
                if ( *o == '/' || *o == '%' ) EMIT( "{ %s dv = (%s)s%d; if ( !dv ) bgdn_error( me, \"%s\", \"Division by zero\" ); *(%s *)(intptr_t)s%d %s= dv; }\n", t.c, t.c, B, pname, t.c, A, o );
                else EMIT( "*(%s *)(intptr_t)s%d %s= (%s)s%d;\n", t.c, A, o, t.c, B );
            }
            d--;
        } else if ( IS( MN_ADD ) || IS( MN_SUB ) || IS( MN_MUL ) || IS( MN_DIV ) || IS( MN_MOD ) ) {
            const char * o = IS( MN_ADD ) ? "+" : IS( MN_SUB ) ? "-" : IS( MN_MUL ) ? "*" : IS( MN_DIV ) ? "/" : "%";
            if ( t.kind == K_STR ) {
                if ( !IS( MN_ADD ) ) BAD( "string operation" );
                else EMIT( "{ int64_t o1 = s%d, o2 = s%d; s%d = (int64_t)(intptr_t)bgdn_strcat( bgdn_sg( (const void *)(intptr_t)o1 ), bgdn_sg( (const void *)(intptr_t)o2 ) ); bgdn_use( s%d ); bgdn_discard( o1 ); bgdn_discard( o2 ); }\n", A, B, A, A );
            } else if ( t.kind == K_DBL || t.kind == K_FLT ) {
                const char * L = t.kind == K_DBL ? "bgdn_dbl" : "bgdn_f";
                if ( *o == '%' ) EMIT( "s%d = %s;\n", A, wr( t.kind, b1, ( snprintf( b2, sizeof b2, "fmod( %s( s%d ), %s( s%d ) )", L, A, L, B ), b2 ) ) );
                else EMIT( "s%d = %s;\n", A, wr( t.kind, b1, ( snprintf( b2, sizeof b2, "%s( s%d ) %s %s( s%d )", L, A, o, L, B ), b2 ) ) );
            } else {
                /* MUL y DIV con tipos pequenos se hacen como QWORD (igual que el interprete) */
                const char * T = t.c; if ( ( IS( MN_MUL ) || IS( MN_DIV ) ) ) T = ( op & MN_UNSIGNED ) ? "uint64_t" : "int64_t";
                if ( IS( MN_ADD ) || IS( MN_SUB ) ) T = ( op & MN_UNSIGNED ) ? "uint64_t" : "int64_t";
                if ( *o == '/' || *o == '%' ) EMIT( "if ( !s%d ) bgdn_error( me, \"%s\", \"Division by zero\" );\n", B, pname );
                EMIT( "s%d %s= (%s)s%d;\n", A, o, T, B );
            }
            d--;
        } else if ( IS( MN_ROR ) || IS( MN_ROL ) || IS( MN_BAND ) || IS( MN_BOR ) || IS( MN_BXOR ) ) {
            const char * o = IS( MN_ROR ) ? ">>" : IS( MN_ROL ) ? "<<" : IS( MN_BAND ) ? "&" : IS( MN_BOR ) ? "|" : "^";
            if ( t.kind != K_INT ) BAD( "bit operator on that type" );
            else EMIT( "s%d %s= (%s)s%d;\n", A, o, t.c, B );
            d--;
        } else if ( IS( MN_BNOT ) ) {
            if ( t.kind != K_INT ) BAD( "BNOT on that type" ); else EMIT( "s%d = (%s)~s%d;\n", B, t.c, B );
        } else if ( IS( MN_NEG ) ) {
            if ( t.kind == K_DBL || t.kind == K_FLT ) EMIT( "s%d = %s;\n", B, wr( t.kind, b1, ( snprintf( b2, sizeof b2, "-%s", rd( t.kind, b3, B ) ), b2 ) ) );
            else EMIT( "s%d = -s%d;\n", B, B );
        } else if ( IS( MN_NOT ) ) {
            if ( t.kind == K_DBL || t.kind == K_FLT ) EMIT( "s%d = %s;\n", B, wr( t.kind, b1, ( snprintf( b2, sizeof b2, "!%s", rd( t.kind, b3, B ) ), b2 ) ) );
            else EMIT( "s%d = !s%d;\n", B, B );
        } else if ( IS( MN_AND ) ) { EMIT( "s%d = (int64_t)s%d && (int64_t)s%d;\n", A, A, B ); d--;
        } else if ( IS( MN_OR ) )  { EMIT( "s%d = (int64_t)s%d || (int64_t)s%d;\n", A, A, B ); d--;
        } else if ( IS( MN_XOR ) ) { EMIT( "s%d = ( s%d != 0 ) ^ ( s%d != 0 );\n", A, A, B ); d--;
        } else if ( IS( MN_EQ ) || IS( MN_NE ) || IS( MN_GT ) || IS( MN_LT ) || IS( MN_GTE ) || IS( MN_LTE ) ) {
            const char * o = IS( MN_EQ ) ? "==" : IS( MN_NE ) ? "!=" : IS( MN_GT ) ? ">" : IS( MN_LT ) ? "<" : IS( MN_GTE ) ? ">=" : "<=";
            if ( t.kind == K_STR )      EMIT( "{ int64_t o1 = s%d, o2 = s%d; s%d = bgdn_strcmp( bgdn_sg( (const void *)(intptr_t)o1 ), bgdn_sg( (const void *)(intptr_t)o2 ) ) %s 0; bgdn_discard( o1 ); bgdn_discard( o2 ); }\n", A, B, A, o );
            else if ( t.kind == K_DBL || t.kind == K_FLT ) { char x[100], y[100]; EMIT( "s%d = %s %s %s;\n", A, rd( t.kind, x, A ), o, rd( t.kind, y, B ) ); }
            else EMIT( "s%d = (%s)s%d %s (%s)s%d;\n", A, t.c, A, o, t.c, B );
            d--;
        } else if ( IS( MN_INC ) || IS( MN_DEC ) || IS( MN_POSTINC ) || IS( MN_POSTDEC ) ) {
            NULLCHK( B );
            int post = IS( MN_POSTINC ) || IS( MN_POSTDEC ); const char * o = ( IS( MN_INC ) || IS( MN_POSTINC ) ) ? "+" : "-";
            if ( t.kind == K_DBL || t.kind == K_FLT ) {
                const char * T = t.c;
                EMIT( "{ %s cur, nv; %s * vp = (%s *)(intptr_t)s%d; memcpy( &cur, vp, sizeof cur ); nv = cur %s %" PRId64 "; memcpy( vp, &nv, sizeof nv );", T, T, T, B, o, arg );
                if ( post ) fprintf( out, " s%d = 0; memcpy( &s%d, &cur, sizeof cur );", B, B );
                fprintf( out, " }\n" );
            } else if ( t.kind == K_INT ) {
                EMIT( "{ %s * vp = (%s *)(intptr_t)s%d; %s cur = *vp; *vp = cur %s INT64_C(%" PRId64 ");", t.c, t.c, B, t.c, o, arg );
                if ( post ) fprintf( out, " s%d = 0; memcpy( &s%d, &cur, sizeof cur );", B, B );
                fprintf( out, " }\n" );
            } else BAD( "INC/DEC on that type" );
        } else if ( IS( MN_INT2STR ) || IS( MN_FLOAT2STR ) || IS( MN_DOUBLE2STR ) || IS( MN_CHR2STR ) ) {
            int k = d - 1 - (int) arg;
            if ( IS( MN_INT2STR ) && t.kind == K_INT )
                EMIT( "s%d = bgdn_newu( %s( (%s)s%d ) );\n", k, ( op & MN_UNSIGNED ) ? "bgdn_utoa" : "bgdn_itoa", t.c, k );
            else if ( IS( MN_FLOAT2STR ) )  EMIT( "s%d = bgdn_newu( bgdn_ftoa( bgdn_f( s%d ) ) );\n", k, k );
            else if ( IS( MN_DOUBLE2STR ) ) EMIT( "s%d = bgdn_newu( bgdn_ftoa( bgdn_dbl( s%d ) ) );\n", k, k );
            else if ( IS( MN_CHR2STR ) )    EMIT( "s%d = bgdn_newu( bgdn_chr2str( s%d ) );\n", k, k );
            else BAD( "conversion a cadena" );
        } else if ( IS( MN_POINTER2STR ) ) {
            int k = d - 1 - (int) arg;
            EMIT( "s%d = bgdn_newu( bgdn_ptoa( s%d ) );\n", k, k );
        } else if ( IS( MN_STR2POINTER ) ) {
            int k = d - 1 - (int) arg;
            EMIT( "{ int64_t o1 = s%d; s%d = bgdn_atop( bgdn_sg( (const void *)(intptr_t)o1 ) ); bgdn_discard( o1 ); }\n", k, k );
        } else if ( IS( MN_STR2INT ) || IS( MN_STR2DOUBLE ) || IS( MN_STR2FLOAT ) || IS( MN_STR2CHR ) ) {
            int k = d - 1 - (int) arg;
            if ( IS( MN_STR2INT ) )         EMIT( "{ int64_t o1 = s%d; s%d = (int64_t)atoll( bgdn_sg( (const void *)(intptr_t)o1 ) ); bgdn_discard( o1 ); }\n", k, k );
            else if ( IS( MN_STR2DOUBLE ) ) EMIT( "{ int64_t o1 = s%d; s%d = bgdn_bits( atof( bgdn_sg( (const void *)(intptr_t)o1 ) ) ); bgdn_discard( o1 ); }\n", k, k );
            else if ( IS( MN_STR2FLOAT ) )  EMIT( "{ int64_t o1 = s%d; s%d = bgdn_fb( (float)atof( bgdn_sg( (const void *)(intptr_t)o1 ) ) ); bgdn_discard( o1 ); }\n", k, k );
            else                            EMIT( "{ int64_t o1 = s%d; s%d = *bgdn_sg( (const void *)(intptr_t)o1 ); bgdn_discard( o1 ); }\n", k, d - 1 );
        } else if ( IS( MN_INT2DOUBLE ) || IS( MN_INT2FLOAT ) ) {
            int k = d - 1 - (int) arg; const char * to = IS( MN_INT2DOUBLE ) ? "double" : "float";
            EMIT( "{ %s src = (%s)s%d; s%d = %s; }\n", t.c, t.c, k, k, IS( MN_INT2DOUBLE ) ? "bgdn_bits( (double)src )" : "bgdn_fb( (float)src )" ); (void) to;
        } else if ( IS( MN_DOUBLE2INT ) || IS( MN_FLOAT2INT ) ) {
            int k = d - 1 - (int) arg;
            EMIT( "s%d = (%s)%s( s%d );\n", k, t.c, IS( MN_DOUBLE2INT ) ? "bgdn_dbl" : "bgdn_f", k );
        } else if ( IS( MN_INT2DWORD ) || IS( MN_INT2WORD ) || IS( MN_INT2BYTE ) ) {
            int k = d - 1 - (int) arg; int64_t ty2 = IS( MN_INT2DWORD ) ? MN_DWORD : IS( MN_INT2WORD ) ? MN_WORD : MN_BYTE;
            tyinfo t2 = ty( ty2 | ( op & MN_UNSIGNED ) );
            EMIT( "s%d = (%s)s%d;\n", k, t2.c, k );
        } else if ( IS( MN_DOUBLE2FLOAT ) || IS( MN_FLOAT2DOUBLE ) ) {
            int k = d - 1 - (int) arg;
            if ( IS( MN_DOUBLE2FLOAT ) ) EMIT( "s%d = bgdn_fb( (float)bgdn_dbl( s%d ) );\n", k, k );
            else                         EMIT( "s%d = bgdn_bits( (double)bgdn_f( s%d ) );\n", k, k );
        } else if ( IS( MN_JUMP ) ) {
            EMIT( "goto L%" PRId64 ";\n", arg ); SETTLE_DEPTH( arg );
        } else if ( IS( MN_JFALSE ) || IS( MN_JTRUE ) ) {
            d--; EMIT( "if ( %ss%d ) goto L%" PRId64 ";\n", IS( MN_JFALSE ) ? "!" : "", d, arg ); SETTLE_DEPTH( arg );
        } else if ( IS( MN_JTFALSE ) || IS( MN_JTTRUE ) ) {
            EMIT( "if ( %ss%d ) goto L%" PRId64 ";\n", IS( MN_JTFALSE ) ? "!" : "", B, arg ); SETTLE_DEPTH( arg );
        } else if ( IS( MN_SWITCH ) ) {
            d--;
            if ( t.kind == K_STR ) EMIT( "{ bgdn_pd * pd = (bgdn_pd *)me->user; if ( pd->sws ) bgdn_discard( pd->sws ); pd->sws = (const char *)(intptr_t)s%d; pd->cased = 0; }\n", d );
            else                   EMIT( "( (bgdn_pd *)me->user )->swv = s%d; ( (bgdn_pd *)me->user )->cased = 0;\n", d );
        } else if ( IS( MN_CASE ) ) {
            d--;
            if ( t.kind == K_STR ) EMIT( "{ if ( !bgdn_strcmp( ( (bgdn_pd *)me->user )->sws, bgdn_sg( (const void *)(intptr_t)s%d ) ) ) ( (bgdn_pd *)me->user )->cased = 2; bgdn_discard( s%d ); }\n", d, d );
            else                   EMIT( "if ( ( (bgdn_pd *)me->user )->swv == s%d ) ( (bgdn_pd *)me->user )->cased = 2;\n", d );
        } else if ( IS( MN_CASE_R ) ) {
            d -= 2;
            if ( t.kind == K_STR ) EMIT( "{ if ( bgdn_strcmp( ( (bgdn_pd *)me->user )->sws, bgdn_sg( (const void *)(intptr_t)s%d ) ) >= 0 && bgdn_strcmp( ( (bgdn_pd *)me->user )->sws, bgdn_sg( (const void *)(intptr_t)s%d ) ) <= 0 ) ( (bgdn_pd *)me->user )->cased = 1; bgdn_discard( s%d ); bgdn_discard( s%d ); }\n", d, d + 1, d, d + 1 );
            else                   EMIT( "if ( ( (bgdn_pd *)me->user )->swv >= s%d && ( (bgdn_pd *)me->user )->swv <= s%d ) ( (bgdn_pd *)me->user )->cased = 1;\n", d, d + 1 );
        } else if ( IS( MN_JNOCASE ) ) {
            EMIT( "if ( ( (bgdn_pd *)me->user )->cased < 1 ) goto L%" PRId64 ";\n", arg ); SETTLE_DEPTH( arg );
        } else if ( IS( MN_FRAME ) ) {
            d--;
            if ( d > 16 ) { CB_ERROR( "FRAME with a very deep stack: %d (process %d %s, offset %d)", d, pn, pname, i ); }
            for ( int k = 0; k < d; k++ ) EMIT( "( (bgdn_pd *)me->user )->sv[%d] = s%d;\n", k, k );
            if ( has_err ) EMIT( "( (bgdn_pd *)me->user )->errdepth = 0;\n" );
            EMIT( "FRAME( (int)s%d );\n", d );
            for ( int k = 0; k < d; k++ ) EMIT( "s%d = ( (bgdn_pd *)me->user )->sv[%d];\n", k, k );
        } else if ( IS( MN_PROC ) || IS( MN_CALL ) ) {
            PROCDEF * cp = arg >= 0 && arg < procdef_count ? procs[arg] : NULL;
            if ( !cp ) { BAD( "llamada a proceso desconocido" ); }
            else {
                int np = (int) cp->params; d -= np;
                fprintf( out, "    {\n        int64_t a[%d] = { ", np > 0 ? np : 1 );
                for ( int k = 0; k < np; k++ ) {
                    int bits = param_bits( cp, k );
                    if ( bits ) fprintf( out, "%sbgdn_arg( s%d, %d )", k ? ", " : "", d + k, bits );
                    else        fprintf( out, "%ss%d", k ? ", " : "", d + k );
                }
                if ( !np ) fputs( "0", out );
                fputs( " };\n        ", out );
                if ( IS( MN_CALL ) ) fprintf( out, "s%d = ", d ); else fputs( "(void) ", out );
                if ( blk_size( cp ) > 0 )
                    fprintf( out, "bgdn_call( me, proc_%" PRId64 ", %" PRId64 ", bgdn_locinit, sizeof bgdn_locinit, bgdn_priinit_%" PRId64 ", sizeof bgdn_priinit_%" PRId64 ", bgdn_pristr_%" PRId64 ", bgdn_npristr_%" PRId64 ", %" PRId64 ", a, %d, %d );\n",
                             arg, arg, arg, arg, arg, arg, pub_size( cp ) > 0 ? pub_ofs( cp ) : blk_size( cp ), np, ( cp->flags & PROC_FUNCTION ) ? 1 : 0 );
                else fprintf( out, "bgdn_call( me, proc_%" PRId64 ", %" PRId64 ", bgdn_locinit, sizeof bgdn_locinit, NULL, 0, NULL, 0, 0, a, %d, %d );\n", arg, arg, np, ( cp->flags & PROC_FUNCTION ) ? 1 : 0 );
                if ( cp->flags & PROC_FUNCTION ) {
                    /* una funcion que hace FRAME deja al llamador en espera: se suspende aqui y se reanuda con el valor de retorno */
                    if ( d > 16 ) { CB_ERROR( "function call with a very deep stack: %d (process %d %s, offset %d)", d, pn, pname, i ); }
                    fprintf( out, "        if ( bgdn_is_waiting( me ) ) {\n" );
                    for ( int k = 0; k < d; k++ ) fprintf( out, "            ( (bgdn_pd *)me->user )->sv[%d] = s%d;\n", k, k );
                    fprintf( out, "            FRAME( 0 );\n            s%d = ( (bgdn_pd *)me->user )->waitret;\n", d );
                    for ( int k = 0; k < d; k++ ) fprintf( out, "            s%d = ( (bgdn_pd *)me->user )->sv[%d];\n", k, k );
                    fprintf( out, "        }\n" );
                }
                fprintf( out, "    }\n" );
                if ( IS( MN_CALL ) ) d++;
                STOPCHK();
            }
        } else if ( IS( MN_CLONE ) ) {
            /* el duplicado ejecuta el bloque (siguiente instruccion); el original salta a `arg` */
            EMIT( "if ( bgdn_clone( me, proc_%d, &&Lcl_%d, sizeof bgdn_locinit, %" PRId64 " ) < 0 ) bgdn_error( me, \"%s\", \"cannot clone\" );\n", pn, i, blk_size( p ), pname );
            EMIT( "goto L%" PRId64 ";\n", arg ); SETTLE_DEPTH( arg );
            fprintf( out, "Lcl_%d:;\n", i );
            depth[i + len] = d;
        } else if ( IS( MN_COPY_ARRAY ) || IS( MN_COPY_ARRAY_REPEAT ) ) {
            int sz = t.kind == K_STR ? 8 : ( ( op & 0x7000 ) == MN_QWORD || ( op & 0x7000 ) == MN_DOUBLE ) ? 8 : ( ( op & 0x7000 ) == MN_DWORD || ( op & 0x7000 ) == MN_FLOAT ) ? 4 : ( ( op & 0x7000 ) == MN_WORD ) ? 2 : 1;
            NULLCHK( d - 3 ); NULLCHK( d - 2 );
            if ( t.kind == K_STR ) {
                if ( IS( MN_COPY_ARRAY ) ) EMIT( "{ bgdn_i64 * dp = (bgdn_i64 *)(intptr_t)s%d, * sp = (bgdn_i64 *)(intptr_t)s%d, n_ = s%d; while ( n_-- > 0 ) { bgdn_discard( *dp ); *dp = *sp; bgdn_use( *dp ); dp++; sp++; } }\n", d - 3, d - 2, d - 1 );
                else EMIT( "{ bgdn_i64 * dp = (bgdn_i64 *)(intptr_t)s%d, * sp = (bgdn_i64 *)(intptr_t)s%d; for ( int64_t r_ = 0; r_ < %" PRId64 "; r_++ ) { bgdn_i64 * q_ = sp; for ( int64_t n_ = s%d; n_-- > 0; ) { bgdn_discard( *dp ); *dp = *q_; bgdn_use( *dp ); dp++; q_++; } } }\n", d - 3, d - 2, arg, d - 1 );
            } else
            if ( IS( MN_COPY_ARRAY ) ) EMIT( "memmove( (void *)(intptr_t)s%d, (const void *)(intptr_t)s%d, (size_t)s%d * %d );\n", d - 3, d - 2, d - 1, sz );
            else EMIT( "{ uint8_t * dp = (uint8_t *)(intptr_t)s%d; int64_t sz_ = s%d * %d; for ( int64_t k_ = 0; k_ < %" PRId64 "; k_++, dp += sz_ ) memmove( dp, (const void *)(intptr_t)s%d, (size_t)sz_ ); }\n", d - 3, d - 1, sz, arg, d - 2 );
            d -= 2;
        } else if ( IS( MN_SYSCALL ) || IS( MN_SYSPROC ) ) {
            SYSPROC * sp = NULL;
            for ( SYSPROC * s = sysprocs; s->name; s++ ) if ( s->code == arg ) { sp = s; break; }
            if ( !sp ) { CB_ERROR( "unknown system function %" PRId64 " (process %d)", arg, pn ); }
            else {
                bgdn_entry * e = bgdn_find( sp->name, sp->paramtypes );
                if ( !e ) {
                    bgdn_entry * pe = bgdn_find_pending( sp->name, sp->paramtypes );
                    CB_ERROR( "function %s(%s) has no native translation (%s)", sp->name, sp->paramtypes, pe ? pe->tpl : "it is in no .bgdn file" );
                    d -= (int) sp->params; if ( IS( MN_SYSCALL ) ) d++;     /* mantener la profundidad para no encadenar errores */
                } else {
                    int np = (int) sp->params, base_d = d - np, raw = 0;
                    char expr[4096]; size_t o = 0;
                    if ( !strncmp( e->tpl, "@wrap ", 6 ) ) {
                        /* envoltorio del modulo copiado tal cual: recibe los huecos de la pila sin convertir */
                        char hn[200]; snprintf( hn, sizeof hn, "bgdn_w_%s", e->tpl + 6 );
                        use_helpers( hn ); raw = 1;
                        o += snprintf( expr + o, 200, "%s( me, (int64_t[]){ ", hn );
                        for ( int k = 0; k < np; k++ ) o += snprintf( expr + o, 32, "%ss%d", k ? ", " : "", base_d + k );
                        if ( !np ) o += snprintf( expr + o, 4, "0" );
                        o += snprintf( expr + o, 8, " } )" );
                    } else {
                    use_helpers( e->tpl );
                    const char * q = e->tpl;
                    while ( *q && o < sizeof expr - 64 ) {
                        /* $N / $sN: N de uno o dos digitos (0..99) */
                        if ( q[0] == '$' && q[1] == 's' && q[2] >= '0' && q[2] <= '9' ) {
                            int k = q[2] - '0'; q += 3;
                            if ( *q >= '0' && *q <= '9' ) k = k * 10 + *q++ - '0';
                            o += snprintf( expr + o, 64, "bgdn_sg( (const void *)(intptr_t)s%d )", base_d + k );
                        } else if ( q[0] == '$' && q[1] >= '0' && q[1] <= '9' ) {
                            int k = q[1] - '0'; q += 2;
                            if ( *q >= '0' && *q <= '9' ) k = k * 10 + *q++ - '0';
                            char L = k < np ? sp->paramtypes[k] : 'I';
                            if ( L == 'D' ) o += snprintf( expr + o, 64, "bgdn_dbl( s%d )", base_d + k );
                            else if ( L == 'F' ) o += snprintf( expr + o, 64, "bgdn_f( s%d )", base_d + k );
                            else             o += snprintf( expr + o, 64, "s%d", base_d + k );
                        } else expr[o++] = *q++;
                    }
                    }
                    expr[o] = 0;
                    d = base_d;
                    int nstrp = 0;
                    if ( !raw ) for ( int k = 0; k < np; k++ ) if ( sp->paramtypes[k] == 'S' ) {
                        if ( !nstrp ) fputs( "    {\n", out );
                        fprintf( out, "    int64_t sa_%d = s%d;\n", k, base_d + k ); nstrp++;
                    }
                    if ( IS( MN_SYSCALL ) ) {
                        if ( raw )                         fprintf( out, "    s%d = (int64_t)( %s );\n", d, expr );
                        else if ( sp->type == TYPE_DOUBLE )     fprintf( out, "    s%d = bgdn_bits( %s );\n", d, expr );
                        else if ( sp->type == TYPE_FLOAT ) fprintf( out, "    s%d = bgdn_fb( %s );\n", d, expr );
                        else if ( sp->type == TYPE_STRING ) fprintf( out, "    s%d = (int64_t)(intptr_t)( %s );\n    bgdn_use( s%d );\n", d, expr, d );
                        else                                fprintf( out, "    s%d = (int64_t)( %s );\n", d, expr );
                        d++;
                    } else fprintf( out, "    (void)( %s );\n", expr );
                    /* las plantillas no descartan sus parametros cadena (los envoltorios copiados si lo hacen ellos mismos) */
                    if ( nstrp ) {
                        for ( int k = 0; k < np; k++ ) if ( sp->paramtypes[k] == 'S' ) fprintf( out, "    bgdn_discard( sa_%d );\n", k );
                        fputs( "    }\n", out );
                    }
                    /* error de ejecucion levantado por el modulo (bgc_rt_error_raise): lo trata ONERROR como en el interprete */
                    EMIT( "bgdn_check_error( me, \"%s\" );\n", pname );
                    if ( !strcmp( sp->name, "EXIT" ) || !strcmp( sp->name, "SIGNAL" ) ) STOPCHK();
                }
            }
        } else if ( IS( MN_STRI2CHR ) ) {
            d--; EMIT( "{ const unsigned char * q = (const unsigned char *)bgdn_sg( (const void *)(intptr_t)s%d ); int64_t n = s%d, o1 = s%d; if ( n < 0 ) n += (int64_t)strlen( (const char *)q ); s%d = n < 0 ? 0 : q[n]; bgdn_discard( o1 ); }\n", d - 1, d, d - 1, d - 1 );
        } else if ( IS( MN_A2STR ) ) {
            int k = d - 1 - (int) arg;
            NULLCHK( k );
            EMIT( "s%d = bgdn_newu( bgdn_str_dup( bgdn_sg( (const void *)(intptr_t)s%d ) ) );\n", k, k );
        } else if ( IS( MN_STR2A ) ) {
            NULLCHK( d - 2 );
            d--; EMIT( "{ char * dst = (char *)(intptr_t)s%d; strncpy( dst, bgdn_sg( (const void *)(intptr_t)s%d ), %" PRId64 " ); dst[%" PRId64 "] = 0; s%d = s%d; }\n", d - 1, d, arg, arg, d - 1, d );
        } else if ( IS( MN_STR2CHARNUL ) ) {
            NULLCHK( d - 2 );
            d--; EMIT( "strcpy( (char *)(intptr_t)s%d, bgdn_sg( (const void *)(intptr_t)s%d ) ); bgdn_discard( s%d );\n", d - 1, d, d );
        } else if ( IS( MN_STRACAT ) ) {
            NULLCHK( d - 2 );
            d--; EMIT( "{ char * dst = (char *)(intptr_t)s%d; size_t l = strlen( dst ); if ( l < %" PRId64 " ) strncat( dst, bgdn_sg( (const void *)(intptr_t)s%d ), %" PRId64 " - l ); dst[%" PRId64 "] = 0; s%d = s%d; }\n", d - 1, arg - 1, d, arg - 1, arg - 1, d - 1, d );
        } else if ( IS( MN_NCALL ) ) {
            /* CALL etiqueta;  subrutina dentro del proceso: la direccion de retorno va a una pila aparte (la de evaluacion sigue vacia) */
            EMIT( "{ bgdn_pd * pd = (bgdn_pd *)me->user; if ( pd->rsn >= BGDN_RS ) bgdn_error( me, \"%s\", \"CALL nesting too deep\" ); pd->rs[pd->rsn++] = &&Lnc_%d; }\n", pname, i );
            EMIT( "goto L%" PRId64 ";\n", arg ); SETTLE_DEPTH( arg );
            fprintf( out, "Lnc_%d:;\n", i );
        } else if ( IS( MN_COPY_STRUCT ) ) {
            NULLCHK( d - 5 ); NULLCHK( d - 4 );
            EMIT( "bgdn_copytypes( (void *)(intptr_t)s%d, (void *)(intptr_t)s%d, (DCB_TYPEDEF *)(intptr_t)s%d, s%d, s%d );\n", d - 5, d - 4, d - 3, d - 2, d - 1 );
            d -= 4;
        } else if ( IS( MN_END ) ) {
            if ( has_ncall ) EMIT( "{ bgdn_pd * pd = (bgdn_pd *)me->user; if ( pd->rsn > 0 ) goto *pd->rs[--pd->rsn]; }\n" );
            EMIT( "return BGC_END;\n" );
        } else if ( IS( MN_RETURN ) ) {
            d--;
            if ( has_ncall ) EMIT( "{ bgdn_pd * pd = (bgdn_pd *)me->user; if ( pd->rsn > 0 ) goto *pd->rs[--pd->rsn]; }\n" );
            EMIT( "bgdn_return( me, s%d );\n    return BGC_END;\n", d );
        } else {
            BAD( "mnemonico" );
        }
        if ( d > hi ) hi = d;
        if ( d > 0 && d <= MAXSAFE ) {
            if ( IS( MN_GLOBAL ) || IS( MN_LOCAL ) || IS( MN_PRIVATE ) || IS( MN_PUBLIC ) || IS( MN_REMOTE ) || IS( MN_REMOTE_PUBLIC ) ) safe[d - 1] = 1;
            else if ( IS( MN_DUP ) ) safe[d - 1] = d > 1 && safe[d - 2];
            else if ( !( IS( MN_INDEX ) || IS( MN_ARRAY ) || IS( MN_LET ) || IS( MN_NOP ) || IS( MN_DEBUG ) || IS( MN_STMT ) || IS( MN_SENTENCE ) ) ) safe[d - 1] = 0;
        }
        i += len;
    }
    if ( has_err ) {
        fprintf( out, "Lst_end:;\n    return BGC_END;\n" );
        /* reached with a goto from ahead of BEGIN: set again the instance that FRAME uses */
        fprintf( out, "Lerr:;\n    bgc__me = me;\n    {\n        bgdn_pd * pd = (bgdn_pd *)me->user;\n        pd->errdepth++; pd->errres = pd->stmt;\n"
                      "        switch ( pd->errmode ) {\n            case 1: goto *pd->errh;\n            case 2: if ( pd->errres ) goto *pd->errres; return BGC_END;\n"
                      "            case 4: bgc_quit( 0 ); return BGC_END;\n            default: return BGC_END;\n        }\n    }\n" );
    }
    fprintf( out, "    return BGC_END;\n}\n\n" );
    FILE * bodytmp = out; out = real_out;
    fprintf( out, "/* proceso %d: %s */\n", pn, pname );
    fprintf( out, "static int proc_%d( bgc_instance * me ) {\n    uint8_t * loc = (uint8_t *) me->h, * pri = BGDN_PRI( me );\n    (void) loc; (void) pri;\n    int64_t ", pn );
    for ( int i = 0; i < hi + 2; i++ ) fprintf( out, "%ss%d", i ? ", " : "", i );
    fprintf( out, ";\n" );
    if ( p->exitcode > 0 && p->exitcode < n ) fprintf( out, "    if ( bgdn_dead_first( me ) ) { if ( bgc_quit_requested() ) return BGC_END; me->resume = &&L%d; }      /* ONEXIT: el nucleo vuelve a llamar con la instancia DEAD; no tras EXIT */\n", p->exitcode );
    if ( has_err ) {
        fprintf( out, "    jmp_buf bgdn_jb;\n    { bgdn_pd * pd = (bgdn_pd *)me->user; pd->jb = &bgdn_jb;\n" );
        if ( p->errorcode > 0 && p->errorcode < n ) fprintf( out, "      if ( !pd->errinit ) { pd->errinit = 1; pd->errmode = 1; pd->errh = &&L%" PRId64 "; }   /* ONERROR: */\n", p->errorcode );
        fprintf( out, "    }\n    if ( setjmp( bgdn_jb ) ) goto Lerr;\n" );
    }
    fprintf( out, "    BEGIN( me );\n" );
    rewind( bodytmp ); { char bb[65536]; size_t r; while ( ( r = fread( bb, 1, sizeof bb, bodytmp ) ) > 0 ) fwrite( bb, 1, r, out ); }
    fclose( bodytmp );
    free( targets ); free( depth ); free( nextstmt );
}

/* ----------------------------------------------------------------------- */
/* Ciclo de vida de los modulos importados (@init/@fini/@oncreate/@ondestroy/@onexec/@hook de los .bgdn)   */
/* ----------------------------------------------------------------------- */

static int64_t lookup_offset( VARSPACE * vs, const char * path, int * ok ) {
    int64_t base = 0; char part[128];
    *ok = 0;
    while ( *path ) {
        size_t l = strcspn( path, "." ); if ( l >= sizeof part ) return 0;
        memcpy( part, path, l ); part[l] = 0; path += l; if ( *path == '.' ) path++;
        VARIABLE * v = NULL;
        for ( int64_t i = 0; vs && i < vs->count; i++ ) {
            const char * nm = identifier_name( vs->vars[i].code );
            if ( nm && !strcasecmp( nm, part ) ) { v = &vs->vars[i]; break; }
        }
        if ( !v ) return 0;
        base += v->offset;
        if ( *path ) { if ( !typedef_is_struct( v->type ) ) return 0; vs = typedef_members( v->type ); }
    }
    *ok = 1; return base;
}

/* sustituye $loc(nombre) y $glo(nombre) por su offset en el bloque de locales / globales del programa */
static char * resolve_tokens( const char * text, const char * what ) {
    size_t cap = strlen( text ) * 2 + 64, o = 0; char * r = malloc( cap );
    for ( const char * q = text; *q; ) {
        int isloc = !strncmp( q, "$loc(", 5 ), isglo = !strncmp( q, "$glo(", 5 );
        if ( isloc || isglo ) {
            const char * e = strchr( q, ')' ); char nm[128];
            if ( !e || (size_t)( e - q - 5 ) >= sizeof nm ) { CB_ERROR( "%s: referencia mal formada", what ); break; }
            memcpy( nm, q + 5, e - q - 5 ); nm[e - q - 5] = 0;
            int ok; int64_t off = lookup_offset( isloc ? &local : &global, nm, &ok );
            if ( !ok ) CB_ERROR( "%s: the %s variable '%s' does not exist in the program", what, isloc ? "local" : "global", nm );
            if ( o + 32 >= cap ) { cap *= 2; r = realloc( r, cap ); }
            o += sprintf( r + o, "%" PRId64, off ); q = e + 1;
        } else { if ( o + 2 >= cap ) { cap *= 2; r = realloc( r, cap ); } r[o++] = *q++; }
    }
    r[o] = 0; return r;
}

/* nombre canonico del modulo importado: los programas antiguos importan "mod_gfx" para "libmod_gfx" */
static const char * imp_name( int i ) {
    static char buf[8][128]; static int k = 0;
    const char * n = ( const char * ) string_get( imports[i] ); if ( !n ) return "";
    char * b = buf[k++ & 7]; snprintf( b, 128, "%s%s", strncasecmp( n, "libmod_", 7 ) && !strncasecmp( n, "mod_", 4 ) ? "lib" : "", n );
    return b;
}

static int module_imported( const char * m ) {
    for ( int i = 0; i < nimports; i++ ) if ( !strcasecmp( imp_name( i ), m ) ) return 1;
    return 0;
}

/* .bgdn de modulos de terceros: para cada modulo importado se busca `<nombre>.bgdn` (y `<nombre>/<nombre>.bgdn`, y `.wrap.bgdn`) en
   la carpeta del programa y las de -i (las que usa el compilador para los ficheros), en BGDN_PATH y en la carpeta `bgdn/` junto a bgdc.
   Los modulos oficiales ya se cargaron en bgdn_load_all; un fichero ya cargado no se lee dos veces. */
extern char * possible_paths[];
extern char * main_path;
static void bgdn_load_imported( void ) {
    /* carpetas donde buscar: la del programa, las de -i, BGDN_PATH (o <bgdc>/bgdn) */
    char * sd[256]; int nsd = 0;
    if ( main_path && *main_path ) sd[nsd++] = main_path;
    for ( int i = 0; possible_paths[i] && nsd < 200; i++ ) sd[nsd++] = possible_paths[i];
    const char * env = getenv( "BGDN_PATH" ); char * envcopy = NULL, defdir[4096];
    if ( env && *env ) {
        envcopy = dupn( env, strlen( env ) ); char * save = NULL;
        for ( char * d = strtok_r( envcopy, ":", &save ); d && nsd < 250; d = strtok_r( NULL, ":", &save ) ) sd[nsd++] = d;
    } else { snprintf( defdir, sizeof defdir, "%sbgdn", appexepath ? appexepath : "./" ); sd[nsd++] = defdir; }
    char path[4096];
    for ( int i = 0; i < nimports; i++ ) {
        const char * names[2] = { imp_name( i ), ( const char * ) string_get( imports[i] ) };
        for ( int n = 0; n < 2; n++ ) {
            if ( !names[n] || !*names[n] || ( n == 1 && !strcmp( names[0], names[1] ) ) ) continue;
            for ( int pi = 0; pi < nsd; pi++ ) {
                const char * d = sd[pi]; size_t dl = strlen( d );
                const char * sep = ( dl && ( d[dl - 1] == '/' || d[dl - 1] == '\\' ) ) ? "" : "/";
                for ( int k = 0; k < 4; k++ ) {
                    if ( k % 2 == 0 ) snprintf( path, sizeof path, "%s%s%s.%sbgdn", d, sep, names[n], k == 2 ? "wrap." : "" );
                    else snprintf( path, sizeof path, "%s%s%s/%s.%sbgdn", d, sep, names[n], names[n], k == 3 ? "wrap." : "" );
                    bgdn_load_file( path, imp_name( i ) );
                }
            }
        }
    }
    free( envcopy );
}

int c_backend_directives( const c_dir ** list ) {
    static c_dir * out = NULL; int n = 0;
    free( out ); out = malloc( ( n_dirs + 1 ) * sizeof *out );
    for ( int i = 0; i < n_dirs; i++ )
        if ( module_imported( dirs[i].module ) ) {
            out[n].module = dirs[i].module; out[n].kind = dirs[i].kind; out[n].value = dirs[i].value; out[n].plats = dirs[i].plats; out[n].neg = dirs[i].neg; n++;
        }
    *list = out;
    return n;
}

/* the name of an imported module as part of a C identifier */
static const char * module_ident( int i ) {
    static char buf[128];
    snprintf( buf, sizeof buf, "%s", imp_name( i ) );
    for ( char * c = buf; *c; c++ ) if ( !isalnum( (unsigned char) *c ) ) *c = '_';
    return buf;
}

/* bgd_module_initialize("name") in an @init block is a direct call to that module's init function; frees text */
static char * resolve_module_init( char * text, const char * module ) {
    static const char call[] = "bgd_module_initialize";
    char * at;
    while ( ( at = strstr( text, call ) ) ) {
        char * q = strchr( at, '"' ), * q2 = q ? strchr( q + 1, '"' ) : NULL, * end = q2 ? strchr( q2, ')' ) : NULL;
        if ( !end ) { CB_ERROR( "%s: bgd_module_initialize needs the module name between quotes", module ); break; }
        int i;
        for ( i = 0; i < nimports; i++ )
            if ( (int) strlen( imp_name( i ) ) == (int)( q2 - q - 1 ) && !strncasecmp( imp_name( i ), q + 1, q2 - q - 1 ) ) break;
        if ( i == nimports ) { CB_ERROR( "%s: bgd_module_initialize asks for a module that is not imported: it must be in its dependencies", module ); break; }
        size_t n = strlen( text ) + 160; char * r = malloc( n );
        snprintf( r, n, "%.*sbgd_init_%s()%s", (int)( at - text ), text, module_ident( i ), end + 1 );
        free( text ); text = r;
    }
    return text;
}

/* Escribe en `f` las funciones de ciclo de vida. Los textos usan `me`, `loc` (locales del proceso) y bgdn_glo (globales). */
static void emit_lifecycle( FILE * f ) {
    if ( getenv( "BGDN_TRACE" ) ) { fprintf( stderr, "blocks=%d imports=%d\n", n_blocks, (int) nimports ); for ( int i = 0; i < nimports; i++ ) fprintf( stderr, " imp %s\n", imp_name( i ) ); }
    static const char * hookfn[] = { "oncreate", "bgdn_on_create", "ondestroy", "bgdn_on_destroy", "onexec", "bgdn_on_exec" };
    for ( int k = 0; k < 6; k += 2 ) {
        fprintf( f, "void %s( bgc_instance * me, uint8_t * loc ) {\n    (void) me; (void) loc;\n", hookfn[k + 1] );
        for ( int i = 0; i < nimports; i++ )
            for ( int b = 0; b < n_blocks; b++ )
                if ( !strcmp( blocks[b].kind, hookfn[k] ) && !strcasecmp( blocks[b].module, imp_name( i ) ) ) {
                    char * t = resolve_tokens( blocks[b].text, blocks[b].module ); use_helpers( t ); fprintf( f, "%s\n", t ); free( t );
                }
        fprintf( f, "}\n\n" );
    }
    int nh = 0;
    for ( int i = 0; i < nimports; i++ )
        for ( int b = 0; b < n_blocks; b++ )
            if ( !strcmp( blocks[b].kind, "hook" ) && !strcasecmp( blocks[b].module, imp_name( i ) ) ) {
                char * t = resolve_tokens( blocks[b].text, blocks[b].module ); use_helpers( t );
                fprintf( f, "static void bgdn_hk_%d( void * u ) { (void) u; %s; }\n", nh++, t ); free( t );
            }
    /* one init function per imported module, run once: a block may ask for another module first with
       bgd_module_initialize("name"). The finalization runs backwards from the order in which they ended */
    for ( int i = 0; i < nimports; i++ ) fprintf( f, "static void bgd_init_%s( void );\n", module_ident( i ) );
    fprintf( f, "static int bgdn_init_order[%d], bgdn_init_count;\n", (int) nimports + 1 );
    for ( int i = 0; i < nimports; i++ ) {
        fprintf( f, "\nstatic void bgd_init_%s( void ) {\n    static int done;\n    if ( done ) return;\n    done = 1;\n", module_ident( i ) );
        for ( int b = 0; b < n_blocks; b++ )
            if ( !strcmp( blocks[b].kind, "init" ) && !strcasecmp( blocks[b].module, imp_name( i ) ) ) {
                char * t = resolve_tokens( blocks[b].text, blocks[b].module ); t = resolve_module_init( t, blocks[b].module );
                use_helpers( t ); fprintf( f, "%s\n", t ); free( t );
            }
        fprintf( f, "    bgdn_init_order[bgdn_init_count++] = %d;\n}\n", i );
    }
    fprintf( f, "\nstatic void bgdn_modules_init( void ) {\n" );
    for ( int i = 0; i < nimports; i++ ) fprintf( f, "    bgd_init_%s();\n", module_ident( i ) );
    nh = 0;
    for ( int i = 0; i < nimports; i++ )
        for ( int b = 0; b < n_blocks; b++ )
            if ( !strcmp( blocks[b].kind, "hook" ) && !strcasecmp( blocks[b].module, imp_name( i ) ) )
                fprintf( f, "    bgc_frame_hook_add( %" PRId64 ", bgdn_hk_%d, NULL );\n", blocks[b].prio, nh++ );
    fprintf( f, "}\n\nstatic void bgdn_modules_fini( void ) {\n    while ( bgdn_init_count ) switch ( bgdn_init_order[--bgdn_init_count] ) {\n" );
    for ( int i = 0; i < nimports; i++ ) {
        fprintf( f, "    case %d: {\n", i );
        for ( int b = 0; b < n_blocks; b++ )
            if ( !strcmp( blocks[b].kind, "fini" ) && !strcasecmp( blocks[b].module, imp_name( i ) ) ) {
                char * t = resolve_tokens( blocks[b].text, blocks[b].module ); use_helpers( t ); fprintf( f, "%s\n", t ); free( t );
            }
        fprintf( f, "    } break;\n" );
    }
    fprintf( f, "    }\n" );
    fprintf( f, "}\n\n" );
}


static void c_escape( FILE * f, const unsigned char * s ) {
    fputc( '"', f );
    for ( ; *s; s++ ) {
        if ( *s == '"' || *s == '\\' ) fprintf( f, "\\%c", *s );
        else if ( *s == '\n' ) fputs( "\\n", f );
        else if ( *s == '\r' ) fputs( "\\r", f );
        else if ( *s == '\t' ) fputs( "\\t", f );
        else if ( *s < 32 || *s >= 127 ) fprintf( f, "\\%03o", *s );
        else fputc( *s, f );
    }
    fputc( '"', f );
}

int c_backend_save( const char * filename ) {
    bgdn_load_all();
    bgdn_load_imported();
    out = fopen( filename, "w" );
    if ( !out ) { fprintf( stderr, "ERROR: can't open %s\n", filename ); return 0; }

    /* El cuerpo va a un fichero temporal en memoria para poder poner antes los includes y helpers que se usen */
    FILE * body = tmpfile();
    FILE * real = out; out = body;
    for ( int i = 0; i < procdef_count; i++ ) gen_proc( i, procs[i] );
    FILE * lifef = tmpfile();
    emit_lifecycle( lifef );
    out = real;

    fprintf( out, "/* Generated by bgd3c -t c. Do not edit. */\n#include <stdint.h>\n#include <stdio.h>\n#include <stdlib.h>\n#include <string.h>\n" );
    /* el mismo backend de render con el que se compilo libbgd3core (lo dice su config.h): los envoltorios copiados de los modulos lo usan en #ifdef */
#ifdef BGD3_NULL_CHECK
    fprintf( out, "#define BGD3_NULL_CHECK 1\n" );
#endif
    fprintf( out, "#include <bgdcore/config.h>\n#if defined(BGC_GFX_SDL_GPU)\n#define USE_SDL2_GPU 1\n#elif defined(BGC_GFX_SDL_RENDERER)\n#define USE_SDL2 1\n#include <SDL.h>   /* the gfx wrappers with SDL_Renderer touch SDL_Surface: they need -I<SDL2> (BGDCORE_SDL_INCLUDE_DIRS in the generated CMake) */\n#endif\n" );
    for ( int i = 0; i < n_includes; i++ ) { if ( include_guard[i] ) fprintf( out, "#if %s\n#include %s\n#endif\n", include_guard[i], includes[i] ); else fprintf( out, "#include %s\n", includes[i] ); }
    fputs( "#include <bgdcore/native.h>\n\n", out );

    /* literales: todos en un unico bloque contiguo; son inmortales por estar en su rango (bgdcore/nstring.h), sin cabecera ni contador */
    {
        size_t total = 0;
        for ( int64_t i = 0; i < string_count; i++ ) total += strlen( string_mem + string_offset[i] ) + 1;
        fprintf( out, "static const char bgdn_strpool[%zu] =", total > 0 ? total : 1 );
        for ( int64_t i = 0; i < string_count; i++ ) { fputs( "\n    ", out ); c_escape( out, string_mem + string_offset[i] ); fputs( " \"\\0\"", out ); }
        if ( !string_count ) fputs( " \"\"", out );
        fputs( ";\n", out );
        fprintf( out, "const char * const bgdn_str[%" PRId64 "] = {\n", string_count > 0 ? string_count : 1 );
        total = 0;
        for ( int64_t i = 0; i < string_count; i++ ) { fprintf( out, "    bgdn_strpool + %zu,\n", total ); total += strlen( string_mem + string_offset[i] ) + 1; }
        if ( string_count <= 0 ) fputs( "    bgdn_strpool\n", out );
        fprintf( out, "};\nstatic const int64_t bgdn_nstr = %" PRId64 ";\n\n", string_count );
    }

    emit_init_block( out, "static uint8_t bgdn_glo", ( const uint8_t * ) globaldata->bytes, globaldata->current, &global, NULL, 0 );
    emit_init_block( out, "static const uint8_t bgdn_locinit", ( const uint8_t * ) localdata->bytes, localdata->current, &local, NULL, 0 );
    for ( int pi = 0; pi < procdef_count; pi++ ) {
        int64_t ps = blk_size( procs[pi] );
        if ( ps <= 0 ) continue;
        uint8_t * pri = calloc( ps, 1 );
        if ( !pri ) { fprintf( stderr, "bgd3c: out of memory\n" ); exit( 1 ); }
        for ( int64_t i = 0; i < ps; i++ ) {
            if ( i < pri_size( procs[pi] ) ) pri[i] = ( (unsigned char *) procs[pi]->pridata->bytes )[i];
            else if ( pub_size( procs[pi] ) > 0 && i >= pub_ofs( procs[pi] ) ) pri[i] = ( (unsigned char *) procs[pi]->pubdata->bytes )[i - pub_ofs( procs[pi] )];
        }
        char decl[64]; snprintf( decl, sizeof decl, "static const uint8_t bgdn_priinit_%d", pi );
        emit_init_block( out, decl, pri, ps, procs[pi]->privars, pub_size( procs[pi] ) > 0 ? procs[pi]->pubvars : NULL, pub_size( procs[pi] ) > 0 ? pub_ofs( procs[pi] ) : 0 );
        free( pri );
    }
    /* offsets de variables de cadena (en el DCB guardan ids de la tabla; al crear la instancia se cambian por punteros) */
    fprintf( out, "const int32_t bgdn_locstr[%" PRId64 "] = {", local.stringvar_count + 1 );
    for ( int64_t i = 0; i < local.stringvar_count; i++ ) fprintf( out, "%" PRId64 ",", local.stringvar_count ? local.stringvars[i] : 0 );
    fprintf( out, "0};\nconst int bgdn_nlocstr = %" PRId64 ";\n", local.stringvar_count );
    fprintf( out, "static const int32_t bgdn_glostr[%" PRId64 "] = {", global.stringvar_count + 1 );
    for ( int64_t i = 0; i < global.stringvar_count; i++ ) fprintf( out, "%" PRId64 ",", global.stringvars[i] );
    fprintf( out, "0};\nstatic const int bgdn_nglostr = %" PRId64 ";\n", global.stringvar_count );
    for ( int pi = 0; pi < procdef_count; pi++ ) {
        VARSPACE * pv = procs[pi]->privars, * pb = procs[pi]->pubvars;
        if ( blk_size( procs[pi] ) <= 0 ) continue;
        int64_t nps = pv->stringvar_count, npb = pub_size( procs[pi] ) > 0 && pb ? pb->stringvar_count : 0;
        fprintf( out, "static const int32_t bgdn_pristr_%d[%" PRId64 "] = {", pi, nps + npb + 1 );
        for ( int64_t i = 0; i < nps; i++ ) fprintf( out, "%" PRId64 ",", pv->stringvars[i] );
        for ( int64_t i = 0; i < npb; i++ ) fprintf( out, "%" PRId64 ",", pub_ofs( procs[pi] ) + pb->stringvars[i] );
        fprintf( out, "0};\nstatic const int bgdn_npristr_%d = %" PRId64 ";\n", pi, nps + npb );
    }
    fputc( '\n', out );
    for ( int pi = 0; pi < procdef_count; pi++ ) fprintf( out, "static int proc_%d( bgc_instance * me );\n", pi );
    fprintf( out, "const bgc_instance_fn bgdn_onexit[%d] = {", procdef_count > 0 ? procdef_count : 1 );
    for ( int pi = 0; pi < procdef_count; pi++ ) { if ( procs[pi]->exitcode > 0 ) fprintf( out, "proc_%d,", pi ); else fputs( "NULL,", out ); }
    fprintf( out, "%s};\n", procdef_count > 0 ? "" : "0" );
    fputc( '\n', out );

    {   /* un helper va despues de los que nombra (primero en profundidad); a igualdad, en el orden de los ficheros .bgdn. Los ciclos los resuelven las declaraciones adelantadas del propio helper */
        emit_emitted = calloc( n_helpers + 1, 1 ); emit_isused = calloc( n_helpers + 1, 1 );
        for ( int j = 0; j < n_helpers; j++ )
            for ( int i = 0; i < n_used_helpers; i++ ) if ( !strcmp( helpers[j].name, used_helpers[i] ) ) { emit_isused[j] = 1; break; }
        for ( int j = 0; j < n_helpers; j++ ) if ( emit_isused[j] ) emit_helper( out, j );
        free( emit_emitted ); free( emit_isused );
    }

    emit_varspaces( out );
    fprintf( out, "static const char * bgdn_appname = \"" ); { const char * b = strrchr( filename, '/' ); b = b ? b + 1 : filename; for ( ; *b && strcmp( b, ".c" ); b++ ) fputc( *b, out ); } fprintf( out, "\";\n\n" );
    rewind( lifef ); { char lb[65536]; size_t lr; while ( ( lr = fread( lb, 1, sizeof lb, lifef ) ) > 0 ) fwrite( lb, 1, lr, out ); }
    fclose( lifef );
    rewind( body );
    char buf[65536]; size_t r;
    while ( ( r = fread( buf, 1, sizeof buf, body ) ) > 0 ) fwrite( buf, 1, r, out );
    fclose( body );

    {
        fprintf( out, "int main( int argc, char ** argv ) {\n    if ( bgc_init( NULL ) != 0 ) { fprintf( stderr, \"%%s\\n\", bgc_last_error() ); return 1; }\n    bgc_app_start( argc > 0 ? argv[0] : NULL );\n" );
        {   /* os_id: en el interprete lo rellena bgdrtm; aqui, el programa generado (mismos valores, commons_defs.h) */
            int ok; int64_t off = lookup_offset( &global, "os_id", &ok );
            if ( ok ) fprintf( out,
                "#if defined(__EMSCRIPTEN__)\n#define BGDN_OS_ID 1007\n#elif defined(__ORBIS__)\n#define BGDN_OS_ID 1006\n#elif defined(__lv2ppu__)\n#define BGDN_OS_ID 1005\n#elif defined(__SWITCH__)\n#define BGDN_OS_ID 1004\n"
                "#elif defined(__ANDROID__)\n#define BGDN_OS_ID 1003\n#elif defined(_WIN32)\n#define BGDN_OS_ID 0\n#elif defined(__APPLE__)\n#define BGDN_OS_ID 3\n"
                "#elif defined(__FreeBSD__)\n#define BGDN_OS_ID 6\n#else\n#define BGDN_OS_ID 1\n#endif\n"
                "    { const char * e = getenv( \"OS_ID\" ); *( int64_t * )( bgdn_glo + %" PRId64 " ) = e ? atoll( e ) : BGDN_OS_ID; }\n", off );
        }
        fprintf( out, "    bgc_nstr_pool( bgdn_strpool, sizeof bgdn_strpool );\n    bgdn_fix_strings( bgdn_glo, bgdn_glostr, bgdn_nglostr, bgdn_str );\n" );
        {   /* argc y argv: en el interprete los rellena bgdrtm; aqui, el programa generado */
            int ok_c, ok_v; int64_t ofs_c = lookup_offset( &global, "argc", &ok_c ), ofs_v = lookup_offset( &global, "argv", &ok_v );
            if ( ok_c ) fprintf( out, "    *(bgdn_i64 *)( bgdn_glo + %" PRId64 " ) = argc;\n", ofs_c );
            if ( ok_v ) fprintf( out, "    for ( int i = 0; i < argc && i < 32; i++ ) { bgdn_i64 * a = (bgdn_i64 *)( bgdn_glo + %" PRId64 " ) + i; bgdn_discard( *a ); *a = bgdn_newu( bgdn_str_dup( argv[i] ) ); }\n", ofs_v );
        }
        fprintf( out, "    bgdn_modules_init();\n" );
        fprintf( out, "    bgdn_call( NULL, proc_0, 0, bgdn_locinit, sizeof bgdn_locinit, %s, %" PRId64 ", NULL, 0, 0 );\n    int64_t r = bgc_quit_requested() ? bgdn_exit_code : bgc_run();\n    bgdn_modules_fini();\n    bgc_shutdown();\n    if ( getenv( \"BGDN_STRSTATS\" ) ) fprintf( stderr, \"cadenas vivas: %%lld\\n\", ( long long ) bgc_nstr_live() );\n    return (int) r;\n}\n",
                 blk_size( procs[0] ) > 0 ? "bgdn_priinit_0, sizeof bgdn_priinit_0, bgdn_pristr_0, bgdn_npristr_0" : "NULL, 0, NULL, 0", pub_size( procs[0] ) > 0 ? pub_ofs( procs[0] ) : blk_size( procs[0] ) );
    }
    fclose( out );
    if ( cb_errors ) { remove( filename ); fprintf( stderr, "bgd3c -t c: %d error(s); %s is not generated\n", cb_errors, filename ); return 0; }
    return 1;
}
