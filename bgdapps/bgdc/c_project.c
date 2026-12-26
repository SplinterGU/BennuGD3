/*
 * c_project.c - `bgd3c -t c --project <dir>`: writes, next to the .c, a project that builds with CMake or with make.
 * The templates live in bgdapps/bgdc/templates/ (the build copies them to <bin>/templates/); `@NAME@` is replaced by the value of the variable.
 * c_backend.c reads the modules' build directives (@source, @lib...) from the .bgdn files. Design: docs/bgd3/PROYECTO_C.md.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdarg.h>
#include <sys/stat.h>
#ifdef _WIN32
#include <direct.h>
#define MKDIR( p ) _mkdir( p )
#else
#include <unistd.h>
#define MKDIR( p ) mkdir( p, 0777 )
#endif

#include <dirent.h>
#include <stdint.h>
#include <time.h>
#include <sys/stat.h>

#include "c_project.h"

extern char * appexepath;

#ifndef BGDC_TEMPLATES_SRC
#define BGDC_TEMPLATES_SRC ""
#endif
#ifndef BGDC_BGDCORE_SRC_INC
#define BGDC_BGDCORE_SRC_INC ""
#endif
#ifndef BGDC_BGDCORE_BIN_INC
#define BGDC_BGDCORE_BIN_INC ""
#endif
#ifndef BGDC_VERSION_TEXT
#define BGDC_VERSION_TEXT "3.0"
#endif

/* ----------------------------------------------------------------------- */
/* Utilidades                                                              */
/* ----------------------------------------------------------------------- */

typedef struct { char * s; size_t n, cap; } sbuf;

static void sb_add( sbuf * b, const char * t ) {
    size_t l = strlen( t );
    if ( b->n + l + 1 > b->cap ) { b->cap = ( b->n + l + 1 ) * 2 + 256; b->s = realloc( b->s, b->cap ); }
    memcpy( b->s + b->n, t, l + 1 ); b->n += l;
}
static void sb_printf( sbuf * b, const char * fmt, ... ) {
    char t[16384]; va_list ap; va_start( ap, fmt ); vsnprintf( t, sizeof t, fmt, ap ); va_end( ap ); sb_add( b, t );
}
static const char * sb_str( sbuf * b ) { return b->s ? b->s : ""; }

static int exists( const char * p ) { struct stat st; return stat( p, &st ) == 0; }

static char * dupstr( const char * s ) { size_t l = strlen( s ); char * p = malloc( l + 1 ); memcpy( p, s, l + 1 ); return p; }

/* forward slashes (CMake and make accept them on Windows too) */
static char * fwd( const char * s ) { char * r = dupstr( s ); for ( char * p = r; *p; p++ ) if ( *p == '\\' ) *p = '/'; return r; }

static void mkdir_p( const char * path ) {
    char * p = dupstr( path );
    for ( char * q = p + 1; *q; q++ )
        if ( *q == '/' || *q == '\\' ) { char c = *q; *q = 0; MKDIR( p ); *q = c; }
    MKDIR( p );
    free( p );
}

static char * read_file( const char * path ) {
    FILE * f = fopen( path, "rb" ); if ( !f ) return NULL;
    fseek( f, 0, SEEK_END ); long n = ftell( f ); fseek( f, 0, SEEK_SET );
    char * t = malloc( n + 1 ); size_t r = fread( t, 1, n, f ); t[r] = 0; fclose( f );
    return t;
}

/* Templates folder: BGDC_TEMPLATES, <bgd3c>/templates, or the one of the source tree bgd3c was built from. */
static const char * templates_dir( void ) {
    static char dir[4096];
    const char * env = getenv( "BGDC_TEMPLATES" );
    if ( env && *env ) { snprintf( dir, sizeof dir, "%s", env ); return dir; }
    snprintf( dir, sizeof dir, "%stemplates", appexepath ? appexepath : "./" );
    if ( exists( dir ) ) return dir;
    snprintf( dir, sizeof dir, "%s", BGDC_TEMPLATES_SRC );
    return dir;
}

typedef struct { const char * name; const char * value; } tvar;

/* `@NAME@` -> value. What is not a known variable (e.g. make's `$@`) is left as is. */
static char * subst( const char * text, const tvar * vars ) {
    sbuf out = { 0 };
    for ( const char * p = text; *p; ) {
        if ( *p == '@' ) {
            const char * e = p + 1;
            while ( isupper( (unsigned char) *e ) || isdigit( (unsigned char) *e ) || *e == '_' ) e++;
            if ( *e == '@' && e > p + 1 ) {
                int found = 0;
                for ( int i = 0; vars[i].name; i++ )
                    if ( strlen( vars[i].name ) == (size_t)( e - p - 1 ) && !strncmp( vars[i].name, p + 1, e - p - 1 ) ) { sb_add( &out, vars[i].value ); found = 1; break; }
                if ( found ) { p = e + 1; continue; }
            }
        }
        char c[2] = { *p++, 0 }; sb_add( &out, c );
    }
    return out.s ? out.s : dupstr( "" );
}

/* Renders the template `tpl` and writes it to `dir/rel`. exec = 1 for scripts. */
static int emit_template( const char * dir, const char * tpl, const char * rel, const tvar * vars, int exec ) {
    char path[4096];
    snprintf( path, sizeof path, "%s/%s", templates_dir(), tpl );
    char * text = read_file( path );
    if ( !text ) { fprintf( stderr, "bgd3c: template %s not found (BGDC_TEMPLATES=<dir> or the templates/ folder next to bgd3c)\n", path ); return 0; }
    char * res = subst( text, vars );
    snprintf( path, sizeof path, "%s/%s", dir, rel );
    char * slash = strrchr( path, '/' );
    if ( slash ) { *slash = 0; mkdir_p( path ); *slash = '/'; }
    FILE * f = fopen( path, "wb" );
    if ( !f ) { fprintf( stderr, "bgd3c: cannot write %s\n", path ); free( text ); free( res ); return 0; }
    fputs( res, f ); fclose( f );
#ifndef _WIN32
    if ( exec ) chmod( path, 0755 );
#else
    (void) exec;
#endif
    free( text ); free( res );
    return 1;
}

/* ----------------------------------------------------------------------- */
/* Module directives -> CMake / make / gcc line                            */
/* ----------------------------------------------------------------------- */

static int applies( const c_dir * d, const char * plat ) {
    if ( !d->plats ) return 1;
    int in = 0; size_t pl = strlen( plat );
    for ( const char * p = d->plats; *p; ) {
        const char * e = strchr( p, ',' ); size_t l = e ? (size_t)( e - p ) : strlen( p );
        if ( l == pl && !strncmp( p, plat, l ) ) in = 1;
        p += l; if ( *p == ',' ) p++;
    }
    return d->neg ? !in : in;
}

/* CMake condition on BGDN_PLATFORM (empty if the directive is valid for all) */
static void cmake_cond( sbuf * b, const c_dir * d ) {
    if ( !d->plats ) return;
    char alt[256]; size_t o = 0;
    for ( const char * p = d->plats; *p && o + 2 < sizeof alt; p++ ) alt[o++] = *p == ',' ? '|' : *p;
    alt[o] = 0;
    sb_printf( b, d->neg ? "if(NOT BGDN_PLATFORM MATCHES \"^(%s)$\")\n" : "if(BGDN_PLATFORM MATCHES \"^(%s)$\")\n", alt );
}

static char * cmake_q( const char * v ) {     /* "valor" escapado */
    sbuf b = { 0 }; sb_add( &b, "\"" );
    for ( ; *v; v++ ) { char c[3] = { 0, 0, 0 }; if ( *v == '"' || *v == '\\' || *v == '$' ) { c[0] = '\\'; c[1] = *v; } else c[0] = *v; sb_add( &b, c ); }
    sb_add( &b, "\"" ); return b.s;
}

/* splits on spaces and calls fn(token) */
static void split_words( const char * v, void ( * fn )( void *, const char * ), void * ctx ) {
    char * c = dupstr( v ); char * save = NULL;
    for ( char * t = strtok_r( c, " \t", &save ); t; t = strtok_r( NULL, " \t", &save ) ) fn( ctx, t );
    free( c );
}

typedef struct { sbuf * b; const char * list; } cm_ctx;
static void cm_word( void * ctx, const char * w ) {
    cm_ctx * c = ctx; char * q = cmake_q( w );
    sb_printf( c->b, "    list(APPEND %s %s)\n", c->list, q ); free( q );
}

static char * cmake_user_block( const c_dir * dl, int n ) {
    sbuf b = { 0 };
    int npc = 0;
    for ( int i = 0; i < n; i++ ) {
        const c_dir * d = &dl[i]; const char * k = d->kind;
        char * fv = fwd( d->value );
        sb_printf( &b, "# %s: @%s %s\n", d->module, k, fv );
        cmake_cond( &b, d );
        const char * ind = d->plats ? "    " : "";
        sbuf in = { 0 };
        cm_ctx cx = { &in, NULL };
        if ( !strcmp( k, "source" ) )            { cx.list = "BGDN_USER_SOURCES";  char * q = cmake_q( fv ); sb_printf( &in, "    list(APPEND BGDN_USER_SOURCES %s)\n", q ); free( q ); }
        else if ( !strcmp( k, "includedir" ) )   { char * q = cmake_q( fv ); sb_printf( &in, "    list(APPEND BGDN_USER_INCLUDES %s)\n", q ); free( q ); }
        else if ( !strcmp( k, "libdir" ) )       { char * q = cmake_q( fv ); sb_printf( &in, "    list(APPEND BGDN_USER_LIBDIRS %s)\n", q ); free( q ); }
        else if ( !strcmp( k, "staticlib" ) )    { char * q = cmake_q( fv ); sb_printf( &in, "    list(APPEND BGDN_USER_LIBS %s)\n", q ); free( q ); }
        else if ( !strcmp( k, "lib" ) )          { cx.list = "BGDN_USER_LIBS"; split_words( fv, cm_word, &cx ); }
        else if ( !strcmp( k, "define" ) )       { char * q = cmake_q( fv ); sb_printf( &in, "    list(APPEND BGDN_USER_DEFINES %s)\n", q ); free( q ); }
        else if ( !strcmp( k, "cflags" ) )       { cx.list = "BGDN_USER_CFLAGS"; split_words( fv, cm_word, &cx ); }
        else if ( !strcmp( k, "ldflags" ) )      { cx.list = "BGDN_USER_LDFLAGS"; split_words( fv, cm_word, &cx ); }
        else if ( !strcmp( k, "framework" ) )    { char t[1024]; snprintf( t, sizeof t, "-framework %s", fv ); char * q = cmake_q( t ); sb_printf( &in, "    list(APPEND BGDN_USER_LIBS %s)\n", q ); free( q ); }
        else if ( !strcmp( k, "frameworkdir" ) ) { char t[1024]; snprintf( t, sizeof t, "-F%s", fv ); char * q = cmake_q( t ); sb_printf( &in, "    list(APPEND BGDN_USER_LDFLAGS %s)\n    list(APPEND BGDN_USER_CFLAGS %s)\n", q, q ); free( q ); }
        else if ( !strcmp( k, "pkgconfig" ) ) {
            char * c = dupstr( fv ); char * save = NULL;
            for ( char * t = strtok_r( c, " \t", &save ); t; t = strtok_r( NULL, " \t", &save ) ) {
                char id[64]; snprintf( id, sizeof id, "BGDN_PC_%d", npc++ );
                char t1[512]; snprintf( t1, sizeof t1, "    pkg_check_modules(%s REQUIRED %s)\n", id, t ); sb_add( &in, t1 );
                snprintf( t1, sizeof t1, "    list(APPEND BGDN_USER_INCLUDES ${%s_INCLUDE_DIRS})\n    list(APPEND BGDN_USER_LIBDIRS ${%s_LIBRARY_DIRS})\n    list(APPEND BGDN_USER_LIBS ${%s_LIBRARIES})\n    list(APPEND BGDN_USER_CFLAGS ${%s_CFLAGS_OTHER})\n", id, id, id, id );
                sb_add( &in, t1 );
            }
            free( c );
        }
        /* one line per directive; with a condition, the indentation given by the template is kept */
        if ( !d->plats ) { for ( char * p = in.s; p && *p; ) { char * e = strchr( p, '\n' ); size_t l = e ? (size_t)( e - p ) : strlen( p ); if ( !strncmp( p, "    ", 4 ) ) { p += 4; l -= 4; } char t[8192]; snprintf( t, sizeof t, "%.*s\n", (int) l, p ); sb_add( &b, t ); p += l + ( e ? 1 : 0 ); } }
        else sb_add( &b, sb_str( &in ) );
        (void) ind;
        if ( d->plats ) sb_add( &b, "endif()\n" );
        free( in.s ); free( fv );
    }
    return b.s ? b.s : dupstr( "" );
}

static void mk_cond_open( sbuf * b, const c_dir * d ) {
    if ( !d->plats ) return;
    char list[256]; size_t o = 0;
    for ( const char * p = d->plats; *p && o + 1 < sizeof list; p++ ) list[o++] = *p == ',' ? ' ' : *p;
    list[o] = 0;
    sb_printf( b, d->neg ? "ifeq (,$(filter %s,$(PLATFORM)))\n" : "ifneq (,$(filter %s,$(PLATFORM)))\n", list );
}

static int is_flag_lib( const char * w ) { return w[0] == '-' || w[0] == '/' || strchr( w, '.' ); }

typedef struct { sbuf * b; } mk_ctx;
static void mk_libword( void * ctx, const char * w ) { mk_ctx * c = ctx; sb_printf( c->b, is_flag_lib( w ) ? "LDLIBS += %s\n" : "LDLIBS += -l%s\n", w ); }
static void mk_cflagword( void * ctx, const char * w ) { mk_ctx * c = ctx; sb_printf( c->b, "CFLAGS += %s\n", w ); }
static void mk_ldflagword( void * ctx, const char * w ) { mk_ctx * c = ctx; sb_printf( c->b, "LDFLAGS += %s\n", w ); }
static void mk_pcword( void * ctx, const char * w ) {
    mk_ctx * c = ctx;
    sb_printf( c->b, "CPPFLAGS += $(shell pkg-config --cflags %s)\n", w );
    sb_printf( c->b, "LDLIBS += $(shell pkg-config --libs %s)\n", w );
}

static char * make_user_block( const c_dir * dl, int n ) {
    sbuf b = { 0 };
    for ( int i = 0; i < n; i++ ) {
        const c_dir * d = &dl[i]; const char * k = d->kind; char * fv = fwd( d->value );
        sb_printf( &b, "# %s: @%s %s\n", d->module, k, fv );
        mk_cond_open( &b, d );
        mk_ctx cx = { &b };
        if ( !strcmp( k, "source" ) )            sb_printf( &b, "USER_SRCS += %s\n", fv );
        else if ( !strcmp( k, "includedir" ) )   sb_printf( &b, "CPPFLAGS += -I\"%s\"\n", fv );
        else if ( !strcmp( k, "libdir" ) )       sb_printf( &b, "LDFLAGS += -L\"%s\"\n", fv );
        else if ( !strcmp( k, "staticlib" ) )    sb_printf( &b, "LDLIBS += \"%s\"\n", fv );
        else if ( !strcmp( k, "lib" ) )          split_words( fv, mk_libword, &cx );
        else if ( !strcmp( k, "define" ) )       sb_printf( &b, "CPPFLAGS += -D%s\n", fv );
        else if ( !strcmp( k, "cflags" ) )       split_words( fv, mk_cflagword, &cx );
        else if ( !strcmp( k, "ldflags" ) )      split_words( fv, mk_ldflagword, &cx );
        else if ( !strcmp( k, "framework" ) )    sb_printf( &b, "LDLIBS += -framework %s\n", fv );
        else if ( !strcmp( k, "frameworkdir" ) ) sb_printf( &b, "LDFLAGS += -F\"%s\"\nCPPFLAGS += -F\"%s\"\n", fv, fv );
        else if ( !strcmp( k, "pkgconfig" ) )    split_words( fv, mk_pcword, &cx );
        if ( d->plats ) sb_add( &b, "endif\n" );
        free( fv );
    }
    return b.s ? b.s : dupstr( "" );
}

/* The command to build by hand for `plat`: the directives valid for that platform. */
static char * manual_cmd( const char * base, const char * cfile, const char * incs, const char * libdir, const c_dir * dl, int n, const char * plat ) {
    sbuf b = { 0 }; sbuf src = { 0 }, fl = { 0 }, ld = { 0 }, lb = { 0 };
    for ( int i = 0; i < n; i++ ) {
        const c_dir * d = &dl[i]; const char * k = d->kind; if ( !applies( d, plat ) ) continue;
        char * fv = fwd( d->value ); char t[8192];
        if ( !strcmp( k, "source" ) )            { snprintf( t, sizeof t, " \"%s\"", fv ); sb_add( &src, t ); }
        else if ( !strcmp( k, "includedir" ) )   { snprintf( t, sizeof t, " -I\"%s\"", fv ); sb_add( &fl, t ); }
        else if ( !strcmp( k, "define" ) )       { snprintf( t, sizeof t, " -D%s", fv ); sb_add( &fl, t ); }
        else if ( !strcmp( k, "cflags" ) )       { snprintf( t, sizeof t, " %s", fv ); sb_add( &fl, t ); }
        else if ( !strcmp( k, "libdir" ) )       { snprintf( t, sizeof t, " -L\"%s\"", fv ); sb_add( &ld, t ); }
        else if ( !strcmp( k, "ldflags" ) )      { snprintf( t, sizeof t, " %s", fv ); sb_add( &ld, t ); }
        else if ( !strcmp( k, "staticlib" ) )    { snprintf( t, sizeof t, " \"%s\"", fv ); sb_add( &lb, t ); }
        else if ( !strcmp( k, "frameworkdir" ) ) { snprintf( t, sizeof t, " -F\"%s\"", fv ); sb_add( &ld, t ); sb_add( &fl, t ); }
        else if ( !strcmp( k, "framework" ) )    { snprintf( t, sizeof t, " -framework %s", fv ); sb_add( &lb, t ); }
        else if ( !strcmp( k, "pkgconfig" ) )    { snprintf( t, sizeof t, " $(pkg-config --cflags %s)", fv ); sb_add( &fl, t ); snprintf( t, sizeof t, " $(pkg-config --libs %s)", fv ); sb_add( &lb, t ); }
        else if ( !strcmp( k, "lib" ) ) {
            char * c = dupstr( fv ); char * save = NULL;
            for ( char * w = strtok_r( c, " \t", &save ); w; w = strtok_r( NULL, " \t", &save ) ) { snprintf( t, sizeof t, is_flag_lib( w ) ? " %s" : " -l%s", w ); sb_add( &lb, t ); }
            free( c );
        }
        free( fv );
    }
    const char * cc = !strcmp( plat, "windows" ) ? "x86_64-w64-mingw32-gcc" : "gcc";
    char t[16384];
    snprintf( t, sizeof t, "%s -O2 -fwrapv -fno-delete-null-pointer-checks %s%s %s%s -o %s%s -L\"%s\"%s -lbgd3core%s -lm", cc, incs, sb_str( &fl ), cfile, sb_str( &src ), base, !strcmp( plat, "windows" ) ? ".exe" : "", libdir, sb_str( &ld ), sb_str( &lb ) );
    if ( strcmp( plat, "windows" ) ) { char r[4400]; snprintf( r, sizeof r, " -Wl,-rpath,\"%s\"", libdir ); strcat( t, r ); }
    sb_add( &b, t );
    free( src.s ); free( fl.s ); free( ld.s ); free( lb.s );
    return b.s;
}

/* ----------------------------------------------------------------------- */
/* Donde esta libbgd3core                                                    */
/* ----------------------------------------------------------------------- */

static int find_lib( const char * dir, char * out, size_t sz ) {
    static const char * names[] = { "libbgd3core.so", "libbgd3core.dylib", "libbgd3core.dll.a", "libbgd3core.a", "bgd3core.dll", "libbgd3core.dll", NULL };
    char t[4096];
    for ( int i = 0; names[i]; i++ ) { snprintf( t, sizeof t, "%s/%s", dir, names[i] ); if ( exists( t ) ) { snprintf( out, sz, "%s", t ); return 1; } }
    return 0;
}

/* Root of the tree bgd3c runs from: BGD3's sources or an SDK, both with <root>/build/<target>/bin/bgd3c and
   <root>/bgdcore/include. Without that layout, the source folder recorded when it was built */
static const char * tree_root( void ) {
    static char root[4096];
    if ( !root[0] ) {
        char t[4200];
        if ( appexepath ) {
            snprintf( root, sizeof root, "%s../../..", appexepath );
            snprintf( t, sizeof t, "%s/bgdcore/include/bgdcore/native.h", root );
            if ( exists( t ) ) {
#ifdef _WIN32
                char * full = _fullpath( NULL, root, 0 );
#else
                char * full = realpath( root, NULL );
#endif
                if ( full ) { char * f = fwd( full ); snprintf( root, sizeof root, "%s", f ); free( f ); free( full ); }
                return root;
            }
        }
        snprintf( root, sizeof root, "%s", BGDC_TEMPLATES_SRC );     /* <root>/bgdapps/bgdc/templates */
        for ( int i = 0; i < 3; i++ ) { char * q = strrchr( root, '/' ); if ( q ) *q = 0; }
    }
    return root;
}

/* Public headers of that tree */
static const char * tree_include( void ) {
    static char inc[4200];
    if ( !inc[0] && tree_root()[0] ) snprintf( inc, sizeof inc, "%s/bgdcore/include", tree_root() );
    return inc;
}

static int has_ext( const char * p, const char * ext ) { size_t a = strlen( p ), b = strlen( ext ); return a >= b && !strcmp( p + a - b, ext ); }

/* Fills inc (CMake list separated by ';'), lib (full path) and libdir. */
static void locate_bgdcore( const char * root, char * inc, size_t isz, char * lib, size_t lsz, char * libdir, size_t dsz ) {
    char bin[4096], t[4096];
    inc[0] = lib[0] = libdir[0] = 0;
    if ( root && *root ) {
        char * r = fwd( root ); size_t rl = strlen( r ); while ( rl > 1 && r[rl - 1] == '/' ) r[--rl] = 0;
        snprintf( t, sizeof t, "%s/include/bgdcore/native.h", r );
        if ( exists( t ) ) snprintf( inc, isz, "%s/include", r );
        else if ( snprintf( t, sizeof t, "%s/bgdcore/include/bgdcore/config.h", r ), exists( t ) && tree_include()[0] )
            snprintf( inc, isz, "%s;%s/bgdcore/include", tree_include(), r );     /* BGD3 build folder (build/<target>): the headers are those of this bgdc's source tree + the build's config.h */
        else {   /* source tree: <root>/bgdcore/include; the folder with config.h (the build's) is not guessed: -DBGDCORE_INCLUDE_DIRS */
            snprintf( t, sizeof t, "%s/bgdcore/include/bgdcore/native.h", r );
            if ( exists( t ) ) snprintf( inc, isz, "%s/bgdcore/include", r );
        }
        const char * sub[] = { "lib", "bin", "lib64", "." };
        for ( int i = 0; i < 4 && !lib[0]; i++ ) { snprintf( t, sizeof t, "%s/%s", r, sub[i] ); if ( find_lib( t, lib, lsz ) ) snprintf( libdir, dsz, "%s", t ); }
        free( r );
    } else {
        char * a = fwd( appexepath ? appexepath : "./" ); size_t al = strlen( a ); while ( al > 1 && a[al - 1] == '/' ) a[--al] = 0;
        snprintf( bin, sizeof bin, "%s", a ); free( a );
        snprintf( t, sizeof t, "%s/../include/bgdcore/native.h", bin );
        if ( exists( t ) ) snprintf( inc, isz, "%s/../include", bin );
        else {   /* <build>/bin/bgd3c: the config.h of this build is in <build>/bgdcore/include */
            snprintf( t, sizeof t, "%s/../bgdcore/include/bgdcore/config.h", bin );
            if ( exists( t ) ) snprintf( inc, isz, "%s;%s/../bgdcore/include", tree_include(), bin );
            else snprintf( inc, isz, "%s;%s", tree_include(), BGDC_BGDCORE_BIN_INC );
        }
        snprintf( t, sizeof t, "%s/../lib", bin );
        if ( find_lib( bin, lib, lsz ) ) snprintf( libdir, dsz, "%s", bin );
        else if ( find_lib( t, lib, lsz ) ) snprintf( libdir, dsz, "%s", t );
    }
}

/* ----------------------------------------------------------------------- */
/* Program resources                                                         */
/* ----------------------------------------------------------------------- */

/* The data folder is never copied whole. What goes into resources-auto.list (generated):
     - every string of the program that is a file of the data folder;
     - what resources.list declares (names built at run time): file, folder or pattern (*, ?, [abc], **);
     - minus what resources-ignore.list excludes (same format; a pattern without '/' matches in any folder). */

extern unsigned char * string_mem;
extern int64_t * string_offset;
extern int64_t string_count;

typedef struct { char ** v; size_t n, cap; } res_list;

static void res_add( res_list * l, const char * s ) {
    for ( size_t i = 0; i < l->n; i++ ) if ( !strcmp( l->v[i], s ) ) return;
    if ( l->n == l->cap ) { l->cap = l->cap ? l->cap * 2 : 64; l->v = realloc( l->v, l->cap * sizeof *l->v ); if ( !l->v ) { fprintf( stderr, "bgd3c: out of memory\n" ); exit( 1 ); } }
    l->v[l->n++] = dupstr( s );
}

/* relative path that does not leave the data folder, with '/' */
static int res_norm( const char * in, char * out, size_t size ) {
    while ( in[0] == '.' && ( in[1] == '/' || in[1] == '\\' ) ) in += 2;
    size_t n = strlen( in );
    if ( !n || n >= size || in[0] == '/' || in[0] == '\\' || strchr( in, ':' ) || strchr( in, '\n' ) || strchr( in, '\r' ) ) return 0;
    for ( size_t i = 0; i <= n; i++ ) out[i] = in[i] == '\\' ? '/' : in[i];
    for ( const char * p = out; p; p = strchr( p, '/' ), p = p ? p + 1 : NULL ) if ( p[0] == '.' && p[1] == '.' && ( !p[2] || p[2] == '/' ) ) return 0;
    while ( n > 1 && out[n - 1] == '/' ) out[--n] = 0;
    return 1;
}

static int res_kind( const char * data, const char * rel ) {   /* 0 does not exist, 1 file, 2 folder */
    char path[8192]; struct stat st;
    snprintf( path, sizeof path, "%s/%s", data, rel );
    if ( stat( path, &st ) ) return 0;
    return S_ISDIR( st.st_mode ) ? 2 : S_ISREG( st.st_mode ) ? 1 : 0;
}

/* sources, build outputs and the lists themselves: they are not resources */
static int res_is_source( const char * rel ) {
    static const char * ext[] = { ".prg", ".inc", ".h", ".c", ".dcb3", ".dcb", ".o", NULL };
    const char * b = strrchr( rel, '/' ); b = b ? b + 1 : rel;
    if ( !strcmp( b, "resources.list" ) || !strcmp( b, "resources-ignore.list" ) || !strcmp( b, "resources-auto.list" ) || !strcmp( b, "package.ini" ) || has_ext( b, ".package.ini" ) ) return 1;
    for ( int i = 0; ext[i]; i++ ) if ( has_ext( b, ext[i] ) ) return 1;
    return 0;
}

static int res_match( const char * pat, const char * s ) {     /* *, ?, [abc] do not cross '/'; ** does */
    if ( !*pat ) return !*s;
    if ( *pat == '*' && pat[1] == '*' ) {
        if ( pat[2] == '/' && res_match( pat + 3, s ) ) return 1;       /* "**" + "/" also matches no folder at all */
        return res_match( pat + 2, s ) || ( *s && res_match( pat, s + 1 ) );
    }
    if ( *pat == '*' ) return res_match( pat + 1, s ) || ( *s && *s != '/' && res_match( pat, s + 1 ) );
    if ( *pat == '?' ) return *s && *s != '/' && res_match( pat + 1, s + 1 );
    if ( *pat == '[' && strchr( pat + 2, ']' ) ) {
        const char * p = pat + 1; int neg = ( *p == '!' || *p == '^' ), in = 0; unsigned char c = *s;
        if ( neg ) p++;
        for ( const char * first = p; *p && ( p == first || *p != ']' ); p++ ) {
            if ( p[1] == '-' && p[2] && p[2] != ']' ) { if ( c >= (unsigned char) p[0] && c <= (unsigned char) p[2] ) in = 1; p += 2; }
            else if ( c == (unsigned char) *p ) in = 1;
        }
        return *p == ']' && c && c != '/' && in != neg && res_match( p + 1, s + 1 );
    }
    return *pat == *s && res_match( pat + 1, s + 1 );
}

/* files under data/sub (recursive); with pat, only those that match */
static int res_walk( res_list * l, const char * data, const char * sub, const char * pat, int depth ) {
    char path[8192]; int found = 0;
    snprintf( path, sizeof path, "%s%s%s", data, *sub ? "/" : "", sub );
    DIR * d = opendir( path );
    if ( !d ) return 0;
    for ( struct dirent * e; ( e = readdir( d ) ); ) {
        if ( e->d_name[0] == '.' ) continue;
        char rel[4096]; snprintf( rel, sizeof rel, "%s%s%s", sub, *sub ? "/" : "", e->d_name );
        int k = res_kind( data, rel );
        if ( k == 2 && depth < 32 ) found += res_walk( l, data, rel, pat, depth + 1 );
        else if ( k == 1 && !res_is_source( rel ) && ( !pat || res_match( pat, rel ) ) ) { res_add( l, rel ); found++; }
    }
    closedir( d );
    return found;
}

static void res_read_patterns( res_list * l, const char * data, const char * name ) {
    char path[8192], line[4096], rel[4096];
    snprintf( path, sizeof path, "%s/%s", data, name );
    FILE * f = fopen( path, "r" );
    if ( !f ) return;
    while ( fgets( line, sizeof line, f ) ) {
        char * s = line; while ( isspace( (unsigned char) *s ) ) s++;
        size_t n = strlen( s ); while ( n && isspace( (unsigned char) s[n - 1] ) ) s[--n] = 0;
        if ( !*s || *s == '#' ) continue;
        if ( res_norm( s, rel, sizeof rel ) ) res_add( l, rel );
        else fprintf( stderr, "bgd3c: warning: %s: '%s' ignored (not a path inside the folder)\n", name, s );
    }
    fclose( f );
}

static int res_excluded( const res_list * no, const char * rel ) {
    const char * b = strrchr( rel, '/' ); b = b ? b + 1 : rel;
    for ( size_t i = 0; i < no->n; i++ ) {
        const char * p = no->v[i]; size_t n = strlen( p );
        if ( res_match( p, rel ) || ( !strchr( p, '/' ) && res_match( p, b ) ) || ( !strncmp( rel, p, n ) && rel[n] == '/' ) ) return 1;
    }
    return 0;
}

static int res_cmp( const void * a, const void * b ) { return strcmp( *( char * const * ) a, *( char * const * ) b ); }

/* package.ini: package data. It lives with the game (not in the generated project); the template is created when generating for a console if missing, and never touched again. */
/* Random PS3 ID ("BGD" + 6 of A-Z0-9). Written once to package.ini; it is not guaranteed to be unique among all games. */
static void random_title_id( char id[10] ) {
    static const char abc[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";
    unsigned char r[6] = { 0 };
    FILE * u = fopen( "/dev/urandom", "rb" );
    size_t got = u ? fread( r, 1, sizeof r, u ) : 0;
    if ( u ) fclose( u );
    if ( got != sizeof r ) {   /* no /dev/urandom (Windows) */
        unsigned long long x = ( unsigned long long ) time( NULL ) * 1000003ULL ^ ( unsigned long long ) clock() ^ ( uintptr_t ) &r;
        for ( int i = 0; i < 6; i++ ) { x = x * 6364136223846793005ULL + 1; r[i] = ( unsigned char )( x >> 33 ); }
    }
    memcpy( id, "BGD", 3 );
    for ( int i = 0; i < 6; i++ ) id[3 + i] = abc[r[i] % 36];
    id[9] = 0;
}

/* Folder with several programs: each one has its <name>.package.ini (own ID and title, or they would overwrite each other when installed). */
static int count_programs( const char * data ) {
    DIR * d = opendir( data );
    if ( !d ) return 0;
    int n = 0;
    for ( struct dirent * e; ( e = readdir( d ) ); ) if ( has_ext( e->d_name, ".prg" ) ) n++;
    closedir( d );
    return n;
}

static unsigned ps4_number( const char * id ) {   /* 5 digits from the random PS3 ID */
    unsigned long n = 0;
    for ( const char * p = id; *p; p++ ) n = n * 36 + ( unsigned char ) *p;
    return ( unsigned )( n % 100000 );
}

extern int quiet;

static void write_package_ini( const char * data, const char * title ) {
    char path[8192]; struct stat st;
    snprintf( path, sizeof path, "%s/%s.package.ini", data, title );
    if ( !stat( path, &st ) ) return;
    if ( count_programs( data ) < 2 ) {
        snprintf( path, sizeof path, "%s/package.ini", data );
        if ( !stat( path, &st ) ) return;
    }
    FILE * f = fopen( path, "w" );
    if ( !f ) { fprintf( stderr, "bgd3c: warning: cannot create %s\n", path ); return; }
    char id[10]; random_title_id( id );
    fprintf( f,
        "# Package data (.nro, .pkg, .apk). Fill in; one item per line, key=value. Empty = default value.\n"
        "# Paths are relative to this folder. After changing it, just build again.\n\n"
        "title=%s\n"
        "author=\n"
        "version=1.0\n\n"
        "# Nintendo Switch: 256x256 JPG\n"
        "switch_icon=\n\n"
        "# PlayStation 3: 9 characters A-Z 0-9. It must be unique among all games on the console: the author decides it.\n"
        "# bgd3c has set a random one; change it to your own before publishing and do not change it afterwards.\n"
        "ps3_title_id=%s\n"
        "# empty = UP0001-<title_id>_00-0000000000000000\n"
        "ps3_content_id=\n"
        "ps3_version=01.00\n"
        "# PNG 320x176 (ICON0) and 1920x1080 (PIC1, menu background)\n"
        "ps3_icon=\n"
        "ps3_background=\n"
        "# 0 to build only the .self\n"
        "ps3_pkg=1\n\n"
        "# PlayStation 4: 4 letters A-Z and 5 digits, unique; 512x512 PNG icon. Empty = default value.\n"
        "ps4_title_id=BGDN%05u\n"
        "ps4_version=01.00\n"
        "ps4_icon=\n\n"
        "# Android. Unique app name (com.company.game; do not change it after publishing) and 512x512 PNG icon\n"
        "android_package=\n"
        "android_icon=\n"
        "# integer that must grow with every published version\n"
        "android_version_code=1\n"
        "# Publishing (bgd3c -t android --release): your own key. Empty = ~/.config/bgd3/android.keystore, created the first time.\n"
        "# The password is not written here: it is asked when building, or goes in the BGD_KEYSTORE_PASS variable\n"
        "android_keystore=\n"
        "android_keyalias=bgd3\n"
        "# empty = arm64-v8a,armeabi-v7a,x86_64 (fewer = builds sooner and takes less space)\n"
        "android_abis=\n"
        "android_admob_app_id=\n", title, id, ps4_number( id ) );
    fclose( f );
    fprintf( stderr, "bgd3c: template %s created: fill in title, author, icons...\n", path );
}

static int write_resources( const char * dir, const char * data ) {
    res_list files = { 0 }, extra = { 0 }, no = { 0 };
    char rel[4096];
    for ( int64_t i = 0; i < string_count; i++ )
        if ( res_norm( ( const char * ) string_mem + string_offset[i], rel, sizeof rel ) && !res_is_source( rel ) && res_kind( data, rel ) == 1 ) res_add( &files, rel );
    size_t from_code = files.n;
    res_read_patterns( &extra, data, "resources.list" );
    for ( size_t i = 0; i < extra.n; i++ ) {
        const char * e = extra.v[i];
        int ok = strpbrk( e, "*?[" ) ? res_walk( &files, data, "", e, 0 )
               : res_kind( data, e ) == 2 ? res_walk( &files, data, e, NULL, 0 )
               : res_kind( data, e ) == 1 ? ( res_add( &files, e ), 1 ) : 0;
        if ( !ok ) fprintf( stderr, "bgd3c: warning: resources.list: '%s' does not match any file\n", e );
    }
    size_t from_list = files.n - from_code;
    res_read_patterns( &no, data, "resources-ignore.list" );
    qsort( files.v, files.n, sizeof *files.v, res_cmp );

    char path[8192]; snprintf( path, sizeof path, "%s/resources-auto.list", dir );
    FILE * f = fopen( path, "w" );
    if ( !f ) { fprintf( stderr, "bgd3c: cannot write %s\n", path ); return 0; }
    size_t out = 0;
    for ( size_t i = 0; i < files.n; i++ ) if ( !res_excluded( &no, files.v[i] ) ) { fprintf( f, "%s\n", files.v[i] ); out++; }
    fclose( f );
    if ( !quiet ) fprintf( stderr, "bgd3c: %zu resources (%zu named in the program, %zu only from resources.list, %zu excluded) from %s\n", out, from_code, from_list, files.n - out, data );
    return 1;
}

/* ----------------------------------------------------------------------- */
/* Writing the project                                                       */
/* ----------------------------------------------------------------------- */

static const char * plat_names[] = { "linux", "windows", "macos", "android", "switch", "ps3", "ps4", "appimage", "web", NULL };

int c_project_write( const char * dir, const char * base, const char * platform, const char * bgdcore, const char * data ) {
    if ( !platform || !*platform ) platform = "linux";
    int all = !strcmp( platform, "all" ), okp = all;
    for ( int i = 0; plat_names[i]; i++ ) if ( !strcmp( platform, plat_names[i] ) ) okp = 1;
    if ( !okp ) { fprintf( stderr, "bgd3c: --platform: '%s' unknown (linux, appimage, windows, macos, android, switch, ps3, ps4, web, all)\n", platform ); return 0; }

    char pname[256]; { size_t o = 0; for ( const char * p = base; *p && o + 1 < sizeof pname; p++ ) pname[o++] = ( isalnum( (unsigned char) *p ) || *p == '_' || *p == '-' || *p == '.' || *p == '+' ) ? *p : '_'; pname[o] = 0; if ( !o ) strcpy( pname, "game" ); }
    char cfile[512]; snprintf( cfile, sizeof cfile, "%s.c", base );

    const c_dir * dl = NULL; int nd = c_backend_directives( &dl );

    char inc[8192], lib[4096], libdir[4096];
    locate_bgdcore( bgdcore, inc, sizeof inc, lib, sizeof lib, libdir, sizeof libdir );

    /* -I for the gcc / make line */
    char incs[8192] = "";
    { char * c = dupstr( inc ); char * save = NULL; for ( char * t = strtok_r( c, ";", &save ); t; t = strtok_r( NULL, ";", &save ) ) { char r[4400]; snprintf( r, sizeof r, "%s-I\"%s\"", incs[0] ? " " : "", t ); strcat( incs, r ); } free( c ); }

    char * cm_user = cmake_user_block( dl, nd );
    char * mk_user = make_user_block( dl, nd );
    const char * hostplat = all || !strcmp( platform, "appimage" ) ? "linux" : platform;
    char * gcc_cmd = manual_cmd( pname, cfile, incs, libdir[0] ? libdir : "<libbgd3core folder>", dl, nd, hostplat );

    char * lib_f = fwd( lib ), * libdir_f = fwd( libdir ), * data_f = fwd( data ? data : "" );
    const char * is_static = has_ext( lib, ".a" ) && !has_ext( lib, ".dll.a" ) ? "ON" : "OFF";
    char nmods[32]; snprintf( nmods, sizeof nmods, "%d", nd );
    char usedmods[4096] = ""; { const char * last = ""; for ( int i = 0; i < nd; i++ ) if ( strcmp( last, dl[i].module ) && !strstr( usedmods, dl[i].module ) ) { strcat( usedmods, usedmods[0] ? ", " : "" ); strcat( usedmods, dl[i].module ); last = dl[i].module; } if ( !usedmods[0] ) strcpy( usedmods, "(no third party modules)" ); }

    const char * srcroot = tree_root();

    tvar vars[] = {
        { "BGD3_SRC", srcroot },
        { "PROJECT", pname }, { "BASE", base }, { "CFILE", cfile }, { "PLATFORM", platform }, { "BGDC_VERSION", BGDC_VERSION_TEXT },
        { "BGDCORE_INCLUDES", inc }, { "BGDCORE_LIBRARY", lib_f }, { "BGDCORE_LIBDIR", libdir_f }, { "BGDCORE_STATIC", is_static },
        { "BGDCORE_ROOT", bgdcore ? bgdcore : "" }, { "ASSETS_DIR", data_f },
        { "MK_INCLUDES", incs }, { "CMAKE_USER", cm_user }, { "MAKE_USER", mk_user }, { "GCC_CMD", gcc_cmd },
        { "USER_MODULES", usedmods }, { "NUM_DIRECTIVES", nmods },
        { NULL, NULL }
    };

    mkdir_p( dir );
    if ( data && ( all || !strcmp( platform, "switch" ) || !strcmp( platform, "ps3" ) || !strcmp( platform, "ps4" ) || !strcmp( platform, "android" ) ) ) write_package_ini( data, pname );   /* consolas y Android */
    int ok = data ? write_resources( dir, data ) : 1;
    ok &= emit_template( dir, "package.sh.in", "package.sh", vars, 1 );
    ok &= emit_template( dir, "fresh.sh.in", "fresh.sh", vars, 1 );
    ok &= emit_template( dir, "CMakeLists.txt.in", "CMakeLists.txt", vars, 0 );
    ok &= emit_template( dir, "Makefile.in", "Makefile", vars, 0 );
    ok &= emit_template( dir, "README-build.txt.in", "README-build.txt", vars, 0 );
    if ( all || !strcmp( platform, "windows" ) ) {
        ok &= emit_template( dir, "toolchain-mingw-w64-x86_64.cmake.in", "cmake/toolchain-mingw-w64-x86_64.cmake", vars, 0 );
        ok &= emit_template( dir, "toolchain-mingw-w64-i686.cmake.in", "cmake/toolchain-mingw-w64-i686.cmake", vars, 0 );
        ok &= emit_template( dir, "build-windows.sh.in", "build-windows.sh", vars, 1 );
    }
    if ( all || !strcmp( platform, "appimage" ) ) ok &= emit_template( dir, "build-appimage.sh.in", "build-appimage.sh", vars, 1 );
    if ( all || !strcmp( platform, "linux" ) )   ok &= emit_template( dir, "build-linux.sh.in", "build-linux.sh", vars, 1 );
    if ( all || !strcmp( platform, "macos" ) ) {
        ok &= emit_template( dir, "build-macos.sh.in", "build-macos.sh", vars, 1 );
        ok &= emit_template( dir, "macos-deps.sh.in", "macos-deps.sh", vars, 0 );
    }
    if ( all || !strcmp( platform, "android" ) ) { ok &= emit_template( dir, "android-README.txt.in", "android/README.txt", vars, 0 ); ok &= emit_template( dir, "build-android.sh.in", "build-android.sh", vars, 1 ); }
    if ( all || !strcmp( platform, "web" ) ) {
        ok &= emit_template( dir, "web-shell.html.in", "web/shell.html", vars, 0 );
        ok &= emit_template( dir, "web-save.js.in", "web/save.js", vars, 0 );
        ok &= emit_template( dir, "build-web.sh.in", "build-web.sh", vars, 1 );
    }
    if ( all || !strcmp( platform, "switch" ) )  ok &= emit_template( dir, "build-switch.sh.in", "build-switch.sh", vars, 1 );
    if ( all || !strcmp( platform, "ps4" ) )     ok &= emit_template( dir, "build-ps4.sh.in", "build-ps4.sh", vars, 1 );
    if ( all || !strcmp( platform, "ps3" ) )     ok &= emit_template( dir, "build-ps3.sh.in", "build-ps3.sh", vars, 1 );

    if ( ok ) {
        if ( !quiet ) fprintf( stderr, "bgd3c: project in %s (CMakeLists.txt, Makefile, README-build.txt%s)\n", dir, all ? ", scripts for all platforms" : "" );
        if ( !lib[0] ) fprintf( stderr, "bgd3c: warning: libbgd3core not found next to bgd3c; use --bgdcore <root> or cmake -DBGDCORE_ROOT=<root> -DBGDCORE_LIBRARY=<file>\n" );
    }
    free( cm_user ); free( mk_user ); free( gcc_cmd ); free( lib_f ); free( libdir_f ); free( data_f );
    return ok;
}
