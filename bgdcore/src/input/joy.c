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
 * libbgdcore - mandos. Port de libbginput/i_joy.c de BGD2 (sin el codigo del hardware Caanoo / GP2X, que necesita I2C).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#include <SDL.h>

#include <bgdcore/bgdcore.h>
#include "../internal.h"

BGC_STATIC_ASSERT(BGC_JOY_HAT_UP == SDL_HAT_UP && BGC_JOY_HAT_RIGHT == SDL_HAT_RIGHT && BGC_JOY_HAT_DOWN == SDL_HAT_DOWN &&
                  BGC_JOY_HAT_LEFT == SDL_HAT_LEFT && BGC_JOY_HAT_LEFTDOWN == SDL_HAT_LEFTDOWN && BGC_JOY_HAT_RIGHTUP == SDL_HAT_RIGHTUP,
                  hat_sdl);

/* Los valores publicos de bgdcore/input.h deben coincidir con los de SDL */
typedef char bgc_chk_btn_a [(SDL_CONTROLLER_BUTTON_A == 0 && SDL_CONTROLLER_BUTTON_DPAD_RIGHT == 14) ? 1 : -1];
/* 15 botones hasta SDL 2.0.12; 21 desde 2.0.14 (los 6 extra: misc1, paddles, touchpad). Los 15 primeros coinciden siempre */
typedef char bgc_chk_btn_max[(SDL_CONTROLLER_BUTTON_MAX >= 15 && SDL_CONTROLLER_BUTTON_MAX <= 21) ? 1 : -1];
/* La tabla se indexa con el codigo publico (boton o eje - BGC_JOY_MAPPING_BASE): su tamano no depende de la SDL. Con
   SDL_CONTROLLER_BUTTON_MAX (15 en PS3) los ejes se guardaban en una posicion y se leian en otra, fuera de la tabla. */
#define JOY_ELEMENTS (BGC_JOY_AXIS_MAX - BGC_JOY_MAPPING_BASE)
typedef char bgc_chk_axis   [(SDL_CONTROLLER_AXIS_LEFTX == 0 && SDL_CONTROLLER_AXIS_TRIGGERRIGHT == 5 && SDL_CONTROLLER_AXIS_MAX == 6) ? 1 : -1];



typedef struct bindElement
{
    SDL_GameControllerBindType inType;
    union
    {
        int64_t button;

        struct
        {
            int64_t axis;
            int64_t axis_min;
            int64_t axis_max;
            int64_t axis_total;     // max - min
            int64_t threshold;
        } axis;

        struct
        {
            int64_t hat;
            int64_t hat_mask;
        } hat;

    } in;

    SDL_GameControllerBindType outType;
    union
    {
        struct
        {
            int64_t axis_min;
            int64_t axis_max;
            int64_t axis_total;       // max - min
        } axis;

    } out;

    struct bindElement * next;

} bindElement;

typedef struct {
    int64_t instanceID;
    SDL_Joystick* joystick;
#if SDL_VERSION_ATLEAST(2, 0, 14)
    SDL_GameController* controller;     /* solo para los sensores */
#endif
    bindElement * mapping[ JOY_ELEMENTS ];
} JoystickInfo;

static int64_t _selected_joystick = -1;
static JoystickInfo _joystickList[BGC_MAX_JOYS];

static void close_controller( int64_t joy ) {
#if SDL_VERSION_ATLEAST(2, 0, 14)
    if ( _joystickList[ joy ].controller ) SDL_GameControllerClose( _joystickList[ joy ].controller );
    _joystickList[ joy ].controller = NULL;
#endif
}

static void free_mapping( int64_t joy ) {
    int i;
    for ( i = 0; i < JOY_ELEMENTS; i++ ) {
        bindElement * b = _joystickList[ joy ].mapping[ i ], * bn;
        while ( b ) {
            bn = b->next;
            free( b );
            b = bn;
        }
        _joystickList[ joy ].mapping[ i ] = NULL;
    }
}

/* --------------------------------------------------------------------------- */
/* Internals mapping functions                                                 */
/* --------------------------------------------------------------------------- */

/*
 * Given a controller button name and a joystick name, update our mapping structure with it
 */

static void parseElement(int64_t joy, const char *szGameButton, const char *szJoystickButton)
{
    SDL_GameControllerButton button;
    SDL_GameControllerAxis axis;
    SDL_bool invert_in = 0;
    char half_axis_in = 0;
    char half_axis_out = 0;

    if (*szGameButton == '+' || *szGameButton == '-') {
        half_axis_out = *szGameButton++;
    }

    axis = SDL_GameControllerGetAxisFromString(szGameButton);
    button = SDL_GameControllerGetButtonFromString(szGameButton);

    /* skip mapping entries that are neither a button nor an axis ("platform:Linux", "crc:...") */
    if (axis == SDL_CONTROLLER_AXIS_INVALID && button == SDL_CONTROLLER_BUTTON_INVALID) return;

    int64_t element = button;

    bindElement * bind = malloc( sizeof( bindElement ) );
    if ( !bind ) return;

    if (axis != SDL_CONTROLLER_AXIS_INVALID) element = BGC_JOY_AXIS_LEFTX - BGC_JOY_MAPPING_BASE + axis;

    bind->next = _joystickList[ joy ].mapping[ element ];

    if (axis != SDL_CONTROLLER_AXIS_INVALID) {
        bind->outType = SDL_CONTROLLER_BINDTYPE_AXIS;

        if (axis == SDL_CONTROLLER_AXIS_TRIGGERLEFT || axis == SDL_CONTROLLER_AXIS_TRIGGERRIGHT) {
            bind->out.axis.axis_min = 0;
            bind->out.axis.axis_max = SDL_JOYSTICK_AXIS_MAX;
        }
        else
        {
            if (half_axis_out == '+') {
                bind->out.axis.axis_min = 0;
                bind->out.axis.axis_max = SDL_JOYSTICK_AXIS_MAX;
            }
            else
            if (half_axis_out == '-') {
                bind->out.axis.axis_min = 0;
                bind->out.axis.axis_max = SDL_JOYSTICK_AXIS_MIN;
            }
            else
            {
                bind->out.axis.axis_min = SDL_JOYSTICK_AXIS_MIN;
                bind->out.axis.axis_max = SDL_JOYSTICK_AXIS_MAX;
            }
        }
        bind->out.axis.axis_total = bind->out.axis.axis_max - bind->out.axis.axis_min;
    }
    else
    if (button != SDL_CONTROLLER_BUTTON_INVALID) {
        bind->outType = SDL_CONTROLLER_BINDTYPE_BUTTON;
    }
    else
    {
        // Unexpected controller element
        free( bind );
        return;
    }

    if (*szJoystickButton == '+' || *szJoystickButton == '-') {
        half_axis_in = *szJoystickButton++;
    }

    if (*szJoystickButton && szJoystickButton[strlen(szJoystickButton) - 1] == '~') {      /* BGD2: con la cadena vacia leia [-1] */
        invert_in = 1;
    }

    if (szJoystickButton[0] == 'a' && isdigit((unsigned char)szJoystickButton[1])) {
        bind->inType = SDL_CONTROLLER_BINDTYPE_AXIS;
        bind->in.axis.axis = atoi(&szJoystickButton[1]);
        if (half_axis_in == '-') {
            if ( invert_in ) {
                bind->in.axis.axis_min = SDL_JOYSTICK_AXIS_MIN;
                bind->in.axis.axis_max = 0;
            }
            else
            {
                bind->in.axis.axis_min = 0;
                bind->in.axis.axis_max = SDL_JOYSTICK_AXIS_MIN;
            }
        }
        else
        {
            if (half_axis_in == '+') {
                if ( invert_in ) {
                    bind->in.axis.axis_min = SDL_JOYSTICK_AXIS_MAX;
                    bind->in.axis.axis_max = 0;
                }
                else
                {
                    bind->in.axis.axis_min = 0;
                    bind->in.axis.axis_max = SDL_JOYSTICK_AXIS_MAX;
                }
            } else {
                if ( invert_in ) {
                    bind->in.axis.axis_min = SDL_JOYSTICK_AXIS_MAX;
                    bind->in.axis.axis_max = SDL_JOYSTICK_AXIS_MIN;
                }
                else
                {
                    bind->in.axis.axis_min = SDL_JOYSTICK_AXIS_MIN;
                    bind->in.axis.axis_max = SDL_JOYSTICK_AXIS_MAX;
                }
            }
        }
        bind->in.axis.axis_total = bind->in.axis.axis_max - bind->in.axis.axis_min;
        bind->in.axis.threshold = bind->in.axis.axis_min + bind->in.axis.axis_total / 2;
    }
    else
    if (szJoystickButton[0] == 'b' && isdigit((unsigned char)szJoystickButton[1])) {
        bind->inType = SDL_CONTROLLER_BINDTYPE_BUTTON;
        bind->in.button = SDL_atoi(&szJoystickButton[1]);
    }
    else
    if (szJoystickButton[0] == 'h' && isdigit((unsigned char)szJoystickButton[1]) &&
        szJoystickButton[2] == '.' && isdigit((unsigned char)szJoystickButton[3])) {
        int64_t hat = atoi(&szJoystickButton[1]);
        int64_t mask = atoi(&szJoystickButton[3]);
        bind->inType = SDL_CONTROLLER_BINDTYPE_HAT;
        bind->in.hat.hat = hat;
        bind->in.hat.hat_mask = mask;
    }
    else
    {
        // Unexpected joystick element
        free( bind );
        return;
    }

    _joystickList[ joy ].mapping[ element ] = bind;
}

/*
 * Given a controller mapping string, update our mapping object
 */

static void ParseMapping(int64_t joy, const char *pchString)
{
    char szGameButton[20];
    char szJoystickButton[20];
    SDL_bool parseButton = 1;

    if ( !pchString ) return;

    const char *pchPos = pchString;

    int64_t i;

    // Skip GUID
    pchPos = strchr(pchPos, ',' );
    if ( !pchPos ) return;

    // Skip Name
    pchPos = strchr(pchPos + 1, ',' );
    if ( !pchPos ) return;

    memset( _joystickList[ joy ].mapping, '\0', sizeof( _joystickList[ joy ].mapping ) );

    i = 0;

    szGameButton[0] = '\0';
    szJoystickButton[0] = '\0';

    while (pchPos && *pchPos) {
        switch(*pchPos) {
            case    ':':
                    i = 0;
                    parseButton = 0;
                    break;

            case    ' ':
                    break;

            case    ',':
                    i = 0;
                    parseButton = 1;
                    parseElement( joy, szGameButton, szJoystickButton );
                    szGameButton[0] = '\0';
                    szJoystickButton[0] = '\0';
                    break;

            default:
                    if (parseButton) {
                        if ((size_t)i + 1 >= sizeof(szGameButton)) return; // Button name too large
                        szGameButton[i] = *pchPos;
                        i++;
                        szGameButton[i] = '\0';
                    }
                    else
                    {
                        if ((size_t)i + 1 >= sizeof(szJoystickButton)) return; // Joystick button name too large (idem)
                        szJoystickButton[i] = *pchPos;
                        i++;
                        szJoystickButton[i] = '\0';
                    }
                    break;

        }
        pchPos++;
    }

    /* No more values if the string was terminated by a comma. Don't report an error. */
    if (szGameButton[0] || szJoystickButton[0] ) {
        parseElement( joy, szGameButton, szJoystickButton );
    }
}

/* the mapping string is allocated by SDL and must be freed */
static void open_mapping(int64_t joy, int device_index)
{
    char *mapping = SDL_GameControllerMappingForGUID(SDL_JoystickGetGUID(_joystickList[joy].joystick));
#if SDL_VERSION_ATLEAST(2,0,9)
    /* sin entrada en la base de mandos, vale el mapeo que genera el driver (PS4) */
    if (!mapping) mapping = SDL_GameControllerMappingForDeviceIndex(device_index);
#else
    (void)device_index;
#endif
    ParseMapping(joy, mapping);
    SDL_free(mapping);
}

/*
 * Queries the button input of the joystick
 */

static int64_t _joy_query_button( int64_t joy, int64_t button ) {
    int64_t value = 0;

    bindElement * bind = _joystickList[ joy ].mapping[ button - BGC_JOY_MAPPING_BASE ];
    SDL_Joystick * joystick = _joystickList[ joy ].joystick;

    while( bind ) {
        switch ( bind->inType ) {
            case SDL_CONTROLLER_BINDTYPE_BUTTON:
                value = SDL_JoystickGetButton(joystick, bind->in.button );
                break;

            case SDL_CONTROLLER_BINDTYPE_AXIS:
                value = SDL_JoystickGetAxis(joystick, bind->in.axis.axis );
                if (bind->in.axis.axis_min < bind->in.axis.axis_max) {
                    value = value >= bind->in.axis.axis_min && value <= bind->in.axis.axis_max && value >= bind->in.axis.threshold;
                } else {
                    value = value >= bind->in.axis.axis_max && value <= bind->in.axis.axis_min && value <= bind->in.axis.threshold;
                }
                break;

            case SDL_CONTROLLER_BINDTYPE_HAT:
                value = ( SDL_JoystickGetHat(joystick, bind->in.hat.hat ) & bind->in.hat.hat_mask ) != 0;
                break;

            default:
                break;

        }
        if ( value ) break;
        bind = bind->next;
    }

    return value;
}


/*
 * Queries the axis input of the joystick
 */

static int64_t _joy_query_axis( int64_t joy, int64_t axis ) {
   int64_t value = 0;

    bindElement * bind = _joystickList[ joy ].mapping[ axis - BGC_JOY_MAPPING_BASE ];
    SDL_Joystick * joystick = _joystickList[ joy ].joystick;

    while( bind ) {
        switch ( bind->inType ) {
            case SDL_CONTROLLER_BINDTYPE_BUTTON:
                value = SDL_JoystickGetButton(joystick, bind->in.button );
                if ( value ) value = bind->out.axis.axis_max;
                else         value = bind->out.axis.axis_min;
                break;

            case SDL_CONTROLLER_BINDTYPE_AXIS:
                value = SDL_JoystickGetAxis(joystick, bind->in.axis.axis );
                if ( (value >= bind->in.axis.axis_min && value <= bind->in.axis.axis_max) ||
                     (value >= bind->in.axis.axis_max && value <= bind->in.axis.axis_min) ) {
                    if (bind->in.axis.axis_min != bind->out.axis.axis_min || bind->in.axis.axis_max != bind->out.axis.axis_max) {
                        float normalized_value = (float)(value - bind->in.axis.axis_min) / bind->in.axis.axis_total;
                        value = bind->out.axis.axis_min + (int64_t)(normalized_value * bind->out.axis.axis_total);
                    }
                } else {
                    value = 0;
                }
                break;

            case SDL_CONTROLLER_BINDTYPE_HAT:
                value = ( SDL_JoystickGetHat(joystick, bind->in.hat.hat ) & bind->in.hat.hat_mask ) != 0;
                if ( value ) value = bind->out.axis.axis_max;
                else         value = bind->out.axis.axis_min;
                break;

            default:
                break;

        }
        if ( value ) break;
        bind = bind->next;
    }

    return value;
}
/* --------------------------------------------------------------------------- */
/* Internals mapping functions end                                             */
/* --------------------------------------------------------------------------- */




/* --------------------------------------------------------------------------- */
/* bgc_joy_name_specific (int64_t JOY)                                             */
/* Returns the name for a given joystick present in the system                 */
/* --------------------------------------------------------------------------- */

char * bgc_joy_name_specific( int64_t joy ) {
    if ( joy >= 0 && joy < BGC_MAX_JOYS && _joystickList[ joy ].joystick ) {
        return ( char * ) SDL_JoystickName( _joystickList[ joy ].joystick );
    }
    return NULL;
}

/* --------------------------------------------------------------------------- */
/* bgc_joy_buttons_specific (int64_t JOY)                                          */
/* Returns the selected joystick total buttons                                 */
/* --------------------------------------------------------------------------- */

int64_t bgc_joy_buttons_specific( int64_t joy ) {
    if ( joy >= 0 && joy < BGC_MAX_JOYS && _joystickList[ joy ].joystick ) {
        return SDL_JoystickNumButtons( _joystickList[ joy ].joystick );
    }
    return 0;
}

/* --------------------------------------------------------------------------- */
/* bgc_joy_axes_specific (int64_t JOY)                                             */
/* Returns the selected joystick total axes                                    */
/* --------------------------------------------------------------------------- */

int64_t bgc_joy_axes_specific( int64_t joy ) {
    if ( joy >= 0 && joy < BGC_MAX_JOYS && _joystickList[ joy ].joystick ) {
        return SDL_JoystickNumAxes( _joystickList[ joy ].joystick );
    }
    return 0;
}

/* --------------------------------------------------------------------------- */
/* bgc_joy_get_button_specific (int64_t JOY, int64_t button)                       */
/* Returns the selected joystick state for the given button                    */
/* --------------------------------------------------------------------------- */

int64_t bgc_joy_get_button_specific( int64_t joy, int64_t button ) {
    if ( joy >= 0 && joy < BGC_MAX_JOYS && _joystickList[ joy ].joystick ) {
        if ( button >= BGC_JOY_BUTTON_A && button < BGC_JOY_BUTTON_MAX ) {
            return _joy_query_button( joy, button );
        }
        else
        if ( button >= 0 && button <= SDL_JoystickNumButtons( _joystickList[ joy ].joystick ) )
        {
            return SDL_JoystickGetButton( _joystickList[ joy ].joystick, button );
        }
    }
    return 0;
}

/* --------------------------------------------------------------------------- */
/* bgc_joy_get_position_specific (int64_t JOY, int64_t axis)                       */
/* Returns the selected joystick state for the given axis                      */
/* --------------------------------------------------------------------------- */

int64_t bgc_joy_get_position_specific( int64_t joy, int64_t axis ) {
    if ( joy >= 0 && joy < BGC_MAX_JOYS && _joystickList[ joy ].joystick ) {
        if ( axis >= BGC_JOY_AXIS_LEFTX && axis < BGC_JOY_AXIS_MAX ) {
            return _joy_query_axis( joy, axis );
        } else
        if ( axis >= 0 && axis <= SDL_JoystickNumAxes( _joystickList[ joy ].joystick ) ) {
            return SDL_JoystickGetAxis( _joystickList[ joy ].joystick, axis );
        }
    }
    return 0;
}

/* --------------------------------------------------------------------------- */
/* Added by Sandman */
/* --------------------------------------------------------------------------- */
/* --------------------------------------------------------------------------- */
/* bgc_joy_hats_specific (int64_t JOY)                                             */
/* Returns the total number of POV hats of the specified joystick              */
/* --------------------------------------------------------------------------- */

int64_t bgc_joy_hats_specific( int64_t joy ) {
    if ( joy >= 0 && joy < BGC_MAX_JOYS && _joystickList[ joy ].joystick ) {
        return SDL_JoystickNumHats( _joystickList[ joy ].joystick );
    }
    return 0;
}

/* --------------------------------------------------------------------------- */
/* bgc_joy_balls_specific (int64_t JOY)                                            */
/* Returns the total number of balls of the specified joystick                 */
/* --------------------------------------------------------------------------- */

int64_t bgc_joy_balls_specific( int64_t joy ) {
    if ( joy >= 0 && joy < BGC_MAX_JOYS && _joystickList[ joy ].joystick ) {
        return SDL_JoystickNumBalls( _joystickList[ joy ].joystick );
    }
    return 0;
}

/* --------------------------------------------------------------------------- */
/* bgc_joy_get_hat_specific (int64_t JOY, int64_t HAT)                             */
/* Returns the state of the specfied hat on the specified joystick             */
/* --------------------------------------------------------------------------- */

int64_t bgc_joy_get_hat_specific( int64_t joy, int64_t hat ) {
    if ( joy >= 0 && joy < BGC_MAX_JOYS && _joystickList[ joy ].joystick ) {
        if ( hat >= 0 && hat <= SDL_JoystickNumHats( _joystickList[ joy ].joystick ) ) {
            return SDL_JoystickGetHat( _joystickList[ joy ].joystick, hat );
        }
    }
    return 0;
}

/* --------------------------------------------------------------------------- */
/* bgc_joy_get_ball_specific (int64_t JOY, int64_t BALL, int64_t* dx, int64_t* dy) */
/* Returns the state of the specfied ball on the specified joystick            */
/* --------------------------------------------------------------------------- */

int64_t bgc_joy_get_ball_specific( int64_t joy, int64_t ball, int64_t * dx, int64_t * dy ) {
    if ( joy >= 0 && joy < BGC_MAX_JOYS && _joystickList[ joy ].joystick ) {
        if ( ball >= 0 && ball <= SDL_JoystickNumBalls( _joystickList[ joy ].joystick ) ) {
            int _dx, _dy;
            int64_t r = SDL_JoystickGetBall( _joystickList[ joy ].joystick, ball, &_dx, &_dy );
            * dx = ( int64_t ) _dx;
            * dy = ( int64_t ) _dy;
            return r;
        }
    }
    return -1;
}

/* --------------------------------------------------------------------------- */

#if SDL_VERSION_ATLEAST(2, 0, 14)
/* SDL solo da los sensores por la API de game controller: se abre aparte del joystick, en la primera lectura */
static int64_t joy_get_sensor( int64_t joy, SDL_SensorType type, float * x, float * y, float * z ) {
    float data[ 3 ];
    SDL_GameController * gc;

    if ( joy < 0 || joy >= BGC_MAX_JOYS || !_joystickList[ joy ].joystick ) return -1;

    gc = _joystickList[ joy ].controller;
    if ( !gc ) {
        int i;
        if ( !SDL_WasInit( SDL_INIT_GAMECONTROLLER ) && SDL_InitSubSystem( SDL_INIT_GAMECONTROLLER ) ) return -1;
        for ( i = 0; i < SDL_NumJoysticks(); i++ ) {
            if ( SDL_JoystickGetDeviceInstanceID( i ) != _joystickList[ joy ].instanceID ) continue;
            if ( SDL_IsGameController( i ) ) gc = SDL_GameControllerOpen( i );
            break;
        }
        if ( !gc ) return -1;
        _joystickList[ joy ].controller = gc;
    }

    if ( !SDL_GameControllerHasSensor( gc, type ) ) return -1;
    if ( !SDL_GameControllerIsSensorEnabled( gc, type ) ) {
        if ( SDL_GameControllerSetSensorEnabled( gc, type, SDL_TRUE ) ) return -1;
        SDL_GameControllerUpdate();
    }
    if ( SDL_GameControllerGetSensorData( gc, type, data, 3 ) ) return -1;

    if ( x ) *x = data[ 0 ];
    if ( y ) *y = data[ 1 ];
    if ( z ) *z = data[ 2 ];
    return 0;
}
#endif

#ifdef __lv2ppu__
/* SIXAXIS, through our SDL2 patch (vendor/patches/sdl2-psl1ght-joystick-sensors.patch). Weak: with an SDL2 without it
   there is no sensor. Three axis accelerometer (about 113 units per g) and a single gyroscope axis, the vertical one
   (about 123 units per 90 degrees per second), all centered on 512 */
extern int SDL_PSL1GHT_JoystickGetSensor( SDL_Joystick * joystick, unsigned short raw[ 4 ] ) __attribute__((weak));

static int64_t joy_get_sixaxis( int64_t joy, int gyro, float * x, float * y, float * z ) {
    unsigned short raw[ 4 ];
    float data[ 3 ] = { 0, 0, 0 };
    int i;

    if ( !SDL_PSL1GHT_JoystickGetSensor || joy < 0 || joy >= BGC_MAX_JOYS || !_joystickList[ joy ].joystick ) return -1;
    if ( SDL_PSL1GHT_JoystickGetSensor( _joystickList[ joy ].joystick, raw ) ) return -1;

    if ( gyro ) data[ 1 ] = ( raw[ 3 ] - 512 ) / 123.0f * 1.57079633f;
    else for ( i = 0; i < 3; i++ ) data[ i ] = -( raw[ i ] - 512 ) / 113.0f * 9.80665f;

    if ( x ) *x = data[ 0 ];
    if ( y ) *y = data[ 1 ];
    if ( z ) *z = data[ 2 ];
    return 0;
}
#endif

/* --------------------------------------------------------------------------- */

int64_t bgc_joy_get_accel_specific( int64_t joy, float * x, float * y, float * z ) {
#ifdef __lv2ppu__
    return joy_get_sixaxis( joy, 0, x, y, z );
#elif SDL_VERSION_ATLEAST(2, 0, 14)
    return joy_get_sensor( joy, SDL_SENSOR_ACCEL, x, y, z );
#else
    return -1;
#endif
}

/* --------------------------------------------------------------------------- */

int64_t bgc_joy_get_gyro_specific( int64_t joy, float * x, float * y, float * z ) {
#ifdef __lv2ppu__
    return joy_get_sixaxis( joy, 1, x, y, z );
#elif SDL_VERSION_ATLEAST(2, 0, 14)
    return joy_get_sensor( joy, SDL_SENSOR_GYRO, x, y, z );
#else
    return -1;
#endif
}

/* --------------------------------------------------------------------------- */
/* bgc_joy_powerlevel_specific (int64_t JOY)                                       */
/* Returns the joystick battery level                                          */
/* --------------------------------------------------------------------------- */

int64_t bgc_joy_powerlevel_specific( int64_t joy ) {
    if ( joy >= 0 && joy < BGC_MAX_JOYS && _joystickList[ joy ].joystick ) {
        return SDL_JoystickCurrentPowerLevel( _joystickList[ joy ].joystick );
    }
    return 0;
}

/* --------------------------------------------------------------------------- */
/* bgc_joy_is_attached_specific (int64_t JOY)                                      */
/* Returns if joystick is attached                                             */
/* --------------------------------------------------------------------------- */

int64_t bgc_joy_is_attached_specific( int64_t joy ) {
#if 0
    if ( joy < 0 || joy >= BGC_MAX_JOYS || !_joystickList[ joy ].joystick ) return 0;
    return ( SDL_JoystickGetAttached( _joystickList[ joy ].joystick ) );
#else
    if ( joy < 0 || joy >= BGC_MAX_JOYS ) return 0;
    return _joystickList[ joy ].joystick != 0;
#endif
}

/* --------------------------------------------------------------------------- */
/* bgc_joy_num ()                                                                  */
/* Returns the number of joysticks present in the system                       */
/* --------------------------------------------------------------------------- */

int64_t bgc_joy_num( void ) {
    return SDL_NumJoysticks();
}

/* --------------------------------------------------------------------------- */
/* bgc_joy_select (int64_t JOY)                                                    */
/* Returns the selected joystick number                                        */
/* --------------------------------------------------------------------------- */

int64_t bgc_joy_select( int64_t joy ) {
    if ( joy < 0 || joy >= BGC_MAX_JOYS ) return -1;
    return ( _selected_joystick = joy );
}

/* --------------------------------------------------------------------------- */
/* bgc_joy_name ()                                                                 */
/* Returns the name for the selected joystick                                  */
/* --------------------------------------------------------------------------- */

char * bgc_joy_name( void ) {
    return bgc_joy_name_specific( _selected_joystick );
}

/* --------------------------------------------------------------------------- */
/* bgc_joy_buttons ()                                                              */
/* Returns the selected joystick total buttons                                 */
/* --------------------------------------------------------------------------- */

int64_t bgc_joy_buttons( void ) {
    return bgc_joy_buttons_specific( _selected_joystick );
}

/* --------------------------------------------------------------------------- */
/* bgc_joy_axes ()                                                                 */
/* Returns the selected joystick total axes                                    */
/* --------------------------------------------------------------------------- */

int64_t bgc_joy_axes( void ) {
    return bgc_joy_axes_specific( _selected_joystick );
}

/* --------------------------------------------------------------------------- */
/* bgc_joy_get_button ( int64_t button )                                           */
/* Returns the selected joystick state for the given button                    */
/* --------------------------------------------------------------------------- */

int64_t bgc_joy_get_button( int64_t button ) {
    return bgc_joy_get_button_specific( _selected_joystick, button );
}

/* --------------------------------------------------------------------------- */
/* bgc_joy_get_position ( int64_t axis )                                           */
/* Returns the selected joystick state for the given axis                      */
/* --------------------------------------------------------------------------- */

int64_t bgc_joy_get_position( int64_t axis ) {
    return bgc_joy_get_position_specific( _selected_joystick, axis );
}

/* --------------------------------------------------------------------------- */
/* bgc_joy_hats ()                                                                 */
/* Returns the total number of POV hats of the current selected joystick       */
/* --------------------------------------------------------------------------- */

int64_t bgc_joy_hats( void ) {
    return bgc_joy_hats_specific( _selected_joystick );
}

/* --------------------------------------------------------------------------- */
/* bgc_joy_balls ()                                                                */
/* Returns the total number of balls of the current selected joystick          */
/* --------------------------------------------------------------------------- */

int64_t bgc_joy_balls( void ) {
    return bgc_joy_balls_specific( _selected_joystick );
}

/* --------------------------------------------------------------------------- */
/* bgc_joy_get_hat (int64_t HAT)                                                   */
/* Returns the state of the specfied hat on the current selected joystick      */
/* --------------------------------------------------------------------------- */

int64_t bgc_joy_get_hat( int64_t hat ) {
    return bgc_joy_get_hat_specific( _selected_joystick, hat );
}

/* --------------------------------------------------------------------------- */
/* bgc_joy_get_ball (int64_t BALL, int64_t* dx, int64_t* dy)                       */
/* Returns the state of the specfied ball on the current selected joystick     */
/* --------------------------------------------------------------------------- */

int64_t bgc_joy_get_ball( int64_t ball, int64_t * dx, int64_t * dy ) {
    return bgc_joy_get_ball_specific( _selected_joystick, ball, dx, dy );
}

/* --------------------------------------------------------------------------- */

int64_t bgc_joy_get_accel( float * x, float * y, float * z ) {
    return bgc_joy_get_accel_specific( _selected_joystick, x, y, z );
}

/* --------------------------------------------------------------------------- */

int64_t bgc_joy_get_gyro( float * x, float * y, float * z ) {
    return bgc_joy_get_gyro_specific( _selected_joystick, x, y, z );
}

/* --------------------------------------------------------------------------- */
/* bgc_joy_powerlevel ()                                                           */
/* Returns the joystick battery level                                          */
/* --------------------------------------------------------------------------- */

int64_t bgc_joy_powerlevel( void ) {
    return bgc_joy_powerlevel_specific( _selected_joystick );
}

/* --------------------------------------------------------------------------- */
/* bgc_joy_is_attached ()                                                          */
/* Returns if selected joystick is attached                                    */
/* --------------------------------------------------------------------------- */

int64_t bgc_joy_is_attached( void ) {
    return bgc_joy_is_attached_specific( _selected_joystick);
}

/* --------------------------------------------------------------------------- */
/* bgc_joy_type_specific(int64_t joy)                                              */
/* Returns the type of the specified joystick                                  */
/* --------------------------------------------------------------------------- */

int bgc_joy_type_specific(int64_t joy) {
    if (joy >= 0 && joy < BGC_MAX_JOYS && _joystickList[joy].joystick) {
        return SDL_JoystickGetType(_joystickList[joy].joystick);
    }
    return SDL_JOYSTICK_TYPE_UNKNOWN;
}

/* --------------------------------------------------------------------------- */
/* bgc_joy_type()                                                                  */
/* Returns the type of the current selected joystick                           */
/* --------------------------------------------------------------------------- */

int bgc_joy_type(void) {
    return bgc_joy_type_specific(_selected_joystick);
}

/* --------------------------------------------------------------------------- */
/* bgc_joy_has_led_specific(int64_t joy)                                           */
/* Checks if the specified joystick has an LED                                 */
/* --------------------------------------------------------------------------- */

int bgc_joy_has_led_specific(int64_t joy) {
#ifndef __lv2ppu__
    if (joy >= 0 && joy < BGC_MAX_JOYS && _joystickList[joy].joystick) {
        return SDL_JoystickHasLED(_joystickList[joy].joystick);
    }
#endif
    return 0;
}

/* --------------------------------------------------------------------------- */
/* bgc_joy_has_led()                                                               */
/* Checks if the current selected joystick has an LED                          */
/* --------------------------------------------------------------------------- */

int bgc_joy_has_led(void) {
    return bgc_joy_has_led_specific(_selected_joystick);
}

/* --------------------------------------------------------------------------- */
/* bgc_joy_has_rumble_specific(int64_t joy)                                        */
/* Checks if the specified joystick has rumble capability                      */
/* --------------------------------------------------------------------------- */

int bgc_joy_has_rumble_specific(int64_t joy) {
    if (joy >= 0 && joy < BGC_MAX_JOYS && _joystickList[joy].joystick) {
#ifdef __lv2ppu__
        return 1;
#elif defined( __SWITCH__ )
        return 1;
#else
        return SDL_JoystickHasRumble(_joystickList[joy].joystick);
#endif
    }
    return 0;
}

/* --------------------------------------------------------------------------- */
/* bgc_joy_has_rumble()                                                            */
/* Checks if the current selected joystick has rumble capability               */
/* --------------------------------------------------------------------------- */

int bgc_joy_has_rumble(void) {
    return bgc_joy_has_rumble_specific(_selected_joystick);
}

/* --------------------------------------------------------------------------- */
/* bgc_joy_has_rumble_triggers_specific(int64_t joy)                               */
/* Checks if the specified joystick has rumble with triggers capability        */
/* --------------------------------------------------------------------------- */

int bgc_joy_has_rumble_triggers_specific(int64_t joy) {
    if (joy >= 0 && joy < BGC_MAX_JOYS && _joystickList[joy].joystick) {
#ifdef __lv2ppu__
        return 0;
#elif defined( __SWITCH__ )
        return 1;
#else
        return SDL_JoystickHasRumbleTriggers(_joystickList[joy].joystick);
#endif
    }
    return 0;
}

/* --------------------------------------------------------------------------- */
/* bgc_joy_has_rumble_triggers()                                                   */
/* Checks if the current selected joystick has rumble with triggers capability */
/* --------------------------------------------------------------------------- */

int bgc_joy_has_rumble_triggers(void) {
    return bgc_joy_has_rumble_triggers_specific(_selected_joystick);
}

/* -------------------------------------------------------------------------------------------- */
/* bgc_joy_set_specific(int64_t joy, int64_t element, int64_t arg1, int64_t arg2, int64_t arg3 )    */
/* Sets specific data for the specified joystick and element.                                   */
/* -------------------------------------------------------------------------------------------- */

int64_t bgc_joy_set_specific(int64_t joy, int64_t element, int64_t arg1, int64_t arg2, int64_t arg3) {
    if (joy >= 0 && joy < BGC_MAX_JOYS && _joystickList[joy].joystick) {
        switch (element) {
            case BGC_JOY_SET_RUMBLE:
                return SDL_JoystickRumble(_joystickList[joy].joystick, (Uint16)arg1 /*low_frequency_rumble*/, (Uint16)arg2 /*high_frequency_rumble*/, (Uint32)arg3 /*duration_ms*/);

            case BGC_JOY_SET_RUMBLE_TRIGGERS:
#ifdef __lv2ppu__
                return 0;
#else
                return SDL_JoystickRumbleTriggers(_joystickList[joy].joystick, (Uint16)arg1 /*left_rumble*/, (Uint16)arg2 /*right_rumble*/, (Uint32)arg3 /*duration_ms*/);
#endif
            case BGC_JOY_SET_LED:
#ifdef __lv2ppu__
                return 0;
#else
                return SDL_JoystickSetLED(_joystickList[joy].joystick, (Uint8)arg1 /*red*/, (Uint8)arg2 /*green*/, (Uint8)arg3 /*blue*/);
#endif

#ifdef JOY_SEND_EFFECT_ENABLED
            case BGC_JOY_SET_SEND_EFFECT:
                return SDL_JoystickSendEffect(_joystickList[joy].joystick, (const void *)arg1 /*data*/, (int)arg2 /*size*/);
#endif
        }
    }

    return -1;
}

/* --------------------------------------------------------------------------- */
/* bgc_joy_query_specific(int64_t joy, int64_t element)                            */
/* Provides specific information about the specified joystick and element.     */
/* --------------------------------------------------------------------------- */

int64_t bgc_joy_query_specific( int64_t joy, int64_t element, int64_t arg1 ) {
    if ( joy >= 0 && joy < BGC_MAX_JOYS && _joystickList[ joy ].joystick ) {
        switch( element ) {
            case BGC_JOY_QUERY_ATTACHED:
                return bgc_joy_is_attached_specific( joy );

            case BGC_JOY_QUERY_HAS_LED:
                return bgc_joy_has_led_specific( joy );

            case BGC_JOY_QUERY_HAS_RUMBLE:
                return bgc_joy_has_rumble_specific( joy );

            case BGC_JOY_QUERY_HAS_RUMBLE_TRIGGERS:
                return bgc_joy_has_rumble_triggers_specific( joy );

            case BGC_JOY_QUERY_NAME:
                return ( int64_t )( intptr_t ) bgc_joy_name_specific( joy );

            case BGC_JOY_QUERY_TYPE:
                return bgc_joy_type_specific( joy );

            case BGC_JOY_QUERY_POWERLEVEL:
                return bgc_joy_powerlevel_specific( joy );

            case BGC_JOY_QUERY_HAS:
                if ( arg1 < BGC_JOY_MAPPING_BASE || arg1 >= BGC_JOY_AXIS_MAX ) return 0;
                return _joystickList[ joy ].mapping[ arg1 - BGC_JOY_MAPPING_BASE ] != NULL;

            case BGC_JOY_QUERY_HAS_BUTTON:
                if ( arg1 < BGC_JOY_MAPPING_BASE || arg1 >= BGC_JOY_BUTTON_MAX ) return 0;
                return _joystickList[ joy ].mapping[ arg1 - BGC_JOY_MAPPING_BASE ] != NULL;

            case BGC_JOY_QUERY_HAS_AXIS:
                if ( arg1 < BGC_JOY_BUTTON_MAX || arg1 >= BGC_JOY_AXIS_MAX ) return 0;
                return _joystickList[ joy ].mapping[ arg1 - BGC_JOY_MAPPING_BASE ] != NULL;

            case BGC_JOY_BUTTON_A:
            case BGC_JOY_BUTTON_B:
            case BGC_JOY_BUTTON_X:
            case BGC_JOY_BUTTON_Y:
            case BGC_JOY_BUTTON_BACK:
            case BGC_JOY_BUTTON_GUIDE:
            case BGC_JOY_BUTTON_START:
            case BGC_JOY_BUTTON_LEFTSTICK:
            case BGC_JOY_BUTTON_RIGHTSTICK:
            case BGC_JOY_BUTTON_LEFTSHOULDER:
            case BGC_JOY_BUTTON_RIGHTSHOULDER:
            case BGC_JOY_BUTTON_DPAD_UP:
            case BGC_JOY_BUTTON_DPAD_DOWN:
            case BGC_JOY_BUTTON_DPAD_LEFT:
            case BGC_JOY_BUTTON_DPAD_RIGHT:
#ifndef __lv2ppu__
            case BGC_JOY_BUTTON_MISC1:
            case BGC_JOY_BUTTON_PADDLE1:
            case BGC_JOY_BUTTON_PADDLE2:
            case BGC_JOY_BUTTON_PADDLE3:
            case BGC_JOY_BUTTON_PADDLE4:
            case BGC_JOY_BUTTON_TOUCHPAD:
#endif
                return _joy_query_button( joy, element );

            case BGC_JOY_AXIS_LEFTX:
            case BGC_JOY_AXIS_LEFTY:
            case BGC_JOY_AXIS_RIGHTX:
            case BGC_JOY_AXIS_RIGHTY:
            case BGC_JOY_AXIS_TRIGGERLEFT:
            case BGC_JOY_AXIS_TRIGGERRIGHT:
                return _joy_query_axis( joy, element );
        }
    }

    switch( element ) {
        case BGC_JOY_QUERY_FIRST_ATTACHED:
            for ( int i = 0; i < BGC_MAX_JOYS; i++ ) if ( _joystickList[ i ].joystick ) return i;
            return -1;
    }

    return 0;
}

/* --------------------------------------------------------------------------- */
/* Initialization functions of the module/plugin                               */
/* --------------------------------------------------------------------------- */

int bgc__joy_init(void) {
    int64_t i;

    memset( _joystickList, 0, sizeof( _joystickList ) );
    _selected_joystick = -1;

    if ( !SDL_WasInit( SDL_INIT_JOYSTICK ) ) {
        SDL_InitSubSystem( SDL_INIT_JOYSTICK );
        SDL_JoystickEventState( SDL_ENABLE );
    }

    bgc_platform_enable_event_range(SDL_JOYDEVICEADDED, SDL_JOYDEVICEREMOVED);

    int max_joys = SDL_NumJoysticks();

    /* Open all joysticks */
    if ( max_joys > BGC_MAX_JOYS ) {
        SDL_LogWarn( SDL_LOG_CATEGORY_APPLICATION, "[JOY] maximum number of joysticks exceeded (%i>%i)", ( int ) max_joys, BGC_MAX_JOYS );
        max_joys = BGC_MAX_JOYS;
    }

    for ( i = 0; i < max_joys; i++ ) {
        _joystickList[i].joystick = SDL_JoystickOpen( i );
        if ( _joystickList[ i ].joystick ) {
            _joystickList[i].instanceID = SDL_JoystickInstanceID( _joystickList[i].joystick );
            open_mapping(i, (int)i);
        } else {
            SDL_LogWarn( SDL_LOG_CATEGORY_APPLICATION, "[JOY] Failed to open joystick '%i'", ( int ) i );
        }
    }

    for ( ; i < BGC_MAX_JOYS; i++ ) {
        _joystickList[i].joystick = NULL;
        _joystickList[i].instanceID = -1;
    }

    SDL_JoystickUpdate();

    return 0;
}

/* ----------------------------------------------------------------- */

void bgc__joy_exit(void) {
    int64_t i;


    for ( i = 0; i < BGC_MAX_JOYS; i++ ) {
        close_controller( i );
        if ( _joystickList[ i ].joystick ) SDL_JoystickClose( _joystickList[ i ].joystick );
        _joystickList[ i ].joystick = NULL;
        _joystickList[ i ].instanceID = -1;
        free_mapping( i );
    }

    if ( SDL_WasInit( SDL_INIT_GAMECONTROLLER ) ) SDL_QuitSubSystem( SDL_INIT_GAMECONTROLLER );
    if ( SDL_WasInit( SDL_INIT_JOYSTICK ) ) SDL_QuitSubSystem( SDL_INIT_JOYSTICK );
}

/* ----------------------------------------------------------------- */

void bgc__joy_process(void) {
    SDL_Event e;

#if 0
    /* Joystick events */
    SDL_JOYAXISMOTION  = 0x600, /**< Joystick axis motion */
    SDL_JOYBALLMOTION,          /**< Joystick trackball motion */
    SDL_JOYHATMOTION,           /**< Joystick hat position change */
    SDL_JOYBUTTONDOWN,          /**< Joystick button pressed */
    SDL_JOYBUTTONUP,            /**< Joystick button released */
    SDL_JOYDEVICEADDED,         /**< A new joystick has been inserted into the system */
    SDL_JOYDEVICEREMOVED,       /**< An opened joystick has been removed */
    SDL_JOYBATTERYUPDATED,      /**< Joystick battery level change */
#endif

    while (SDL_PeepEvents(&e, 1, SDL_GETEVENT, SDL_JOYDEVICEADDED, SDL_JOYDEVICEREMOVED) > 0) {
        if (e.type == SDL_JOYDEVICEADDED) {
            SDL_LogDebug( SDL_LOG_CATEGORY_APPLICATION, "SDL_JOYDEVICEADDED" );
            int64_t device_index = e.jdevice.which;
            for (int j = 0; j < BGC_MAX_JOYS; j++) {
                // Add joy to list
                if (_joystickList[j].instanceID == -1) {
                    _joystickList[j].joystick = SDL_JoystickOpen(device_index);
                    if (_joystickList[j].joystick) {
                        _joystickList[j].instanceID = SDL_JoystickInstanceID(_joystickList[j].joystick); // instanceID;
                        open_mapping(j, device_index);
                    }
                    break;
                }
            }
        } else if (e.type == SDL_JOYDEVICEREMOVED) {
            SDL_LogDebug( SDL_LOG_CATEGORY_APPLICATION, "SDL_JOYDEVICEREMOVED" );
            int64_t instanceID = e.jdevice.which;
            for (int j = 0; j < BGC_MAX_JOYS; j++) {
                // Remove joy from list
                if (_joystickList[j].instanceID == instanceID) {
                    close_controller( j );
                    SDL_JoystickClose(_joystickList[j].joystick);
                    _joystickList[j].instanceID = -1;
                    _joystickList[j].joystick = NULL;

                    // Free mapping and clear the pointers, since the slot may be reused
                    free_mapping( j );
                    break;
                }
            }
        }
    }
}
