/*
 * libbgdcore - Steam, through the flat C API of libsteam_api loaded at run time (see bgdcore/steam.h).
 */
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <bgdcore/config.h>
#include <bgdcore/steam.h>

#if defined(BGC_WITH_SDL2) && (defined(_WIN32) || (defined(__linux__) && !defined(__ANDROID__) && !defined(__SWITCH__)) || (defined(__APPLE__) && defined(__MACH__)))

#include <SDL.h>
#include <bgdcore/instance.h>

#if defined(_WIN64)
#define STEAM_LIB "steam_api64.dll"
#elif defined(_WIN32)
#define STEAM_LIB "steam_api.dll"
#elif defined(__APPLE__)
#define STEAM_LIB "libsteam_api.dylib"
#else
#define STEAM_LIB "libsteam_api.so"
#endif

/* interfaces are opaque; the accessors are versioned: the newest known one that exists is used */
#define FUNCTIONS(X) \
    X(void, SteamAPI_Shutdown, (void)) \
    X(int32_t, SteamAPI_GetHSteamPipe, (void)) \
    X(void, SteamAPI_ManualDispatch_Init, (void)) \
    X(void, SteamAPI_ManualDispatch_RunFrame, (int32_t)) \
    X(bool, SteamAPI_ManualDispatch_GetNextCallback, (int32_t, void *)) \
    X(void, SteamAPI_ManualDispatch_FreeLastCallback, (int32_t)) \
    X(bool, SteamAPI_RestartAppIfNecessary, (uint32_t)) \
    X(bool, SteamAPI_ISteamUser_BLoggedOn, (void *)) \
    X(uint64_t, SteamAPI_ISteamUser_GetSteamID, (void *)) \
    X(const char *, SteamAPI_ISteamFriends_GetPersonaName, (void *)) \
    X(void, SteamAPI_ISteamFriends_ActivateGameOverlay, (void *, const char *)) \
    X(void, SteamAPI_ISteamFriends_ActivateGameOverlayToWebPage, (void *, const char *, int)) \
    X(void, SteamAPI_ISteamFriends_ActivateGameOverlayToStore, (void *, uint32_t, int)) \
    X(uint32_t, SteamAPI_ISteamUtils_GetAppID, (void *)) \
    X(bool, SteamAPI_ISteamUtils_IsOverlayEnabled, (void *)) \
    X(bool, SteamAPI_ISteamUtils_IsSteamRunningOnSteamDeck, (void *)) \
    X(const char *, SteamAPI_ISteamApps_GetCurrentGameLanguage, (void *)) \
    X(bool, SteamAPI_ISteamApps_BIsSubscribedApp, (void *, uint32_t)) \
    X(bool, SteamAPI_ISteamApps_BIsDlcInstalled, (void *, uint32_t)) \
    X(bool, SteamAPI_ISteamUserStats_GetAchievement, (void *, const char *, bool *)) \
    X(bool, SteamAPI_ISteamUserStats_SetAchievement, (void *, const char *)) \
    X(bool, SteamAPI_ISteamUserStats_ClearAchievement, (void *, const char *)) \
    X(bool, SteamAPI_ISteamUserStats_IndicateAchievementProgress, (void *, const char *, uint32_t, uint32_t)) \
    X(bool, SteamAPI_ISteamUserStats_SetStatInt32, (void *, const char *, int32_t)) \
    X(bool, SteamAPI_ISteamUserStats_GetStatInt32, (void *, const char *, int32_t *)) \
    X(bool, SteamAPI_ISteamUserStats_SetStatFloat, (void *, const char *, float)) \
    X(bool, SteamAPI_ISteamUserStats_GetStatFloat, (void *, const char *, float *)) \
    X(bool, SteamAPI_ISteamUserStats_StoreStats, (void *)) \
    X(bool, SteamAPI_ManualDispatch_GetAPICallResult, (int32_t, uint64_t, void *, int, int, bool *)) \
    X(bool, SteamAPI_ISteamInventory_LoadItemDefinitions, (void *)) \
    X(bool, SteamAPI_ISteamInventory_GetItemDefinitionIDs, (void *, int32_t *, uint32_t *)) \
    X(bool, SteamAPI_ISteamInventory_GetItemDefinitionProperty, (void *, int32_t, const char *, char *, uint32_t *)) \
    X(bool, SteamAPI_ISteamInventory_GetAllItems, (void *, int32_t *)) \
    X(int, SteamAPI_ISteamInventory_GetResultStatus, (void *, int32_t)) \
    X(bool, SteamAPI_ISteamInventory_GetResultItems, (void *, int32_t, void *, uint32_t *)) \
    X(void, SteamAPI_ISteamInventory_DestroyResult, (void *, int32_t)) \
    X(bool, SteamAPI_ISteamInventory_ConsumeItem, (void *, int32_t *, uint64_t, uint32_t)) \
    X(uint64_t, SteamAPI_ISteamInventory_StartPurchase, (void *, const int32_t *, const uint32_t *, uint32_t)) \
    X(uint64_t, SteamAPI_ISteamInventory_RequestPrices, (void *)) \
    X(bool, SteamAPI_ISteamInventory_GetItemPrice, (void *, int32_t, uint64_t *, uint64_t *))

#define DECLARE(r, n, a) static r (*p_##n) a;
FUNCTIONS(DECLARE)

static void *lib, *s_user, *s_friends, *s_utils, *s_apps, *s_stats, *s_inventory;
static int ready;

/* the SDK's CallbackMsg_t and GetTicketForWebApiResponse_t */
typedef struct { int32_t user; int32_t id; uint8_t *param; int32_t size; } CallbackMsg;
typedef struct { uint32_t handle; int32_t result; int32_t size; uint8_t data[2560]; } TicketResponse;
#define TICKET_CALLBACK 168
#define MICROTXN_CALLBACK 152
#define CALL_COMPLETED_CALLBACK 703
#define RESULT_READY_CALLBACK 4700
#define RESULT_OK 1

/* the SDK packs callback structures to 8 bytes on Windows and to 4 elsewhere */
#ifdef _WIN32
#pragma pack(push, 8)
#else
#pragma pack(push, 4)
#endif
typedef struct { uint32_t app; uint64_t order; uint8_t authorized; } MicroTxnResponse;
typedef struct { uint64_t call; int32_t id; uint32_t size; } CallCompleted;
typedef struct { int32_t handle; int32_t result; } ResultReady;
typedef struct { int32_t result; uint64_t order; uint64_t transaction; } PurchaseStarted;
typedef struct { int32_t result; char currency[4]; } PricesResult;
typedef struct { uint64_t id; int32_t definition; uint16_t quantity; uint16_t flags; } ItemDetails;
#pragma pack(pop)

#define MAX_STACKS 128
static int events[32], event_first, event_count;
static ItemDetails *items;
static uint32_t item_count;
static int32_t refresh_result = -1, delivery_result = -1;
static struct { int32_t result; uint64_t id; uint32_t quantity; } consuming[MAX_STACKS];
static int consuming_left, consume_failed;
static uint64_t purchase_call, purchase_order, prices_call;
/* purchase_state: 0 idle, 1 waiting for Steam to accept the order, 2 waiting for the payment, 3 checking the inventory */
static int purchase_state, inventory_known;
static int64_t purchase_item, purchase_quantity, purchase_baseline;
static char currency[4];
static int32_t *definitions;
static uint32_t definition_count;

static void push_event(int event) {
    if (event_count == 32) return;
    events[(event_first + event_count++) % 32] = event;
}

static int read_items(int32_t result) {
    uint32_t n = 0;
    if (p_SteamAPI_ISteamInventory_GetResultStatus(s_inventory, result) != RESULT_OK) return 0;
    if (!p_SteamAPI_ISteamInventory_GetResultItems(s_inventory, result, NULL, &n)) return 0;
    ItemDetails *list = n ? malloc(n * sizeof(*list)) : NULL;
    if (n && (!list || !p_SteamAPI_ISteamInventory_GetResultItems(s_inventory, result, list, &n))) { free(list); return 0; }
    free(items);
    items = list;
    item_count = n;
    inventory_known = 1;
    return 1;
}

static void result_ready(const ResultReady *r) {
    int i;
    if (r->handle == refresh_result) {
        refresh_result = -1;
        push_event(read_items(r->handle) ? BGC_STEAM_EVENT_INVENTORY_OK : BGC_STEAM_EVENT_INVENTORY_FAIL);
    } else if (r->handle == delivery_result) {
        /* Steam also sends inventory results nobody asked for: the purchase counts only if the items are really there */
        delivery_result = -1;
        if (read_items(r->handle) && bgc_steam_inventory_count(purchase_item) >= purchase_baseline + purchase_quantity) {
            purchase_state = 0;
            push_event(BGC_STEAM_EVENT_PURCHASE_OK);
        } else purchase_state = 2;
    } else {
        for (i = 0; i < MAX_STACKS && !(consuming[i].quantity && consuming[i].result == r->handle); i++);
        if (i < MAX_STACKS) {
            if (r->result != RESULT_OK) consume_failed = 1;
            else for (uint32_t k = 0; k < item_count; k++)
                if (items[k].id == consuming[i].id)
                    items[k].quantity -= items[k].quantity < consuming[i].quantity ? items[k].quantity : consuming[i].quantity;
            consuming[i].quantity = 0;
            if (!--consuming_left) push_event(consume_failed ? BGC_STEAM_EVENT_CONSUME_FAIL : BGC_STEAM_EVENT_CONSUME_OK);
        } else if (purchase_state == 2 && r->result == RESULT_OK && delivery_result < 0) {
            /* a result nobody asked for while the payment is open: read the whole inventory to see whether it changed */
            purchase_state = 3;
            if (!p_SteamAPI_ISteamInventory_GetAllItems(s_inventory, &delivery_result)) {
                delivery_result = -1;
                purchase_state = 2;
            }
        }
    }
    p_SteamAPI_ISteamInventory_DestroyResult(s_inventory, r->handle);
}

static void call_completed(int32_t pipe, const CallCompleted *c) {
    union { PurchaseStarted purchase; PricesResult prices; } data;
    bool failed = false;
    if (!c->call || (c->call != purchase_call && c->call != prices_call) || c->size > sizeof(data)) return;
    if (!p_SteamAPI_ManualDispatch_GetAPICallResult(pipe, c->call, &data, (int)c->size, c->id, &failed)) failed = true;
    if (c->call == purchase_call) {
        purchase_call = 0;
        if (failed || data.purchase.result != RESULT_OK) { purchase_state = 0; push_event(BGC_STEAM_EVENT_PURCHASE_FAIL); }
        else { purchase_order = data.purchase.order; purchase_state = 2; }
    } else {
        prices_call = 0;
        if (!failed && data.prices.result == RESULT_OK) {
            memcpy(currency, data.prices.currency, 3);
            push_event(BGC_STEAM_EVENT_PRICES_OK);
        } else push_event(BGC_STEAM_EVENT_PRICES_FAIL);
    }
}

static void reset_store(void) {
    free(items);
    items = NULL;
    item_count = 0;
    event_count = 0;
    refresh_result = delivery_result = -1;
    memset(consuming, 0, sizeof(consuming));
    consuming_left = purchase_state = inventory_known = 0;
    purchase_call = purchase_order = prices_call = 0;
    currency[0] = 0;
}

static uint32_t ticket_handle;
static int ticket_status;
static char ticket_hex[2 * 2560 + 1];

static void ticket_received(const TicketResponse *r) {
    if (ticket_status != 1 || r->handle != ticket_handle) return;
    if (r->result != 1 /* k_EResultOK */ || r->size <= 0 || r->size > (int)sizeof(r->data)) { ticket_status = -1; return; }
    for (int i = 0; i < r->size; i++) snprintf(ticket_hex + 2 * i, 3, "%02x", r->data[i]);
    ticket_status = 2;
}

static int load_library(void) {
    if (lib) return 1;
    char *base = SDL_GetBasePath();
    if (base) {
        char path[4096];
        snprintf(path, sizeof(path), "%s%s", base, STEAM_LIB);
        lib = SDL_LoadObject(path);
        SDL_free(base);
    }
    if (!lib) lib = SDL_LoadObject(STEAM_LIB);
    if (!lib) return 0;
#define LOAD(r, n, a) *(void **)&p_##n = SDL_LoadFunction(lib, #n); \
    if (!p_##n) { fprintf(stderr, "steam: %s lacks %s\n", STEAM_LIB, #n); SDL_UnloadObject(lib); lib = NULL; return 0; }
    FUNCTIONS(LOAD)
    return 1;
}

static void *interface_of(const char *prefix, int newest, int oldest) {
    for (int v = newest; v >= oldest; v--) {
        char name[64];
        void *(*accessor)(void);
        snprintf(name, sizeof(name), "%s%03d", prefix, v);
        *(void **)&accessor = SDL_LoadFunction(lib, name);
        if (accessor) return accessor();
    }
    return NULL;
}

static void run_callbacks(void *userdata) {
    (void)userdata;
    if (!ready) return;
    int32_t pipe = p_SteamAPI_GetHSteamPipe();
    CallbackMsg msg;
    p_SteamAPI_ManualDispatch_RunFrame(pipe);
    while (p_SteamAPI_ManualDispatch_GetNextCallback(pipe, &msg)) {
        switch (msg.id) {
        case TICKET_CALLBACK: ticket_received((const TicketResponse *)msg.param); break;
        case CALL_COMPLETED_CALLBACK: call_completed(pipe, (const CallCompleted *)msg.param); break;
        case RESULT_READY_CALLBACK: if (s_inventory) result_ready((const ResultReady *)msg.param); break;
        case MICROTXN_CALLBACK: {
            const MicroTxnResponse *r = (const MicroTxnResponse *)msg.param;
            if (purchase_state >= 2 && r->order == purchase_order && !r->authorized) {
                purchase_state = 0;
                push_event(BGC_STEAM_EVENT_PURCHASE_CANCEL);
            }
            break;
        }
        }
        p_SteamAPI_ManualDispatch_FreeLastCallback(pipe);
    }
}

int64_t bgc_steam_restart_if_necessary(int64_t app_id) {
    return load_library() && p_SteamAPI_RestartAppIfNecessary((uint32_t)app_id);
}

int64_t bgc_steam_init(void) {
    if (ready) return 1;
    if (!load_library()) return 0;

    /* SDK 1.58 and later export InitFlat (0 = ok); older ones export Init */
    int (*init_flat)(char *);
    bool (*init_old)(void);
    char error[1024] = "";
    *(void **)&init_flat = SDL_LoadFunction(lib, "SteamAPI_InitFlat");
    *(void **)&init_old = SDL_LoadFunction(lib, "SteamAPI_Init");
    if (init_flat ? init_flat(error) != 0 : !(init_old && init_old())) {
        fprintf(stderr, "steam: init failed (is the Steam client running?) %s\n", error);
        return 0;
    }
    s_user    = interface_of("SteamAPI_SteamUser_v", 30, 20);
    s_friends = interface_of("SteamAPI_SteamFriends_v", 25, 17);
    s_utils   = interface_of("SteamAPI_SteamUtils_v", 15, 10);
    s_apps    = interface_of("SteamAPI_SteamApps_v", 12, 8);
    s_stats   = interface_of("SteamAPI_SteamUserStats_v", 20, 12);
    if (!s_user || !s_friends || !s_utils || !s_apps || !s_stats) {
        fprintf(stderr, "steam: unsupported %s version\n", STEAM_LIB);
        p_SteamAPI_Shutdown();
        return 0;
    }
    s_inventory = interface_of("SteamAPI_SteamInventory_v", 10, 3);
    p_SteamAPI_ManualDispatch_Init();
    if (s_inventory) p_SteamAPI_ISteamInventory_LoadItemDefinitions(s_inventory);
    ready = 1;

    /* needed before SDK 1.61, which no longer has it */
    bool (*request_stats)(void *);
    *(void **)&request_stats = SDL_LoadFunction(lib, "SteamAPI_ISteamUserStats_RequestCurrentStats");
    if (request_stats) request_stats(s_stats);

    static int registered;
    if (!registered) {
        registered = 1;
        atexit(bgc_steam_shutdown);
    }
    bgc_frame_hook_remove(run_callbacks, NULL);
    bgc_frame_hook_add(0, run_callbacks, NULL);
    return 1;
}

void bgc_steam_shutdown(void) {
    if (!ready) return;
    ready = 0;
    ticket_status = 0;
    ticket_hex[0] = 0;
    reset_store();
    free(definitions);
    definitions = NULL;
    definition_count = 0;
    p_SteamAPI_Shutdown();
}

int64_t bgc_steam_is_ready(void) { return ready; }

int64_t bgc_steam_get_app_id(void) { return ready ? p_SteamAPI_ISteamUtils_GetAppID(s_utils) : 0; }
int64_t bgc_steam_get_user_id(void) { return ready ? (int64_t)p_SteamAPI_ISteamUser_GetSteamID(s_user) : 0; }
const char *bgc_steam_get_user_name(void) { return ready ? p_SteamAPI_ISteamFriends_GetPersonaName(s_friends) : ""; }
const char *bgc_steam_get_language(void) { return ready ? p_SteamAPI_ISteamApps_GetCurrentGameLanguage(s_apps) : ""; }
int64_t bgc_steam_is_subscribed_app(int64_t id) { return ready && p_SteamAPI_ISteamApps_BIsSubscribedApp(s_apps, (uint32_t)id); }
int64_t bgc_steam_is_dlc_installed(int64_t id) { return ready && p_SteamAPI_ISteamApps_BIsDlcInstalled(s_apps, (uint32_t)id); }
int64_t bgc_steam_is_overlay_enabled(void) { return ready && p_SteamAPI_ISteamUtils_IsOverlayEnabled(s_utils); }
int64_t bgc_steam_is_steam_deck(void) { return ready && p_SteamAPI_ISteamUtils_IsSteamRunningOnSteamDeck(s_utils); }

int64_t bgc_steam_overlay_open(const char *dialog) {
    if (!ready || !dialog) return 0;
    p_SteamAPI_ISteamFriends_ActivateGameOverlay(s_friends, dialog);
    return 1;
}

int64_t bgc_steam_overlay_open_url(const char *url) {
    if (!ready || !url) return 0;
    p_SteamAPI_ISteamFriends_ActivateGameOverlayToWebPage(s_friends, url, 0);
    return 1;
}

int64_t bgc_steam_overlay_open_store(int64_t app_id) {
    if (!ready) return 0;
    p_SteamAPI_ISteamFriends_ActivateGameOverlayToStore(s_friends, (uint32_t)app_id, 0);
    return 1;
}

static void load_definitions(void) {
    uint32_t n = 0;
    free(definitions);
    definitions = NULL;
    definition_count = 0;
    if (!ready || !s_inventory || !p_SteamAPI_ISteamInventory_GetItemDefinitionIDs(s_inventory, NULL, &n) || !n) return;
    definitions = malloc(n * sizeof(*definitions));
    if (definitions && p_SteamAPI_ISteamInventory_GetItemDefinitionIDs(s_inventory, definitions, &n)) definition_count = n;
}

int64_t bgc_steam_item_definition_count(void) {
    load_definitions();
    return definition_count;
}

int64_t bgc_steam_item_definition_id(int64_t index) {
    if (!definitions) load_definitions();
    return index >= 0 && index < definition_count ? definitions[index] : 0;
}

const char *bgc_steam_item_definition_property(int64_t item, const char *property) {
    static char text[1024];
    uint32_t size = sizeof(text);
    text[0] = 0;
    if (ready && s_inventory && property && !p_SteamAPI_ISteamInventory_GetItemDefinitionProperty(s_inventory, (int32_t)item, property, text, &size)) text[0] = 0;
    text[sizeof(text) - 1] = 0;
    return text;
}

int64_t bgc_steam_poll_event(void) {
    if (!event_count) return BGC_STEAM_EVENT_NONE;
    int event = events[event_first];
    event_first = (event_first + 1) % 32;
    event_count--;
    return event;
}

int64_t bgc_steam_inventory_refresh(void) {
    if (!ready || !s_inventory) return 0;
    if (refresh_result >= 0) return 1;
    if (p_SteamAPI_ISteamInventory_GetAllItems(s_inventory, &refresh_result)) return 1;
    refresh_result = -1;
    return 0;
}

int64_t bgc_steam_inventory_count(int64_t item) {
    int64_t n = 0;
    for (uint32_t i = 0; i < item_count; i++)
        if (items[i].definition == item) n += items[i].quantity;
    return n;
}

int64_t bgc_steam_inventory_consume(int64_t item, int64_t quantity) {
    if (!ready || !s_inventory || consuming_left || quantity <= 0 || bgc_steam_inventory_count(item) < quantity) return 0;
    /* the quantity may be spread over several stacks: all or nothing */
    int64_t left = quantity;
    int stacks = 0;
    for (uint32_t i = 0; i < item_count && left > 0; i++)
        if (items[i].definition == item && items[i].quantity) { left -= items[i].quantity; stacks++; }
    if (stacks > MAX_STACKS) return 0;
    consume_failed = 0;
    for (uint32_t i = 0; i < item_count && quantity > 0; i++) {
        if (items[i].definition != item || !items[i].quantity) continue;
        uint32_t n = quantity < items[i].quantity ? (uint32_t)quantity : items[i].quantity;
        if (!p_SteamAPI_ISteamInventory_ConsumeItem(s_inventory, &consuming[consuming_left].result, items[i].id, n)) {
            consume_failed = 1;
            break;
        }
        consuming[consuming_left].id = items[i].id;
        consuming[consuming_left++].quantity = n;
        quantity -= n;
    }
    return consuming_left > 0;
}

int64_t bgc_steam_purchase(int64_t item, int64_t quantity) {
    /* the inventory must have been read before: the purchase is confirmed by comparing against it */
    if (!ready || !s_inventory || !inventory_known || purchase_state == 1 || purchase_state == 3 || quantity <= 0) return 0;
    int32_t definition = (int32_t)item;
    uint32_t n = (uint32_t)quantity;
    purchase_order = 0;
    purchase_item = item;
    purchase_quantity = quantity;
    purchase_baseline = bgc_steam_inventory_count(item);
    purchase_call = p_SteamAPI_ISteamInventory_StartPurchase(s_inventory, &definition, &n, 1);
    purchase_state = purchase_call != 0 ? 1 : 0;
    return purchase_state == 1;
}

int64_t bgc_steam_prices_request(void) {
    if (!ready || !s_inventory) return 0;
    prices_call = p_SteamAPI_ISteamInventory_RequestPrices(s_inventory);
    return prices_call != 0;
}

const char *bgc_steam_price_get(int64_t item) {
    static char text[48];
    uint64_t price = 0, base = 0;
    if (!ready || !s_inventory || !currency[0]
        || !p_SteamAPI_ISteamInventory_GetItemPrice(s_inventory, (int32_t)item, &price, &base)) return "";
    snprintf(text, sizeof(text), "%llu.%02llu %s", (unsigned long long)(price / 100), (unsigned long long)(price % 100), currency);
    return text;
}

int64_t bgc_steam_auth_ticket_request(const char *identity) {
    uint32_t (*request)(void *, const char *);
    if (!ready) return 0;
    *(void **)&request = SDL_LoadFunction(lib, "SteamAPI_ISteamUser_GetAuthTicketForWebApi");
    if (!request) return 0;
    bgc_steam_auth_ticket_cancel();
    ticket_handle = request(s_user, identity && *identity ? identity : NULL);
    if (!ticket_handle) return 0;
    ticket_status = 1;
    return 1;
}

void bgc_steam_auth_ticket_cancel(void) {
    void (*cancel)(void *, uint32_t);
    if (ready && ticket_status) {
        *(void **)&cancel = SDL_LoadFunction(lib, "SteamAPI_ISteamUser_CancelAuthTicket");
        if (cancel) cancel(s_user, ticket_handle);
    }
    ticket_status = 0;
    ticket_hex[0] = 0;
}

int64_t bgc_steam_auth_ticket_status(void) { return ticket_status; }
const char *bgc_steam_auth_ticket_get(void) { return ticket_status == 2 ? ticket_hex : ""; }

int64_t bgc_steam_stats_store(void) { return ready && p_SteamAPI_ISteamUserStats_StoreStats(s_stats); }

int64_t bgc_steam_achievement_unlock(const char *name) {
    return ready && name && p_SteamAPI_ISteamUserStats_SetAchievement(s_stats, name) && bgc_steam_stats_store();
}

int64_t bgc_steam_achievement_clear(const char *name) {
    return ready && name && p_SteamAPI_ISteamUserStats_ClearAchievement(s_stats, name) && bgc_steam_stats_store();
}

int64_t bgc_steam_achievement_get(const char *name) {
    bool achieved = false;
    if (!ready || !name || !p_SteamAPI_ISteamUserStats_GetAchievement(s_stats, name, &achieved)) return -1;
    return achieved;
}

int64_t bgc_steam_achievement_progress(const char *name, int64_t current, int64_t max) {
    return ready && name && p_SteamAPI_ISteamUserStats_IndicateAchievementProgress(s_stats, name, (uint32_t)current, (uint32_t)max);
}

int64_t bgc_steam_stat_set_int(const char *name, int64_t value) {
    return ready && name && value >= INT32_MIN && value <= INT32_MAX && p_SteamAPI_ISteamUserStats_SetStatInt32(s_stats, name, (int32_t)value);
}

int64_t bgc_steam_stat_get_int(const char *name) {
    int32_t value = 0;
    if (ready && name) p_SteamAPI_ISteamUserStats_GetStatInt32(s_stats, name, &value);
    return value;
}

int64_t bgc_steam_stat_set_float(const char *name, double value) {
    return ready && name && p_SteamAPI_ISteamUserStats_SetStatFloat(s_stats, name, (float)value);
}

double bgc_steam_stat_get_float(const char *name) {
    float value = 0;
    if (ready && name) p_SteamAPI_ISteamUserStats_GetStatFloat(s_stats, name, &value);
    return value;
}

#else   /* platforms without Steam */

int64_t bgc_steam_restart_if_necessary(int64_t app_id) { (void)app_id; return 0; }
int64_t bgc_steam_init(void) { return 0; }
void    bgc_steam_shutdown(void) {}
int64_t bgc_steam_is_ready(void) { return 0; }
int64_t bgc_steam_get_app_id(void) { return 0; }
int64_t bgc_steam_get_user_id(void) { return 0; }
const char *bgc_steam_get_user_name(void) { return ""; }
const char *bgc_steam_get_language(void) { return ""; }
int64_t bgc_steam_is_subscribed_app(int64_t id) { (void)id; return 0; }
int64_t bgc_steam_is_dlc_installed(int64_t id) { (void)id; return 0; }
int64_t bgc_steam_is_overlay_enabled(void) { return 0; }
int64_t bgc_steam_is_steam_deck(void) { return 0; }
int64_t bgc_steam_overlay_open(const char *d) { (void)d; return 0; }
int64_t bgc_steam_overlay_open_url(const char *u) { (void)u; return 0; }
int64_t bgc_steam_achievement_unlock(const char *n) { (void)n; return 0; }
int64_t bgc_steam_achievement_clear(const char *n) { (void)n; return 0; }
int64_t bgc_steam_achievement_get(const char *n) { (void)n; return -1; }
int64_t bgc_steam_achievement_progress(const char *n, int64_t c, int64_t m) { (void)n; (void)c; (void)m; return 0; }
int64_t bgc_steam_stat_set_int(const char *n, int64_t v) { (void)n; (void)v; return 0; }
int64_t bgc_steam_stat_get_int(const char *n) { (void)n; return 0; }
int64_t bgc_steam_stat_set_float(const char *n, double v) { (void)n; (void)v; return 0; }
double  bgc_steam_stat_get_float(const char *n) { (void)n; return 0; }
int64_t bgc_steam_stats_store(void) { return 0; }
int64_t bgc_steam_item_definition_count(void) { return 0; }
int64_t bgc_steam_item_definition_id(int64_t i) { (void)i; return 0; }
const char *bgc_steam_item_definition_property(int64_t i, const char *p) { (void)i; (void)p; return ""; }
int64_t bgc_steam_poll_event(void) { return 0; }
int64_t bgc_steam_inventory_refresh(void) { return 0; }
int64_t bgc_steam_inventory_count(int64_t i) { (void)i; return 0; }
int64_t bgc_steam_inventory_consume(int64_t i, int64_t n) { (void)i; (void)n; return 0; }
int64_t bgc_steam_purchase(int64_t i, int64_t n) { (void)i; (void)n; return 0; }
int64_t bgc_steam_prices_request(void) { return 0; }
const char *bgc_steam_price_get(int64_t i) { (void)i; return ""; }
int64_t bgc_steam_overlay_open_store(int64_t id) { (void)id; return 0; }
int64_t bgc_steam_auth_ticket_request(const char *i) { (void)i; return 0; }
int64_t bgc_steam_auth_ticket_status(void) { return 0; }
const char *bgc_steam_auth_ticket_get(void) { return ""; }
void    bgc_steam_auth_ticket_cancel(void) {}

#endif
