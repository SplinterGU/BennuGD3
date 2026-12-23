/*
 *  Copyright (C) SplinterGU (Fenix/BennuGD) (Since 2006)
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

#ifndef __G_SHADERS_H
#define __G_SHADERS_H

#include <bgdcore/export.h>
#include <bgdcore/instance.h>
#include <bgdcore/config.h>

BGC_BEGIN_DECLS

#include <stdint.h>

#ifdef BGC_GFX_SDL_GPU
#include <bgdcore/gfx/sdl_gpu_api.h>

#define BGC_SHADER_LANGUAGE_NONE            GPU_LANGUAGE_NONE
#define BGC_SHADER_LANGUAGE_ARB_ASSEMBLY    GPU_LANGUAGE_ARB_ASSEMBLY
#define BGC_SHADER_LANGUAGE_GLSL            GPU_LANGUAGE_GLSL
#define BGC_SHADER_LANGUAGE_GLSLES          GPU_LANGUAGE_GLSLES
#define BGC_SHADER_LANGUAGE_HLSL            GPU_LANGUAGE_HLSL
#define BGC_SHADER_LANGUAGE_CG              GPU_LANGUAGE_CG
#else
#define BGC_SHADER_LANGUAGE_NONE            -1
#define BGC_SHADER_LANGUAGE_ARB_ASSEMBLY    -1
#define BGC_SHADER_LANGUAGE_GLSL            -1
#define BGC_SHADER_LANGUAGE_GLSLES          -1
#define BGC_SHADER_LANGUAGE_HLSL            -1
#define BGC_SHADER_LANGUAGE_CG              -1
#endif


// Define los tipos de atributo y uniforme
enum {
    BGC_SHADER_IMAGE,
#if 0
    BGC_ATTRIBUTE_INT,
    BGC_ATTRIBUTE_INT_ARRAY,
    BGC_ATTRIBUTE_UINT,
    BGC_ATTRIBUTE_UINT_ARRAY,
    BGC_ATTRIBUTE_FLOAT,
    BGC_ATTRIBUTE_FLOAT_ARRAY,
#endif
    BGC_UNIFORM_INT,
    BGC_UNIFORM_INT_ARRAY,
    BGC_UNIFORM_INT2_ARRAY,
    BGC_UNIFORM_INT3_ARRAY,
    BGC_UNIFORM_INT4_ARRAY,
    BGC_UNIFORM_UINT,
    BGC_UNIFORM_UINT_ARRAY,
    BGC_UNIFORM_UINT2_ARRAY,
    BGC_UNIFORM_UINT3_ARRAY,
    BGC_UNIFORM_UINT4_ARRAY,
    BGC_UNIFORM_FLOAT,
    BGC_UNIFORM_FLOAT_ARRAY,
    BGC_UNIFORM_FLOAT2_ARRAY,
    BGC_UNIFORM_FLOAT3_ARRAY,
    BGC_UNIFORM_FLOAT4_ARRAY,
    BGC_UNIFORM_MATRIX
};

/* --------------------------------------------------------------------------- */

/* Clases de tipo de uniforme (escalar, vector de 1-4 componentes, matriz, imagen). */
static inline int bgc_gfx_shader_type_is_scalar( int t ) { return t == BGC_UNIFORM_INT || t == BGC_UNIFORM_UINT || t == BGC_UNIFORM_FLOAT; }
static inline int bgc_gfx_shader_type_is_integer_scalar( int t ) { return t == BGC_UNIFORM_INT || t == BGC_UNIFORM_UINT; }
static inline int bgc_gfx_shader_type_is_vector( int t ) {
    return t >= BGC_UNIFORM_INT_ARRAY && t <= BGC_UNIFORM_FLOAT4_ARRAY && t != BGC_UNIFORM_UINT && t != BGC_UNIFORM_FLOAT;
}
static inline int bgc_gfx_shader_type_is_matrix( int t ) { return t == BGC_UNIFORM_MATRIX; }

/* posiciones de los atributos estandar (GPU_ShaderBlock de sdl-gpu) */
typedef struct { int position_loc, texcoord_loc, color_loc, modelViewProjection_loc; } bgc_shader_block;

typedef struct {
#ifdef BGC_GFX_SDL_GPU
    uint32_t shader;
    bgc_shader_block block;
#else
    uint32_t unused;                      /* SDL_Renderer no tiene shaders (struct vacio no es C) */
#endif
    void * next_free;                     /* shaders liberados: la estructura no se devuelve (hay quien aun la apunta) */
} bgc_shader;

typedef struct {
    int type;
    int location;

    /* for shader_image begin */
    int image_unit;
    /* for shader_image end */

    /* for matrix begin */
    int num_matrices;
    int num_rows;
    int num_columns;
    int transpose;
    /* for matrix end */

    int n_values;
    BGC_EXTENSION union {
        int32_t value;
        uint32_t uvalue;
        float fvalue;
        void * values;
    };
} bgc_shader_param;

typedef struct {
    uint32_t nparams;
    bgc_shader_param *params;
    void * next_free;                     /* como en bgc_shader */
} bgc_shader_parameters;

/* --------------------------------------------------------------------------- */

BGC_API extern bgc_shader * bgc_gfx_g_current_shader;

/* --------------------------------------------------------------------------- */

BGC_API int bgc_gfx_shader_get_language(void);
BGC_API int bgc_gfx_shader_get_min_version(void);
BGC_API int bgc_gfx_shader_get_max_version(void);

BGC_API bgc_shader * bgc_gfx_shader_create( char * vertex, char * fragment );
BGC_API void bgc_gfx_shader_free( bgc_shader * shader );

/* ultimo error de compilacion o enlace ("" si el ultimo bgc_gfx_shader_create funciono) */
BGC_API const char * bgc_gfx_shader_get_message( void );

BGC_API void bgc_gfx_shader_activate( bgc_shader * shader );
BGC_API void bgc_gfx_shader_deactivate( void );
/* shader of map_put and map_block_copy (map_shader), NULL: none; its parameters, NULL: none */
BGC_API extern bgc_shader * bgc_gfx_map_shader;
BGC_API extern bgc_shader_parameters * bgc_gfx_map_shader_params;
/* activates it and applies the parameters (or deactivates, if there is none); deactivate after drawing */
BGC_API void bgc_gfx_map_shader_begin( void );

#if 0
BGC_API int shader_getattributelocation( bgc_shader * shader, const char * name );
#endif

BGC_API int bgc_gfx_shader_getuniformlocation( bgc_shader * shader, const char * name );

BGC_API int bgc_gfx_shader_set_param( bgc_shader_parameters * params, int type, int location, int n_values, void *values, int image_unit, int num_matrices, int num_rows, int num_columns, int transpose );
/* parametro de imagen por identificador (file, code): si el grafico se libera, no se usa memoria liberada */
BGC_API int bgc_gfx_shader_set_param_image( bgc_shader_parameters * params, int location, int64_t file, int64_t code, int image_unit );
BGC_API int bgc_gfx_shader_get_param( bgc_shader_parameters * params, int location, int *type, int *n_values, void **values, int *image_unit, int *num_matrices, int *num_rows, int *num_columns, int *transpose);
BGC_API bgc_shader_parameters * bgc_gfx_shader_create_parameters( int num_params );
BGC_API void bgc_gfx_shader_free_parameters( bgc_shader_parameters* params );
BGC_API void bgc_gfx_shader_apply_parameters( bgc_shader_parameters* params );

/* --------------------------------------------------------------------------- */

BGC_END_DECLS

#endif

/* --------------------------------------------------------------------------- */
