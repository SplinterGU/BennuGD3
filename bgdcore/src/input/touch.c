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
 * libbgdcore - tactil. Port de libbginput/i_touch.c de BGD2.
 * BGD2 lo compilaba solo para Android (aqui AUTO tambien vale en Switch); aqui se decide en ejecucion (bgc_touch_set_mode): AUTO = Android o Switch
 * con dispositivos tactiles, ON/OFF para forzarlo.
 */
#include <SDL.h>
#include <bgdcore/bgdcore.h>
#include "../internal.h"

/* SDL_FINGERCANCEL no existe en SDL2 estandar: lo anade el SDL parcheado que usa BGD2 en Android (vendor/android/sdl-include.patch,
 * tras SDL_FINGERMOTION = 0x702). Se usa el valor numerico para compilar con cualquier SDL; con SDL estandar nunca llega. */
#define BGC_FINGERCANCEL 0x703

static bgc_touch_point g_touches_own[BGC_MAX_TOUCHES];
bgc_touch_point *bgc__touches = g_touches_own;
int bgc__touch_mode = BGC_TOUCH_AUTO;
static int g_enabled = 0;

void bgc_touch_set_mode(int mode) { bgc__touch_mode = mode; }
bgc_touch_point *bgc_input_touches(void) { return bgc__touches; }
void bgc_input_bind_touches(bgc_touch_point *external) { bgc__touches = external ? external : g_touches_own; }

static float view_x(float nx) { return (float)((nx * bgc__view.width  - bgc__view.off_x) / bgc__view.scale_w); }
static float view_y(float ny) { return (float)((ny * bgc__view.height - bgc__view.off_y) / bgc__view.scale_h); }

void bgc__touch_process(void) {
    SDL_Event e;
    bgc_touch_point *touches = bgc__touches;
    int i;

    if (!g_enabled) return;

    while (SDL_PeepEvents(&e, 1, SDL_GETEVENT, SDL_FINGERDOWN, BGC_FINGERCANCEL) > 0) {
        switch (e.type) {
            case SDL_FINGERDOWN: {
                int64_t id; int free_index = -1;
                if (e.tfinger.touchId == SDL_MOUSE_TOUCHID) break;
                id = (int64_t)e.tfinger.fingerId;
                for (i = 0; i < BGC_MAX_TOUCHES; i++) {
                    if (!touches[i].active && free_index == -1) free_index = i;
                    if (touches[i].finger_id == id) { free_index = i; break; }
                }
                if (free_index != -1) {
                    touches[free_index].active = 1;
                    touches[free_index].touch_id = e.tfinger.touchId;
                    touches[free_index].finger_id = id;
                    touches[free_index].x = view_x(e.tfinger.x);
                    touches[free_index].y = view_y(e.tfinger.y);
                    touches[free_index].pressure = e.tfinger.pressure;
                }
                break;
            }
            case SDL_FINGERMOTION: {
                int64_t id;
                if (e.tfinger.touchId == SDL_MOUSE_TOUCHID) break;
                id = (int64_t)e.tfinger.fingerId;
                for (i = 0; i < BGC_MAX_TOUCHES; i++) {
                    if (touches[i].active && touches[i].finger_id == id) {
                        touches[i].x = view_x(e.tfinger.x);
                        touches[i].y = view_y(e.tfinger.y);
                        touches[i].pressure = e.tfinger.pressure;
                        break;
                    }
                }
                break;
            }
            case SDL_FINGERUP: {
                int64_t id;
                if (e.tfinger.touchId == SDL_MOUSE_TOUCHID) break;
                id = (int64_t)e.tfinger.fingerId;
                for (i = 0; i < BGC_MAX_TOUCHES; i++) {
                    if (touches[i].active && touches[i].finger_id == id) {
                        touches[i].active = 0;
                        touches[i].touch_id = -1;
                        touches[i].finger_id = -1;
                        touches[i].pressure = 0;
                        break;
                    }
                }
                break;
            }
            case BGC_FINGERCANCEL: {                       /* SDL parcheado (Android): se cancelan todos los dedos de ese dispositivo */
                if (e.tfinger.touchId == SDL_MOUSE_TOUCHID) break;
                for (i = 0; i < BGC_MAX_TOUCHES; i++) {
                    if (touches[i].touch_id == (int64_t)e.tfinger.touchId) {
                        touches[i].active = 0;
                        touches[i].touch_id = -1;
                        touches[i].finger_id = -1;
                        touches[i].pressure = 0;
                    }
                }
                break;
            }
        }
    }
}

void bgc__touch_init(void) {
    int want = 0;
    g_enabled = 0;
    if (bgc__touch_mode == BGC_TOUCH_ON) want = 1;
#if defined(__ANDROID__) || defined(__SWITCH__)
    else if (bgc__touch_mode == BGC_TOUCH_AUTO && SDL_GetNumTouchDevices() > 0) want = 1;
#endif
    if (want) {
        bgc_platform_enable_event_range(SDL_FINGERDOWN, BGC_FINGERCANCEL);
        g_enabled = 1;
    }
}
