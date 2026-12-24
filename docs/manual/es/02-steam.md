# 2. Referencia: Steam

Logros, estadísticas, *overlay*, compras y datos del usuario a través de Steam. En BGDScript vienen de `libmod_steam`; en C están en `<bgdcore/steam.h>`. Linux, Windows y macOS; en otras plataformas las funciones existen y no hacen nada.

| Función | Qué hace |
|---|---|
| [`steam_init`, `steam_shutdown`, ...](#arranque-y-cierre) | Arranque y cierre |
| [`steam_get_user_name`, ...](#usuario-y-aplicación) | Quién juega, y en qué |
| [`steam_overlay_open`, ...](#overlay) | El *overlay* de Steam |
| [`steam_achievement_unlock`, ...](#logros) | Logros |
| [`steam_stat_set_int`, ...](#estadísticas) | Estadísticas |
| [`steam_poll_event`](#eventos) | Resultado de las peticiones |
| [`steam_inventory_refresh`, ...](#inventario) | Qué posee el jugador |
| [`steam_purchase`, `steam_price_get`, ...](#compras) | Objetos a la venta |
| [`steam_auth_ticket_request`, ...](#tickets-de-sesión) | Identificar al jugador en tu servidor |

## Conceptos comunes

Para compilar no hace falta el SDK de Steamworks. La biblioteca de Valve se carga cuando el juego se ejecuta: ponla junto al juego, o junto a `bgd3i`.

| Plataforma | Archivo en `redistributable_bin` del SDK |
|---|---|
| Linux | `linux64/libsteam_api.so` |
| Windows 64 / 32 | `win64/steam_api64.dll` / `steam_api.dll` |
| macOS | `osx/libsteam_api.dylib` |

Al empaquetar, apunta `STEAMWORKS_SDK` a la carpeta `sdk` del SDK y `bgd3c -t <platform>` copia la biblioteca en el paquete.

El cliente de Steam tiene que estar en marcha. Mientras desarrollas, un archivo `steam_appid.txt` con el identificador de tu aplicación en el directorio actual permite que el juego arranque sin que lo lance Steam; no lo distribuyas.

**Sin la biblioteca o sin Steam**, `steam_init` devuelve 0 y las demás funciones no hacen nada: un juego no necesita código especial para funcionar fuera de Steam. Los ejemplos de esta página muestran los valores en ese caso.

Las peticiones se responden más tarde. Las respuestas de Steam se procesan una vez por *frame*, así que el programa debe seguir ejecutando `frame`. En C, llama a `bgc_platform_pump` y ejecuta los *hooks* de *frame* con el *dispatcher* (`bgc_run`), o dibuja *frames* con las funciones gráficas.

En C los nombres son los de BGDScript con `bgc_` delante, excepto `bgc_steam_item_definition_count`, `bgc_steam_item_definition_id` y `bgc_steam_item_definition_property`. Las funciones que devuelven una *string* devuelven `""` cuando no hay nada.

Cualquiera puede sustituir la biblioteca de Valve, así que lo que responden estas funciones puede falsificarse: valida en un servidor todo lo que tenga valor.

## Ejemplo

```bgd
import "libmod_misc";
import "libmod_steam";

begin
    if (steam_restart_if_necessary(480))
        return;
    end
    if (!steam_init())
        say("no Steam");                      // no Steam
    end
    steam_achievement_unlock("ACH_WIN_ONE_GAME");
    frame;
    say("game goes on");                      // el juego sigue
end
```

```c
#include <stdio.h>
#include <bgdcore/steam.h>

int main(void) {
    if (bgc_steam_restart_if_necessary(480)) return 0;
    if (!bgc_steam_init())
        puts("no Steam");                     // no Steam
    bgc_steam_achievement_unlock("ACH_WIN_ONE_GAME");
    puts("game goes on");                     // el juego sigue
    return 0;
}
```

## Arranque y cierre

```
BGDScript   int steam_restart_if_necessary(int app_id)
            int steam_init()
            int steam_is_ready()
            int steam_shutdown()
C           int64_t bgc_steam_restart_if_necessary(int64_t app_id);
            int64_t bgc_steam_init(void);
            int64_t bgc_steam_is_ready(void);
            void bgc_steam_shutdown(void);
```

`steam_restart_if_necessary` va primero: si devuelve 1, el juego no lo lanzó Steam, que lo está lanzando otra vez, y el programa debe terminar enseguida. `steam_init` devuelve 1 si tiene éxito, también si ya estaba hecho. Steam se cierra al terminar el programa; `steam_shutdown` lo cierra antes.

```bgd
say(steam_init() + " " + steam_is_ready());    // 0 0
```

```c
printf("%d %d\n", (int)bgc_steam_init(), (int)bgc_steam_is_ready());    // 0 0
```

## Usuario y aplicación

```
BGDScript   int steam_get_app_id()
            int steam_get_user_id()
            string steam_get_user_name()
            string steam_get_language()
            int steam_is_subscribed_app(int app_id)
            int steam_is_dlc_installed(int app_id)
            int steam_is_steam_deck()
C           int64_t bgc_steam_get_app_id(void);          bgc_steam_get_user_id
            const char *bgc_steam_get_user_name(void);   bgc_steam_get_language
            int64_t bgc_steam_is_subscribed_app(int64_t app_id);
            int64_t bgc_steam_is_dlc_installed(int64_t app_id);
            int64_t bgc_steam_is_steam_deck(void);
```

`user_id` es el Steam ID de 64 bits y `language` el elegido para el juego (`"english"`, `"spanish"`, ...).

```bgd
say(steam_get_app_id() + " [" + steam_get_user_name() + "]");    // 0 []
say(steam_is_dlc_installed(1234));                               // 0
```

```c
printf("%d [%s]\n", (int)bgc_steam_get_app_id(), bgc_steam_get_user_name());    // 0 []
printf("%d\n", (int)bgc_steam_is_dlc_installed(1234));                          // 0
```

## *Overlay*

```
BGDScript   int steam_is_overlay_enabled()
            int steam_overlay_open(string dialog)
            int steam_overlay_open_url(string url)
            int steam_overlay_open_store(int app_id)
C           int64_t bgc_steam_is_overlay_enabled(void);
            int64_t bgc_steam_overlay_open(const char *dialog);
            int64_t bgc_steam_overlay_open_url(const char *url);
            int64_t bgc_steam_overlay_open_store(int64_t app_id);
```

`dialog` es `"Friends"`, `"Achievements"`, `"Community"`, `"Players"`, `"Settings"`, `"Stats"` u `"OfficialGameGroup"`. `open_store` muestra la página de la tienda de un juego o DLC. Devuelven 1 si se pidió, 0 sin Steam.

El *overlay* solo aparece cuando Steam arranca el juego con su propio identificador de aplicación; si no, estas llamadas abren el cliente de Steam. En Linux necesita una ventana X11 o XWayland.

```bgd
say(steam_overlay_open("Achievements"));    // 0
```

```c
printf("%d\n", (int)bgc_steam_overlay_open("Achievements"));    // 0
```

## Logros

```
BGDScript   int steam_achievement_unlock(string name)
            int steam_achievement_get(string name)
            int steam_achievement_progress(string name, int current, int max)
            int steam_achievement_clear(string name)
C           int64_t bgc_steam_achievement_unlock(const char *name);
            int64_t bgc_steam_achievement_get(const char *name);
            int64_t bgc_steam_achievement_progress(const char *name, int64_t current, int64_t max);
            int64_t bgc_steam_achievement_clear(const char *name);
```

`name` es el nombre de API configurado en Steamworks. `unlock` y `clear` (para pruebas) guardan al momento. `get` devuelve 1 si está desbloqueado, 0 si está bloqueado y -1 si no se conoce: los logros llegan un momento después de `steam_init`. `progress` solo muestra el aviso «actual de máximo»; no desbloquea.

```bgd
say(steam_achievement_get("ACH_WIN_ONE_GAME"));    // -1
```

```c
printf("%d\n", (int)bgc_steam_achievement_get("ACH_WIN_ONE_GAME"));    // -1
```

## Estadísticas

```
BGDScript   int steam_stat_set_int(string name, int value)
            int steam_stat_get_int(string name)
            int steam_stat_set_float(string name, double value)
            double steam_stat_get_float(string name)
            int steam_stats_store()
C           int64_t bgc_steam_stat_set_int(const char *name, int64_t value);
            int64_t bgc_steam_stat_get_int(const char *name);
            int64_t bgc_steam_stat_set_float(const char *name, double value);
            double bgc_steam_stat_get_float(const char *name);
            int64_t bgc_steam_stats_store(void);
```

Steam guarda las estadísticas enteras en 32 bits: `set_int` devuelve 0 para un valor que no cabe, o para un cambio que Steamworks no permite (bajar una estadística configurada como solo creciente).

Steam las guarda como enteros y *floats* de 32 bits. Los cambios se envían con `steam_stats_store`. Una estadística desconocida se lee como 0.

```bgd
say(steam_stat_set_int("NumGames", 3));    // 0
say(steam_stat_get_int("NumGames"));       // 0
```

```c
printf("%d\n", (int)bgc_steam_stat_set_int("NumGames", 3));    // 0
printf("%d\n", (int)bgc_steam_stat_get_int("NumGames"));       // 0
```

## Eventos

```
BGDScript   int steam_poll_event()
C           int64_t bgc_steam_poll_event(void);
```

Devuelve la siguiente respuesta pendiente, o `STEAM_EVENT_NONE` (BGDScript) / `BGC_STEAM_EVENT_NONE` (C) (0). Llámala en cada *frame* hasta que devuelva 0: esperan a ser leídas hasta 32 respuestas, y las posteriores se pierden. En C los nombres empiezan por `BGC_`.

| Evento (BGDScript) | C | Significado |
|---|---|---|
| `STEAM_EVENT_INVENTORY_OK`, `STEAM_EVENT_INVENTORY_FAIL` | `BGC_STEAM_EVENT_INVENTORY_OK`, `BGC_STEAM_EVENT_INVENTORY_FAIL` | El inventario se leyó, o no |
| `STEAM_EVENT_PRICES_OK`, `STEAM_EVENT_PRICES_FAIL` | `BGC_STEAM_EVENT_PRICES_OK`, `BGC_STEAM_EVENT_PRICES_FAIL` | Los precios llegaron, o no |
| `STEAM_EVENT_PURCHASE_OK` | `BGC_STEAM_EVENT_PURCHASE_OK` | Los objetos comprados están en el inventario |
| `STEAM_EVENT_PURCHASE_CANCEL`, `STEAM_EVENT_PURCHASE_FAIL` | `BGC_STEAM_EVENT_PURCHASE_CANCEL`, `BGC_STEAM_EVENT_PURCHASE_FAIL` | El jugador canceló, o el pedido se rechazó |
| `STEAM_EVENT_CONSUME_OK`, `STEAM_EVENT_CONSUME_FAIL` | `BGC_STEAM_EVENT_CONSUME_OK`, `BGC_STEAM_EVENT_CONSUME_FAIL` | Los objetos se consumieron, o no |

```bgd
say(steam_poll_event() == STEAM_EVENT_NONE);    // 1
```

```c
printf("%d\n", bgc_steam_poll_event() == BGC_STEAM_EVENT_NONE);    // 1
```

## Inventario

```
BGDScript   int steam_inventory_refresh()
            int steam_inventory_count(int item)
            int steam_inventory_consume(int item, int quantity)
C           int64_t bgc_steam_inventory_refresh(void);
            int64_t bgc_steam_inventory_count(int64_t item);
            int64_t bgc_steam_inventory_consume(int64_t item, int64_t quantity);
```

Los objetos usan el Steam Inventory Service, así que no hace falta servidor. `item` es el número de definición del objeto configurado en Steamworks. `refresh` pide el inventario y `count` dice cuántos tenía el jugador en la última respuesta. `consume` gasta algunos, y devuelve 0, sin gastar nada, si no hay suficientes, si aún hay un consumo pendiente o si están repartidos en más de 128 pilas. Cada una devuelve 1 cuando se envía la petición; el resultado llega como [evento](#eventos).

```bgd
say(steam_inventory_refresh());    // 0
say(steam_inventory_count(100));   // 0
```

```c
printf("%d\n", (int)bgc_steam_inventory_refresh());    // 0
printf("%d\n", (int)bgc_steam_inventory_count(100));   // 0
```

## Compras

```
BGDScript   int steam_purchase(int item, int quantity)
            int steam_prices_request()
            string steam_price_get(int item)
            int steam_item_count()
            int steam_item_id(int index)
            string steam_item_property(int item, string property)
C           int64_t bgc_steam_purchase(int64_t item, int64_t quantity);
            int64_t bgc_steam_prices_request(void);
            const char *bgc_steam_price_get(int64_t item);
            int64_t bgc_steam_item_definition_count(void);
            int64_t bgc_steam_item_definition_id(int64_t index);
            const char *bgc_steam_item_definition_property(int64_t item, const char *property);
```

El jugador confirma y paga en el *overlay*. `purchase` necesita un `inventory_refresh` previo respondido con `INVENTORY_OK`, y devuelve 0 en caso contrario. `price_get` da un texto como `"1.99 USD"` después de `PRICES_OK`.

`item_count` e `item_id` recorren los objetos definidos para la aplicación, e `item_property` lee `"name"`, `"description"`, `"type"`, `"price"`, ...

Estas son las compras de Steam. En Android usa las [compras dentro de la aplicación](02-iap.md).

```bgd
say(steam_purchase(100, 1));                      // 0
say("[" + steam_price_get(100) + "]");            // []
say(steam_item_count());                          // 0
```

```c
printf("%d\n", (int)bgc_steam_purchase(100, 1));              // 0
printf("[%s]\n", bgc_steam_price_get(100));                   // []
printf("%d\n", (int)bgc_steam_item_definition_count());       // 0
```

Una tienda, en esquema:

```
steam_inventory_refresh();
steam_prices_request();
...
loop
    switch (steam_poll_event())
        case STEAM_EVENT_INVENTORY_OK, STEAM_EVENT_PURCHASE_OK:
            coins = steam_inventory_count(100);
        end
        case STEAM_EVENT_PRICES_OK:
            price = steam_price_get(100);
        end
    end
    if (key_down(_B)) steam_purchase(100, 1); end
    frame;
end
```

## *Tickets* de sesión

```
BGDScript   int steam_auth_ticket_request(string identity)
            int steam_auth_ticket_status()
            string steam_auth_ticket_get()
            int steam_auth_ticket_cancel()
C           int64_t bgc_steam_auth_ticket_request(const char *identity);
            int64_t bgc_steam_auth_ticket_status(void);
            const char *bgc_steam_auth_ticket_get(void);
            void bgc_steam_auth_ticket_cancel(void);
```

Solo para juegos que comprueban a sus jugadores en su propio servidor. `identity` nombra tu servicio (`""` para ninguno). `status` es 0 sin *ticket*, 1 esperando, 2 listo y -1 fallido; `get` devuelve el *ticket* en hexadecimal cuando está listo. El servidor lo comprueba con `ISteamUserAuth/AuthenticateUserTicket` de la Steam Web API, usando tu clave de editor, que se queda en el servidor. Necesita el SDK 1.57 o posterior.

```bgd
say(steam_auth_ticket_request("my_service"));    // 0
say(steam_auth_ticket_status());                 // 0
```

```c
printf("%d\n", (int)bgc_steam_auth_ticket_request("my_service"));    // 0
printf("%d\n", (int)bgc_steam_auth_ticket_status());                 // 0
```
