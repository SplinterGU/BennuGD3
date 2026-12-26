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

#include <bgdcore/gfx.h>
#include "gfx_priv.h"
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include <SDL.h>
#ifdef __EMSCRIPTEN__
#include <emscripten.h>
extern double bgc__web_frame_due;
#endif

/* --------------------------------------------------------------------------- */

#define FPS_INTIAL_VALUE    60
#define FPS_INTIAL_SKIP     2

/* --------------------------------------------------------------------------- */

int64_t bgc_gfx_fps_value = FPS_INTIAL_VALUE;
int64_t bgc_gfx_max_jump = FPS_INTIAL_SKIP;
double bgc_gfx_frame_ms = 1000.0 / FPS_INTIAL_VALUE; /* 40.0; */

uint64_t bgc_gfx_frames_count = 0;
int64_t bgc_gfx_last_frame_ticks = 0;
int64_t bgc_gfx_jump = 0;

int64_t bgc_gfx_FPS_count = 0;
int64_t bgc_gfx_FPS_init = 0;

int64_t bgc_gfx_FPS_count_sync = 0;
int64_t bgc_gfx_FPS_init_sync = 0;

double bgc_gfx_ticks_per_frame = 0.0;
double bgc_gfx_fps_partial = 0.0;

/* --------------------------------------------------------------------------- */
/* Inicializaci�n y controles de tiempo                                        */
/* --------------------------------------------------------------------------- */

/*
 *  FUNCTION : bgc_gfx_set_fps
 *
 *  Change the game fps and frameskip values
 *
 *  PARAMS :
 *      fps         New number of frames per second
 *      bgc_gfx_jump        New value of maximum frameskip
 *
 *  RETURN VALUE :
 *      None
 */

void bgc_gfx_set_fps( int64_t fps, int64_t skip ) {
    if ( fps == bgc_gfx_fps_value && skip == bgc_gfx_max_jump ) return;

    bgc_gfx_frame_ms = fps ? 1000.0 / ( double ) fps : 0.0;
    bgc_gfx_max_jump = skip;
    bgc_gfx_fps_value = ( int64_t ) fps;

    bgc_gfx_FPS_init_sync = bgc_gfx_FPS_init = 0;
    bgc_gfx_FPS_count_sync = bgc_gfx_FPS_count = 0;

    bgc_gfx_jump = 0;
}

/* --------------------------------------------------------------------------- */
/*
 *  FUNCTION : bgc_gfx_wait_frame
 *
 *  Wait for the next frame start.
 *
 *  PARAMS :
 *      None
 *
 *  RETURN VALUE :
 *      None
 */

void bgc_gfx_wait_frame() {
    int64_t frame_ticks;

    bgc_gfx_state.frame_info.frames_count = ++bgc_gfx_frames_count;

    /* -------------- */

    /* Tomo Tick actual */
#if defined(TARGET_GP2X_WIZ) || defined(TARGET_CAANOO)
    frame_ticks = bgdrtm_ptimer_get_ticks_us() / 1000L;
#else
    frame_ticks = SDL_GetTicks();
#endif
    if ( !bgc_gfx_FPS_init_sync ) {
#if defined(TARGET_GP2X_WIZ) || defined(TARGET_CAANOO)
        bgc_gfx_FPS_init_sync = bgc_gfx_FPS_init = bgdrtm_ptimer_get_ticks_us() / 1000L;
#else
        bgc_gfx_FPS_init_sync = bgc_gfx_FPS_init = SDL_GetTicks();
#endif
        bgc_gfx_FPS_count_sync = bgc_gfx_FPS_count = 0;
        bgc_gfx_jump = 0;

        /* Tiempo inicial del nuevo frame */
        bgc_gfx_last_frame_ticks = frame_ticks;

        return;
    }

    /* Tiempo transcurrido total del ejecucion del ultimo frame (Frame time en ms) */
    * ( double * ) &bgc_gfx_state.frame_info.frame_time = ( frame_ticks - bgc_gfx_last_frame_ticks ) / 1000.0f;

    /* -------------- */

    bgc_gfx_FPS_count++;

    /* -------------- */

    if ( bgc_gfx_fps_value ) {
        bgc_gfx_FPS_count_sync++;

        bgc_gfx_ticks_per_frame = ( ( double ) ( frame_ticks - bgc_gfx_FPS_init_sync ) ) / ( double ) bgc_gfx_FPS_count_sync;
        bgc_gfx_fps_partial = 1000.0 / bgc_gfx_ticks_per_frame;

        if ( bgc_gfx_fps_partial == bgc_gfx_fps_value ) {
            bgc_gfx_FPS_init_sync = frame_ticks;
            bgc_gfx_FPS_count_sync = 0;
            bgc_gfx_jump = 0;
        }
        else if ( bgc_gfx_fps_partial > bgc_gfx_fps_value ) {
            int32_t delay = bgc_gfx_FPS_count_sync * bgc_gfx_frame_ms - ( frame_ticks - bgc_gfx_FPS_init_sync );

            if ( delay > 0 ) {
#if defined(TARGET_GP2X_WIZ) || defined(TARGET_CAANOO)
            {
                    unsigned long ta = bgdrtm_ptimer_get_ticks_us(), te = ta + delay * 1000;
                    if ( ta > te ) while ( bgdrtm_ptimer_get_ticks_us() > te );
                    while ( bgdrtm_ptimer_get_ticks_us() < te );
                }
#elif defined(__EMSCRIPTEN__)
                bgc__web_frame_due = emscripten_get_now() + delay;   /* the page cannot sleep: the next frame waits */
#else
                SDL_Delay( delay );
#endif
                /* Reajust after delay */
#if defined(TARGET_GP2X_WIZ) || defined(TARGET_CAANOO)
                frame_ticks = bgdrtm_ptimer_get_ticks_us() / 1000L;
#elif defined(__EMSCRIPTEN__)
                frame_ticks += delay;
#else
                frame_ticks = SDL_GetTicks();
#endif
                bgc_gfx_ticks_per_frame = ( ( double ) ( frame_ticks - bgc_gfx_FPS_init_sync ) ) / ( double ) bgc_gfx_FPS_count_sync;
                bgc_gfx_fps_partial = 1000.0 / bgc_gfx_ticks_per_frame;
            }

            bgc_gfx_jump = 0;
        } else {
            if ( bgc_gfx_jump < bgc_gfx_max_jump ) /* Como no me alcanza el tiempo, voy a hacer skip */
                bgc_gfx_jump++; /* No dibujar el frame */
            else {
                bgc_gfx_FPS_init_sync = frame_ticks;
                bgc_gfx_FPS_count_sync = 0;
                bgc_gfx_jump = 0;
            }
        }
    }

    /* Si paso 1 segundo o mas desde la ultima lectura */
    if ( frame_ticks - bgc_gfx_FPS_init >= 1000 ) {
        if ( bgc_gfx_fps_value ) {
            bgc_gfx_state.frame_info.speed_gauge = bgc_gfx_FPS_count /*bgc_gfx_fps_partial*/ * 100.0 / bgc_gfx_fps_value;
        } else {
            bgc_gfx_state.frame_info.speed_gauge = 100;
        }

        bgc_gfx_state.frame_info.fps = bgc_gfx_FPS_count;

        bgc_gfx_FPS_init = frame_ticks;
        bgc_gfx_FPS_count = 0;
    }

    /* Tiempo inicial del nuevo frame */
    bgc_gfx_last_frame_ticks = frame_ticks;
}

/* --------------------------------------------------------------------------- */

void bgc_gfx_draw_frame() {
    if ( bgc_gfx_jump ) return;

    /* Set Viewport */
//    SDL_RenderSetViewport( bgc_gfx_gRenderer, NULL );

    /* Clear screen */
#ifdef BGC_GFX_SDL_RENDERER
    SDL_SetRenderDrawColor( bgc_gfx_gRenderer, 0x00, 0x00, 0x00, 0xFF );
    SDL_RenderClear( bgc_gfx_gRenderer );
#endif
#ifdef BGC_GFX_SDL_GPU
    GPU_Clear( bgc_gfx_gRenderer );
#endif

    bgc_graph * background = NULL;
    int64_t background_graph = bgc_gfx_state.background.graph;

    /* Put background */
    if ( background_graph && ( background = bgc_gfx_bitmap_get( bgc_gfx_state.background.file, background_graph ) ) ) {
        double sizex = bgc_gfx_state.background.size_x,
               sizey = bgc_gfx_state.background.size_y;
        if ( sizex == 100.0 && sizey == 100.0 ) sizex = sizey = bgc_gfx_state.background.size;

        bgc_gfx_shader_activate( ( bgc_shader * ) ( intptr_t ) bgc_gfx_state.background.shader );
        bgc_shader_parameters * shader_params = ( bgc_shader_parameters * ) ( intptr_t ) bgc_gfx_state.background.shader_params;
        if ( shader_params ) bgc_gfx_shader_apply_parameters( shader_params );

        bgc_gfx_blit( NULL,
                 NULL,
                 bgc_gfx_scr_width / 2.0,
                 bgc_gfx_scr_height / 2.0,
                 bgc_gfx_state.background.flags,
                 bgc_gfx_state.background.angle,
                 sizex,
                 sizey,
                 BGC_POINT_UNDEFINED,
                 BGC_POINT_UNDEFINED,
                 background,
                 NULL,
                 255,
                 bgc_gfx_state.background.color_r,
                 bgc_gfx_state.background.color_g,
                 bgc_gfx_state.background.color_b,
                 bgc_gfx_state.background.blendmode,
                 (&bgc_gfx_state.background.custom_blendmode)
                );
    }

    /* Update the object list */
    bgc_gfx_update_objects();

    /* Dump everything */
    bgc_gfx_draw_objects();

    /* que lo que dibuje el programa en sus graficos no herede el ultimo shader */
    bgc_gfx_shader_activate( NULL );

//    if ( bgc_gfx_fade_on || bgc_gfx_fade_set ) gr_fade_step();

    //Update screen
#ifdef BGC_GFX_SDL_RENDERER
    bgc_gfx_present();
    SDL_RenderSetClipRect( bgc_gfx_gRenderer, NULL );
#endif
#ifdef BGC_GFX_SDL_GPU
    bgc_gfx_present();
    bgc_gfx_bitmap_release_deferred();
#endif
}

/* --------------------------------------------------------------------------- */

void bgc_gfx_frame_init() {
#ifndef TARGET_DINGUX_A320
    if ( !SDL_WasInit( SDL_INIT_TIMER ) ) SDL_InitSubSystem( SDL_INIT_TIMER );
#endif
}

/* --------------------------------------------------------------------------- */

void bgc_gfx_frame_exit() {
#ifndef TARGET_DINGUX_A320
    if ( SDL_WasInit( SDL_INIT_TIMER ) ) SDL_QuitSubSystem( SDL_INIT_TIMER );
#endif
}

/* --------------------------------------------------------------------------- */
