/*
 * libbgdcore - Steam (achievements, stats, overlay, user). Desktop only (Linux, Windows, macOS).
 *
 * The Steamworks SDK is not needed to build: libsteam_api is loaded at run time. Put it next to the game
 * (libsteam_api.so, steam_api64.dll, steam_api.dll or libsteam_api.dylib, from the SDK's redistributable_bin).
 * Without it, bgc_steam_init() returns 0 and every other function does nothing.
 */
#ifndef BGDCORE_STEAM_H
#define BGDCORE_STEAM_H

#include <stdint.h>
#include "export.h"

/* purchase and inventory events, read with bgc_steam_poll_event() */
#define BGC_STEAM_EVENT_NONE             0
#define BGC_STEAM_EVENT_PURCHASE_OK      1   /* the items are already in the inventory */
#define BGC_STEAM_EVENT_PURCHASE_CANCEL  2
#define BGC_STEAM_EVENT_PURCHASE_FAIL    3
#define BGC_STEAM_EVENT_INVENTORY_OK     4
#define BGC_STEAM_EVENT_INVENTORY_FAIL   5
#define BGC_STEAM_EVENT_CONSUME_OK       6
#define BGC_STEAM_EVENT_CONSUME_FAIL     7
#define BGC_STEAM_EVENT_PRICES_OK        8
#define BGC_STEAM_EVENT_PRICES_FAIL      9

#ifdef __cplusplus
extern "C" {
#endif

/* 1: the game was not started by Steam, which is now relaunching it: exit at once. Call it before init. */
BGC_API int64_t bgc_steam_restart_if_necessary(int64_t app_id);
/* 1 on success (also if already initialised). Callbacks then run once per frame. */
BGC_API int64_t bgc_steam_init(void);
BGC_API void    bgc_steam_shutdown(void);   /* also done at exit */
BGC_API int64_t bgc_steam_is_ready(void);

BGC_API int64_t     bgc_steam_get_app_id(void);
BGC_API int64_t     bgc_steam_get_user_id(void);
BGC_API const char *bgc_steam_get_user_name(void);
BGC_API const char *bgc_steam_get_language(void);
BGC_API int64_t     bgc_steam_is_subscribed_app(int64_t app_id);
BGC_API int64_t     bgc_steam_is_dlc_installed(int64_t app_id);
BGC_API int64_t     bgc_steam_is_overlay_enabled(void);
BGC_API int64_t     bgc_steam_is_steam_deck(void);
/* dialog: "Friends", "Achievements", "Community", "Players", "Settings", "Stats", "OfficialGameGroup" */
BGC_API int64_t     bgc_steam_overlay_open(const char *dialog);
BGC_API int64_t     bgc_steam_overlay_open_url(const char *url);
BGC_API int64_t     bgc_steam_overlay_open_store(int64_t app_id);   /* store page of a game or DLC */

/* Achievements and stats arrive from Steam a moment after init: until then the getters return -1 / 0. */
BGC_API int64_t bgc_steam_achievement_unlock(const char *name);      /* stores at once */
BGC_API int64_t bgc_steam_achievement_clear(const char *name);       /* for testing; stores at once */
BGC_API int64_t bgc_steam_achievement_get(const char *name);         /* 1 unlocked, 0 locked, -1 unknown */
BGC_API int64_t bgc_steam_achievement_progress(const char *name, int64_t current, int64_t max);
BGC_API int64_t bgc_steam_stat_set_int(const char *name, int64_t value);     /* call stats_store() to upload */
BGC_API int64_t bgc_steam_stat_get_int(const char *name);
BGC_API int64_t bgc_steam_stat_set_float(const char *name, double value);
BGC_API double  bgc_steam_stat_get_float(const char *name);
BGC_API int64_t bgc_steam_stats_store(void);

/* Purchases and items (Steam Inventory Service). item is the item definition number set up in Steamworks.
 * The requests return 1 if sent; the outcome arrives as an event. */
/* Item definitions of the app, as set up in Steamworks. Properties: "name", "description", "type", "price"... */
BGC_API int64_t     bgc_steam_item_definition_count(void);
BGC_API int64_t     bgc_steam_item_definition_id(int64_t index);              /* 0 if out of range */
BGC_API const char *bgc_steam_item_definition_property(int64_t item, const char *property);   /* "" if none */
BGC_API int64_t     bgc_steam_poll_event(void);
BGC_API int64_t     bgc_steam_inventory_refresh(void);
BGC_API int64_t     bgc_steam_inventory_count(int64_t item);    /* as of the last refresh */
BGC_API int64_t     bgc_steam_inventory_consume(int64_t item, int64_t quantity);
BGC_API int64_t     bgc_steam_purchase(int64_t item, int64_t quantity);   /* paid in the overlay; needs a previous inventory refresh */
BGC_API int64_t     bgc_steam_prices_request(void);
BGC_API const char *bgc_steam_price_get(int64_t item);          /* "1.99 USD", "" if unknown */

/* Session ticket, only for games that check their players on their own server (optional). The game requests
 * it, waits until status is 2 and sends the hex string to the server, which verifies it with the Steam Web API
 * (ISteamUserAuth/AuthenticateUserTicket). Needs SDK 1.57 or later. identity names your service ("" for none). */
BGC_API int64_t     bgc_steam_auth_ticket_request(const char *identity);   /* 1: requested */
BGC_API int64_t     bgc_steam_auth_ticket_status(void);   /* 0 none, 1 pending, 2 ready, -1 failed */
BGC_API const char *bgc_steam_auth_ticket_get(void);      /* hex, "" until ready */
BGC_API void        bgc_steam_auth_ticket_cancel(void);

#ifdef __cplusplus
}
#endif

#endif
