// every steam function without a Steam client: same output in bgdi and native.
// If a client answers, the test stops before touching achievements, stats or purchases.
import "libmod_steam";
import "libmod_misc";

process main()
begin
    if (steam_init()) say("a Steam client answered: not tested"); steam_shutdown(); return; end
    say("state " + steam_is_ready() + " " + steam_get_app_id() + " " + steam_get_user_id() + " [" + steam_get_user_name() + "][" + steam_get_language() + "]");
    say("apps " + steam_is_subscribed_app(480) + " " + steam_is_dlc_installed(480) + " restart " + steam_restart_if_necessary(480));
    say("overlay " + steam_is_overlay_enabled() + " " + steam_is_steam_deck() + " " + steam_overlay_open("friends") + " " + steam_overlay_open_url("x") + " " + steam_overlay_open_store(480));
    say("achievement " + steam_achievement_unlock("a") + " " + steam_achievement_clear("a") + " " + steam_achievement_get("a") + " " + steam_achievement_progress("a", 1, 2));
    say("stats " + steam_stat_set_int("s", 1) + " " + steam_stat_get_int("s") + " " + steam_stat_set_float("f", 1.5) + " " + steam_stat_get_float("f") + " " + steam_stats_store());
    say("ticket " + steam_auth_ticket_request("x") + " " + steam_auth_ticket_status() + " [" + steam_auth_ticket_get() + "] " + steam_auth_ticket_cancel());
    say("inventory " + steam_poll_event() + " " + steam_inventory_refresh() + " " + steam_inventory_count(1) + " " + steam_inventory_consume(1, 1) + " " + steam_purchase(1, 1));
    say("prices " + steam_prices_request() + " [" + steam_price_get(1) + "]");
    say("items " + steam_item_count() + " " + steam_item_id(0) + " [" + steam_item_property(1, "name") + "]");
    say("shutdown " + steam_shutdown());
    say("fin");
end
