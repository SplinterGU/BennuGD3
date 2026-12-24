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

#include <bgdcore/gfx.h>
#include "gfx_priv.h"
#include <SDL.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* --------------------------------------------------------------------------- */

bgc_shader * bgc_gfx_g_current_shader = NULL;

/* Lo liberado se queda aqui: procesos, fondo, texto, scroll o cursor pueden seguir apuntandolo; asi lo ven vacio en
   vez de leer memoria devuelta. Son unos pocos bytes por cada free. */
static bgc_shader * dead_shaders = NULL;
static bgc_shader_parameters * dead_params = NULL;

static char shader_message[ 2048 ] = "";

const char * bgc_gfx_shader_get_message( void ) {
    return shader_message;
}

/*
    sample headers:

    GPU_LANGUAGE_GLSL

        #version 130
        #version 120
        #version 110

    GPU_LANGUAGE_GLSLES

        #version 300 es
        precision mediump int
        precision mediump float;

*/

/* --------------------------------------------------------------------------- */
/**
 * @brief Retrieves the shader language used by the current renderer.
 *
 * @return An integer representing the shader language. Returns -1 if the renderer is not available.
 */

int bgc_gfx_shader_get_language() {
#ifdef BGC_GFX_SDL_GPU
    GPU_Renderer * renderer = GPU_GetCurrentRenderer();
    if ( !renderer ) return -1;
    return renderer->shader_language;
#endif
    return -1;
}

/* --------------------------------------------------------------------------- */
/**
 * @brief Retrieves the minimum supported shader version by the current renderer.
 *
 * @return An integer representing the minimum shader version. Returns -1 if the renderer is not available.
 */

int bgc_gfx_shader_get_min_version() {
#ifdef BGC_GFX_SDL_GPU
    GPU_Renderer * renderer = GPU_GetCurrentRenderer();
    if ( !renderer ) return -1;
    return renderer->min_shader_version;
#endif
    return -1;
}

/* --------------------------------------------------------------------------- */
/**
 * @brief Retrieves the maximum supported shader version by the current renderer.
 *
 * @return An integer representing the maximum shader version. Returns -1 if the renderer is not available.
 */

int bgc_gfx_shader_get_max_version() {
#ifdef BGC_GFX_SDL_GPU
    GPU_Renderer * renderer = GPU_GetCurrentRenderer();
    if ( !renderer ) return -1;
    return renderer->max_shader_version;
#endif
    return -1;
}

/* --------------------------------------------------------------------------- */
/**
 * @brief Creates a shader program from provided vertex and fragment shaders.
 *
 * @param vertex A string containing the source code of the vertex shader.
 * @param fragment A string containing the source code of the fragment shader.
 *
 * @return A pointer to the created shader program. Returns NULL if creation fails.
 */

bgc_shader * bgc_gfx_shader_create( char * vertex, char * fragment ) {
#ifdef BGC_GFX_SDL_GPU
    uint32_t vertex_shader = 0, frags_shader = 0, program;

    shader_message[ 0 ] = '\0';

    GPU_Renderer * renderer = GPU_GetCurrentRenderer();
    if ( !renderer ) {
        snprintf( shader_message, sizeof( shader_message ), "no hay modo de video" );
        return NULL;
    }

    bgc_shader * shader = calloc( 1, sizeof( bgc_shader ) );
    if ( !shader ) return NULL;

    // Compile the shader
    if ( !( vertex_shader = GPU_CompileShader( GPU_VERTEX_SHADER, vertex ) ) ) {
        snprintf( shader_message, sizeof( shader_message ), "vertex: %s", GPU_GetShaderMessage() );
        printf( "ERROR compiling %s\n", shader_message );
        free( shader );
        return NULL;
    }

    // Compile the shader
    if ( !( frags_shader = GPU_CompileShader( GPU_FRAGMENT_SHADER, fragment ) ) ) {
        snprintf( shader_message, sizeof( shader_message ), "fragment: %s", GPU_GetShaderMessage() );
        printf( "ERROR compiling %s\n", shader_message );
        GPU_FreeShader( vertex_shader );
        free( shader );
        return NULL;
    }

    program = GPU_LinkShaders( vertex_shader, frags_shader );
    if ( !program ) snprintf( shader_message, sizeof( shader_message ), "link: %s", GPU_GetShaderMessage() );
    /* enlazado o no, los intermedios ya no hacen falta */
    GPU_FreeShader( vertex_shader );
    GPU_FreeShader( frags_shader );
    if ( !program ) {
        printf( "ERROR %s\n", shader_message );
        free( shader );
        return NULL;
    }
    shader->shader = program;

    {
        GPU_ShaderBlock block = GPU_LoadShaderBlock( shader->shader, "bgd_Vertex", "bgd_TexCoord", "bgd_Color", "bgd_ModelViewProjectionMatrix" );
        memcpy( &shader->block, &block, sizeof( block ) );
    }

    return shader;
#else
    snprintf( shader_message, sizeof( shader_message ), "este backend grafico no tiene shaders" );
    return NULL;
#endif
}

/* --------------------------------------------------------------------------- */
/**
 * @brief Activates the specified shader program for rendering.
 *
 * @param shader A pointer to the shader program to activate.
 */

void bgc_gfx_shader_activate( bgc_shader * shader ) {
#ifdef BGC_GFX_SDL_GPU
    if ( shader && !shader->shader ) shader = NULL;     /* liberado */
    if ( !shader && bgc_gfx_g_current_shader ) {
        bgc_gfx_shader_deactivate();
    } else if ( bgc_gfx_g_current_shader != shader ) {
        GPU_ActivateShaderProgram( shader ? shader->shader : 0, shader ? ( GPU_ShaderBlock * ) &shader->block : NULL );
        bgc_gfx_g_current_shader = shader;
    }
#endif
}

/* --------------------------------------------------------------------------- */
/**
 * @brief Deactivates the currently active shader program.
 */

bgc_shader * bgc_gfx_map_shader = NULL;
bgc_shader_parameters * bgc_gfx_map_shader_params = NULL;

void bgc_gfx_map_shader_begin( void ) {
    bgc_gfx_shader_activate( bgc_gfx_map_shader );
    if ( bgc_gfx_map_shader && bgc_gfx_map_shader_params ) bgc_gfx_shader_apply_parameters( bgc_gfx_map_shader_params );
}

void bgc_gfx_shader_deactivate( void ) {
#ifdef BGC_GFX_SDL_GPU
    GPU_DeactivateShaderProgram();
    bgc_gfx_g_current_shader = NULL;
#endif
}

/* --------------------------------------------------------------------------- */
/**
 * @brief Sets a parameter for a shader program.
 *
 * @param params A pointer to the bgc_shader_parameters structure containing the parameters.
 * @param type The type of parameter to set.
 * @param location The location of the parameter in the shader program.
 * @param n_values The number of values in the parameter.
 * @param values A pointer to the values of the parameter.
 * @param image_unit The image unit of the parameter (for image parameters).
 * @param num_matrices The number of matrices (for matrix parameters).
 * @param num_rows The number of rows in each matrix (for matrix parameters).
 * @param num_columns The number of columns in each matrix (for matrix parameters).
 * @param transpose Whether the matrices should be transposed (for matrix parameters).
 *
 * @return Returns 0 on success, 1 if the parameter is not found.
 */

int bgc_gfx_shader_set_param(   bgc_shader_parameters * params,
                        int type,
                        int location,
                        int n_values,
                        void *values,
                        int image_unit,
                        int num_matrices,
                        int num_rows,
                        int num_columns,
                        int transpose )
{
#if defined( BGC_GFX_SDL_GPU )
    bgc_shader_param *param = NULL;

    for ( int i = 0; i < params->nparams; ++i ) {
        if ( !param && params->params[ i ].location == -1 ) param = &params->params[ i ];
        if ( params->params[ i ].location == location ) {
            param = &params->params[ i ];
            break;
        }
    }

    if ( !param ) return 1;

    param->type = type;
    param->location = location;
    param->n_values = n_values;
    param->values = values;

    // shader_image
    param->image_unit = image_unit;

    // matrix
    param->num_matrices = num_matrices;
    param->num_rows = num_rows;
    param->num_columns = num_columns;
    param->transpose = transpose;
#endif
    return 0;
}

/* --------------------------------------------------------------------------- */
int bgc_gfx_shader_set_param_image( bgc_shader_parameters * params, int location, int64_t file, int64_t code, int image_unit ) {
    return bgc_gfx_shader_set_param( params, BGC_SHADER_IMAGE, location, 0, NULL, image_unit, ( int ) file, ( int ) code, 0, 0 );
}

/* --------------------------------------------------------------------------- */
/**
 * @brief Retrieves the parameter information for a shader program.
 *
 * This function retrieves the parameter information for a shader program.
 *
 * @param params A pointer to the bgc_shader_parameters structure containing the parameters.
 * @param location The location of the parameter to retrieve.
 * @param type Pointer to store the type of the parameter.
 * @param n_values Pointer to store the number of values in the parameter.
 * @param values Pointer to store the values of the parameter.
 * @param image_unit Pointer to store the image unit of the parameter (for image parameters).
 * @param num_matrices Pointer to store the number of matrices (for matrix parameters).
 * @param num_rows Pointer to store the number of rows in each matrix (for matrix parameters).
 * @param num_columns Pointer to store the number of columns in each matrix (for matrix parameters).
 * @param transpose Pointer to store whether the matrices should be transposed (for matrix parameters).
 *
 * @return Returns 0 on success, 1 if the parameter with the specified location is not found.
 */

int bgc_gfx_shader_get_param(   bgc_shader_parameters *params,
                        int location,
                        int *type,
                        int *n_values,
                        void **values,
                        int *image_unit,
                        int *num_matrices,
                        int *num_rows,
                        int *num_columns,
                        int *transpose) {
#if defined( BGC_GFX_SDL_GPU )
    for (int i = 0; i < params->nparams; ++i) {
        if (params->params[i].location == location) {
            if (type) *type = params->params[i].type;
            if (n_values) *n_values = params->params[i].n_values;
            if (values) *values = params->params[i].values;
            if (image_unit) *image_unit = params->params[i].image_unit;
            if (num_matrices) *num_matrices = params->params[i].num_matrices;
            if (num_rows) *num_rows = params->params[i].num_rows;
            if (num_columns) *num_columns = params->params[i].num_columns;
            if (transpose) *transpose = params->params[i].transpose;
            return 0;
        }
    }
    return 1; // Parameter with specified location not found
#endif
    return 0;
}

/* --------------------------------------------------------------------------- */
/**
 * @brief Creates and initializes a bgc_shader_parameters structure.
 *
 * This function creates and initializes a bgc_shader_parameters structure.
 *
 * @param num_params The number of parameters to allocate space for.
 *
 * @return A pointer to the created bgc_shader_parameters structure, or NULL if memory allocation fails.
 */

bgc_shader_parameters * bgc_gfx_shader_create_parameters( int num_params ) {
#if defined( BGC_GFX_SDL_GPU )
    bgc_shader_parameters* params = (bgc_shader_parameters*)malloc(sizeof(bgc_shader_parameters));
    if (!params) {
        // Handle memory allocation error
        return NULL;
    }

    params->nparams = num_params;
    params->next_free = NULL;
    params->params = (bgc_shader_param*)calloc(num_params, sizeof(bgc_shader_param));
    if (!params->params) {
        // Handle memory allocation error
        free(params);
        return NULL;
    }

    for ( int i = 0; i < num_params; ++i ) params->params[ i ].type = params->params[ i ].location = -1;

    return params;
#endif
    return 0;
}

/* --------------------------------------------------------------------------- */
/**
 * @brief Frees the memory allocated for a bgc_shader_parameters structure.
 *
 * This function frees the memory allocated for a bgc_shader_parameters structure.
 *
 * @param params A pointer to the bgc_shader_parameters structure to free.
 */

void bgc_gfx_shader_free_parameters( bgc_shader_parameters* params ) {
    if ( params == bgc_gfx_map_shader_params ) bgc_gfx_map_shader_params = NULL;
#if defined( BGC_GFX_SDL_GPU )
    if ( params && params->params ) {
        free( params->params );
        params->params = NULL;
        params->nparams = 0;
        params->next_free = dead_params;
        dead_params = params;
    }
#endif
}

/* --------------------------------------------------------------------------- */
/**
 * @brief Retrieves the location of a uniform variable in the specified shader program.
 *
 * This function retrieves the location of a uniform variable in the specified shader program.
 *
 * @param shader A pointer to the shader program.
 * @param name The name of the uniform variable.
 *
 * @return The location of the uniform variable, or -1 if the variable is not found.
 */

int bgc_gfx_shader_getuniformlocation( bgc_shader * shader, const char * name ) {
#ifdef BGC_GFX_SDL_GPU
    if ( !shader || !shader->shader ) return -1;
    return ( int ) GPU_GetUniformLocation( shader->shader, name );
#else
    return -1;
#endif
}

/* --------------------------------------------------------------------------- */
/**
 * @brief Frees the memory allocated for a shader program.
 *
 * This function frees the memory allocated for a shader program.
 *
 * @param shader A pointer to the shader program to free.
 */

void bgc_gfx_shader_free( bgc_shader * shader ) {
    if ( shader == bgc_gfx_map_shader ) bgc_gfx_map_shader = NULL;
#ifdef BGC_GFX_SDL_GPU
    if ( !shader || !shader->shader ) return;
    if ( bgc_gfx_g_current_shader == shader ) bgc_gfx_shader_deactivate();
    GPU_FreeShaderProgram( shader->shader );
    shader->shader = 0;
    shader->next_free = dead_shaders;
    dead_shaders = shader;
#endif
}

/* --------------------------------------------------------------------------- */
/* A scalar uniform travels in the low 32 bits of the pointer-sized "values". Reading the union's 32-bit
   members instead would give the other half on big endian with 64-bit pointers (PS3). */
static float scalar_float( const void * values ) {
    union { uint32_t u; float f; } v;
    v.u = ( uint32_t )( uintptr_t ) values;
    return v.f;
}

/**
 * @brief Applies settings using bgc_shader_parameters to a shader program.
 *
 * This function applies settings using bgc_shader_parameters to a shader program.
 *
 * @param params A pointer to the bgc_shader_parameters structure containing the settings.
 */

void bgc_gfx_shader_apply_parameters( bgc_shader_parameters* params ) {
#ifdef BGC_GFX_SDL_GPU
    // Handle case of null parameters
    if (!params) return;

    for (uint32_t i = 0; i < params->nparams; ++i) {
        bgc_shader_param *param = &params->params[i];

        switch (param->type) {
            case BGC_SHADER_IMAGE: {
                /* sin puntero: (file, code) en num_matrices/num_rows; si ya no existe, no se pone */
                bgc_graph * image = param->values ? ( bgc_graph * ) param->values : bgc_gfx_bitmap_get( param->num_matrices, param->num_rows );
                if ( image ) bgc_gfx_texture_sync( image );
                if ( image && image->tex ) GPU_SetShaderImage( image->tex, param->location, param->image_unit );
                break;
            }

#if 0
            case BGC_ATTRIBUTE_INT:
                GPU_SetAttributei( param->location, ( int32_t ) param->value );
                break;

            case BGC_ATTRIBUTE_INT_ARRAY:
                GPU_SetAttributeiv( param->location, param->nvalues, ( int32_t * ) param->values );
                break;

            case BGC_ATTRIBUTE_UINT:
                GPU_SetAttributeui( param->location, ( uint32_t ) param->value );
                break;

            case BGC_ATTRIBUTE_UINT_ARRAY:
                GPU_SetAttributeuiv( param->location, param->n_values, ( uint32_t * ) param->values );
                break;

            case BGC_ATTRIBUTE_FLOAT:
                GPU_SetAttributef( location, *( float * ) &param->values );
                break;

            case BGC_ATTRIBUTE_FLOAT_ARRAY:
                GPU_SetAttributefv( param->location, param->n_values, ( float * )param->values );
                break;
#endif
            case BGC_UNIFORM_INT:
                GPU_SetUniformi( param->location, ( int32_t )( intptr_t ) param->values );
                break;

            case BGC_UNIFORM_INT_ARRAY:
                GPU_SetUniformiv( param->location, 1, param->n_values, ( int32_t * ) param->values );
                break;

            case BGC_UNIFORM_INT2_ARRAY:
                GPU_SetUniformiv( param->location, 2, param->n_values, ( int32_t * ) param->values );
                break;

            case BGC_UNIFORM_INT3_ARRAY:
                GPU_SetUniformiv( param->location, 3, param->n_values, ( int32_t * ) param->values );
                break;

            case BGC_UNIFORM_INT4_ARRAY:
                GPU_SetUniformiv( param->location, 4, param->n_values, ( int32_t * ) param->values );
                break;

            case BGC_UNIFORM_UINT:
                GPU_SetUniformui( param->location, ( uint32_t )( uintptr_t ) param->values );
                break;

            case BGC_UNIFORM_UINT_ARRAY:
                GPU_SetUniformuiv( param->location, 1, param->n_values, ( uint32_t * ) param->values );
                break;

            case BGC_UNIFORM_UINT2_ARRAY:
                GPU_SetUniformuiv( param->location, 2, param->n_values, ( uint32_t * ) param->values );
                break;

            case BGC_UNIFORM_UINT3_ARRAY:
                GPU_SetUniformuiv( param->location, 3, param->n_values, ( uint32_t * ) param->values );
                break;

            case BGC_UNIFORM_UINT4_ARRAY:
                GPU_SetUniformuiv( param->location, 4, param->n_values, ( uint32_t * ) param->values );
                break;

            case BGC_UNIFORM_FLOAT:
                GPU_SetUniformf( param->location, scalar_float( param->values ) );
                break;

            case BGC_UNIFORM_FLOAT_ARRAY:
                GPU_SetUniformfv( param->location, 1, param->n_values, ( float * ) param->values );
                break;

            case BGC_UNIFORM_FLOAT2_ARRAY:
                GPU_SetUniformfv( param->location, 2, param->n_values, ( float * ) param->values );
                break;

            case BGC_UNIFORM_FLOAT3_ARRAY:
                GPU_SetUniformfv( param->location, 3, param->n_values, ( float * ) param->values );
                break;

            case BGC_UNIFORM_FLOAT4_ARRAY:
                GPU_SetUniformfv( param->location, 4, param->n_values, ( float * ) param->values );
                break;

            case BGC_UNIFORM_MATRIX:
                GPU_SetUniformMatrixfv( param->location, param->num_matrices, param->num_rows, param->num_columns, ( GPU_bool ) param->transpose, param->values );
                break;

            default:
                // Handle invalid parameter type
                break;
        }
    }
#endif
}

/* --------------------------------------------------------------------------- */
