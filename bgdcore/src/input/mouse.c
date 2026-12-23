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
 * libbgdcore - raton. Port de libbginput/i_mouse.c de BGD2 (solo el procesado de eventos; el dibujado del cursor,
 * mouse.graph/size/region/shader..., es de gfx y se porta en la fase 4).
 */
#include <SDL.h>
#include <bgdcore/bgdcore.h>
#include "../internal.h"

int bgc_input_mouse_set_relative(int on) {
    return SDL_SetRelativeMouseMode(on ? SDL_TRUE : SDL_FALSE) ? -1 : 0;
}

void bgc_input_mouse_get_motion(int64_t *dx, int64_t *dy) {
    if (dx) *dx = bgc__in.mouse.dx;
    if (dy) *dy = bgc__in.mouse.dy;
}

void bgc__mouse_process(void) {
    /* lo que sobra al pasar a enteros se guarda: con la ventana escalada un movimiento lento no se pierde */
    static double resto_x, resto_y;
    SDL_Event e;

    bgc__in.mouse.wheelup = bgc__in.mouse.wheeldown = bgc__in.mouse.wheelright = bgc__in.mouse.wheelleft = 0;

    while (SDL_PeepEvents(&e, 1, SDL_GETEVENT, SDL_MOUSEMOTION, SDL_MOUSEWHEEL) > 0) {
        switch (e.type) {
            case SDL_MOUSEMOTION:
                bgc__in.mouse.x = (int64_t)((e.motion.x - bgc__view.off_x) / bgc__view.scale_w);
                bgc__in.mouse.y = (int64_t)((e.motion.y - bgc__view.off_y) / bgc__view.scale_h);
                resto_x += e.motion.xrel / bgc__view.scale_w;
                resto_y += e.motion.yrel / bgc__view.scale_h;
                break;

            case SDL_MOUSEBUTTONDOWN:
                if (e.button.button == SDL_BUTTON_LEFT)   bgc__in.mouse.left   = e.button.clicks;
                if (e.button.button == SDL_BUTTON_MIDDLE) bgc__in.mouse.middle = e.button.clicks;
                if (e.button.button == SDL_BUTTON_RIGHT)  bgc__in.mouse.right  = e.button.clicks;
                if (e.button.button == SDL_BUTTON_X1)     bgc__in.mouse.x1     = e.button.clicks;
                if (e.button.button == SDL_BUTTON_X2)     bgc__in.mouse.x2     = e.button.clicks;
                break;

            case SDL_MOUSEBUTTONUP:
                if (e.button.button == SDL_BUTTON_LEFT)   bgc__in.mouse.left   = 0;
                if (e.button.button == SDL_BUTTON_MIDDLE) bgc__in.mouse.middle = 0;
                if (e.button.button == SDL_BUTTON_RIGHT)  bgc__in.mouse.right  = 0;
                if (e.button.button == SDL_BUTTON_X1)     bgc__in.mouse.x1     = 0;
                if (e.button.button == SDL_BUTTON_X2)     bgc__in.mouse.x2     = 0;
                break;

            case SDL_MOUSEWHEEL:
                if (e.wheel.x > 0) bgc__in.mouse.wheelright += e.wheel.x;
                else               bgc__in.mouse.wheelleft  -= e.wheel.x;

                if (e.wheel.y > 0) bgc__in.mouse.wheelup    += e.wheel.y;
                else               bgc__in.mouse.wheeldown  -= e.wheel.y;
                break;
        }
    }

    bgc__in.mouse.dx = (int64_t)resto_x;
    bgc__in.mouse.dy = (int64_t)resto_y;
    resto_x -= (double)bgc__in.mouse.dx;
    resto_y -= (double)bgc__in.mouse.dy;
}

void bgc__mouse_init(void) {
#ifdef __SWITCH__
    /* The SDL2 port turns it off by default: without it the touch screen does not reach the mouse */
    SDL_SetHint(SDL_HINT_TOUCH_MOUSE_EVENTS, "1");
#endif
    bgc_platform_enable_event_range(SDL_MOUSEMOTION, SDL_MOUSEWHEEL);
}
