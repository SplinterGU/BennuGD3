# Appendix: constants of `libmod_net`

See [network](02-net.md). The module has no predefined variables.

| BGDScript | C | Value | Meaning | Used with |
|---|---|---|---|---|
| `NET_MODE_SERVER`, `NET_MODE_CLIENT` | `BGC_NET_MODE_SERVER`, `BGC_NET_MODE_CLIENT` | 0, 1 | Wait for connections, or connect | `net_open` |
| `NET_MODE_CLIENT_ASYNC` | `BGC_NET_MODE_CLIENT_ASYNC` | 2 | Connect without waiting | `net_open` |
| `NET_PROTO_UDP`, `NET_PROTO_TCP` | `BGC_NET_PROTO_UDP`, `BGC_NET_PROTO_TCP` | 0, 1 | Protocol | `net_open` |
| `NET_CONNECTING`, `NET_CONNECTED` | `BGC_NET_CONNECTING`, `BGC_NET_CONNECTED` | 0, 1 | State of a connection | `net_status` |
| `NET_ERROR` | `BGC_NET_ERROR` | -1 | The call failed | results of the network functions |
| `NET_TIMEOUT` | `BGC_NET_TIMEOUT` | 0 | Nothing happened in the time given | `net_wait` |
| `NET_DISCONNECTED` | `BGC_NET_DISCONNECTED` | 0 | The other end closed the connection | `net_recv` |
