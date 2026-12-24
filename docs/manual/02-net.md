# 2. Reference: network

TCP and UDP sockets. In BGDScript they come from `libmod_net`; in C they are in `<bgdcore/net.h>`. PS3 uses IPv4 only.

| Function | What it does |
|---|---|
| [`net_open`, `net_close`](#net_open-net_close) | Server or client |
| [`net_status`](#net_status) | Connect without stopping the game |
| [`net_wait`](#net_wait) | Wait for connections and data |
| [`net_send`, `net_recv`](#net_send-net_recv) | Send and receive |
| [`net_getavailablebytes`, ...](#information) | About a connection |

## Common concepts

A connection is a `pointer`, `NULL` if it could not be opened; in BGDScript keep it in an `int pointer`, with a conversion where the compiler asks for it. The program puts its connections in a [list](02-memory.md#lists) and asks `net_wait` which of them have something; with a timeout of 0 it does not stop the game.

With **TCP** the two ends are connected and bytes arrive in order, without marks between one send and the next. A server receives a new connection for each client. With **UDP** there are no connections: each send is a datagram that may be lost, and the server answers to whoever sent the last one received.

## Example

A server and a client in the same program.

```bgd
import "libmod_misc";
import "libmod_net";

private
    int pointer server, client, peer, watch, events, ctx;
    byte hello[4], got[4];

begin
    server = (int pointer) net_open(NET_MODE_SERVER, NET_PROTO_TCP, "127.0.0.1", 40123);
    client = (int pointer) net_open(NET_MODE_CLIENT, NET_PROTO_TCP, "127.0.0.1", 40123);
    watch = (int pointer) list_create();
    events = (int pointer) list_create();

    list_insertitem(watch, server);
    say(net_wait(watch, 1000, events));       // 1
    ctx = null;
    peer = (int pointer) list_walk(events, &ctx);           // the server's end of the connection
    say(net_is_new_connection(peer));         // 1

    hello[0] = asc("H"); hello[1] = asc("i");
    say(net_send(client, &hello, 2));         // 2

    list_empty(watch);
    list_insertitem(watch, peer);
    say(net_wait(watch, 1000, events));       // 1
    say(net_recv(peer, &got, 4));             // 2
    say(chr(got[0]) + chr(got[1]));           // Hi

    net_close(client);
    say(net_wait(watch, 1000, events));       // 1
    say(net_recv(peer, &got, 4));             // 0

    net_close(peer);
    net_close(server);
    list_free(events);
    list_free(watch);
end
```

```c
#include <stdio.h>
#include <bgdcore/list.h>
#include <bgdcore/net.h>

int main(void) {
    if (bgc_net_init() != 0) return 1;
    bgc_net *server = bgc_net_open(BGC_NET_MODE_SERVER, BGC_NET_PROTO_TCP, "127.0.0.1", 40124);
    bgc_net *client = bgc_net_open(BGC_NET_MODE_CLIENT, BGC_NET_PROTO_TCP, "127.0.0.1", 40124);
    bgc_list *watch = bgc_list_create(-1), *events = bgc_list_create(-1);
    void *ctx = NULL;
    char got[4] = { 0 };

    bgc_list_insertItem(watch, server);
    printf("%d\n", bgc_net_wait(watch, 1000, events));    // 1
    bgc_net *peer = bgc_list_walk(events, &ctx);
    printf("%d\n", bgc_net_is_new_connection(peer));      // 1

    printf("%d\n", bgc_net_send(client, "Hi", 2));        // 2

    bgc_list_empty(watch, NULL);
    bgc_list_insertItem(watch, peer);
    printf("%d\n", bgc_net_wait(watch, 1000, events));    // 1
    printf("%d\n", bgc_net_recv(peer, got, sizeof got));  // 2
    printf("%s\n", got);                                  // Hi

    bgc_net_close(client);
    printf("%d\n", bgc_net_wait(watch, 1000, events));    // 1
    printf("%d\n", bgc_net_recv(peer, got, sizeof got));  // 0

    bgc_net_close(peer);
    bgc_net_close(server);
    bgc_list_free(events, NULL);
    bgc_list_free(watch, NULL);
    bgc_net_exit();
    return 0;
}
```

In C call `bgc_net_init` before and `bgc_net_exit` after; BGDScript does it by itself.

## net_open, net_close

```
BGDScript   pointer net_open(int mode, int protocol, string address, int port)
            int net_close(pointer connection)
C           bgc_net *bgc_net_open(int mode, int protocol, const char *address, int port);
            void bgc_net_close(bgc_net *n);
```

`mode` is `NET_MODE_SERVER` (BGDScript) / `BGC_NET_MODE_SERVER` (C), `NET_MODE_CLIENT` (BGDScript) / `BGC_NET_MODE_CLIENT` (C) or `NET_MODE_CLIENT_ASYNC` (BGDScript) / `BGC_NET_MODE_CLIENT_ASYNC` (C) (see [`net_status`](#net_status)), and `protocol` `NET_PROTO_TCP` (BGDScript) / `BGC_NET_PROTO_TCP` (C) or `NET_PROTO_UDP` (BGDScript) / `BGC_NET_PROTO_UDP` (C). `address` is a name or an IPv4 or IPv6 address; empty (`NULL` in C) means any for a server and this machine for a client. Opening a TCP client with `NET_MODE_CLIENT` (BGDScript) / `BGC_NET_MODE_CLIENT` (C) waits until the server answers or refuses.

```bgd
int pointer p = net_open(NET_MODE_CLIENT, NET_PROTO_TCP, "127.0.0.1", 1);
say(p == null);                           // 1
```

```c
printf("%d\n", bgc_net_open(BGC_NET_MODE_CLIENT, BGC_NET_PROTO_TCP, "127.0.0.1", 1) == NULL);    // 1
```

## net_status

```
BGDScript   int net_status(pointer connection)
C           int bgc_net_status(bgc_net *n);
```

A TCP client opened with `NET_MODE_CLIENT_ASYNC` (BGDScript) / `BGC_NET_MODE_CLIENT_ASYNC` (C) is returned at once, still connecting, and `net_status` tells how it goes, without waiting: `NET_CONNECTING` (BGDScript) / `BGC_NET_CONNECTING` (C), `NET_CONNECTED` (BGDScript) / `BGC_NET_CONNECTED` (C) or `NET_ERROR` (BGDScript) / `BGC_NET_ERROR` (C) (it could not connect; close it). Call it once per frame until it stops returning `NET_CONNECTING` (BGDScript) / `BGC_NET_CONNECTING` (C); nothing can be sent before, and `net_wait` ignores it meanwhile. Turning a name into an address still waits.

Any other connection is `NET_CONNECTED` (BGDScript) / `BGC_NET_CONNECTED` (C). A connection closed by the other end is seen when `net_recv` returns 0 (`NET_DISCONNECTED` (BGDScript) / `BGC_NET_DISCONNECTED` (C)), not here.

```bgd
int pointer p = net_open(NET_MODE_CLIENT_ASYNC, NET_PROTO_TCP, "127.0.0.1", 1);
while (net_status(p) == NET_CONNECTING)
    frame;
end
say(net_status(p) == NET_ERROR);          // 1: nobody listens there
net_close(p);
```

```c
bgc_net *p = bgc_net_open(BGC_NET_MODE_CLIENT_ASYNC, BGC_NET_PROTO_TCP, "127.0.0.1", 1);
while (bgc_net_status(p) == BGC_NET_CONNECTING) { }    // a game draws its frame here
printf("%d\n", bgc_net_status(p) == BGC_NET_ERROR);    // 1
bgc_net_close(p);
```

## net_wait

```
BGDScript   int net_wait(pointer connections, int timeout_ms, pointer events)
C           int bgc_net_wait(bgc_list *connections, int timeout_ms, bgc_list *events);
```

Waits until some connection of the list has something to read, at most `timeout_ms` milliseconds (-1: without limit). Returns how many, 0 if the time passed, or -1 (`NET_ERROR` (BGDScript) / `BGC_NET_ERROR` (C)) on error.

`events` is emptied and filled with them; it can be `null`. For a TCP server, what is added is not the server but **the new connection** with the client, which the program must close. `net_is_new_connection` tells the two cases apart.

```bgd
int pointer server = net_open(NET_MODE_SERVER, NET_PROTO_UDP, "127.0.0.1", 40125);
int pointer watch = list_create();
list_insertitem(watch, server);
say(net_wait(watch, 0, null));            // 0
net_close(server);
```

```c
bgc_net_init();
bgc_net *server = bgc_net_open(BGC_NET_MODE_SERVER, BGC_NET_PROTO_UDP, "127.0.0.1", 40126);
bgc_list *watch = bgc_list_create(-1);
bgc_list_insertItem(watch, server);
printf("%d\n", bgc_net_wait(watch, 0, NULL));    // 0
bgc_net_close(server);
```

## net_send, net_recv

```
BGDScript   int net_send(pointer connection, pointer data, int length)
            int net_recv(pointer connection, pointer buffer, int size)
C           int bgc_net_send(bgc_net *n, const void *data, size_t length);
            int bgc_net_recv(bgc_net *n, void *buffer, size_t size);
```

Return the bytes sent or received, which can be fewer than asked, or -1 on error. `net_recv` returns 0 when the other end of a TCP connection closed it. Neither waits: `net_recv` returns -1 if nothing has arrived.

```bgd
int pointer server = net_open(NET_MODE_SERVER, NET_PROTO_UDP, "127.0.0.1", 40127);
int pointer client = net_open(NET_MODE_CLIENT, NET_PROTO_UDP, "127.0.0.1", 40127);
int pointer watch = list_create();
int n = 1234, got;
list_insertitem(watch, server);
say(net_recv(server, &got, sizeof(got)));     // -1
net_send(client, &n, sizeof(n));
net_wait(watch, 1000, null);
say(net_recv(server, &got, sizeof(got)));     // 8
say(got);                                     // 1234
net_close(client);
net_close(server);
```

```c
bgc_net_init();
bgc_net *server = bgc_net_open(BGC_NET_MODE_SERVER, BGC_NET_PROTO_UDP, "127.0.0.1", 40128);
bgc_net *client = bgc_net_open(BGC_NET_MODE_CLIENT, BGC_NET_PROTO_UDP, "127.0.0.1", 40128);
bgc_list *watch = bgc_list_create(-1);
long long n = 1234, got = 0;
bgc_list_insertItem(watch, server);
printf("%d\n", bgc_net_recv(server, &got, sizeof got));    // -1
bgc_net_send(client, &n, sizeof n);
bgc_net_wait(watch, 1000, NULL);
printf("%d\n", bgc_net_recv(server, &got, sizeof got));    // 8
printf("%lld\n", got);                                     // 1234
bgc_net_close(client);
bgc_net_close(server);
```

Numbers are sent as they are in memory; `int` is 8 bytes in BGDScript.

## Information

```
BGDScript   int net_getavailablebytes(pointer connection)
            int net_getreceivebuffersize(pointer connection)
            string net_getremoteaddr(pointer connection)
            int net_is_new_connection(pointer connection)
            int net_is_message_incoming(pointer connection)
C           int bgc_net_available_bytes(bgc_net *n);
            int bgc_net_receive_buffer_size(bgc_net *n);
            int bgc_net_remote_addr(bgc_net *n, char *buffer, size_t size);
            int bgc_net_is_new_connection(const bgc_net *n);
            int bgc_net_is_message_incoming(const bgc_net *n);
```

`net_getavailablebytes` says how much is waiting to be read (on PS3 it is not supported and returns -1). `net_getremoteaddr` gives the address of the other end of a TCP connection, or an empty string (in C it returns 0, or -1). `net_is_message_incoming` is the opposite of `net_is_new_connection`; both make sense for the connections that `net_wait` puts in `events`.

```bgd
int pointer server = net_open(NET_MODE_SERVER, NET_PROTO_TCP, "127.0.0.1", 40129);
int pointer client = net_open(NET_MODE_CLIENT, NET_PROTO_TCP, "127.0.0.1", 40129);
say(net_getremoteaddr(client));           // 127.0.0.1
say(net_getavailablebytes(client));       // 0
net_close(client);
net_close(server);
```

```c
char ip[64];
bgc_net_init();
bgc_net *server = bgc_net_open(BGC_NET_MODE_SERVER, BGC_NET_PROTO_TCP, "127.0.0.1", 40130);
bgc_net *client = bgc_net_open(BGC_NET_MODE_CLIENT, BGC_NET_PROTO_TCP, "127.0.0.1", 40130);
if (bgc_net_remote_addr(client, ip, sizeof ip) == 0) puts(ip);    // 127.0.0.1
printf("%d\n", bgc_net_available_bytes(client));                  // 0
bgc_net_close(client);
bgc_net_close(server);
```
