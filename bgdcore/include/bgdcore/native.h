/*
 * libbgdcore - soporte para el codigo C generado por `bgdc -t c` (docs/bgd3/NATIVE.md).
 * Solo funciones pequenas y en linea. SPIKE: las cadenas se reservan con malloc y aun no se liberan (paso 4: gestion en el core).
 */
#ifndef BGDCORE_NATIVE_H
#define BGDCORE_NATIVE_H

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

/* Tipos "sin alinear" para leer/escribir la memoria del programa. Las variables de un struct o una privada pueden quedar en cualquier
   desplazamiento (BGD no alinea: un BYTE seguido de un STRING deja el hueco de 64 bits en un impar), asi que un acceso `*(int64_t *)p`
   es comportamiento indefinido (UBSan: -fsanitize=alignment) y falla en arquitecturas estrictas. Con aligned(1) el compilador genera el
   acceso correcto en cada plataforma (en x86 sigue siendo una sola instruccion). El codigo generado y el core deben usarlos para
   acceder a variables del programa en lugar de `int64_t *`, `uint16_t *`... */
#if defined( __GNUC__ ) || defined( __clang__ )
#  define BGDN_UNALIGNED __attribute__(( aligned( 1 ) ))
#else
#  define BGDN_UNALIGNED
#endif
typedef int64_t  bgdn_i64 BGDN_UNALIGNED;
typedef uint64_t bgdn_u64 BGDN_UNALIGNED;
typedef int32_t  bgdn_i32 BGDN_UNALIGNED;
typedef uint32_t bgdn_u32 BGDN_UNALIGNED;
typedef int16_t  bgdn_i16 BGDN_UNALIGNED;
typedef uint16_t bgdn_u16 BGDN_UNALIGNED;

/* An argument for a parameter narrower than 8 bytes. The callee reads it with its own width from the start of the
   slot, so on big endian it has to be moved there (the interpreter does the same when it creates the instance). */
static inline int64_t bgdn_arg( int64_t v, int bits ) {
#if defined( __BYTE_ORDER__ ) && __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__
    return (int64_t)( (uint64_t) v << ( 64 - bits ) );
#else
    (void) bits;
    return v;
#endif
}

/* doubles en la pila de enteros del codigo generado */
static inline double  bgdn_dbl( int64_t b ) { double d; memcpy( &d, &b, 8 ); return d; }
static inline int64_t bgdn_bits( double d ) { int64_t b; memcpy( &b, &d, 8 ); return b; }

/* A float in a 64 bit slot is in the low 32 bits of the number, on every endianness (as _STACK_FPTR in the interpreter
   and the float constants of the generated code) */
static inline float   bgdn_f( int64_t b )  { uint32_t u = (uint32_t) b; float f; memcpy( &f, &u, 4 ); return f; }
static inline int64_t bgdn_fb( float f )   { uint32_t u; memcpy( &u, &f, 4 ); return (int64_t) u; }

/* acceso a double/float en memoria sin alinear ni romper el aliasing */
static inline int64_t bgdn_ld8( const void * p ) { double d; memcpy( &d, p, 8 ); int64_t b; memcpy( &b, &d, 8 ); return b; }
static inline int64_t bgdn_ldf( const void * p ) { uint32_t u; memcpy( &u, p, 4 ); return (int64_t) u; }
static inline void bgdn_st8( void * p, int64_t b ) { memcpy( p, &b, 8 ); }
static inline void bgdn_stf( void * p, int64_t b ) { uint32_t u = (uint32_t) b; memcpy( p, &u, 4 ); }

#include <bgdcore/rterror.h>
static inline void bgdn_fatal( const char * m ) {
    char full[300]; snprintf( full, sizeof full, "ERROR: Runtime error - %s", m );
    bgc_fatal_message( full ); exit( 0 );
}

/* ---- cadenas ---------------------------------------------------------------------------------------------------------
   Contador de referencias: bgdcore/nstring.h. Todas las cadenas que se crean aqui salen con contador 0, como string_new del interprete;
   quien las guarda (variable, pila) las "usa" y quien las suelta las "descarta". */
#include <bgdcore/nstring.h>
#define bgdn_use( x )      bgc_nstr_use( ( int64_t )( x ) )
#define bgdn_discard( x )  bgc_nstr_discard( ( int64_t )( x ) )
/* devuelve la cadena ya usada: es lo que se deja en la pila */
static inline int64_t bgdn_newu( char * p ) { int64_t v = ( int64_t )( intptr_t ) p; bgc_nstr_use( v ); return v; }

/* Enteros a texto: mismo algoritmo (digitos de derecha a izquierda) que string_itoa/string_uitoa de BGD. */
static inline char * bgdn_utoa( uint64_t n ) {
    char buf[24], * p = buf + 23;
    *p = '\0';
    do { *--p = ( char )( '0' + n % 10 ); } while ( n /= 10 );
    return bgc_nstr_dup( p );
}
static inline char * bgdn_itoa( int64_t n ) {
    char buf[24], * p = buf + 23; uint64_t u = n < 0 ? ( uint64_t ) ( -( n + 1 ) ) + 1 : ( uint64_t ) n;
    *p = '\0';
    do { *--p = ( char )( '0' + u % 10 ); } while ( u /= 10 );
    if ( n < 0 ) *--p = '-';
    return bgc_nstr_dup( p );
}

/* puntero <-> texto hexadecimal de 16 digitos (POINTER2STR / STR2POINTER) */
static inline char * bgdn_ptoa( int64_t p ) { char t[17]; snprintf( t, sizeof t, "%016llX", ( unsigned long long ) p ); return bgc_nstr_dup( t ); }
static inline int64_t bgdn_atop( const char * s ) {
    int64_t r = 0; if ( !s ) return 0;
    for ( ; *s; s++ ) { int c = *s, v; if ( c >= '0' && c <= '9' ) v = c - '0'; else if ( c >= 'A' && c <= 'F' ) v = c - 'A' + 10; else if ( c >= 'a' && c <= 'f' ) v = c - 'a' + 10; else break; r = ( r << 4 ) | v; }
    return r;
}
/* la cadena 0 (NULL) es la vacia, como el id 0 de BGD */
static inline const char * bgdn_sg( const void * p ) { return p ? ( const char * ) p : ""; }
static inline char * bgdn_strcat( const char * a, const char * b ) { return bgc_nstr_cat( a, b ); }
static inline char * bgdn_str_dup( const char * a ) { return bgc_nstr_dup( a ); }
/* cadena de `malloc` (p. ej. lo que devuelven las funciones del core): pasa a ser una cadena con contador 0; NULL = cadena vacia */
static inline char * bgdn_str_take( char * m ) { return bgc_nstr_adopt( m ); }
static inline int bgdn_strcmp( const char * a, const char * b ) { return strcmp( bgdn_sg( a ), bgdn_sg( b ) ); }
/* float/double a texto: igual que string_ftoa de BGD (%lf sin ceros finales ni punto final) */
static inline char * bgdn_ftoa( double n ) {
    char str[384], * ptr = str;
    ptr += snprintf( str, sizeof str, "%lf", n ) - 1;
    while ( ptr >= str ) { if ( *ptr != '0' ) break; *ptr-- = 0; }
    if ( ptr >= str && *ptr == '.' ) *ptr = 0;
    if ( *str == 0 ) { *str = '0'; *( str + 1 ) = '\0'; }
    return bgc_nstr_dup( str );
}
static inline char * bgdn_chr2str( int64_t c ) { char t[2]; t[0] = ( char )( uint8_t ) c; t[1] = 0; return bgc_nstr_dup( t ); }

/* ---- procesos ------------------------------------------------------------------------------------------------------ */
#include <setjmp.h>
#include <bgdcore/bgdcore.h>
#include <bgdcore/rterror.h>
#include <bgdcore/instance.h>
#include <bgdcore/process.h>

/* Datos de una instancia fuera de sus locales (que viven en el bloque de la cabecera, con el layout del DCB):
   las privadas y donde dejar el valor de RETURN mientras el llamador espera. */
#define BGDN_RS 32
typedef struct bgdn_pd { void * rs[BGDN_RS]; int rsn;
    /* ONERROR: modo (0 por defecto, 1 GOTO errh, 2 IGNORE, 3 TERMINATE, 4 EXIT), errores seguidos, inicio de la sentencia siguiente
       (stmt) y punto de reanudacion del error en curso (errres); jb apunta al setjmp de la activacion actual */
    jmp_buf * jb; void * errh, * errres, * stmt; int errmode, errdepth, errinit; int64_t * retp; int64_t caller, waitret; int isfn; int64_t sv[16]; int64_t swv, cased; const char * sws; int inexit; uint8_t * pub; const int32_t * pristr; int npristr; uint8_t pri[8]; } bgdn_pd;
#define BGDN_PRI(me) ( ( (bgdn_pd *)(me)->user )->pri )
extern const bgc_instance_fn bgdn_onexit[];      /* por tipo de proceso: la funcion si tiene ONEXIT */
/* ONEXIT: la primera vez que el nucleo llama a un proceso ya DEAD, hay que entrar en el bloque de salida */
static inline int bgdn_dead_first( bgc_instance * me ) {
    bgdn_pd * pd = ( bgdn_pd * ) me->user;
    if ( ( me->h->status & ~( BGC_STATUS_PAUSED_MASK | BGC_STATUS_WAITING_MASK ) ) != BGC_STATUS_DEAD || pd->inexit ) return 0;
    pd->inexit = 1; return 1;
}
#define BGDN_PUB(me) ( ( (bgdn_pd *)(me)->user )->pub )       /* publicas: tras las privadas, en el mismo bloque */

/* Ganchos de los modulos importados (los define el codigo generado a partir de los @oncreate/@ondestroy/@onexec de los .bgdn):
   los locales de la instancia viven en `loc` (= el bloque de la cabecera). */
extern void bgdn_on_create( bgc_instance * me, uint8_t * loc );
extern void bgdn_on_destroy( bgc_instance * me, uint8_t * loc );
extern void bgdn_on_exec( bgc_instance * me, uint8_t * loc );
static inline void bgdn__pre_exec( bgc_instance * o ) { bgdn_on_exec( o, ( uint8_t * ) o->h ); }
/* Una FUNCION que hace FRAME deja al llamador en espera (WAITING) hasta que termina; entonces se le entrega su valor y se le despierta. */
static inline void bgdn_wake( bgc_instance * o, int64_t v ) {
    bgdn_pd * pd = ( bgdn_pd * ) o->user; bgc_instance * f;
    if ( !pd->caller ) return;
    f = bgc_instance_get( pd->caller ); pd->caller = 0;
    if ( f && ( f->h->status & BGC_STATUS_WAITING_MASK ) ) { ( ( bgdn_pd * ) f->user )->waitret = v; f->h->status &= ~( int64_t ) BGC_STATUS_WAITING_MASK; }
}
static inline int bgdn_is_waiting( bgc_instance * me ) { return ( me->h->status & BGC_STATUS_WAITING_MASK ) != 0; }


/* Llamar a un proceso: lo crea (locales y privadas con sus valores iniciales), copia los parametros a las privadas y lo ejecuta
   hasta su primer FRAME (como BGD). Devuelve su id, o el valor de RETURN si lo hizo antes de morir; -1 si no se pudo crear. */
/* Las variables de cadena del DCB guardan ids de la tabla de cadenas: al crear la instancia se sustituyen por punteros. */
extern const char * const bgdn_str[];
extern const int32_t bgdn_locstr[]; extern const int bgdn_nlocstr;
static inline void bgdn_fix_strings( uint8_t * base, const int32_t * offs, int n, const char * const * table ) {
    for ( int k = 0; k < n; k++ ) { bgdn_i64 * v = ( bgdn_i64 * )( base + offs[k] ); *v = ( int64_t )( intptr_t ) table[*v]; }
}

/* Las cadenas de las variables (locales, privadas, publicas) y el valor del SWITCH en curso se sueltan al destruir la instancia (instance_on_destroy) */
static inline void bgdn__discard_strings( const uint8_t * base, const int32_t * offs, int n ) {
    for ( int k = 0; k < n; k++ ) bgdn_discard( *( const bgdn_i64 * )( base + offs[k] ) );
}
static inline void bgdn__use_strings( const uint8_t * base, const int32_t * offs, int n ) {
    for ( int k = 0; k < n; k++ ) bgdn_use( *( const bgdn_i64 * )( base + offs[k] ) );
}
static inline void bgdn__free_user( bgc_instance * o ) {
    bgdn_pd * pd = ( bgdn_pd * ) o->user;
    bgdn_wake( o, o->h->id ); bgdn_on_destroy( o, ( uint8_t * ) o->h );
    bgdn__discard_strings( ( const uint8_t * ) o->h, bgdn_locstr, bgdn_nlocstr );
    bgdn__discard_strings( pd->pri, pd->pristr, pd->npristr );
    if ( pd->sws ) bgdn_discard( ( int64_t )( intptr_t ) pd->sws );
    free( o->user );
}

static inline int64_t bgdn_call( bgc_instance * father, bgc_instance_fn exec, int64_t type, const uint8_t * locinit, size_t locsize,
                                 const uint8_t * priinit, size_t prisize, const int32_t * pristr, int npristr, size_t pubofs, const int64_t * params, int np, int isfn ) {
    uint8_t * loc = ( uint8_t * ) malloc( locsize );
    bgdn_pd * pd  = ( bgdn_pd * ) calloc( 1, sizeof( bgdn_pd ) + prisize );   /* a cero: el handler de ONERROR es de cada proceso */
    if ( !loc || !pd ) bgdn_fatal( "out of memory" );
    memcpy( loc, locinit, locsize );
    pd->rsn = 0; pd->retp = NULL; pd->swv = pd->cased = 0; pd->sws = NULL; pd->inexit = 0; pd->caller = 0; pd->waitret = 0; pd->isfn = isfn;
    if ( prisize ) memcpy( pd->pri, priinit, prisize );
    pd->pub = pd->pri + pubofs; pd->pristr = pristr; pd->npristr = npristr;
    bgdn_fix_strings( loc, bgdn_locstr, bgdn_nlocstr, bgdn_str );
    bgdn_fix_strings( pd->pri, pristr, npristr, bgdn_str );
    for ( int k = 0; k < np; k++ ) memcpy( pd->pri + 8 * k, &params[k], 8 );

    bgc_instance_desc d;
    memset( &d, 0, sizeof d );
    d.flags = BGC_INSTANCE_OWN_HEADER; d.type = type; d.father = father; d.header = ( bgc_header * ) loc;
    d.user = pd; d.exec = exec; d.on_destroy = bgdn__free_user; d.on_pre_exec = bgdn__pre_exec; d.on_exit = bgdn_onexit[type];
    bgc_instance * o = bgc_instance_create( &d );
    if ( !o ) { free( loc ); free( pd ); return -1; }
    bgdn_on_create( o, loc );

    int64_t id = o->h->id, ret = id;
    pd->retp = &ret;
    if ( isfn && father ) { pd->caller = father->h->id; father->h->status |= BGC_STATUS_WAITING_MASK; }
    bgc_instance_exec( o );
    o = bgc_instance_get( id );
    if ( o ) ( ( bgdn_pd * ) o->user )->retp = NULL;       /* sigue viva (hizo FRAME): ya no hay quien espere el valor */
    if ( father && isfn ) {
        if ( !o || !( ( bgdn_pd * ) o->user )->caller ) father->h->status &= ~( int64_t ) BGC_STATUS_WAITING_MASK;   /* ya termino: sigue el llamador */
    }
    return ret;
}

static inline void bgdn_return( bgc_instance * me, int64_t v ) { bgdn_pd * pd = ( bgdn_pd * ) me->user; if ( pd->retp ) *pd->retp = v; else bgdn_wake( me, v ); }

/* Error de ejecucion: si el proceso tiene handler (ONERROR: / ON ERROR ...) salta a el con longjmp (el estado vive en memoria del proceso;
   solo se pierden los temporales de la sentencia en curso); si no, o tras 8 errores seguidos sin avanzar, es fatal como en el interprete. */
static inline void bgdn_raise( bgc_instance * me, int64_t code, const char * pname, const char * msg ) {
    bgdn_pd * pd = ( bgdn_pd * ) me->user;
    char full[256];
    snprintf( full, sizeof full, "ERROR: Runtime error in %s(%lld) - %s", pname, ( long long ) me->h->id, msg );
    if ( pd->errmode != 0 && pd->errdepth < 8 && pd->jb ) { bgc_rt_error_set( code, full ); longjmp( *pd->jb, 1 ); }
    bgc_fatal_message( full ); exit( 0 );
}
static inline void bgdn_no_process( bgc_instance * me, const char * pname, int64_t id ) {
    char m[64]; snprintf( m, sizeof m, "Process %lld not active", ( long long ) id );
    bgdn_raise( me, BGC_ERR_NO_PROCESS, pname, m );
}
static inline void bgdn_error( bgc_instance * me, const char * pname, const char * msg ) {
    bgdn_raise( me, !strcmp( msg, "Division by zero" ) ? BGC_ERR_DIV_ZERO : !strncmp( msg, "CALL nesting", 12 ) ? BGC_ERR_STACK : BGC_ERR_OTHER, pname, msg );
}

/* Error de modulo / core pendiente (bgc_rt_error_raise): el codigo generado lo llama despues de las funciones de modulo que pueden fallar. Con handler
   salta a el (longjmp), sin handler es fatal, igual que bgdn_error. Lo que no pase por aqui lo recoge bgc_run_frame_hooks al acabar el frame. */
static inline void bgdn_check_error( bgc_instance * me, const char * pname ) {
    if ( !bgc_rt_error_pending() ) return;
    int64_t code = bgc_rt_error_code(); char m[256]; snprintf( m, sizeof m, "%s", bgc_rt_error_message() );
    bgc_rt_error_clear_pending();
    bgdn_raise( me, code, pname, m );
}

/* Reading or writing through a null pointer: an address in the first 64 KiB, so that p.field and p[n] are caught too. The generated code
   checks it in programs that use ONERROR */
#ifdef BGD3_NULL_CHECK
#define BGDN_NULL( a ) __builtin_expect( ( uint64_t ) ( a ) < 0x10000, 0 )
static __attribute__(( noinline, cold, unused )) void bgdn_null( bgc_instance * me, const char * pname ) {
    bgdn_raise( me, BGC_ERR_NULL_POINTER, pname, "Null pointer access" );
}
#endif

/* The interpreter checks before every instruction whether the process has to stop. The generated code does it where that can change:
   after EXIT, SIGNAL and calls to processes and functions */
static inline int bgdn_stopped( bgc_instance * me ) {
    return me->h->status & ( BGC_STATUS_KILLED | BGC_STATUS_PAUSED_MASK );    /* EXIT marks every process as killed */
}
static __attribute__(( unused )) int64_t bgdn_exit_code;          /* EXIT( message, code ) before the first frame: bgc_run() is not entered */

/* Locales de otro proceso (child.x): su bloque de locales; error de ejecucion si no existe. */
static inline uint8_t * bgdn_remote( bgc_instance * me, const char * pname, int64_t id ) {
    bgc_instance * o = bgc_instance_get( id );
    if ( !o ) bgdn_no_process( me, pname, id );
    return ( uint8_t * ) o->h;
}
/* Publicas de otro proceso (child.pub) */
static inline uint8_t * bgdn_remote_pub( bgc_instance * me, const char * pname, int64_t id ) {
    bgc_instance * o = bgc_instance_get( id );
    if ( !o ) bgdn_no_process( me, pname, id );
    return ( ( bgdn_pd * ) o->user )->pub;
}
/* CLONE: duplica la instancia (locales, privadas, estado del switch); el duplicado sigue en `resume`. Devuelve el id del duplicado. */
static inline int64_t bgdn_clone( bgc_instance * me, bgc_instance_fn exec, void * resume, size_t locsize, size_t prisize ) {
    uint8_t * loc = ( uint8_t * ) malloc( locsize );
    bgdn_pd * pd  = ( bgdn_pd * ) malloc( sizeof( bgdn_pd ) + prisize ), * src = ( bgdn_pd * ) me->user;
    if ( !loc || !pd ) bgdn_fatal( "out of memory" );
    memcpy( loc, me->h, locsize );
    memcpy( pd, src, sizeof( bgdn_pd ) + prisize ); pd->retp = NULL; pd->inexit = 0; pd->pub = pd->pri + ( src->pub - src->pri );
    bgdn__use_strings( loc, bgdn_locstr, bgdn_nlocstr ); bgdn__use_strings( pd->pri, pd->pristr, pd->npristr ); if ( pd->sws ) bgdn_use( ( int64_t )( intptr_t ) pd->sws );   /* el duplicado tiene sus propias referencias */
    bgc_instance_desc d; memset( &d, 0, sizeof d );
    d.flags = BGC_INSTANCE_OWN_HEADER | BGC_INSTANCE_INHERIT; d.type = me->h->type; d.father = me; d.header = ( bgc_header * ) loc;
    d.user = pd; d.exec = exec; d.on_destroy = bgdn__free_user; d.on_pre_exec = bgdn__pre_exec; d.on_exit = bgdn_onexit[me->h->type];
    bgc_instance * o = bgc_instance_create( &d );
    if ( !o ) { free( loc ); free( pd ); return -1; }
    bgdn_on_create( o, loc );
    o->resume = resume;
    return o->h->id;
}

#endif
