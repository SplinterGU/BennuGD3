/*
 *  Red. Portado de libmod_net/net.c.
 *
 *  Copyright (C) SplinterGU (Fenix/BennuGD) (Since 2006)
 *  Licencia zlib, como el original.
 */
#if defined(_WIN32)
#if !defined(_WIN32_WINNT) || _WIN32_WINNT < 0x0600
#undef _WIN32_WINNT
#define _WIN32_WINNT 0x0600         /* getaddrinfo, inet_ntop */
#endif
#elif !defined(_DEFAULT_SOURCE)
#define _DEFAULT_SOURCE 1
#define _POSIX_C_SOURCE 200112L
#endif

#include <bgdcore/net.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef PS3_PPU

/* Pendiente: BGD2 usa una implementacion propia (libmod_net/net_ps3.inc). */
struct bgc_net { int mode; };
int bgc_net_init( void ) { return -1; }
void bgc_net_exit( void ) {}
bgc_net * bgc_net_open( int mode, int proto, const char * addr, int port ) { ( void ) mode; ( void ) proto; ( void ) addr; ( void ) port; return NULL; }
void bgc_net_close( bgc_net * n ) { ( void ) n; }
int bgc_net_status( bgc_net * n ) { ( void ) n; return -1; }
int bgc_net_wait( bgc_list * s, int t, bgc_list * e ) { ( void ) s; ( void ) t; ( void ) e; return -1; }
int bgc_net_send( bgc_net * n, const void * b, size_t l ) { ( void ) n; ( void ) b; ( void ) l; return -1; }
int bgc_net_recv( bgc_net * n, void * b, size_t l ) { ( void ) n; ( void ) b; ( void ) l; return -1; }
int bgc_net_available_bytes( bgc_net * n ) { ( void ) n; return 0; }
int bgc_net_receive_buffer_size( bgc_net * n ) { ( void ) n; return 0; }
int bgc_net_remote_addr( bgc_net * n, char * b, size_t s ) { ( void ) n; ( void ) b; ( void ) s; return -1; }
int bgc_net_is_new_connection( const bgc_net * n ) { ( void ) n; return 0; }
int bgc_net_is_message_incoming( const bgc_net * n ) { ( void ) n; return 0; }

#else

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#else
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/select.h>
#include <sys/time.h>
#include <sys/ioctl.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <unistd.h>
#include <errno.h>
#ifdef __SWITCH__
#include <switch.h>
#endif
#ifdef __ORBIS__   /* OpenOrbis no los define; valores de FreeBSD, que es el nucleo. Red sin probar. */
#ifndef FIONBIO
#define FIONBIO  0x8004667EUL
#endif
#ifndef FIONREAD
#define FIONREAD 0x4004667FUL
#endif
#endif
typedef int SOCKET;
#define closesocket( x ) close( x )
#endif

#ifdef MSG_NOSIGNAL
#define SEND_FLAGS MSG_NOSIGNAL
#else
#define SEND_FLAGS 0                    /* macOS/BSD: se usa SO_NOSIGPIPE en el socket */
#endif

struct bgc_net {
    int mode;
    int proto;
    SOCKET sock;
    struct sockaddr_storage srcaddr;
    socklen_t srcaddrlen;
    int is_new_connection;
    int status;                             /* BGC_NET_CONNECTING, _CONNECTED or _ERROR */
    struct addrinfo * addrs, * next_addr;   /* async connect: the addresses still to be tried */
};

#define NO_SOCKET ( ( SOCKET ) -1 )

static void no_sigpipe( SOCKET s ) {
#ifdef SO_NOSIGPIPE
    int one = 1;
    setsockopt( s, SOL_SOCKET, SO_NOSIGPIPE, &one, sizeof one );
#else
    ( void ) s;
#endif
}

static void set_nonblocking( SOCKET s ) {
#ifdef _WIN32
    unsigned long one = 1;
    ioctlsocket( s, FIONBIO, &one );
#else
    unsigned long one = 1;
    ioctl( s, FIONBIO, &one );
#endif
}

int bgc_net_init( void ) {
#ifdef _WIN32
    WSADATA data;
    if ( WSAStartup( MAKEWORD( 2, 2 ), &data ) != 0 ) return -1;
#elif defined(__SWITCH__)
    socketInitializeDefault();
#endif
    return 0;
}

void bgc_net_exit( void ) {
#ifdef _WIN32
    WSACleanup();
#elif defined(__SWITCH__)
    socketExit();
#endif
}

static void set_options( SOCKET s, int proto ) {
    int one = 1;
    setsockopt( s, SOL_SOCKET, SO_REUSEADDR, ( const char * ) &one, sizeof one );
    if ( proto == BGC_NET_PROTO_TCP ) {
        setsockopt( s, SOL_SOCKET, SO_KEEPALIVE, ( const char * ) &one, sizeof one );
        setsockopt( s, IPPROTO_TCP, TCP_NODELAY, ( const char * ) &one, sizeof one );
    }
    no_sigpipe( s );
}

static int connect_in_progress( void ) {
#ifdef _WIN32
    return WSAGetLastError() == WSAEWOULDBLOCK;
#else
    return errno == EINPROGRESS;
#endif
}

/* Starts connecting to the next address; without any left, the connection has failed. */
static void connect_next( bgc_net * n ) {
    while ( n->next_addr ) {
        struct addrinfo * p = n->next_addr;
        n->next_addr = p->ai_next;

        n->sock = socket( p->ai_family, p->ai_socktype, p->ai_protocol );
        if ( n->sock == NO_SOCKET ) continue;
        set_options( n->sock, n->proto );
        set_nonblocking( n->sock );

        memcpy( &n->srcaddr, p->ai_addr, p->ai_addrlen );
        n->srcaddrlen = ( socklen_t ) p->ai_addrlen;

        if ( connect( n->sock, p->ai_addr, p->ai_addrlen ) == 0 ) n->status = BGC_NET_CONNECTED;
        else if ( connect_in_progress() ) n->status = BGC_NET_CONNECTING;
        else {
            closesocket( n->sock );
            n->sock = NO_SOCKET;
            continue;
        }
        return;
    }
    n->sock = NO_SOCKET;
    n->status = BGC_NET_ERROR;
}

bgc_net * bgc_net_open( int mode, int proto, const char * addr, int port ) {
    struct addrinfo hints, * res, * p;
    int async = 0;
    char port_str[16];
    bgc_net * n = ( bgc_net * ) calloc( 1, sizeof *n );

    if ( !n ) return NULL;
    if ( mode == BGC_NET_MODE_CLIENT_ASYNC ) {
        mode = BGC_NET_MODE_CLIENT;
        async = 1;
    }
    n->mode = mode;
    n->status = BGC_NET_CONNECTED;
    n->proto = proto;

    snprintf( port_str, sizeof port_str, "%d", port );
    memset( &hints, 0, sizeof hints );
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = ( proto == BGC_NET_PROTO_UDP ) ? SOCK_DGRAM : SOCK_STREAM;
    hints.ai_flags = ( mode == BGC_NET_MODE_SERVER ) ? AI_PASSIVE : 0;

    if ( getaddrinfo( addr, port_str, &hints, &res ) != 0 ) {
        free( n );
        return NULL;
    }

    if ( async && proto == BGC_NET_PROTO_TCP ) {
        n->addrs = n->next_addr = res;
        connect_next( n );
        if ( n->status == BGC_NET_ERROR ) {
            freeaddrinfo( res );
            n->addrs = NULL;
        }
        return n;
    }

    for ( p = res; p != NULL; p = p->ai_next ) {
        n->sock = socket( p->ai_family, p->ai_socktype, p->ai_protocol );
        if ( n->sock == ( SOCKET ) -1 ) continue;

        set_options( n->sock, proto );

        if ( mode == BGC_NET_MODE_SERVER ) {
            if ( bind( n->sock, p->ai_addr, p->ai_addrlen ) != 0 ||
                 ( proto == BGC_NET_PROTO_TCP && listen( n->sock, SOMAXCONN ) == -1 ) ) {
                closesocket( n->sock );
                continue;
            }
        } else if ( proto == BGC_NET_PROTO_TCP ) {
            if ( connect( n->sock, p->ai_addr, p->ai_addrlen ) != 0 ) {
                closesocket( n->sock );
                continue;
            }
        }

        set_nonblocking( n->sock );
        memcpy( &n->srcaddr, p->ai_addr, p->ai_addrlen );
        n->srcaddrlen = ( socklen_t ) p->ai_addrlen;
        break;
    }

    freeaddrinfo( res );

    if ( p == NULL ) {
        free( n );
        return NULL;
    }
    return n;
}

void bgc_net_close( bgc_net * n ) {
    if ( !n ) return;
    if ( n->sock != NO_SOCKET ) closesocket( n->sock );
    if ( n->addrs ) freeaddrinfo( n->addrs );
    free( n );
}

/* select() does not accept descriptors >= FD_SETSIZE */
static int selectable( SOCKET s ) {
#ifdef _WIN32
    ( void ) s;
    return 1;
#else
    return s >= 0 && s < FD_SETSIZE;
#endif
}

int bgc_net_status( bgc_net * n ) {
    fd_set writable, failed;
    struct timeval now = { 0, 0 };
    int err = 0;
    socklen_t len = sizeof err;

    if ( !n ) return BGC_NET_ERROR;
    if ( n->status != BGC_NET_CONNECTING ) return n->status;

    if ( selectable( n->sock ) ) {
        FD_ZERO( &writable );
        FD_ZERO( &failed );
        FD_SET( n->sock, &writable );
        FD_SET( n->sock, &failed );             /* Windows reports a failed connect here */

        if ( select( ( int ) n->sock + 1, NULL, &writable, &failed, &now ) == 0 ) return BGC_NET_CONNECTING;

        if ( !FD_ISSET( n->sock, &failed ) && getsockopt( n->sock, SOL_SOCKET, SO_ERROR, ( void * ) &err, &len ) == 0 && !err ) {
            n->status = BGC_NET_CONNECTED;
            return n->status;
        }
    }

    closesocket( n->sock );
    connect_next( n );
    return n->status;
}

int bgc_net_wait( bgc_list * socks, int timeout, bgc_list * events ) {
    fd_set set;
    struct timeval tv;
    int result;
    SOCKET max_sock = 0;
    bgc_net * s;
    void * ctx = NULL;

    if ( events ) bgc_list_empty( events, NULL );
    if ( !socks ) return -1;

    FD_ZERO( &set );
    while ( ( s = ( bgc_net * ) bgc_list_walk( socks, &ctx ) ) ) {
        s->is_new_connection = 0;
        if ( s->status != BGC_NET_CONNECTED || !selectable( s->sock ) ) continue;
        FD_SET( s->sock, &set );
        if ( s->sock > max_sock ) max_sock = s->sock;
    }

    if ( timeout != -1 ) {
        tv.tv_sec = timeout / 1000;
        tv.tv_usec = ( timeout % 1000 ) * 1000;
    }

    result = select( ( int ) max_sock + 1, &set, NULL, NULL, ( timeout != -1 ) ? &tv : NULL );
    if ( result <= 0 ) return result < 0 ? -1 : 0;

    if ( events ) {
        ctx = NULL;
        while ( ( s = ( bgc_net * ) bgc_list_walk( socks, &ctx ) ) ) {
            if ( s->status != BGC_NET_CONNECTED || !selectable( s->sock ) || !FD_ISSET( s->sock, &set ) ) continue;
            if ( s->mode == BGC_NET_MODE_SERVER && s->proto == BGC_NET_PROTO_TCP ) {
                SOCKET fd = accept( s->sock, NULL, NULL );
                if ( fd != ( SOCKET ) -1 ) {
                    bgc_net * client = ( bgc_net * ) calloc( 1, sizeof *client );
                    if ( !client ) {
                        closesocket( fd );
                        continue;
                    }
                    client->mode = BGC_NET_MODE_CLIENT;
                    client->proto = BGC_NET_PROTO_TCP;
                    client->sock = fd;
                    client->is_new_connection = 1;
                    client->status = BGC_NET_CONNECTED;
                    no_sigpipe( fd );
                    bgc_list_insertItem( events, client );
                }
            } else {
                bgc_list_insertItem( events, s );
            }
            FD_CLR( s->sock, &set );
        }
    }

    return result;
}

int bgc_net_send( bgc_net * n, const void * buf, size_t len ) {
    int r;
    if ( !n ) return -1;
    if ( n->proto == BGC_NET_PROTO_TCP )
        r = ( int ) send( n->sock, buf, ( int ) len, SEND_FLAGS );
    else
        r = ( int ) sendto( n->sock, buf, ( int ) len, SEND_FLAGS, ( struct sockaddr * ) &n->srcaddr, n->srcaddrlen );
    return r < 0 ? -1 : r;
}

int bgc_net_recv( bgc_net * n, void * buf, size_t len ) {
    int r;
    if ( !n ) return -1;
    if ( n->proto == BGC_NET_PROTO_TCP ) {
        r = ( int ) recv( n->sock, buf, ( int ) len, 0 );
    } else {
        socklen_t alen = sizeof n->srcaddr;      /* must be reset before every call */
        r = ( int ) recvfrom( n->sock, buf, ( int ) len, 0, ( struct sockaddr * ) &n->srcaddr, &alen );
        if ( r >= 0 ) n->srcaddrlen = alen;
    }
    return r < 0 ? -1 : r;
}

int bgc_net_available_bytes( bgc_net * n ) {
#ifdef _WIN32
    unsigned long avail = 0;
    if ( !n || ioctlsocket( n->sock, FIONREAD, &avail ) != 0 ) return 0;
#else
    int avail = 0;
    if ( !n || ioctl( n->sock, FIONREAD, &avail ) < 0 ) return 0;
#endif
    return ( int ) avail;
}

int bgc_net_receive_buffer_size( bgc_net * n ) {
    int size = 0;
    socklen_t len = sizeof size;
    if ( !n || getsockopt( n->sock, SOL_SOCKET, SO_RCVBUF, ( void * ) &size, &len ) != 0 ) return -1;
    return size;
}

int bgc_net_remote_addr( bgc_net * n, char * buf, size_t size ) {
    struct sockaddr_storage addr;
    socklen_t len = sizeof addr;
    const void * src;

    if ( !n || !buf || !size || getpeername( n->sock, ( struct sockaddr * ) &addr, &len ) != 0 ) return -1;

    if ( addr.ss_family == AF_INET ) src = &( ( struct sockaddr_in * ) &addr )->sin_addr;
    else if ( addr.ss_family == AF_INET6 ) src = &( ( struct sockaddr_in6 * ) &addr )->sin6_addr;
    else return -1;

    return inet_ntop( addr.ss_family, ( void * ) src, buf, ( socklen_t ) size ) ? 0 : -1;
}

int bgc_net_is_new_connection( const bgc_net * n ) { return n ? n->is_new_connection : 0; }
int bgc_net_is_message_incoming( const bgc_net * n ) { return n ? !n->is_new_connection : 0; }

#endif
