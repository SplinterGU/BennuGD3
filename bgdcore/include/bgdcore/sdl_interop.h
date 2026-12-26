/*
 *  libbgdcore - puente con SDL. NO forma parte de la API normal y <bgdcore/bgdcore.h> no la incluye: un programa no necesita
 *  saber de SDL. Es para el propio core, los enlaces del interprete, los tests y quien quiera mezclar SDL a proposito
 *  (en ese caso hay que anadir los flags de SDL2, y de sdl-gpu si es el backend, al compilar).
 */
#ifndef BGC_SDL_INTEROP_H
#define BGC_SDL_INTEROP_H

#include <stddef.h>
#include <SDL.h>
#include <bgdcore/bgdcore.h>
#ifdef BGC_GFX_SDL_GPU
#include <SDL_gpu.h>
#endif
#if defined(BGC_GFX_SDL_RENDERER) && !defined(__lv2ppu__) && !defined(__ORBIS__)
#if !defined(__ANDROID__) && !defined(__APPLE__)
#include <GL/glew.h>
#endif
#include <SDL_opengl.h>
#endif

BGC_BEGIN_DECLS

/* BGD names of the SDL types the library uses */
typedef SDL_Window       bgc_window;
typedef SDL_RendererInfo bgc_renderer_info;
typedef SDL_PixelFormat  bgc_pixel_format;
typedef SDL_RWops        bgc_rwops;
#ifdef BGC_GFX_SDL_GPU
typedef GPU_Target       bgc_renderer;
typedef GPU_FilterEnum   bgc_filter;
#define BGC_FILTER_NEAREST        GPU_FILTER_NEAREST
#define BGC_FILTER_LINEAR         GPU_FILTER_LINEAR
#define BGC_FILTER_LINEAR_MIPMAP  GPU_FILTER_LINEAR_MIPMAP
#endif
#ifdef BGC_GFX_SDL_RENDERER
typedef SDL_Renderer     bgc_renderer;
#endif

/* values of bgc_pixel_format.format: the two the engine uses */
#define BGC_PIXELFORMAT_RGBA8888  SDL_PIXELFORMAT_RGBA8888
#define BGC_PIXELFORMAT_ARGB8888  SDL_PIXELFORMAT_ARGB8888
/* bits of bgc_renderer_info.flags */
#define BGC_RENDERER_SOFTWARE       SDL_RENDERER_SOFTWARE
#define BGC_RENDERER_ACCELERATED    SDL_RENDERER_ACCELERATED
#define BGC_RENDERER_PRESENTVSYNC   SDL_RENDERER_PRESENTVSYNC
#define BGC_RENDERER_TARGETTEXTURE  SDL_RENDERER_TARGETTEXTURE

/* closes what bgc_file_rwops returned, and with it the file. 0 done, negative on error */
BGC_API int bgc_rwops_close(bgc_rwops *rw);

/* SDL_RWops sobre un bgc_file (para SDL_image, SDL_mixer...). Cerrar el RWops cierra el fichero. NULL si falla. */
BGC_API bgc_rwops *bgc_file_rwops(bgc_file *fp);

#if defined(BGC_GFX_SDL_GPU) || defined(BGC_GFX_SDL_RENDERER)

/* los tipos propios de la API tienen la forma de los de SDL: se pueden convertir con un cast */
BGC_STATIC_ASSERT(sizeof(bgc_point) == sizeof(SDL_Point) && offsetof(bgc_point, y) == offsetof(SDL_Point, y), point_sdl);
BGC_STATIC_ASSERT(sizeof(bgc_irect) == sizeof(SDL_Rect) && offsetof(bgc_irect, h) == offsetof(SDL_Rect, h), irect_sdl);
BGC_STATIC_ASSERT(sizeof(bgc_color) == sizeof(SDL_Color) && offsetof(bgc_color, a) == offsetof(SDL_Color, a), color_sdl);
#ifdef BGC_GFX_SDL_GPU
BGC_STATIC_ASSERT(sizeof(bgc_rect) == sizeof(GPU_Rect) && offsetof(bgc_rect, h) == offsetof(GPU_Rect, h), rect_gpu);
BGC_STATIC_ASSERT(sizeof(bgc_shader_block) == sizeof(GPU_ShaderBlock), shader_block);
BGC_STATIC_ASSERT(BGC_SHADER_LANGUAGE_NONE == (int)GPU_LANGUAGE_NONE && BGC_SHADER_LANGUAGE_GLSL == (int)GPU_LANGUAGE_GLSL &&
                  BGC_SHADER_LANGUAGE_CG == (int)GPU_LANGUAGE_CG, shader_language);
#else
BGC_STATIC_ASSERT(sizeof(bgc_rect) == sizeof(SDL_Rect) && offsetof(bgc_rect, h) == offsetof(SDL_Rect, h), rect_sdl);
#endif

/* grafico nuevo a partir de una superficie (se copia); con surface == NULL, de width x height y sin contenido */
BGC_API bgc_graph * bgc_gfx_bitmap_new( int64_t code, int64_t width, int64_t height, bgc_surface * surface );

/* empty image in RAM with the pixel format of the engine, and its release. NULL if it fails */
BGC_API bgc_surface * bgc_surface_new( int64_t width, int64_t height );
BGC_API void bgc_surface_free( bgc_surface * surface );
/* the value to store in the pixels of a surface for a color */
BGC_API uint32_t bgc_surface_map_rgba( const bgc_surface * surface, uint8_t r, uint8_t g, uint8_t b, uint8_t a );

/* ventana, renderer y formato de pixel del motor */
#ifndef __BGDC__
BGC_API extern bgc_window * bgc_gfx_gWindow;
BGC_API extern bgc_renderer * bgc_gfx_gRenderer;
BGC_API extern bgc_renderer_info bgc_gfx_gRendererInfo;
BGC_API extern bgc_pixel_format * bgc_gfx_gPixelFormat;
BGC_API bgc_pixel_format * bgc_gfx_get_system_pixel_format( void );
#endif

#ifdef BGC_GFX_SDL_GPU
BGC_API extern bgc_filter bgc_gfx_filter_mode;
GPU_BlendPresetEnum bgc_gfx_blend_get_gpu_blend_mode( bgc_blendmode blend_mode, bgc_custom_blendmode * custom_blendmode, int * custom );
#endif
#ifdef BGC_GFX_SDL_RENDERER
SDL_BlendMode bgc_gfx_blend_get_sdl2_blend_mode( bgc_blendmode blend_mode, bgc_custom_blendmode * custom_blendmode );
/* modo estandar mas parecido, para renderers sin mezclas a medida (software: PS3, PS4) */
SDL_BlendMode bgc_gfx_blend_get_sdl2_fallback( bgc_blendmode blend_mode );
BGC_API SDL_BlendFactor bgc_gfx___Get_SDL_BlendFactor( int64_t factor );
BGC_API SDL_BlendOperation bgc_gfx___Get_SDL_BlendOperation( int64_t operation );
#endif

#ifdef BGC_WITH_VIDEO
BGC_API void bgc_gfx_thr_set_shadow_surface(bgc_thr_id *ctx, bgc_surface *shadow);
#endif

#endif /* gfx */

BGC_END_DECLS

#endif
