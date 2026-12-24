# Apéndice: constantes de `libmod_net`

Ver [red](02-net.md). El módulo no tiene variables predefinidas.

| BGDScript | C | Valor | Significado | Se usa con |
|---|---|---|---|---|
| `NET_MODE_SERVER`, `NET_MODE_CLIENT` | `BGC_NET_MODE_SERVER`, `BGC_NET_MODE_CLIENT` | 0, 1 | Esperar conexiones, o conectar | `net_open` |
| `NET_MODE_CLIENT_ASYNC` | `BGC_NET_MODE_CLIENT_ASYNC` | 2 | Conectar sin esperar | `net_open` |
| `NET_PROTO_UDP`, `NET_PROTO_TCP` | `BGC_NET_PROTO_UDP`, `BGC_NET_PROTO_TCP` | 0, 1 | Protocolo | `net_open` |
| `NET_CONNECTING`, `NET_CONNECTED` | `BGC_NET_CONNECTING`, `BGC_NET_CONNECTED` | 0, 1 | Estado de una conexión | `net_status` |
| `NET_ERROR` | `BGC_NET_ERROR` | -1 | La llamada falló | resultados de las funciones de red |
| `NET_TIMEOUT` | `BGC_NET_TIMEOUT` | 0 | No pasó nada en el tiempo dado | `net_wait` |
| `NET_DISCONNECTED` | `BGC_NET_DISCONNECTED` | 0 | El otro extremo cerró la conexión | `net_recv` |
