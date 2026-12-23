#ifndef __LIBMOD_STEAM_EXPORTS
#define __LIBMOD_STEAM_EXPORTS

#include "bgddl.h"

#if defined(__BGDC__) || !defined(__STATIC__)

#include <bgdcore/steam.h>

DLCONSTANT __bgdexport( libmod_steam, constants_def )[] =
{
    { "STEAM_EVENT_NONE", TYPE_QWORD, BGC_STEAM_EVENT_NONE },
    { "STEAM_EVENT_PURCHASE_OK", TYPE_QWORD, BGC_STEAM_EVENT_PURCHASE_OK },
    { "STEAM_EVENT_PURCHASE_CANCEL", TYPE_QWORD, BGC_STEAM_EVENT_PURCHASE_CANCEL },
    { "STEAM_EVENT_PURCHASE_FAIL", TYPE_QWORD, BGC_STEAM_EVENT_PURCHASE_FAIL },
    { "STEAM_EVENT_INVENTORY_OK", TYPE_QWORD, BGC_STEAM_EVENT_INVENTORY_OK },
    { "STEAM_EVENT_INVENTORY_FAIL", TYPE_QWORD, BGC_STEAM_EVENT_INVENTORY_FAIL },
    { "STEAM_EVENT_CONSUME_OK", TYPE_QWORD, BGC_STEAM_EVENT_CONSUME_OK },
    { "STEAM_EVENT_CONSUME_FAIL", TYPE_QWORD, BGC_STEAM_EVENT_CONSUME_FAIL },
    { "STEAM_EVENT_PRICES_OK", TYPE_QWORD, BGC_STEAM_EVENT_PRICES_OK },
    { "STEAM_EVENT_PRICES_FAIL", TYPE_QWORD, BGC_STEAM_EVENT_PRICES_FAIL },
    { NULL, 0, 0 }
};

#endif

DLSYSFUNCS __bgdexport( libmod_steam, functions_exports )[] = {
    FUNC( "STEAM_RESTART_IF_NECESSARY"  , "I"   , TYPE_INT    , libmod_steam_restart_if_necessary ),
    FUNC( "STEAM_INIT"                  , ""    , TYPE_INT    , libmod_steam_init ),
    FUNC( "STEAM_SHUTDOWN"              , ""    , TYPE_INT    , libmod_steam_shutdown ),
    FUNC( "STEAM_IS_READY"              , ""    , TYPE_INT    , libmod_steam_is_ready ),
    FUNC( "STEAM_GET_APP_ID"            , ""    , TYPE_INT    , libmod_steam_get_app_id ),
    FUNC( "STEAM_GET_USER_ID"           , ""    , TYPE_INT    , libmod_steam_get_user_id ),
    FUNC( "STEAM_GET_USER_NAME"         , ""    , TYPE_STRING , libmod_steam_get_user_name ),
    FUNC( "STEAM_GET_LANGUAGE"          , ""    , TYPE_STRING , libmod_steam_get_language ),
    FUNC( "STEAM_IS_SUBSCRIBED_APP"     , "I"   , TYPE_INT    , libmod_steam_is_subscribed_app ),
    FUNC( "STEAM_IS_DLC_INSTALLED"      , "I"   , TYPE_INT    , libmod_steam_is_dlc_installed ),
    FUNC( "STEAM_IS_OVERLAY_ENABLED"    , ""    , TYPE_INT    , libmod_steam_is_overlay_enabled ),
    FUNC( "STEAM_IS_STEAM_DECK"         , ""    , TYPE_INT    , libmod_steam_is_steam_deck ),
    FUNC( "STEAM_OVERLAY_OPEN"          , "S"   , TYPE_INT    , libmod_steam_overlay_open ),
    FUNC( "STEAM_OVERLAY_OPEN_URL"      , "S"   , TYPE_INT    , libmod_steam_overlay_open_url ),
    FUNC( "STEAM_ACHIEVEMENT_UNLOCK"    , "S"   , TYPE_INT    , libmod_steam_achievement_unlock ),
    FUNC( "STEAM_ACHIEVEMENT_CLEAR"     , "S"   , TYPE_INT    , libmod_steam_achievement_clear ),
    FUNC( "STEAM_ACHIEVEMENT_GET"       , "S"   , TYPE_INT    , libmod_steam_achievement_get ),
    FUNC( "STEAM_ACHIEVEMENT_PROGRESS"  , "SII" , TYPE_INT    , libmod_steam_achievement_progress ),
    FUNC( "STEAM_STAT_SET_INT"          , "SI"  , TYPE_INT    , libmod_steam_stat_set_int ),
    FUNC( "STEAM_STAT_GET_INT"          , "S"   , TYPE_INT    , libmod_steam_stat_get_int ),
    FUNC( "STEAM_STAT_SET_FLOAT"        , "SD"  , TYPE_INT    , libmod_steam_stat_set_float ),
    FUNC( "STEAM_STAT_GET_FLOAT"        , "S"   , TYPE_DOUBLE , libmod_steam_stat_get_float ),
    FUNC( "STEAM_STATS_STORE"           , ""    , TYPE_INT    , libmod_steam_stats_store ),
    FUNC( "STEAM_AUTH_TICKET_REQUEST"   , "S"   , TYPE_INT    , libmod_steam_auth_ticket_request ),
    FUNC( "STEAM_AUTH_TICKET_STATUS"    , ""    , TYPE_INT    , libmod_steam_auth_ticket_status ),
    FUNC( "STEAM_AUTH_TICKET_GET"       , ""    , TYPE_STRING , libmod_steam_auth_ticket_get ),
    FUNC( "STEAM_AUTH_TICKET_CANCEL"    , ""    , TYPE_INT    , libmod_steam_auth_ticket_cancel ),
    FUNC( "STEAM_OVERLAY_OPEN_STORE"    , "I"   , TYPE_INT    , libmod_steam_overlay_open_store ),
    FUNC( "STEAM_POLL_EVENT"            , ""    , TYPE_INT    , libmod_steam_poll_event ),
    FUNC( "STEAM_INVENTORY_REFRESH"     , ""    , TYPE_INT    , libmod_steam_inventory_refresh ),
    FUNC( "STEAM_INVENTORY_COUNT"       , "I"   , TYPE_INT    , libmod_steam_inventory_count ),
    FUNC( "STEAM_INVENTORY_CONSUME"     , "II"  , TYPE_INT    , libmod_steam_inventory_consume ),
    FUNC( "STEAM_PURCHASE"              , "II"  , TYPE_INT    , libmod_steam_purchase ),
    FUNC( "STEAM_PRICES_REQUEST"        , ""    , TYPE_INT    , libmod_steam_prices_request ),
    FUNC( "STEAM_PRICE_GET"             , "I"   , TYPE_STRING , libmod_steam_price_get ),
    FUNC( "STEAM_ITEM_COUNT"            , ""    , TYPE_INT    , libmod_steam_item_definition_count ),
    FUNC( "STEAM_ITEM_ID"               , "I"   , TYPE_INT    , libmod_steam_item_definition_id ),
    FUNC( "STEAM_ITEM_PROPERTY"         , "IS"  , TYPE_STRING , libmod_steam_item_definition_property ),
    FUNC( 0, 0, 0, 0 )
};

#endif
