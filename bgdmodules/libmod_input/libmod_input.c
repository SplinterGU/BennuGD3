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

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>

#include "bgddl.h"
#include "bgdrtm.h"
#include "xstrings.h"
#include "xctype.h"

#include <bgdcore/input.h>
#include "libmod_input.h"
#include "dlvaracc.h"

/* --------------------------------------------------------------------------- */

static int64_t libmod_input_mouse_set_relative( INSTANCE * my, int64_t * params ) {
    return ( bgc_input_mouse_set_relative( params[0] ) );
}

/* --------------------------------------------------------------------------- */

static int64_t libmod_input_mouse_get_motion( INSTANCE * my, int64_t * params ) {
    bgc_input_mouse_get_motion( ( int64_t * ) ( intptr_t ) params[0], ( int64_t * ) ( intptr_t ) params[1] );
    return ( 1 );
}

/* --------------------------------------------------------------------------- */

static int64_t libmod_input_key( INSTANCE * my, int64_t * params ) {
    return ( bgc_key_pressed( params[0] ) );
}

/* --------------------------------------------------------------------------- */

static int64_t libmod_input_key_up( INSTANCE * my, int64_t * params ) {
    return ( bgc_key_up( params[0] ) );
}

/* --------------------------------------------------------------------------- */

static int64_t libmod_input_key_down( INSTANCE * my, int64_t * params ) {
    return ( bgc_key_down( params[0] ) );
}

/* --------------------------------------------------------------------------- */
/* Thanks Sandman for suggest on openjoys at initialization time               */
/* --------------------------------------------------------------------------- */
/* Credits SplinterGU/Sandman 2007-2009                                        */
/* --------------------------------------------------------------------------- */

/* --------------------------------------------------------------------------- */
/**
 * JOY_NUMBER()
 * JOY_NUMJOYSTICKS()
 * NUMBER_JOY()
 *
 * Returns the number of joysticks present in the system
 *
 **/

static int64_t libmod_input_joy_num( INSTANCE * my, int64_t * params ) {
    return ( bgc_joy_num() );
}

/* --------------------------------------------------------------------------- */
/**
 * JOY_NAME ()
 *
 * Returns the name for the selected joystick
 *
 **/

static int64_t libmod_input_joy_name( INSTANCE * my, int64_t * params ) {
    char * name = bgc_joy_name();
    int64_t result;
    if ( !name ) result = string_new("");
    else         result = string_new(name);
    string_use(result);
    return ( result );
}

/* --------------------------------------------------------------------------- */
/**
 * JOY_NAME (int JOY)
 *
 * Returns the name for a given joystick present in the system
 *
 **/

static int64_t libmod_input_joy_name_specific( INSTANCE * my, int64_t * params ) {
    char * name = bgc_joy_name_specific( params[0] );
    int64_t result;
    if ( !name ) result = string_new("");
    else         result = string_new(name);
    string_use(result);
    return ( result );
}

/* --------------------------------------------------------------------------- */
/**
 * JOY_SELECT (int JOY)
 * SELECT_JOY(int JOY)
 *
 * Returns the selected joystick number
 *
 **/

static int64_t libmod_input_joy_select( INSTANCE * my, int64_t * params ) {
    return ( bgc_joy_select( params[0] ) );
}

/* --------------------------------------------------------------------------- */
/**
 * JOY_BUTTONS ()
 * JOY_NUMBUTTONS ()
 *
 * Returns the selected joystick total buttons
 *
 **/

static int64_t libmod_input_joy_buttons( INSTANCE * my, int64_t * params ) {
    return ( bgc_joy_buttons() );
}

/* --------------------------------------------------------------------------- */
/**
 * JOY_AXES ()
 * JOY_NUMAXES()
 *
 * Returns the selected joystick total axes
 *
 **/

static int64_t libmod_input_joy_axes( INSTANCE * my, int64_t * params ) {
    return ( bgc_joy_axes() );
}

/* --------------------------------------------------------------------------- */
/**
 * JOY_GETBUTTON (int button)
 * GET_JOY_BUTTON (int button)
 *
 * Returns the selected joystick state for the given button
 *
 **/

static int64_t libmod_input_joy_get_button( INSTANCE * my, int64_t * params ) {
    return ( bgc_joy_get_button( params[0] ) );
}

/* --------------------------------------------------------------------------- */
/**
 * JOY_GETAXIS (int axis)
 * JOY_GETPOSITION (int axis)
 * GET_JOY_POSITION (int axis)
 *
 * Returns the selected joystick state for the given axis
 *
 **/

static int64_t libmod_input_joy_get_position( INSTANCE * my, int64_t * params ) {
    return ( bgc_joy_get_position( params[0] ) );
}

/* --------------------------------------------------------------------------- */
/**
 * JOY_NUMHATS ()
 *
 * Returns the total number of POV hats of the current selected joystick
 *
 **/

static int64_t libmod_input_joy_hats( INSTANCE * my, int64_t * params ) {
    return ( bgc_joy_hats() );
}

/* --------------------------------------------------------------------------- */
/**
 * JOY_NUMBALLS ()
 *
 * Returns the total number of balls of the current selected joystick
 *
 **/

static int64_t libmod_input_joy_balls( INSTANCE * my, int64_t * params ) {
    return ( bgc_joy_balls() );
}

/* --------------------------------------------------------------------------- */
/**
 * JOY_GETHAT (int HAT)
 *
 * Returns the state of the specfied hat on the current selected joystick
 *
 **/

static int64_t libmod_input_joy_get_hat( INSTANCE * my, int64_t * params ) {
    return ( bgc_joy_get_hat( params[0] ) );
}

/* --------------------------------------------------------------------------- */
/**
 * JOY_GETBALL (int BALL, int64_t * dx, int64_t * dy)
 *
 * Returns the state of the specfied ball on the current selected joystick
 *
 **/

static int64_t libmod_input_joy_get_ball( INSTANCE * my, int64_t * params ) {
    return ( bgc_joy_get_ball( params[0], ( int64_t * )( intptr_t )params[1], ( int64_t * )( intptr_t )params[2] ) );
}

/* --------------------------------------------------------------------------- */

static int64_t libmod_input_joy_get_accel( INSTANCE * my, int64_t * params ) {
    return ( bgc_joy_get_accel( ( float * ) ( intptr_t ) params[0], ( float * ) ( intptr_t ) params[1], ( float * ) ( intptr_t ) params[2] ) );
}

/* --------------------------------------------------------------------------- */

static int64_t libmod_input_joy_get_gyro( INSTANCE * my, int64_t * params ) {
    return ( bgc_joy_get_gyro( ( float * ) ( intptr_t ) params[0], ( float * ) ( intptr_t ) params[1], ( float * ) ( intptr_t ) params[2] ) );
}

/* --------------------------------------------------------------------------- */
/**
 * JOY_IS_ATTACHED ()
 *
 * Returns if the current selected joystick is attached
 *
 **/

static int64_t libmod_input_joy_is_attached( INSTANCE * my, int64_t * params ) {
    return bgc_joy_is_attached();
}

/* --------------------------------------------------------------------------- */
/* --------------------------------------------------------------------------- */
/* --------------------------------------------------------------------------- */

/* --------------------------------------------------------------------------- */
/**
 * JOY_BUTTONS (int JOY)
 * JOY_NUMBUTTONS (int JOY)
 *
 * Returns the selected joystick total buttons
 *
 **/

static int64_t libmod_input_joy_buttons_specific( INSTANCE * my, int64_t * params ) {
    return ( bgc_joy_buttons_specific( params[0] ) );
}

/* --------------------------------------------------------------------------- */
/**
 * JOY_AXES (int JOY)
 * JOY_NUMAXES (int JOY)
 *
 * Returns the selected joystick total axes
 *
 **/

static int64_t libmod_input_joy_axes_specific( INSTANCE * my, int64_t * params ) {
    return ( bgc_joy_axes_specific( params[0] ) );
}

/* --------------------------------------------------------------------------- */
/**
 * JOY_GETBUTTON (int JOY, int button)
 * GET_JOY_BUTTON (int JOY, int button)
 *
 * Returns the selected joystick state for the given button
 *
 **/

static int64_t libmod_input_joy_get_button_specific( INSTANCE * my, int64_t * params ) {
    return ( bgc_joy_get_button_specific( params[0], params[1] ) );
}

/* --------------------------------------------------------------------------- */
/**
 * JOY_GETAXIS (int JOY, int axis)
 * JOY_GETPOSITION (int JOY, int axis)
 * GET_JOY_POSITION (int JOY, int axis)
 *
 * Returns the selected joystick state for the given axis
 *
 **/

static int64_t libmod_input_joy_get_position_specific( INSTANCE * my, int64_t * params ) {
    return ( bgc_joy_get_position_specific( params[0], params[1] ) );
}

/* --------------------------------------------------------------------------- */
/* Added by Sandman */
/* --------------------------------------------------------------------------- */
/**
 * JOY_NUMHATS (int JOY)
 *
 * Returns the total number of POV hats of the specified joystick
 *
 **/

static int64_t libmod_input_joy_hats_specific( INSTANCE * my, int64_t * params ) {
    return ( bgc_joy_hats_specific( params[0] ) );
}

/* --------------------------------------------------------------------------- */
/**
 * JOY_NUMBALLS (int JOY)
 *
 * Returns the total number of balls of the specified joystick
 *
 **/

static int64_t libmod_input_joy_balls_specific( INSTANCE * my, int64_t * params ) {
    return ( bgc_joy_balls_specific( params[0] ) );
}

/* --------------------------------------------------------------------------- */
/**
 * JOY_GETHAT (int JOY, int HAT)
 *
 * Returns the state of the specfied hat on the specified joystick
 *
 **/

static int64_t libmod_input_joy_get_hat_specific( INSTANCE * my, int64_t * params ) {
    return ( bgc_joy_get_hat_specific( params[0], params[1] ) );
}

/* --------------------------------------------------------------------------- */
/**
 * JOY_GETBALL (int JOY, int BALL, int64_t * dx, int64_t * dy)
 *
 * Returns the state of the specfied ball on the specified joystick
 *
 **/

static int64_t libmod_input_joy_get_ball_specific( INSTANCE * my, int64_t * params ) {
    return ( bgc_joy_get_ball_specific( params[0], params[1], ( int64_t * ) ( intptr_t ) params[2], ( int64_t * ) ( intptr_t ) params[3] ) );
}

/* --------------------------------------------------------------------------- */

static int64_t libmod_input_joy_get_accel_specific( INSTANCE * my, int64_t * params ) {
    return ( bgc_joy_get_accel_specific( params[0], ( float * ) ( intptr_t ) params[1], ( float * ) ( intptr_t ) params[2], ( float * ) ( intptr_t ) params[3] ) );
}

/* --------------------------------------------------------------------------- */

static int64_t libmod_input_joy_get_gyro_specific( INSTANCE * my, int64_t * params ) {
    return ( bgc_joy_get_gyro_specific( params[0], ( float * ) ( intptr_t ) params[1], ( float * ) ( intptr_t ) params[2], ( float * ) ( intptr_t ) params[3] ) );
}

/* --------------------------------------------------------------------------- */
/**
 * JOY_IS_ATTACHED (int JOY)
 *
 * Returns if the specified joystick is attached
 *
 **/

static int64_t libmod_input_joy_is_attached_specific( INSTANCE * my, int64_t * params ) {
    return bgc_joy_is_attached_specific( params[0] );
}

/* --------------------------------------------------------------------------- */
/**
 * JOY_QUERY(int element)
 * 
 * Retrieve general information about joysticks.
 *
 **/

static int64_t libmod_input_joy_query( INSTANCE * my, int64_t * params ) {
    return bgc_joy_query_specific( -1, params[0], 0 );
}

/* --------------------------------------------------------------------------- */
/**
 * JOY_QUERY(int joy, int element)
 * 
 * Obtain specific information about the designated joystick.
 *
 **/

static int64_t libmod_input_joy_query_specific( INSTANCE * my, int64_t * params ) {
    return bgc_joy_query_specific( params[0], params[1], 0 );
}

/* --------------------------------------------------------------------------- */
/**
 * JOY_QUERY(int joy, int element, int arg1)
 * 
 * Obtain specific information about the designated joystick.
 *
 **/

static int64_t libmod_input_joy_query_specificA( INSTANCE * my, int64_t * params ) {
    return bgc_joy_query_specific( params[0], params[1], params[2] );
}

/* --------------------------------------------------------------------------- */
/**
 * JOY_SET(int joy, int element, int arg1, int arg2)
 * 
 * Sets specific information for the specified joystick, with options for 2 arguments.
 *
 **/

static int64_t libmod_input_joy_set_specific2( INSTANCE * my, int64_t * params ) {
    int64_t arg2;
#ifdef JOY_SEND_EFFECT_ENABLED
    if ( params[1] == JOY_SET_SEND_EFFECT ) {
        arg2 = (int64_t) string_get( params[2] );
    } else {
#endif
        arg2 = params[2];
#ifdef JOY_SEND_EFFECT_ENABLED
    }
#endif

    return bgc_joy_set_specific( params[0], params[1], arg2, params[3], 0 );
}

/* --------------------------------------------------------------------------- */
/**
 * JOY_SET(int joy, int element, int arg1, int arg2, int arg3)
 * 
 * Sets specific information for the specified joystick, with options for 3 arguments.
 *
 **/

static int64_t libmod_input_joy_set_specific3( INSTANCE * my, int64_t * params ) {
    int64_t arg2;
#ifdef JOY_SEND_EFFECT_ENABLED
    if ( params[1] == JOY_SET_SEND_EFFECT ) {
        arg2 = (int64_t) string_get( params[2] );
    } else {
#endif
        arg2 = params[2];
#ifdef JOY_SEND_EFFECT_ENABLED
    }
#endif

    return bgc_joy_set_specific( params[0], params[1], arg2, params[3], params[4] );
}

/* --------------------------------------------------------------------------- */
/* exports                                                                     */
/* --------------------------------------------------------------------------- */

DLVARFIXUP  __bgdexport( libmod_input, globals_fixup )[] = {
    /* Nombre de variable global, puntero al dato, tama�o del elemento, cantidad de elementos */
    { "keyboard.shift_status"                   , NULL, -1, -1 },
    { "keyboard.ascii"                          , NULL, -1, -1 },
    { "keyboard.scan_code"                      , NULL, -1, -1 },

    { "mouse.x"                                 , NULL, -1, -1 },
    { "mouse.y"                                 , NULL, -1, -1 },
    { "mouse.z"                                 , NULL, -1, -1 },
    { "mouse.file"                              , NULL, -1, -1 },
    { "mouse.graph"                             , NULL, -1, -1 },
    { "mouse.angle"                             , NULL, -1, -1 },
    { "mouse.size"                              , NULL, -1, -1 },
    { "mouse.size_x"                            , NULL, -1, -1 },
    { "mouse.size_y"                            , NULL, -1, -1 },
    { "mouse.flags"                             , NULL, -1, -1 },
    { "mouse.region"                            , NULL, -1, -1 },
    { "mouse.left"                              , NULL, -1, -1 },
    { "mouse.middle"                            , NULL, -1, -1 },
    { "mouse.right"                             , NULL, -1, -1 },
    { "mouse.x1"                                , NULL, -1, -1 },
    { "mouse.x2"                                , NULL, -1, -1 },
    { "mouse.wheelup"                           , NULL, -1, -1 },
    { "mouse.wheeldown"                         , NULL, -1, -1 },
    { "mouse.wheelright"                        , NULL, -1, -1 },
    { "mouse.wheelleft"                         , NULL, -1, -1 },
    { "mouse.clip.x"                            , NULL, -1, -1 },
    { "mouse.clip.y"                            , NULL, -1, -1 },
    { "mouse.clip.w"                            , NULL, -1, -1 },
    { "mouse.clip.h"                            , NULL, -1, -1 },
    { "mouse.center.x"                          , NULL, -1, -1 },
    { "mouse.center.y"                          , NULL, -1, -1 },
    { "mouse.alpha"                             , NULL, -1, -1 },
    { "mouse.color_r"                           , NULL, -1, -1 },
    { "mouse.color_g"                           , NULL, -1, -1 },
    { "mouse.color_b"                           , NULL, -1, -1 },
    { "mouse.blendmode"                         , NULL, -1, -1 },
    { "mouse.custom_blendmode"                  , NULL, -1, -1 },
    { "mouse.custom_blendmode.src_rgb"          , NULL, -1, -1 },
    { "mouse.custom_blendmode.dst_rgb"          , NULL, -1, -1 },
    { "mouse.custom_blendmode.src_alpha"        , NULL, -1, -1 },
    { "mouse.custom_blendmode.dst_alpha"        , NULL, -1, -1 },
    { "mouse.custom_blendmode.equation_rgb"     , NULL, -1, -1 },
    { "mouse.custom_blendmode.equation_alpha"   , NULL, -1, -1 },
    { "mouse.shader"                            , NULL, -1, -1 },
    { "mouse.shader_params"                     , NULL, -1, -1 },

    { "touches"                                 , NULL, -1, -1 },

    { "sensors"                                 , NULL, -1, -1 },

    { NULL                                      , NULL, -1, -1 }
};

/* ---------------------------------------------------------------------- */

/* Bigest priority first execute
   Lowest priority last execute */

HOOK __bgdexport( libmod_input, handler_hooks )[] =
{
    { 4900, process_key_events      },
    { 4890, process_mouse_events    },
    { 4880, process_touch_events    },
    { 4870, process_joy_events      },
    { 4860, process_sensors_events  },
    {    0, NULL                    }
} ;

/* ---------------------------------------------------------------------- */
/* Funciones de inicializacion del modulo/plugin                     */

void __bgdexport( libmod_input, module_initialize )() {
    bgd_module_initialize( "libmod_gfx" );      /* the video belongs to gfx: it goes first whatever the import order */
    key_init();
    mouse_init();
    touch_init();
    joy_init();
    sensors_init();
}

/* ---------------------------------------------------------------------- */

void __bgdexport( libmod_input, module_finalize )() {
    sensors_exit();
    joy_exit();
//    touch_exit();
//    mouse_exit();
    key_exit();
}

/* --------------------------------------------------------------------------- */
/* exports                                                                     */
/* --------------------------------------------------------------------------- */

#include "libmod_input_exports.h"

/* --------------------------------------------------------------------------- */
