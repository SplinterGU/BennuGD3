#include "bgddl.h"
BGD_ABI_EXPORT_EXACT
#include "dlvaracc.h"
#include "xstrings.h"

#include <bgdcore/steam.h>

static int64_t new_string( const char * s ) {
    int64_t r = string_new( ( unsigned char * ) s );
    string_use( r );
    return r;
}

#define STR( i ) ( ( const char * ) string_get( params[i] ) )

static int64_t libmod_steam_restart_if_necessary( INSTANCE * my, int64_t * params ) { return bgc_steam_restart_if_necessary( params[0] ); }
static int64_t libmod_steam_init( INSTANCE * my, int64_t * params ) { return bgc_steam_init(); }
static int64_t libmod_steam_shutdown( INSTANCE * my, int64_t * params ) { bgc_steam_shutdown(); return 1; }
static int64_t libmod_steam_is_ready( INSTANCE * my, int64_t * params ) { return bgc_steam_is_ready(); }
static int64_t libmod_steam_get_app_id( INSTANCE * my, int64_t * params ) { return bgc_steam_get_app_id(); }
static int64_t libmod_steam_get_user_id( INSTANCE * my, int64_t * params ) { return bgc_steam_get_user_id(); }
static int64_t libmod_steam_get_user_name( INSTANCE * my, int64_t * params ) { return new_string( bgc_steam_get_user_name() ); }
static int64_t libmod_steam_get_language( INSTANCE * my, int64_t * params ) { return new_string( bgc_steam_get_language() ); }
static int64_t libmod_steam_is_subscribed_app( INSTANCE * my, int64_t * params ) { return bgc_steam_is_subscribed_app( params[0] ); }
static int64_t libmod_steam_is_dlc_installed( INSTANCE * my, int64_t * params ) { return bgc_steam_is_dlc_installed( params[0] ); }
static int64_t libmod_steam_is_overlay_enabled( INSTANCE * my, int64_t * params ) { return bgc_steam_is_overlay_enabled(); }
static int64_t libmod_steam_is_steam_deck( INSTANCE * my, int64_t * params ) { return bgc_steam_is_steam_deck(); }
static int64_t libmod_steam_overlay_open( INSTANCE * my, int64_t * params ) { int64_t r = bgc_steam_overlay_open( STR( 0 ) ); string_discard( params[0] ); return r; }
static int64_t libmod_steam_overlay_open_url( INSTANCE * my, int64_t * params ) { int64_t r = bgc_steam_overlay_open_url( STR( 0 ) ); string_discard( params[0] ); return r; }
static int64_t libmod_steam_achievement_unlock( INSTANCE * my, int64_t * params ) { int64_t r = bgc_steam_achievement_unlock( STR( 0 ) ); string_discard( params[0] ); return r; }
static int64_t libmod_steam_achievement_clear( INSTANCE * my, int64_t * params ) { int64_t r = bgc_steam_achievement_clear( STR( 0 ) ); string_discard( params[0] ); return r; }
static int64_t libmod_steam_achievement_get( INSTANCE * my, int64_t * params ) { int64_t r = bgc_steam_achievement_get( STR( 0 ) ); string_discard( params[0] ); return r; }
static int64_t libmod_steam_achievement_progress( INSTANCE * my, int64_t * params ) { int64_t r = bgc_steam_achievement_progress( STR( 0 ), params[1], params[2] ); string_discard( params[0] ); return r; }
static int64_t libmod_steam_stat_set_int( INSTANCE * my, int64_t * params ) { int64_t r = bgc_steam_stat_set_int( STR( 0 ), params[1] ); string_discard( params[0] ); return r; }
static int64_t libmod_steam_stat_get_int( INSTANCE * my, int64_t * params ) { int64_t r = bgc_steam_stat_get_int( STR( 0 ) ); string_discard( params[0] ); return r; }
static int64_t libmod_steam_stat_set_float( INSTANCE * my, int64_t * params ) { int64_t r = bgc_steam_stat_set_float( STR( 0 ), *( double * ) &params[1] ); string_discard( params[0] ); return r; }
static int64_t libmod_steam_stat_get_float( INSTANCE * my, int64_t * params ) { double r = bgc_steam_stat_get_float( STR( 0 ) ); string_discard( params[0] ); return *( int64_t * ) &r; }
static int64_t libmod_steam_auth_ticket_request( INSTANCE * my, int64_t * params ) { int64_t r = bgc_steam_auth_ticket_request( STR( 0 ) ); string_discard( params[0] ); return r; }
static int64_t libmod_steam_auth_ticket_status( INSTANCE * my, int64_t * params ) { return bgc_steam_auth_ticket_status(); }
static int64_t libmod_steam_auth_ticket_get( INSTANCE * my, int64_t * params ) { return new_string( bgc_steam_auth_ticket_get() ); }
static int64_t libmod_steam_auth_ticket_cancel( INSTANCE * my, int64_t * params ) { bgc_steam_auth_ticket_cancel(); return 1; }
static int64_t libmod_steam_overlay_open_store( INSTANCE * my, int64_t * params ) { return bgc_steam_overlay_open_store( params[0] ); }
static int64_t libmod_steam_poll_event( INSTANCE * my, int64_t * params ) { return bgc_steam_poll_event(); }
static int64_t libmod_steam_inventory_refresh( INSTANCE * my, int64_t * params ) { return bgc_steam_inventory_refresh(); }
static int64_t libmod_steam_inventory_count( INSTANCE * my, int64_t * params ) { return bgc_steam_inventory_count( params[0] ); }
static int64_t libmod_steam_inventory_consume( INSTANCE * my, int64_t * params ) { return bgc_steam_inventory_consume( params[0], params[1] ); }
static int64_t libmod_steam_purchase( INSTANCE * my, int64_t * params ) { return bgc_steam_purchase( params[0], params[1] ); }
static int64_t libmod_steam_prices_request( INSTANCE * my, int64_t * params ) { return bgc_steam_prices_request(); }
static int64_t libmod_steam_price_get( INSTANCE * my, int64_t * params ) { return new_string( bgc_steam_price_get( params[0] ) ); }
static int64_t libmod_steam_item_definition_count( INSTANCE * my, int64_t * params ) { return bgc_steam_item_definition_count(); }
static int64_t libmod_steam_item_definition_id( INSTANCE * my, int64_t * params ) { return bgc_steam_item_definition_id( params[0] ); }
static int64_t libmod_steam_item_definition_property( INSTANCE * my, int64_t * params ) { int64_t r = new_string( bgc_steam_item_definition_property( params[0], STR( 1 ) ) ); string_discard( params[1] ); return r; }
static int64_t libmod_steam_stats_store( INSTANCE * my, int64_t * params ) { return bgc_steam_stats_store(); }

#include "libmod_steam_exports.h"

void __bgdexport( libmod_steam, module_initialize )() {}
void __bgdexport( libmod_steam, module_finalize )() { bgc_steam_shutdown(); }
