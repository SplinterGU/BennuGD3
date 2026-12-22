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
#if defined(BGC_GFX_SDL_RENDERER) && !defined(PS3_PPU) && !defined(__ORBIS__)
#if !defined(__ANDROID__) && !defined(__APPLE__)
#include <GL/glew.h>
#endif
#include <SDL_opengl.h>
#endif

BGC_BEGIN_DECLS

/* SDL_RWops sobre un bgc_file (para SDL_image, SDL_mixer...). Cerrar el RWops cierra el fichero. NULL si falla. */
BGC_API struct SDL_RWops *bgc_file_rwops(bgc_file *fp);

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
BGC_API bgc_graph * bgc_gfx_bitmap_new( int64_t code, int64_t width, int64_t height, SDL_Surface * surface );

/* ventana, renderer y formato de pixel del motor */
#ifndef __BGDC__
BGC_API extern SDL_Window * bgc_gfx_gWindow;
#ifdef BGC_GFX_SDL_RENDERER
BGC_API extern SDL_Renderer * bgc_gfx_gRenderer;
#endif
#ifdef BGC_GFX_SDL_GPU
BGC_API extern GPU_Target * bgc_gfx_gRenderer;
#endif
BGC_API extern SDL_RendererInfo bgc_gfx_gRendererInfo;
BGC_API extern SDL_PixelFormat * bgc_gfx_gPixelFormat;
BGC_API SDL_PixelFormat * bgc_gfx_get_system_pixel_format( void );
#endif

#ifdef BGC_GFX_SDL_GPU
BGC_API extern GPU_FilterEnum bgc_gfx_filter_mode;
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
BGC_API void bgc_gfx_thr_set_shadow_surface(bgc_thr_id *ctx, SDL_Surface *shadow);
#endif

#endif /* gfx */

BGC_END_DECLS

#endif
