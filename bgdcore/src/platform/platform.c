/*
 *  Copyright (C) SplinterGU (Fenix/BennuGD) (Since 2006)
 *  Copyright (C) 2002-2006 Fenix Team (Fenix)
 *  Copyright (C) 1999-2002 José Luis Cebrián Pagüe (Fenix)
 *
 *  This file is part of Bennu Game Development
 *
 *  This software is provided 'as-is', without any express or implied
 *  warranty. In no event will the authors be held liable for any damages
 *  arising from the use of this software.
 *
 *  Permission is granted to anyone to use this software for any purpose,
 *  including commercial applications, and to alter it and redistribute it
 *  freely, subject to the following restrictions:
 *
 *     1. The origin of this software must not be misrepresented; you must not
 *     claim that you wrote the original software. If you use this software
 *     in a product, an acknowledgment in the product documentation would be
 *     appreciated but is not required.
 *
 *     2. Altered source versions must be plainly marked as such, and must not be
 *     misrepresented as being the original software.
 *
 *     3. This notice may not be removed or altered from any source
 *     distribution.
 *
 */

/*
 * libbgdcore - plataforma. Port de libsdlhandler de BGD2: lista blanca de eventos de SDL y bombeo por frame.
 */
#include <string.h>
#include <SDL.h>
#include <bgdcore/sdl_interop.h>    /* exporta bgc_file_rwops */
#include <bgdcore/bgdcore.h>
#include "../internal.h"

#define MAX_EVENT_ID     0x1200
#define EVENT_MASK_BYTES ((MAX_EVENT_ID + 7) >> 3)

static uint8_t sdl_event_mask[EVENT_MASK_BYTES];
int bgc__auto_hooks = 1;
void bgc_set_auto_hooks(int on) { bgc__auto_hooks = on != 0; }
static int     g_initialized = 0;
static int     g_owns_events = 0;       /* este modulo inicializo el subsistema de eventos */
static int     g_hook_added  = 0;

void bgc_platform_enable_event(uint32_t type) {
    if (type > 0 && type <= MAX_EVENT_ID) sdl_event_mask[(type - 1) >> 3] |= (uint8_t)(1 << ((type - 1) & 7));
}

void bgc_platform_enable_event_range(uint32_t first, uint32_t last) {
    uint32_t type;
    if (first == 0) first = 1;
    if (last > MAX_EVENT_ID) last = MAX_EVENT_ID;
    for (type = first; type <= last; ++type) sdl_event_mask[(type - 1) >> 3] |= (uint8_t)(1 << ((type - 1) & 7));
}

int bgc_event_get(bgc_event *events, int max, uint32_t first, uint32_t last) {
    return SDL_PeepEvents(events, max, SDL_GETEVENT, first, last);
}

int bgc_event_push(bgc_event *event) {
    return SDL_PushEvent(event);
}

void bgc_event_free(bgc_event *event) {
#if SDL_VERSION_ATLEAST(2, 0, 5)
    if (event->type == SDL_DROPFILE || event->type == SDL_DROPTEXT) {
        SDL_free(event->drop.file);
        event->drop.file = NULL;
    }
#else
    (void)event;
#endif
}

int bgc_platform_event_enabled(uint32_t type) {
    if (type > 0 && type <= MAX_EVENT_ID) return (sdl_event_mask[(type - 1) >> 3] & (1 << ((type - 1) & 7))) != 0;
    return 0;
}

/* Filtro de SDL: deja pasar solo los eventos habilitados (a SDL_PushEvent tambien le afecta). */
static int event_filter(void *userdata, SDL_Event *event) {
    (void)userdata;
    return bgc_platform_event_enabled(event->type);
}

void bgc_platform_pump(void) { SDL_PumpEvents(); }

static void pump_hook(void *ud) { (void)ud; SDL_PumpEvents(); }

int bgc_platform_init(void) {
    if (g_initialized) return 0;
    if (!SDL_WasInit(SDL_INIT_EVENTS)) {
        if (SDL_InitSubSystem(SDL_INIT_EVENTS) != 0) { bgc__set_error(SDL_GetError()); return -1; }
        g_owns_events = 1;
    }
    SDL_SetEventFilter(event_filter, NULL);
    g_hook_added = bgc__auto_hooks && (bgc_frame_hook_add(5000, pump_hook, NULL) == 0);  /* sin core no hay dispatcher */
    g_initialized = 1;
    return 0;
}

void bgc_platform_shutdown(void) {
    if (!g_initialized) return;
    if (g_hook_added) bgc_frame_hook_remove(pump_hook, NULL);
    g_hook_added = 0;
    SDL_SetEventFilter(NULL, NULL);
    if (g_owns_events && SDL_WasInit(SDL_INIT_EVENTS)) SDL_QuitSubSystem(SDL_INIT_EVENTS);
    g_owns_events = 0;
    memset(sdl_event_mask, 0, sizeof sdl_event_mask);
    g_initialized = 0;
}

int bgc_platform_is_initialized(void) { return g_initialized; }

/* ---------------------------------------------------------------------------------------------------------------- */
/* SDL_RWops on top of bgc_file */

static Sint64 SDLCALL rw_size(struct SDL_RWops *c) { return bgc_file_size((bgc_file *)c->hidden.unknown.data1); }

static Sint64 SDLCALL rw_seek(struct SDL_RWops *c, Sint64 offset, int whence) {
    bgc_file *fp = (bgc_file *)c->hidden.unknown.data1;
    if (bgc_file_seek(fp, (long)offset, whence) < 0) return -1;
    return bgc_file_pos(fp);
}

static size_t SDLCALL rw_read(struct SDL_RWops *c, void *ptr, size_t size, size_t maxnum) {
    int ret;
    if (!size || !maxnum) return 0;
    ret = bgc_file_read((bgc_file *)c->hidden.unknown.data1, ptr, (int)(size * maxnum));
    if (ret > 0) ret /= (int)size;
    return ret > 0 ? (size_t)ret : 0;
}

static size_t SDLCALL rw_write(struct SDL_RWops *c, const void *ptr, size_t size, size_t num) {
    int ret;
    if (!size || !num) return 0;
    ret = bgc_file_write((bgc_file *)c->hidden.unknown.data1, ptr, (int)(size * num));
    if (ret > 0) ret /= (int)size;
    return ret > 0 ? (size_t)ret : 0;
}

static int SDLCALL rw_close(struct SDL_RWops *c) {
    if (c) {
        bgc_file_close((bgc_file *)c->hidden.unknown.data1);
        SDL_FreeRW(c);
    }
    return 0;
}

int bgc_rwops_close(bgc_rwops *rw) {
    return rw ? SDL_RWclose(rw) : -1;
}

SDL_RWops *bgc_file_rwops(bgc_file *fp) {
    SDL_RWops *rw = fp ? SDL_AllocRW() : NULL;
    if (rw) {
        rw->size = rw_size; rw->seek = rw_seek; rw->read = rw_read; rw->write = rw_write; rw->close = rw_close;
        rw->type = SDL_RWOPS_UNKNOWN;
        rw->hidden.unknown.data1 = fp;
    }
    return rw;
}
