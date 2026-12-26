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

#ifndef __I_JOY_H
    #define __I_JOY_H

    enum {
        JOY_QUERY_FIRST_ATTACHED = 1,
        JOY_QUERY_ATTACHED,
        JOY_QUERY_HAS_LED,
        JOY_QUERY_HAS_RUMBLE,
        JOY_QUERY_HAS_RUMBLE_TRIGGERS,
        JOY_QUERY_NAME,
        JOY_QUERY_TYPE,
        JOY_QUERY_POWERLEVEL,
        JOY_QUERY_HAS,
        JOY_QUERY_HAS_BUTTON,
        JOY_QUERY_HAS_AXIS,
        JOY_SET_RUMBLE,
        JOY_SET_RUMBLE_TRIGGERS,
        JOY_SET_LED,
#ifdef JOY_SEND_EFFECT_ENABLED
        JOY_SET_SEND_EFFECT
#endif
    };

    #define JOY_MAPPING_BASE                0x100
    #define JOY_BUTTON_A                    ( JOY_MAPPING_BASE + SDL_CONTROLLER_BUTTON_A )
    #define JOY_BUTTON_B                    ( JOY_MAPPING_BASE + SDL_CONTROLLER_BUTTON_B )
    #define JOY_BUTTON_X                    ( JOY_MAPPING_BASE + SDL_CONTROLLER_BUTTON_X )
    #define JOY_BUTTON_Y                    ( JOY_MAPPING_BASE + SDL_CONTROLLER_BUTTON_Y )
    #define JOY_BUTTON_BACK                 ( JOY_MAPPING_BASE + SDL_CONTROLLER_BUTTON_BACK )
    #define JOY_BUTTON_GUIDE                ( JOY_MAPPING_BASE + SDL_CONTROLLER_BUTTON_GUIDE )
    #define JOY_BUTTON_START                ( JOY_MAPPING_BASE + SDL_CONTROLLER_BUTTON_START )
    #define JOY_BUTTON_LEFTSTICK            ( JOY_MAPPING_BASE + SDL_CONTROLLER_BUTTON_LEFTSTICK )
    #define JOY_BUTTON_RIGHTSTICK           ( JOY_MAPPING_BASE + SDL_CONTROLLER_BUTTON_RIGHTSTICK )
    #define JOY_BUTTON_LEFTSHOULDER         ( JOY_MAPPING_BASE + SDL_CONTROLLER_BUTTON_LEFTSHOULDER )
    #define JOY_BUTTON_RIGHTSHOULDER        ( JOY_MAPPING_BASE + SDL_CONTROLLER_BUTTON_RIGHTSHOULDER )
    #define JOY_BUTTON_DPAD_UP              ( JOY_MAPPING_BASE + SDL_CONTROLLER_BUTTON_DPAD_UP )
    #define JOY_BUTTON_DPAD_DOWN            ( JOY_MAPPING_BASE + SDL_CONTROLLER_BUTTON_DPAD_DOWN )
    #define JOY_BUTTON_DPAD_LEFT            ( JOY_MAPPING_BASE + SDL_CONTROLLER_BUTTON_DPAD_LEFT )
    #define JOY_BUTTON_DPAD_RIGHT           ( JOY_MAPPING_BASE + SDL_CONTROLLER_BUTTON_DPAD_RIGHT )
#ifndef __lv2ppu__                         /* SDL >= 2.0.14 */
    #define JOY_BUTTON_MISC1                ( JOY_MAPPING_BASE + SDL_CONTROLLER_BUTTON_MISC1 )    /* Xbox Series X share button PS5 microphone button Nintendo Switch Pro capture button Amazon Luna microphone button */
    #define JOY_BUTTON_PADDLE1              ( JOY_MAPPING_BASE + SDL_CONTROLLER_BUTTON_PADDLE1 )  /* Xbox Elite paddle P1 (upper left facing the back) */
    #define JOY_BUTTON_PADDLE2              ( JOY_MAPPING_BASE + SDL_CONTROLLER_BUTTON_PADDLE2 )  /* Xbox Elite paddle P3 (upper right facing the back) */
    #define JOY_BUTTON_PADDLE3              ( JOY_MAPPING_BASE + SDL_CONTROLLER_BUTTON_PADDLE3 )  /* Xbox Elite paddle P2 (lower left facing the back) */
    #define JOY_BUTTON_PADDLE4              ( JOY_MAPPING_BASE + SDL_CONTROLLER_BUTTON_PADDLE4 )  /* Xbox Elite paddle P4 (lower right facing the back) */
    #define JOY_BUTTON_TOUCHPAD             ( JOY_MAPPING_BASE + SDL_CONTROLLER_BUTTON_TOUCHPAD ) /* PS4/PS5 touchpad button */
#else
    /* SDL 2.0.13 (PS3) no tiene estos botones: las constantes del lenguaje conservan el valor del resto de plataformas */
    #define JOY_BUTTON_MISC1                BGC_JOY_BUTTON_MISC1
    #define JOY_BUTTON_PADDLE1              BGC_JOY_BUTTON_PADDLE1
    #define JOY_BUTTON_PADDLE2              BGC_JOY_BUTTON_PADDLE2
    #define JOY_BUTTON_PADDLE3              BGC_JOY_BUTTON_PADDLE3
    #define JOY_BUTTON_PADDLE4              BGC_JOY_BUTTON_PADDLE4
    #define JOY_BUTTON_TOUCHPAD             BGC_JOY_BUTTON_TOUCHPAD
#endif
    /* n� de botones del mapeo: el del core (21), igual en todas las plataformas aunque la SDL tenga menos */
    #define BGC_JOY_BUTTONS 21
    #define JOY_BUTTON_MAX                  ( JOY_MAPPING_BASE + BGC_JOY_BUTTONS )

    #define JOY_AXIS_LEFTX                  ( JOY_MAPPING_BASE + BGC_JOY_BUTTONS + SDL_CONTROLLER_AXIS_LEFTX )
    #define JOY_AXIS_LEFTY                  ( JOY_MAPPING_BASE + BGC_JOY_BUTTONS + SDL_CONTROLLER_AXIS_LEFTY )
    #define JOY_AXIS_RIGHTX                 ( JOY_MAPPING_BASE + BGC_JOY_BUTTONS + SDL_CONTROLLER_AXIS_RIGHTX )
    #define JOY_AXIS_RIGHTY                 ( JOY_MAPPING_BASE + BGC_JOY_BUTTONS + SDL_CONTROLLER_AXIS_RIGHTY )
    #define JOY_AXIS_TRIGGERLEFT            ( JOY_MAPPING_BASE + BGC_JOY_BUTTONS + SDL_CONTROLLER_AXIS_TRIGGERLEFT )
    #define JOY_AXIS_TRIGGERRIGHT           ( JOY_MAPPING_BASE + BGC_JOY_BUTTONS + SDL_CONTROLLER_AXIS_TRIGGERRIGHT )
    #define JOY_AXIS_MAX                    ( JOY_MAPPING_BASE + BGC_JOY_BUTTONS + SDL_CONTROLLER_AXIS_MAX )



    extern void process_joy_events();

    extern void joy_init();
    extern void joy_exit();

#endif
