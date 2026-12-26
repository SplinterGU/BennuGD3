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

/* --------------------------------------------------------------------------- */

#include <bgdcore/rterror.h>
#include <bgdcore/gfx.h>
#include "gfx_priv.h"
#include <stdlib.h>
#include <inttypes.h>                   /* PRIX32: en MinGW no llegaba por otra cabecera */
#include <string.h>

#ifdef _WIN32
#include <initguid.h>
#include "ddraw.h"
#endif

#ifdef BGC_GFX_SDL_GPU
#ifdef BGC_VULKAN
#include <SDL_vulkan.h>
#endif
#if defined(__ORBIS__)
/* PS4: solo Vulkan, no hay OpenGL */
#elif defined(__APPLE__)
#include <OpenGL/gl.h>
#elif __ANDROID__
#include <GLES2/gl2.h>
#elif defined(__lv2ppu__)
#define GL3_PROTOTYPES
#include <GL3/gl3.h>
#else
#include <GL/gl.h>
#endif
#endif

/* la ventana ya esta creada con Vulkan o con OpenGL: se elige una vez y para cambiarlo hay que reiniciar */
static int gfx_vulkan = 0;

BGC_API const char * bgc_gfx_get_renderer( void ) { return bgc_gfx_gRenderer ? ( gfx_vulkan ? "vulkan" : "opengl" ) : ""; }

static void drawable_size( SDL_Window * window, int * w, int * h ) {
#ifdef BGC_VULKAN
    if ( gfx_vulkan ) { SDL_Vulkan_GetDrawableSize( window, w, h ); return; }
#endif
    SDL_GL_GetDrawableSize( window, w, h );
}

#ifdef __ANDROID__
#include "jni.h"
#include <android/log.h>
#define LOG_TAG "bgdi-native"
#endif

/* --------------------------------------------------------------------------- */

//bgc_graph * icon = NULL ;

char * bgc_gfx_apptitle = NULL ;

int64_t bgc_gfx_scr_width = 320 ;
int64_t bgc_gfx_scr_height = 240 ;

int64_t bgc_gfx_scr_initialized = 0 ;

int64_t bgc_gfx_fullscreen = 0 ;
int64_t bgc_gfx_grab_input = 0 ;
int64_t bgc_gfx_frameless = 0 ;
int64_t bgc_gfx_waitvsync = 0 ;

int64_t bgc_gfx_scale_resolution = -1 ;
int64_t bgc_gfx_scale_resolution_aspectratio = 0;

#ifdef BGC_GFX_SDL_GPU
/* With scale_resolution, everything is drawn into a texture of the logical size, which is scaled to
 * the window when presenting. NULL while drawing straight to the window (no scaling, or a renderer
 * without render targets). */
GPU_Target * bgc_gfx_window_target = NULL;
static GPU_Image * logical_image = NULL;

static void logical_target_end( void ) {
    if ( !bgc_gfx_window_target ) return;
    bgc_gfx_gRenderer = bgc_gfx_window_target;
    bgc_gfx_window_target = NULL;
    GPU_FreeImage( logical_image );
    logical_image = NULL;
}

static int logical_target_begin( int width, int height ) {
    if ( !GPU_IsFeatureEnabled( GPU_FEATURE_RENDER_TARGETS ) ) return 0;
    logical_image = GPU_CreateImage( width, height, GPU_FORMAT_RGB );
    if ( !logical_image || !GPU_LoadTarget( logical_image ) ) {
        if ( logical_image ) GPU_FreeImage( logical_image );
        logical_image = NULL;
        return 0;
    }
    GPU_SetImageFilter( logical_image, GPU_FILTER_NEAREST );
    GPU_SetSnapMode( logical_image, GPU_SNAP_NONE );
    GPU_SetBlending( logical_image, GPU_FALSE );
    bgc_gfx_window_target = bgc_gfx_gRenderer;
    bgc_gfx_gRenderer = logical_image->target;
    GPU_Clear( bgc_gfx_gRenderer );
    return 1;
}

void bgc_gfx_present( void ) {
    if ( bgc_gfx_window_target ) {
        GPU_Rect dst = GPU_MakeRect( bgc_gfx_renderer_offset_x, bgc_gfx_renderer_offset_y, bgc_gfx_renderer_scaled_width, bgc_gfx_renderer_scaled_height );
        GPU_Clear( bgc_gfx_window_target );
        GPU_BlitRect( logical_image, NULL, bgc_gfx_window_target, &dst );
        GPU_Flip( bgc_gfx_window_target );
        return;
    }
    GPU_Flip( bgc_gfx_gRenderer );
}
#endif

#ifdef BGC_GFX_SDL_RENDERER
/* Same as with SDL_gpu: with scale_resolution everything is drawn into a texture of the logical size,
 * which is scaled to the window when presenting. NULL without scaling or without target textures. */
SDL_Texture * bgc_gfx_screen_texture = NULL;

void bgc_gfx_target_screen( void ) {
    SDL_SetRenderTarget( bgc_gfx_gRenderer, bgc_gfx_screen_texture );
}

static void logical_target_end( void ) {
    if ( !bgc_gfx_screen_texture ) return;
    SDL_SetRenderTarget( bgc_gfx_gRenderer, NULL );
    SDL_DestroyTexture( bgc_gfx_screen_texture );
    bgc_gfx_screen_texture = NULL;
}

static int logical_target_begin( int width, int height ) {
    if ( !SDL_RenderTargetSupported( bgc_gfx_gRenderer ) ) return 0;
    SDL_Texture * tex = SDL_CreateTexture( bgc_gfx_gRenderer, SDL_PIXELFORMAT_RGB888, SDL_TEXTUREACCESS_TARGET, width, height );   /* no alpha */
    if ( !tex ) return 0;
    SDL_SetTextureBlendMode( tex, SDL_BLENDMODE_NONE );
#if SDL_VERSION_ATLEAST( 2, 0, 12 )
    SDL_SetTextureScaleMode( tex, SDL_ScaleModeNearest );
#endif
    bgc_gfx_screen_texture = tex;
    bgc_gfx_target_screen();
    SDL_SetRenderDrawColor( bgc_gfx_gRenderer, 0x00, 0x00, 0x00, 0xFF );
    SDL_RenderClear( bgc_gfx_gRenderer );
    return 1;
}

void bgc_gfx_present( void ) {
    if ( !bgc_gfx_screen_texture ) {
        SDL_RenderPresent( bgc_gfx_gRenderer );
        return;
    }
    SDL_Rect dst = { ( int ) floor( bgc_gfx_renderer_offset_x + 0.5 ), ( int ) floor( bgc_gfx_renderer_offset_y + 0.5 ),
                     ( int ) floor( bgc_gfx_renderer_scaled_width + 0.5 ), ( int ) floor( bgc_gfx_renderer_scaled_height + 0.5 ) };
    SDL_SetRenderTarget( bgc_gfx_gRenderer, NULL );
    SDL_RenderSetClipRect( bgc_gfx_gRenderer, NULL );
    SDL_SetRenderDrawColor( bgc_gfx_gRenderer, 0x00, 0x00, 0x00, 0xFF );
    SDL_RenderClear( bgc_gfx_gRenderer );
    SDL_RenderCopy( bgc_gfx_gRenderer, bgc_gfx_screen_texture, NULL, &dst );
    SDL_RenderPresent( bgc_gfx_gRenderer );
    bgc_gfx_target_screen();
}
#endif

int bgc_gfx_renderer_width = 0;
int bgc_gfx_renderer_height = 0;

//The window we'll be rendering to
SDL_Window * bgc_gfx_gWindow = NULL;

#ifdef BGC_GFX_SDL_RENDERER
// shaders -> SDL_GLContext glContext = NULL;
SDL_Renderer * bgc_gfx_gRenderer = NULL;
#else
GPU_Target * bgc_gfx_gRenderer = NULL;
#endif

SDL_RendererInfo bgc_gfx_gRendererInfo = { 0 };
SDL_PixelFormat * bgc_gfx_gPixelFormat = NULL;
SDL_Surface * bgc_gfx_gIcon = NULL;
int64_t bgc_gfx_gMaxTextureSize = 0;

double bgc_gfx_renderer_scale_factor_width = 1.0,
       bgc_gfx_renderer_scale_factor_height = 1.0,
       bgc_gfx_renderer_offset_x = 0.0,
       bgc_gfx_renderer_offset_y = 0.0,
       bgc_gfx_renderer_scaled_width = 0.0,
       bgc_gfx_renderer_scaled_height = 0.0;


static int fullscreen_last = 0;

/*
SDL_RendererInfo

Data Fields

const char* name; // the name of the renderer
Uint32 flags; // a mask of supported renderer flags; see Remarks for details
Uint32 num_texture_formats; // the number of available texture formats
Uint32[16] texture_formats; // the available texture formats; see Remarks for details
int max_texture_width; // the maximum texture width
int max_texture_height; // the maximum texture height

flags may be 0 or a mask of any of the following SDL_RendererFlags values OR'd together:

SDL_RENDERER_SOFTWARE             the renderer is a software fallback
SDL_RENDERER_ACCELERATED          the renderer uses hardware acceleration
SDL_RENDERER_PRESENTVSYNC         present is synchronized with the refresh rate
SDL_RENDERER_TARGETTEXTURE        the renderer supports rendering to texture

Note that providing no flags gives priority to available SDL_RENDERER_ACCELERATED renderers.

texture_formats is an array of SDL_PixelFormatEnum values representing the available texture formats for the renderer
*/

/* --------------------------------------------------------------------------- */

static void show_renderer_info( SDL_RendererInfo * ri ) {
    Uint32 Rmask, Gmask, Bmask, Amask;
    int    bpp;

    if ( !bgc__gfx_verbose ) return;                /* BGD2 lo imprimia siempre */

    printf( "Name                       : %s\n", ri->name );
    printf( "Software Render            : %s\n", ri->flags & SDL_RENDERER_SOFTWARE      ? "Yes" : "No" );
    printf( "Hardware Acceleration      : %s\n", ri->flags & SDL_RENDERER_ACCELERATED   ? "Yes" : "No" );
    printf( "Vsync Present              : %s\n", ri->flags & SDL_RENDERER_PRESENTVSYNC  ? "Yes" : "No" );
    printf( "Rendering to Texture       : %s\n", ri->flags & SDL_RENDERER_TARGETTEXTURE ? "Yes" : "No" );
    printf( "Max Texture Size           : %d x %d\n", ri->max_texture_width, ri->max_texture_height );
    printf( "Supported Texture Formats  :\n" );

    for ( int i = 0; i < ri->num_texture_formats; ++i ) {
        SDL_PixelFormatEnumToMasks( ri->texture_formats[i],
                                    &bpp,
                                    &Rmask,
                                    &Gmask,
                                    &Bmask,
                                    &Amask);
        printf( "%s Bpp: %d RGBA Mask: %08"PRIX32" %08"PRIX32" %08"PRIX32" %08"PRIX32"\n",
                SDL_GetPixelFormatName( ri->texture_formats[i] ),
                bpp,
                Rmask,
                Gmask,
                Bmask,
                Amask
                );

    }
    printf("\n");

}

/* --------------------------------------------------------------------------- */

SDL_PixelFormat * bgc_gfx_get_system_pixel_format( void ) {
#ifdef BGC_GFX_SDL_RENDERER
    #define PIXFMT  SDL_PIXELFORMAT_ARGB8888
#endif
#ifdef BGC_GFX_SDL_GPU
    #define PIXFMT  SDL_PIXELFORMAT_RGBA8888
#endif
    if ( !bgc_gfx_gPixelFormat ) bgc_gfx_gPixelFormat = SDL_AllocFormat( PIXFMT );
    return bgc_gfx_gPixelFormat;
}

/* --------------------------------------------------------------------------- */

int bgc_gfx_set_icon( bgc_graph * map ) {
    if ( bgc_gfx_gWindow ) {
#ifdef BGC_GFX_SDL_RENDERER
        bgc_gfx_bitmap_update_surface( map );
        bgc_gfx_gIcon = map->surface;
#endif
#ifdef BGC_GFX_SDL_GPU
        if ( bgc_gfx_gIcon ) SDL_FreeSurface( bgc_gfx_gIcon );
        bgc_gfx_texture_sync( map );
        bgc_gfx_gIcon = GPU_CopySurfaceFromImage( map->tex );
#endif
        SDL_SetWindowIcon( bgc_gfx_gWindow, bgc_gfx_gIcon );
    }

    return 1;
}

/* --------------------------------------------------------------------------- */

void bgc_gfx_set_caption( char * title ) {
    SDL_SetWindowTitle( bgc_gfx_gWindow, title );
}

/* --------------------------------------------------------------------------- */

int bgc_gfx_set_mode( int width, int height, int flags ) {
    char * e;
    SDL_DisplayMode current;

    SDL_GetCurrentDisplayMode( 0, &current );

    logical_target_end();

    if ( !width ) width = current.w;
    if ( !height ) height = current.h;

    bgc_gfx_renderer_width = width;
    bgc_gfx_renderer_height = height;

#if defined(__lv2ppu__) || defined(__ORBIS__)
    bgc_gfx_fullscreen = 0;
    bgc_gfx_grab_input = 0;
    bgc_gfx_frameless = 0;
    bgc_gfx_waitvsync = 0;
    bgc_gfx_fullscreen = 0;
  #if defined(__ORBIS__) && defined(BGC_GFX_SDL_GPU)
    /* Como en PC: solo con MODE_WAITVSYNC. Sin él no hay tope de fps y la imagen puede cortarse. */
    bgc_gfx_waitvsync = ( flags & BGC_MODE_WAITVSYNC ) ? 1 : 0 ;
  #endif
#else
    bgc_gfx_fullscreen = ( flags & BGC_MODE_FULLSCREEN ) ? 1 : 0 ;
    bgc_gfx_grab_input = ( flags & BGC_MODE_GRAB_INPUT ) ? 1 : 0 ;
    bgc_gfx_frameless = ( flags & BGC_MODE_FRAMELESS ) ? 1 : 0 ;
    bgc_gfx_waitvsync = ( flags & BGC_MODE_WAITVSYNC ) ? 1 : 0 ;
    bgc_gfx_fullscreen |= bgc_gfx_state.screen.fullscreen;
#endif
#ifdef __ANDROID__
    bgc_gfx_fullscreen = 1;     /* en un telefono, siempre sin las barras del sistema */
#endif

    int64_t current_scale_resolution_aspectratio = bgc_gfx_scale_resolution_aspectratio;

    bgc_gfx_scale_resolution = bgc_gfx_state.screen.scale_resolution;
    bgc_gfx_scale_resolution_aspectratio = bgc_gfx_state.screen.scale_resolution_aspectratio;

    /* Overwrite all params */

    if ( ( e = getenv( "SCALE_RESOLUTION"             ) ) ) bgc_gfx_scale_resolution = atol( e );
    if ( ( e = getenv( "SCALE_RESOLUTION_ASPECTRATIO" ) ) ) bgc_gfx_scale_resolution_aspectratio = atol( e );

    if ( !bgc_gfx_scale_resolution ) bgc_gfx_scale_resolution = ( int ) current.w * 10000L + ( int ) current.h ;

    if ( bgc_gfx_scale_resolution != -1 ) {
        bgc_gfx_renderer_width  = ( int ) bgc_gfx_scale_resolution / 10000L ;
        bgc_gfx_renderer_height = ( int ) bgc_gfx_scale_resolution % 10000L ;
    }

    SDL_SetHint( SDL_HINT_GRAB_KEYBOARD, "1" );

#ifdef BGC_GFX_SDL_RENDERER
    SDL_SetHint( SDL_HINT_RENDER_VSYNC, bgc_gfx_waitvsync ? "1" : "0" );
    if ( !bgc_gfx_gWindow ) {
        //Create window
        int sdl_flags = SDL_WINDOW_SHOWN;
        if ( bgc_gfx_frameless ) sdl_flags |= SDL_WINDOW_BORDERLESS;
        if ( bgc_gfx_fullscreen ) sdl_flags |= SDL_WINDOW_FULLSCREEN_DESKTOP;
        if ( bgc_gfx_grab_input ) sdl_flags |= SDL_WINDOW_INPUT_GRABBED;
  #if defined(__lv2ppu__) || defined(__ORBIS__)
        bgc_gfx_gWindow = SDL_CreateWindow( bgc_gfx_apptitle, SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED, bgc_gfx_renderer_width, bgc_gfx_renderer_height, sdl_flags );
  #else
        bgc_gfx_gWindow = SDL_CreateWindow( bgc_gfx_apptitle, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, bgc_gfx_renderer_width, bgc_gfx_renderer_height, sdl_flags | ( bgc__gfx_software ? 0 : SDL_WINDOW_OPENGL ) );
  #endif

        if( bgc_gfx_gWindow == NULL ) return -1;
    } else {
        SDL_SetWindowFullscreen( bgc_gfx_gWindow, bgc_gfx_fullscreen  ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0 );
        SDL_SetWindowBordered( bgc_gfx_gWindow, bgc_gfx_frameless ? SDL_FALSE : SDL_TRUE );
        SDL_SetWindowGrab( bgc_gfx_gWindow, bgc_gfx_grab_input ? SDL_TRUE : SDL_FALSE );
        SDL_SetWindowSize( bgc_gfx_gWindow, bgc_gfx_renderer_width, bgc_gfx_renderer_height );
        SDL_SetWindowPosition( bgc_gfx_gWindow, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED );
    }

  #if !defined(__lv2ppu__) && !defined(__ORBIS__)
    SDL_SetHint(SDL_HINT_RENDER_DRIVER, bgc__gfx_software ? "software" : "opengl");
  #endif

    SDL_SetHint(SDL_HINT_RENDER_BATCHING, "1");

    if ( !bgc_gfx_gRenderer ) {
        //Create renderer for window
  #if defined(__lv2ppu__) || defined(__ORBIS__)
        bgc_gfx_gRenderer = SDL_CreateRenderer( bgc_gfx_gWindow, -1, SDL_RENDERER_SOFTWARE | SDL_RENDERER_TARGETTEXTURE );
  #else
        bgc_gfx_gRenderer = SDL_CreateRenderer( bgc_gfx_gWindow, -1, bgc__gfx_software ? ( SDL_RENDERER_SOFTWARE | SDL_RENDERER_TARGETTEXTURE ) : SDL_RENDERER_ACCELERATED );   /* software: opcion en ejecucion (BGD2 solo lo hacia en PS3) */
  #endif
        if( bgc_gfx_gRenderer == NULL ) {
            printf( "Renderer could not be created! SDL Error: %s\n", SDL_GetError() );
            return -1;
        }
        SDL_GetRendererInfo( bgc_gfx_gRenderer, &bgc_gfx_gRendererInfo );

        bgc_gfx_gMaxTextureSize = bgc_gfx_gRendererInfo.max_texture_width;

        show_renderer_info( &bgc_gfx_gRendererInfo );
//        printf( "max texture size: %d x %d\n", bgc_gfx_gRendererInfo.max_texture_width, bgc_gfx_gRendererInfo.max_texture_height );
    }
#endif
#ifdef BGC_GFX_SDL_GPU
  #if defined(__lv2ppu__)
    /* the screen is always the video mode of the console (1280x720): the game is drawn into its logical
       size texture and that one is scaled */
    bgc_gfx_renderer_width = current.w;
    bgc_gfx_renderer_height = current.h;
    if ( bgc_gfx_scale_resolution == -1 ) bgc_gfx_scale_resolution = current.w * 10000L + current.h;
  #endif
    if ( !bgc_gfx_gRenderer ) {


#ifdef __ANDROID__
        __android_log_print(ANDROID_LOG_INFO, LOG_TAG, "CreateRenderer render %dx%d", bgc_gfx_renderer_width, bgc_gfx_renderer_height );
#endif
        // Create Renderer
        int sdl_flags = SDL_WINDOW_SHOWN;
        if ( bgc_gfx_frameless ) sdl_flags |= SDL_WINDOW_BORDERLESS;
        if ( bgc_gfx_fullscreen ) sdl_flags |= SDL_WINDOW_FULLSCREEN_DESKTOP;
        if ( bgc_gfx_grab_input ) sdl_flags |= SDL_WINDOW_INPUT_GRABBED;
/*
        GPU_InitFlagEnum GPU_flags = GPU_GetPreInitFlags() & ~( GPU_INIT_ENABLE_VSYNC | GPU_INIT_DISABLE_VSYNC );
        if ( !bgc_gfx_waitvsync ) GPU_flags |= GPU_INIT_DISABLE_VSYNC;
        GPU_SetPreInitFlags( GPU_flags );
*/
        /* Backend: automatico (Vulkan y, si no arranca, OpenGL) salvo que se fuerce con MODE_VULKAN / MODE_OPENGL
           o VIDEO_RENDERER=vulkan|opengl|auto (la variable manda). Forzado: sin paso al otro, falla si no existe. */
        int force = 0;                                  /* 0 auto, 1 Vulkan, 2 OpenGL */
        if ( ( flags & BGC_MODE_VULKAN ) && !( flags & BGC_MODE_OPENGL ) ) force = 1;
        if ( ( flags & BGC_MODE_OPENGL ) && !( flags & BGC_MODE_VULKAN ) ) force = 2;
  #ifdef __ORBIS__
        force = 1;
  #else
        const char * renderer = getenv( "VIDEO_RENDERER" );
        if ( renderer && !SDL_strcasecmp( renderer, "opengl" ) ) force = 2;
        if ( renderer && !SDL_strcasecmp( renderer, "vulkan" ) ) force = 1;
        if ( renderer && !SDL_strcasecmp( renderer, "auto" ) ) force = 0;
  #endif
        gfx_vulkan = ( force != 2 );
  #ifdef BGC_VULKAN
        if ( gfx_vulkan ) {
            bgc_gfx_gRenderer = GPU_InitRenderer( GPU_RENDERER_VULKAN, bgc_gfx_renderer_width, bgc_gfx_renderer_height, sdl_flags );
            if ( !bgc_gfx_gRenderer ) {
                char why[256];
                snprintf( why, sizeof why, "Vulkan no arranca: %s", GPU_PopErrorCode().details );
                if ( force == 1 ) { bgc_fatal_message( why ); return -1; }
                fprintf( stderr, "%s; se usa OpenGL\n", why );
                gfx_vulkan = 0;
            }
        }
  #else
        if ( force == 1 ) { bgc_fatal_message( "Vulkan no esta incluido en esta version" ); return -1; }
        gfx_vulkan = 0;
  #endif
  #if defined(__lv2ppu__)
        /* plain window: the OpenGL context does not come from SDL there, and it refuses SDL_WINDOW_OPENGL */
        bgc_gfx_gRenderer = GPU_Init( bgc_gfx_renderer_width, bgc_gfx_renderer_height, sdl_flags );
  #elif !defined(__ORBIS__)
        if ( !gfx_vulkan ) bgc_gfx_gRenderer = GPU_Init( bgc_gfx_renderer_width, bgc_gfx_renderer_height, sdl_flags | SDL_WINDOW_OPENGL );
  #endif
        if( bgc_gfx_gRenderer == NULL ) return -1;
        bgc_gfx_gWindow = SDL_GetWindowFromID( bgc_gfx_gRenderer->context->windowID );
        bgc_gfx_set_caption( bgc_gfx_apptitle );

        int params = 0;
  #ifdef SDL_GPU_HAS_SWAP_INTERVAL
        params = GPU_GetMaxTextureSize();           /* 0: renderer OpenGL, se le pregunta a GL */
  #endif
  #ifndef __ORBIS__
        if ( !params && !gfx_vulkan ) glGetIntegerv( GL_MAX_TEXTURE_SIZE, ( GLint * ) &params );
  #endif
        bgc_gfx_gMaxTextureSize = ( int64_t ) params;

    } else {
#ifdef __ANDROID__
        __android_log_print(ANDROID_LOG_INFO, LOG_TAG, "ResizeWindowResolution render %dx%d fs %ld %d", bgc_gfx_renderer_width, bgc_gfx_renderer_height, bgc_gfx_fullscreen, fullscreen_last );
#endif
        if ( /* !bgc_gfx_fullscreen && GPU_GetFullscreen() */ fullscreen_last != bgc_gfx_fullscreen ) GPU_SetWindowResolution( 1, 1 ); // Force Update when go to window mode (dirty fix)

        GPU_SetFullscreen( bgc_gfx_fullscreen ? GPU_TRUE : GPU_FALSE, GPU_TRUE );     /* escritorio: el modo exclusivo no existe en Wayland y deja un drawable distinto del que se calcula aqui */
        GPU_SetWindowResolution( bgc_gfx_renderer_width, bgc_gfx_renderer_height );

        GPU_SetViewport( bgc_gfx_gRenderer, GPU_MakeRect(0, 0, bgc_gfx_renderer_width, bgc_gfx_renderer_height) );
        GPU_SetVirtualResolution( bgc_gfx_gRenderer, bgc_gfx_renderer_width, bgc_gfx_renderer_height );

        GPU_Clear( bgc_gfx_gRenderer );

        bgc_gfx_gWindow = SDL_GetWindowFromID( bgc_gfx_gRenderer->context->windowID );

        SDL_SetWindowBordered( bgc_gfx_gWindow, bgc_gfx_frameless ? SDL_FALSE : SDL_TRUE );
        SDL_SetWindowGrab( bgc_gfx_gWindow, bgc_gfx_grab_input ? SDL_TRUE : SDL_FALSE );
    }

  #ifdef SDL_GPU_HAS_SWAP_INTERVAL
    if ( bgc_gfx_waitvsync ) {
        if ( !GPU_SetSwapInterval( -1 ) ) GPU_SetSwapInterval( 1 );
    } else {
        GPU_SetSwapInterval( 0 );
    }
  #else
    if ( bgc_gfx_waitvsync ) {
        if ( SDL_GL_SetSwapInterval( -1 ) == -1 ) {
            SDL_GL_SetSwapInterval( 1 );
        }
    } else {
        SDL_GL_SetSwapInterval( 0 );
    }
  #endif

#endif

    if ( bgc_gfx_fullscreen ) {
        SDL_GetCurrentDisplayMode( 0, &current );
        /* el cambio a pantalla completa es asincrono (Wayland, SDL3): esperar a que la ventana llegue al tamano del escritorio y trabajar con el tamano REAL */
        if ( bgc_gfx_gWindow ) {
            int dw = 0, dh = 0;
            for ( int t = 0; t < 100; t++ ) {
                SDL_PumpEvents();
                drawable_size( bgc_gfx_gWindow, &dw, &dh );
                if ( dw == current.w && dh == current.h ) break;
                SDL_Delay( 10 );
            }
            if ( dw > 0 && dh > 0 ) { current.w = dw; current.h = dh; }
#ifdef BGC_GFX_SDL_GPU
            if ( dw > 0 && dh > 0 ) GPU_SetWindowResolution( dw, dh );      /* refresca las medidas que guarda SDL_gpu (ventana/drawable) sin redimensionar */
#endif
        }
        if ( current.w != bgc_gfx_renderer_width || current.h != bgc_gfx_renderer_height ) {
            bgc_gfx_renderer_width = current.w;
            bgc_gfx_renderer_height = current.h;
            if ( bgc_gfx_scale_resolution == -1 ) {
                bgc_gfx_scale_resolution = bgc_gfx_renderer_width * 10000L + bgc_gfx_renderer_height;
                //bgc_gfx_scale_resolution_aspectratio = BGC_SRA_PRESERVE;
            }
        }
    }

#ifdef BGC_GFX_SDL_RENDERER
    //Initialize renderer color
    SDL_SetRenderDrawColor( bgc_gfx_gRenderer, 0x00, 0x00, 0x00, 0xFF );
#endif

    SDL_ShowCursor( 0 ) ;

    bgc_gfx_scr_initialized = 1 ;

    bgc_gfx_renderer_scale_factor_width = ( double ) bgc_gfx_renderer_width / ( double ) width;
    bgc_gfx_renderer_scale_factor_height = ( double ) bgc_gfx_renderer_height / ( double ) height;
    bgc_gfx_renderer_offset_x = 0.0;
    bgc_gfx_renderer_offset_y = 0.0;
    bgc_gfx_renderer_scaled_width = bgc_gfx_renderer_width;
    bgc_gfx_renderer_scaled_height = bgc_gfx_renderer_height;

    if ( bgc_gfx_scale_resolution != -1 && ( bgc_gfx_renderer_width != width || bgc_gfx_renderer_height != height || bgc_gfx_scale_resolution_aspectratio != current_scale_resolution_aspectratio ) ) {

        int adjust_on_x = 0, adjust_on_y = 0;
        switch ( bgc_gfx_scale_resolution_aspectratio ) {
            case BGC_SRA_PRESERVE:
                if ( bgc_gfx_renderer_scale_factor_width > bgc_gfx_renderer_scale_factor_height ) adjust_on_x = 1;
                else if ( bgc_gfx_renderer_scale_factor_width < bgc_gfx_renderer_scale_factor_height ) adjust_on_y = 1;
                break;

            case BGC_SRA_OVERSCAN:
                if ( bgc_gfx_renderer_scale_factor_width < bgc_gfx_renderer_scale_factor_height ) adjust_on_x = 1;
                else if ( bgc_gfx_renderer_scale_factor_width > bgc_gfx_renderer_scale_factor_height ) adjust_on_y = 1;
                break;

            case BGC_SRA_FIT:
                break;
        }

        if ( adjust_on_x ) {
            bgc_gfx_renderer_scaled_width = width * bgc_gfx_renderer_scale_factor_height;
            bgc_gfx_renderer_offset_x = ( bgc_gfx_renderer_width - bgc_gfx_renderer_scaled_width ) / 2.0;
        } else if ( adjust_on_y ) {
            bgc_gfx_renderer_scaled_height = height * bgc_gfx_renderer_scale_factor_width;
            bgc_gfx_renderer_offset_y = ( bgc_gfx_renderer_height - bgc_gfx_renderer_scaled_height ) / 2.0;
        }

        // Update factos
        bgc_gfx_renderer_scale_factor_width = ( double ) bgc_gfx_renderer_scaled_width / ( double ) width;
        bgc_gfx_renderer_scale_factor_height = ( double ) bgc_gfx_renderer_scaled_height / ( double ) height;

#ifdef BGC_GFX_SDL_GPU
        logical_target_begin( width, height );
#if 0
        /* Old way of scaling, disabled: everything is drawn into a logical-size texture now. It was the
         * fallback for renderers without render targets, which would now show the game unscaled. */
        GPU_SetViewport( bgc_gfx_gRenderer, GPU_MakeRect( bgc_gfx_renderer_offset_x, bgc_gfx_renderer_offset_y, bgc_gfx_renderer_scaled_width, bgc_gfx_renderer_scaled_height ) );
        GPU_SetVirtualResolution( bgc_gfx_gRenderer, width, height );
#endif
#endif
#ifdef BGC_GFX_SDL_RENDERER
        logical_target_begin( width, height );
#if 0
        /* Old way of scaling, disabled: everything is drawn into a logical-size texture now. It was the
         * fallback for renderers without render targets, which would now show the game unscaled. */
        // Issues with rotated textures (FIX ONLY ON BGC_SRA_FIT ?)
        SDL_SetHint( SDL_HINT_RENDER_LOGICAL_SIZE_MODE, bgc_gfx_scale_resolution_aspectratio == BGC_SRA_PRESERVE ? "letterbox" : "overscan");
        SDL_RenderSetLogicalSize( bgc_gfx_gRenderer, width, height );
        if ( bgc_gfx_scale_resolution_aspectratio == BGC_SRA_FIT ) {
            SDL_RenderSetScale( bgc_gfx_gRenderer, bgc_gfx_renderer_scale_factor_width, bgc_gfx_renderer_scale_factor_height );
            SDL_RenderSetViewport(bgc_gfx_gRenderer, NULL); // Fix SDL_RenderSetScale issue
        }
#endif
#endif
    }

#ifdef BGC_GFX_SDL_GPU
    if ( !bgc_gfx_window_target ) {    /* not scaling: the mouse coordinates are used as they come */
#endif
#ifdef BGC_GFX_SDL_RENDERER
    if ( !bgc_gfx_screen_texture ) {   /* not scaling: the mouse coordinates are used as they come */
#endif
        bgc_gfx_renderer_offset_x = bgc_gfx_renderer_offset_y = 0.0;
        bgc_gfx_renderer_scale_factor_width = bgc_gfx_renderer_scale_factor_height = 1.0;
    }

#ifdef __ANDROID__
        __android_log_print(ANDROID_LOG_INFO, LOG_TAG, "video %ldx%ld render %dx%d offset %f,%f scaled %fx%f", bgc_gfx_scr_width, bgc_gfx_scr_height, bgc_gfx_renderer_width, bgc_gfx_renderer_height, bgc_gfx_renderer_offset_x, bgc_gfx_renderer_offset_y, bgc_gfx_renderer_scaled_width, bgc_gfx_renderer_scaled_height );
#endif

    if ( getenv( "BGDN_VIDEODEBUG" ) && bgc_gfx_gWindow ) {          /* traza de diagnostico del modo de video (fullscreen/escala) */
        int ww = 0, wh = 0, dw = 0, dh = 0; SDL_DisplayMode dm; SDL_GetWindowSize( bgc_gfx_gWindow, &ww, &wh ); drawable_size( bgc_gfx_gWindow, &dw, &dh ); SDL_GetCurrentDisplayMode( 0, &dm );
        fprintf( stderr, "VIDEO set_mode %dx%d flags=%d | fullscreen=%ld scale_res=%ld ar=%ld | renderer %dx%d scaled %.0fx%.0f off %.1f,%.1f | ventana %dx%d drawable %dx%d display %dx%d driver=%s\n",
                 width, height, flags, ( long ) bgc_gfx_fullscreen, ( long ) bgc_gfx_scale_resolution, ( long ) bgc_gfx_scale_resolution_aspectratio, bgc_gfx_renderer_width, bgc_gfx_renderer_height,
                 bgc_gfx_renderer_scaled_width, bgc_gfx_renderer_scaled_height, bgc_gfx_renderer_offset_x, bgc_gfx_renderer_offset_y, ww, wh, dw, dh, dm.w, dm.h, SDL_GetCurrentVideoDriver() );
    }

    bgc_gfx_scr_width = width;
    bgc_gfx_scr_height = height;

    bgc_gfx_regions[0].x  = 0 ;
    bgc_gfx_regions[0].y  = 0 ;
    bgc_gfx_regions[0].x2 = bgc_gfx_scr_width - 1 ;
    bgc_gfx_regions[0].y2 = bgc_gfx_scr_height - 1 ;

    fullscreen_last = bgc_gfx_fullscreen;

    return 0;
}

/* --------------------------------------------------------------------------- */

void bgc_gfx_video_init() {
/*
    char * e;
    int flags = 0;
*/
#if defined(__lv2ppu__) && defined(BGC_GFX_SDL_GPU)
    SDL_SetHint( "PS3_VIDEO_OPENGL", "1" );     /* OpenGL owns the RSX, SDL only the window and the events */
#endif
    if ( !SDL_WasInit( SDL_INIT_VIDEO ) ) SDL_InitSubSystem( SDL_INIT_VIDEO );

    SDL_DisableScreenSaver();

    ( void ) bgc_gfx_get_system_pixel_format();

    bgc_gfx_apptitle = ( char * ) bgc__gfx_app_title;

/*
    if ( ( e = getenv( "VIDEO_WIDTH"  ) ) ) bgc_gfx_scr_width = atoi(e);
    if ( ( e = getenv( "VIDEO_HEIGHT" ) ) ) bgc_gfx_scr_height = atoi(e);
    if ( ( e = getenv( "VIDEO_FULLSCREEN" ) ) ) flags = atoi(e) ? BGC_MODE_FULLSCREEN : 0;

    bgc_gfx_set_mode( bgc_gfx_scr_width, bgc_gfx_scr_height, flags );
*/
}

/* --------------------------------------------------------------------------- */

void bgc_gfx_video_exit() {
    logical_target_end();
    if ( bgc_gfx_gPixelFormat ) SDL_FreeFormat( bgc_gfx_gPixelFormat );
    bgc_gfx_gPixelFormat = NULL;
#ifdef BGC_GFX_SDL_RENDERER
    if ( bgc_gfx_gRenderer ) SDL_DestroyRenderer( bgc_gfx_gRenderer );
    if ( bgc_gfx_gWindow ) SDL_DestroyWindow( bgc_gfx_gWindow );
#endif
#ifdef BGC_GFX_SDL_GPU
    if ( bgc_gfx_gRenderer ) { bgc_gfx_bitmap_release_deferred(); GPU_Quit(); }
#endif

    bgc_gfx_gRenderer = NULL;
#ifdef BGC_GFX_SDL_RENDERER
    bgc_gfx_gWindow = NULL;
#endif

    if ( SDL_WasInit( SDL_INIT_VIDEO ) ) SDL_QuitSubSystem( SDL_INIT_VIDEO );
}

/* --------------------------------------------------------------------------- */
