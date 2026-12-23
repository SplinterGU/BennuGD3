# Steam

`libmod_steam` gives achievements, stats, overlay, user data and session tickets on Linux, Windows and macOS.
On other platforms the functions exist and do nothing. It works with `bgd3i` and in native builds, where the
code is part of the engine; the only external file is Valve's `libsteam_api`.

## Setup

The Steamworks SDK is not needed to build BGD3 and is not part of it. Download it from the Steamworks partner
site and use the library in `redistributable_bin`:

| Platform | File |
|---|---|
| Linux | `linux64/libsteam_api.so` |
| Windows 64 / 32 | `win64/steam_api64.dll` / `steam_api.dll` |
| macOS | `osx/libsteam_api.dylib` |

- Packaging: set `STEAMWORKS_SDK` to the SDK's `sdk` folder and `bgd3c -t <platform>` copies the library into the package.
- With `bgd3i`: put the library next to `bgd3i`.
- While developing, a `steam_appid.txt` file with your app ID in the current directory lets the game start
  without being launched by Steam. Do not ship it. The Steam client must be running.

The overlay (Shift+Tab, achievement toasts and `steam_overlay_open*`) only works when Steam starts the game with its
own app ID. A game started by hand, or added to the library as a non-Steam game, gets no overlay, and the calls
open the Steam client instead. The test app 480 (Spacewar) works on Linux once Steam Play (Proton) is enabled for it.
On Linux the overlay needs an X11 or XWayland window.

## Use

```
import "libmod_steam";

process main()
begin
    if (steam_restart_if_necessary(480)) return; end
    if (!steam_init()) say("Steam not available"); end
    ...
    steam_achievement_unlock("ACH_WIN_ONE_GAME");
end
```

Callbacks run once per frame. The full list of functions is in `bgdcore/include/bgdcore/steam.h`
(`bgc_steam_x` is `steam_x` in BennuGD).

## DLC

`steam_overlay_open_store(dlc_app_id)` shows its store page and `steam_is_dlc_installed(dlc_app_id)` tells whether
the player has it.

## Purchases and items

They use the Steam Inventory Service, so no server is needed. Define the items and their prices in Steamworks;
`item` is the item definition number. Purchases are confirmed by the player in the overlay. Call
`steam_poll_event()` every frame:

```
steam_inventory_refresh();                 // what the player owns
steam_prices_request();
...
steam_purchase(100, 1);
...
switch (steam_poll_event())
    case STEAM_EVENT_PURCHASE_OK, STEAM_EVENT_INVENTORY_OK:
        coins = steam_inventory_count(100);
    end
    case STEAM_EVENT_PRICES_OK:
        price = steam_price_get(100);      // "1.99 USD"
    end
end
steam_inventory_consume(100, 1);           // CONSUME_OK or CONSUME_FAIL
```

`steam_item_count()`, `steam_item_id(index)` and `steam_item_property(item, "name")` list the items defined for the
app ("name", "description", "type", "price"...).

On Android, purchases are made with `libmod_iap`; the two are independent.

## Session tickets (optional)

Only for games that check their players on their own server:

```
steam_auth_ticket_request("my_service");
while (steam_auth_ticket_status() == 1) frame; end
if (steam_auth_ticket_status() == 2)
    // send steam_auth_ticket_get() to your server
end
```

The server verifies the hex string with `ISteamUserAuth/AuthenticateUserTicket` of the Steam Web API, using
your publisher key. That key stays on the server.

## Security

`libsteam_api` is a separate file that anyone can replace, as in every Steam game, so answers such as
`steam_is_subscribed_app` or `steam_is_dlc_installed` can be forged. Do not ship content that has not been
bought, and validate anything of value on a server.
