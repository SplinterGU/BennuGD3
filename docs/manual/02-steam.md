# 2. Reference: Steam

Achievements, stats, overlay, purchases and user data through Steam. In BGDScript they come from `libmod_steam`; in C they are in `<bgdcore/steam.h>`. Linux, Windows and macOS; on other platforms the functions exist and do nothing.

| Function | What it does |
|---|---|
| [`steam_init`, `steam_shutdown`, ...](#start-and-end) | Start and end |
| [`steam_get_user_name`, ...](#user-and-application) | Who is playing, and on what |
| [`steam_overlay_open`, ...](#overlay) | The Steam overlay |
| [`steam_achievement_unlock`, ...](#achievements) | Achievements |
| [`steam_stat_set_int`, ...](#stats) | Stats |
| [`steam_poll_event`](#events) | Outcome of the requests |
| [`steam_inventory_refresh`, ...](#inventory) | What the player owns |
| [`steam_purchase`, `steam_price_get`, ...](#purchases) | Items for sale |
| [`steam_auth_ticket_request`, ...](#session-tickets) | Identify the player on your server |

## Common concepts

The Steamworks SDK is not needed to build. Valve's library is loaded when the game runs: put it next to the game, or next to `bgd3i`.

| Platform | File in the SDK's `redistributable_bin` |
|---|---|
| Linux | `linux64/libsteam_api.so` |
| Windows 64 / 32 | `win64/steam_api64.dll` / `steam_api.dll` |
| macOS | `osx/libsteam_api.dylib` |

When packaging, set `STEAMWORKS_SDK` to the SDK's `sdk` folder and `bgd3c -t <platform>` copies the library into the package.

The Steam client must be running. While developing, a `steam_appid.txt` file with your application ID in the current directory lets the game start without being launched by Steam; do not ship it.

**Without the library or without Steam**, `steam_init` returns 0 and every other function does nothing: a game needs no special code to run outside Steam. The examples of this page show the values in that case.

Requests are answered later. Steam's answers are processed once per frame, so the program must keep running `frame`. In C, call `bgc_platform_pump` and run the frame hooks through the dispatcher (`bgc_run`), or draw frames with the graphics functions.

In C the names are those of BGDScript with `bgc_` in front, except `bgc_steam_item_definition_count`, `bgc_steam_item_definition_id` and `bgc_steam_item_definition_property`. Functions that return a string return `""` when there is nothing.

Anyone can replace Valve's library, so what these functions answer can be forged: validate anything of value on a server.

## Example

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
    say("game goes on");                      // game goes on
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
    puts("game goes on");                     // game goes on
    return 0;
}
```

## Start and end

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

`steam_restart_if_necessary` goes first: if it returns 1, the game was not started by Steam, which is now starting it again, and the program must end at once. `steam_init` returns 1 on success, also if it was already done. Steam is closed when the program ends; `steam_shutdown` closes it earlier.

```bgd
say(steam_init() + " " + steam_is_ready());    // 0 0
```

```c
printf("%d %d\n", (int)bgc_steam_init(), (int)bgc_steam_is_ready());    // 0 0
```

## User and application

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

`user_id` is the 64-bit Steam ID and `language` the one chosen for the game (`"english"`, `"spanish"`, ...).

```bgd
say(steam_get_app_id() + " [" + steam_get_user_name() + "]");    // 0 []
say(steam_is_dlc_installed(1234));                               // 0
```

```c
printf("%d [%s]\n", (int)bgc_steam_get_app_id(), bgc_steam_get_user_name());    // 0 []
printf("%d\n", (int)bgc_steam_is_dlc_installed(1234));                          // 0
```

## Overlay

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

`dialog` is `"Friends"`, `"Achievements"`, `"Community"`, `"Players"`, `"Settings"`, `"Stats"` or `"OfficialGameGroup"`. `open_store` shows the store page of a game or DLC. Return 1 if asked, 0 without Steam.

The overlay only appears when Steam starts the game with its own application ID; otherwise these calls open the Steam client. On Linux it needs an X11 or XWayland window.

```bgd
say(steam_overlay_open("Achievements"));    // 0
```

```c
printf("%d\n", (int)bgc_steam_overlay_open("Achievements"));    // 0
```

## Achievements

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

`name` is the API name set in Steamworks. `unlock` and `clear` (for testing) save at once. `get` returns 1 if unlocked, 0 if locked and -1 if it is not known: the achievements arrive a moment after `steam_init`. `progress` only shows the notice "current of max"; it does not unlock.

```bgd
say(steam_achievement_get("ACH_WIN_ONE_GAME"));    // -1
```

```c
printf("%d\n", (int)bgc_steam_achievement_get("ACH_WIN_ONE_GAME"));    // -1
```

## Stats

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

Steam keeps integer stats in 32 bits: `set_int` returns 0 for a value that does not fit, or for a change that Steamworks does not allow (lowering a stat set as increment only).

Steam keeps them as 32-bit integers and floats. The changes are sent with `steam_stats_store`. A stat that is not known reads 0.

```bgd
say(steam_stat_set_int("NumGames", 3));    // 0
say(steam_stat_get_int("NumGames"));       // 0
```

```c
printf("%d\n", (int)bgc_steam_stat_set_int("NumGames", 3));    // 0
printf("%d\n", (int)bgc_steam_stat_get_int("NumGames"));       // 0
```

## Events

```
BGDScript   int steam_poll_event()
C           int64_t bgc_steam_poll_event(void);
```

Returns the next pending answer, or `STEAM_EVENT_NONE` (BGDScript) / `BGC_STEAM_EVENT_NONE` (C) (0). Call it every frame until it returns 0: up to 32 answers wait to be read, and later ones are lost. In C the names begin with `BGC_`.

| Event (BGDScript) | C | Meaning |
|---|---|---|
| `STEAM_EVENT_INVENTORY_OK`, `STEAM_EVENT_INVENTORY_FAIL` | `BGC_STEAM_EVENT_INVENTORY_OK`, `BGC_STEAM_EVENT_INVENTORY_FAIL` | The inventory was read, or not |
| `STEAM_EVENT_PRICES_OK`, `STEAM_EVENT_PRICES_FAIL` | `BGC_STEAM_EVENT_PRICES_OK`, `BGC_STEAM_EVENT_PRICES_FAIL` | The prices arrived, or not |
| `STEAM_EVENT_PURCHASE_OK` | `BGC_STEAM_EVENT_PURCHASE_OK` | The items bought are in the inventory |
| `STEAM_EVENT_PURCHASE_CANCEL`, `STEAM_EVENT_PURCHASE_FAIL` | `BGC_STEAM_EVENT_PURCHASE_CANCEL`, `BGC_STEAM_EVENT_PURCHASE_FAIL` | The player cancelled, or the order was refused |
| `STEAM_EVENT_CONSUME_OK`, `STEAM_EVENT_CONSUME_FAIL` | `BGC_STEAM_EVENT_CONSUME_OK`, `BGC_STEAM_EVENT_CONSUME_FAIL` | The items were consumed, or not |

```bgd
say(steam_poll_event() == STEAM_EVENT_NONE);    // 1
```

```c
printf("%d\n", bgc_steam_poll_event() == BGC_STEAM_EVENT_NONE);    // 1
```

## Inventory

```
BGDScript   int steam_inventory_refresh()
            int steam_inventory_count(int item)
            int steam_inventory_consume(int item, int quantity)
C           int64_t bgc_steam_inventory_refresh(void);
            int64_t bgc_steam_inventory_count(int64_t item);
            int64_t bgc_steam_inventory_consume(int64_t item, int64_t quantity);
```

Items use the Steam Inventory Service, so no server is needed. `item` is the item definition number set up in Steamworks. `refresh` asks for the inventory and `count` says how many the player had at the last answer. `consume` spends some, and returns 0, spending nothing, if there are not enough, a consume is still pending or they are spread over more than 128 stacks. Each returns 1 when the request is sent; the outcome arrives as an [event](#events).

```bgd
say(steam_inventory_refresh());    // 0
say(steam_inventory_count(100));   // 0
```

```c
printf("%d\n", (int)bgc_steam_inventory_refresh());    // 0
printf("%d\n", (int)bgc_steam_inventory_count(100));   // 0
```

## Purchases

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

The player confirms and pays in the overlay. `purchase` needs a previous `inventory_refresh` answered with `INVENTORY_OK`, and returns 0 otherwise. `price_get` gives a text such as `"1.99 USD"` after `PRICES_OK`.

`item_count` and `item_id` list the items defined for the application, and `item_property` reads `"name"`, `"description"`, `"type"`, `"price"`, ...

These are the purchases of Steam. On Android use [in-app purchases](02-iap.md).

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

A shop, in outline:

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

## Session tickets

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

Only for games that check their players on their own server. `identity` names your service (`""` for none). `status` is 0 with no ticket, 1 waiting, 2 ready and -1 failed; `get` returns the ticket in hexadecimal when it is ready. The server checks it with `ISteamUserAuth/AuthenticateUserTicket` of the Steam Web API, using your publisher key, which stays on the server. It needs SDK 1.57 or later.

```bgd
say(steam_auth_ticket_request("my_service"));    // 0
say(steam_auth_ticket_status());                 // 0
```

```c
printf("%d\n", (int)bgc_steam_auth_ticket_request("my_service"));    // 0
printf("%d\n", (int)bgc_steam_auth_ticket_status());                 // 0
```
