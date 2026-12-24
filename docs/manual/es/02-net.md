# 2. Referencia: red

*Sockets* TCP y UDP. En BGDScript vienen de `libmod_net`; en C están en `<bgdcore/net.h>`. En PS3 solo hay IPv4.

| Función | Qué hace |
|---|---|
| [`net_open`, `net_close`](#net_open-net_close) | Servidor o cliente |
| [`net_status`](#net_status) | Conectar sin detener el juego |
| [`net_wait`](#net_wait) | Esperar conexiones y datos |
| [`net_send`, `net_recv`](#net_send-net_recv) | Enviar y recibir |
| [`net_getavailablebytes`, ...](#información) | Sobre una conexión |

## Conceptos comunes

Una conexión es un `pointer`, `NULL` si no se pudo abrir; en BGDScript guárdala en un `int pointer`, con una conversión donde el compilador la pida. El programa pone sus conexiones en una [lista](02-memory.md#listas) y pregunta a `net_wait` cuáles tienen algo; con un *timeout* de 0 no detiene el juego.

Con **TCP** los dos extremos están conectados y los bytes llegan en orden, sin marcas entre un envío y el siguiente. Un servidor recibe una conexión nueva por cada cliente. Con **UDP** no hay conexiones: cada envío es un datagrama que puede perderse, y el servidor responde a quien envió el último recibido.

## Ejemplo

Un servidor y un cliente en el mismo programa.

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
    peer = (int pointer) list_walk(events, &ctx);           // el extremo de la conexión en el servidor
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

En C llama a `bgc_net_init` antes y a `bgc_net_exit` después; BGDScript lo hace solo.

## net_open, net_close

```
BGDScript   pointer net_open(int mode, int protocol, string address, int port)
            int net_close(pointer connection)
C           bgc_net *bgc_net_open(int mode, int protocol, const char *address, int port);
            void bgc_net_close(bgc_net *n);
```

`mode` es `NET_MODE_SERVER` (BGDScript) / `BGC_NET_MODE_SERVER` (C), `NET_MODE_CLIENT` (BGDScript) / `BGC_NET_MODE_CLIENT` (C) o `NET_MODE_CLIENT_ASYNC` (BGDScript) / `BGC_NET_MODE_CLIENT_ASYNC` (C) (ver [`net_status`](#net_status)), y `protocol` `NET_PROTO_TCP` (BGDScript) / `BGC_NET_PROTO_TCP` (C) o `NET_PROTO_UDP` (BGDScript) / `BGC_NET_PROTO_UDP` (C). `address` es un nombre o una dirección IPv4 o IPv6; vacía (`NULL` en C) significa cualquiera para un servidor y esta máquina para un cliente. Abrir un cliente TCP con `NET_MODE_CLIENT` (BGDScript) / `BGC_NET_MODE_CLIENT` (C) espera hasta que el servidor responde o rechaza.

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

Un cliente TCP abierto con `NET_MODE_CLIENT_ASYNC` (BGDScript) / `BGC_NET_MODE_CLIENT_ASYNC` (C) se devuelve enseguida, todavía conectando, y `net_status` dice cómo va, sin esperar: `NET_CONNECTING` (BGDScript) / `BGC_NET_CONNECTING` (C), `NET_CONNECTED` (BGDScript) / `BGC_NET_CONNECTED` (C) o `NET_ERROR` (BGDScript) / `BGC_NET_ERROR` (C) (no pudo conectar; ciérralo). Llámala una vez por *frame* hasta que deje de devolver `NET_CONNECTING` (BGDScript) / `BGC_NET_CONNECTING` (C); antes no puede enviarse nada, y `net_wait` mientras tanto lo ignora. Convertir un nombre en una dirección sigue esperando.

Cualquier otra conexión está en `NET_CONNECTED` (BGDScript) / `BGC_NET_CONNECTED` (C). Una conexión cerrada por el otro extremo se detecta cuando `net_recv` devuelve 0 (`NET_DISCONNECTED` (BGDScript) / `BGC_NET_DISCONNECTED` (C)), no aquí.

```bgd
int pointer p = net_open(NET_MODE_CLIENT_ASYNC, NET_PROTO_TCP, "127.0.0.1", 1);
while (net_status(p) == NET_CONNECTING)
    frame;
end
say(net_status(p) == NET_ERROR);          // 1: nadie escucha ahí
net_close(p);
```

```c
bgc_net *p = bgc_net_open(BGC_NET_MODE_CLIENT_ASYNC, BGC_NET_PROTO_TCP, "127.0.0.1", 1);
while (bgc_net_status(p) == BGC_NET_CONNECTING) { }    // un juego dibuja aquí su frame
printf("%d\n", bgc_net_status(p) == BGC_NET_ERROR);    // 1
bgc_net_close(p);
```

## net_wait

```
BGDScript   int net_wait(pointer connections, int timeout_ms, pointer events)
C           int bgc_net_wait(bgc_list *connections, int timeout_ms, bgc_list *events);
```

Espera hasta que alguna conexión de la lista tenga algo que leer, como máximo `timeout_ms` milisegundos (-1: sin límite). Devuelve cuántas, 0 si pasó el tiempo, o -1 (`NET_ERROR` (BGDScript) / `BGC_NET_ERROR` (C)) si hay un error.

`events` se vacía y se llena con ellas; puede ser `null`. Para un servidor TCP, lo que se añade no es el servidor sino **la conexión nueva** con el cliente, que el programa debe cerrar. `net_is_new_connection` distingue los dos casos.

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

Devuelven los bytes enviados o recibidos, que pueden ser menos que los pedidos, o -1 si hay un error. `net_recv` devuelve 0 cuando el otro extremo de una conexión TCP la ha cerrado. Ninguna espera: `net_recv` devuelve -1 si no ha llegado nada.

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

Los números se envían tal como están en memoria; `int` ocupa 8 bytes en BGDScript.

## Información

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

`net_getavailablebytes` dice cuánto hay pendiente de leer (en PS3 no está soportado y devuelve -1). `net_getremoteaddr` da la dirección del otro extremo de una conexión TCP, o una *string* vacía (en C devuelve 0, o -1). `net_is_message_incoming` es lo contrario de `net_is_new_connection`; las dos tienen sentido para las conexiones que `net_wait` pone en `events`.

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
