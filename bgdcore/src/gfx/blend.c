#include <bgdcore/gfx.h>
#include "gfx_priv.h"


#ifdef BGC_GFX_SDL_RENDERER

SDL_BlendMode bgc_gfx_blend_get_sdl2_fallback( bgc_blendmode blend_mode ) {
    if ( blend_mode == BGC_BLEND_ADD ) return SDL_BLENDMODE_ADD;
    if ( blend_mode == BGC_BLEND_MULTIPLY ) return SDL_BLENDMODE_MOD;
    return SDL_BLENDMODE_BLEND;   /* sustractiva y demas: sin equivalente, al menos respetan la transparencia */
}

SDL_BlendMode bgc_gfx_blend_get_sdl2_blend_mode(
    bgc_blendmode blend_mode,
    bgc_custom_blendmode * custom_blendmode
) {
    SDL_BlendMode b;

    if ( blend_mode == BGC_BLEND_CUSTOM ) {
        if ( custom_blendmode ) {
            b = SDL_ComposeCustomBlendMode(
                bgc_gfx___Get_SDL_BlendFactor( custom_blendmode->src_rgb ),
                bgc_gfx___Get_SDL_BlendFactor( custom_blendmode->dst_rgb ),
                bgc_gfx___Get_SDL_BlendOperation( custom_blendmode->eq_rgb ),
                bgc_gfx___Get_SDL_BlendFactor( custom_blendmode->src_alpha ),
                bgc_gfx___Get_SDL_BlendFactor( custom_blendmode->dst_alpha ),
                bgc_gfx___Get_SDL_BlendOperation( custom_blendmode->eq_alpha )
            );
        } else {
            b = SDL_BLENDMODE_BLEND;
        }

        return b;
    }

    switch ( blend_mode ) {
        case BGC_BLEND_NORMAL:
            b = SDL_ComposeCustomBlendMode(
                SDL_BLENDFACTOR_SRC_ALPHA,
                SDL_BLENDFACTOR_ONE_MINUS_SRC_ALPHA,
                SDL_BLENDOPERATION_ADD,
                SDL_BLENDFACTOR_ONE,
                SDL_BLENDFACTOR_ONE_MINUS_SRC_ALPHA,
                SDL_BLENDOPERATION_ADD
            );
            break;

        case BGC_BLEND_PREMULTIPLIED_ALPHA:
            b = SDL_ComposeCustomBlendMode(
                SDL_BLENDFACTOR_ONE,
                SDL_BLENDFACTOR_ONE_MINUS_SRC_ALPHA,
                SDL_BLENDOPERATION_ADD,
                SDL_BLENDFACTOR_ONE,
                SDL_BLENDFACTOR_ONE_MINUS_SRC_ALPHA,
                SDL_BLENDOPERATION_ADD
            );
            break;

        case BGC_BLEND_MULTIPLY:
            b = SDL_ComposeCustomBlendMode(
                SDL_BLENDFACTOR_DST_COLOR,
                SDL_BLENDFACTOR_ZERO,
                SDL_BLENDOPERATION_ADD,
                SDL_BLENDFACTOR_ZERO,
                SDL_BLENDFACTOR_ONE,
                SDL_BLENDOPERATION_ADD
            );
            break;

        case BGC_BLEND_ADD:
            b = SDL_ComposeCustomBlendMode(
                SDL_BLENDFACTOR_SRC_ALPHA,
                SDL_BLENDFACTOR_ONE,
                SDL_BLENDOPERATION_ADD,
                SDL_BLENDFACTOR_ONE,
                SDL_BLENDFACTOR_ONE,
                SDL_BLENDOPERATION_ADD
            );
            break;

        case BGC_BLEND_SUBTRACT:
            b = SDL_ComposeCustomBlendMode(
                SDL_BLENDFACTOR_SRC_ALPHA,
                SDL_BLENDFACTOR_ONE,
                SDL_BLENDOPERATION_REV_SUBTRACT,
                SDL_BLENDFACTOR_ZERO,
                SDL_BLENDFACTOR_ONE,
                SDL_BLENDOPERATION_ADD
            );
            break;

        case BGC_BLEND_MOD_ALPHA:
            b = SDL_ComposeCustomBlendMode(
                SDL_BLENDFACTOR_ZERO,
                SDL_BLENDFACTOR_ONE,
                SDL_BLENDOPERATION_ADD,
                SDL_BLENDFACTOR_ZERO,
                SDL_BLENDFACTOR_SRC_ALPHA,
                SDL_BLENDOPERATION_ADD
            );
            break;

        case BGC_BLEND_SET_ALPHA:
            b = SDL_ComposeCustomBlendMode(
                SDL_BLENDFACTOR_ZERO,
                SDL_BLENDFACTOR_ONE,
                SDL_BLENDOPERATION_ADD,
                SDL_BLENDFACTOR_ONE,
                SDL_BLENDFACTOR_ZERO,
                SDL_BLENDOPERATION_ADD
            );
            break;

        case BGC_BLEND_SET:
            b = SDL_ComposeCustomBlendMode(
                SDL_BLENDFACTOR_ONE,
                SDL_BLENDFACTOR_ZERO,
                SDL_BLENDOPERATION_ADD,
                SDL_BLENDFACTOR_ONE,
                SDL_BLENDFACTOR_ZERO,
                SDL_BLENDOPERATION_ADD
            );
            break;

        case BGC_BLEND_NORMAL_KEEP_ALPHA:
            b = SDL_ComposeCustomBlendMode(
                SDL_BLENDFACTOR_SRC_ALPHA,
                SDL_BLENDFACTOR_ONE_MINUS_SRC_ALPHA,
                SDL_BLENDOPERATION_ADD,
                SDL_BLENDFACTOR_ZERO,
                SDL_BLENDFACTOR_ONE,
                SDL_BLENDOPERATION_ADD
            );
            break;

        case BGC_BLEND_NORMAL_ADD_ALPHA:
            b = SDL_ComposeCustomBlendMode(
                SDL_BLENDFACTOR_SRC_ALPHA,
                SDL_BLENDFACTOR_ONE_MINUS_SRC_ALPHA,
                SDL_BLENDOPERATION_ADD,
                SDL_BLENDFACTOR_ONE,
                SDL_BLENDFACTOR_ONE,
                SDL_BLENDOPERATION_ADD
            );
            break;

        case BGC_BLEND_NORMAL_FACTOR_ALPHA:
            b = SDL_ComposeCustomBlendMode(
                SDL_BLENDFACTOR_SRC_ALPHA,
                SDL_BLENDFACTOR_ONE_MINUS_SRC_ALPHA,
                SDL_BLENDOPERATION_ADD,
                SDL_BLENDFACTOR_ONE_MINUS_DST_ALPHA,
                SDL_BLENDFACTOR_ONE,
                SDL_BLENDOPERATION_ADD
            );
            break;

        case BGC_BLEND_ALPHA_MASK:
            b = SDL_ComposeCustomBlendMode(
                SDL_BLENDFACTOR_ZERO,
                SDL_BLENDFACTOR_ONE,
                SDL_BLENDOPERATION_ADD,
                SDL_BLENDFACTOR_ZERO,
                SDL_BLENDFACTOR_ONE_MINUS_SRC_ALPHA,
                SDL_BLENDOPERATION_ADD
            );
            break;

        default:
            b = SDL_BLENDMODE_BLEND;
            break;
    }

    return b;
}

#endif /* BGC_GFX_SDL_RENDERER */

#ifdef BGC_GFX_SDL_GPU

GPU_BlendPresetEnum bgc_gfx_blend_get_gpu_blend_mode(
    bgc_blendmode blend_mode,
    bgc_custom_blendmode * custom_blendmode,
    int * custom
) {
    *custom = 0;

    if ( blend_mode == BGC_BLEND_CUSTOM ) {
        *custom = 1;
        return GPU_BLEND_NORMAL;
    }

    /* SUBTRACT too: SDL_gpu's preset is source - destination, alpha included, which leaves an opaque destination
       invisible. Ours darkens: destination - source * source alpha, destination alpha untouched */
    if ( blend_mode == BGC_BLEND_ALPHA_MASK || blend_mode == BGC_BLEND_SUBTRACT ) {
        *custom = 1;
        return GPU_BLEND_NORMAL;
    }

    switch ( blend_mode ) {
        case BGC_BLEND_NORMAL:
            return GPU_BLEND_NORMAL;

        case BGC_BLEND_PREMULTIPLIED_ALPHA:
            return GPU_BLEND_PREMULTIPLIED_ALPHA;

        case BGC_BLEND_MULTIPLY:
            return GPU_BLEND_MULTIPLY;

        case BGC_BLEND_ADD:
            return GPU_BLEND_ADD;

        case BGC_BLEND_MOD_ALPHA:
            return GPU_BLEND_MOD_ALPHA;

        case BGC_BLEND_SET_ALPHA:
            return GPU_BLEND_SET_ALPHA;

        case BGC_BLEND_SET:
            return GPU_BLEND_SET;

        case BGC_BLEND_NORMAL_KEEP_ALPHA:
            return GPU_BLEND_NORMAL_KEEP_ALPHA;

        case BGC_BLEND_NORMAL_ADD_ALPHA:
            return GPU_BLEND_NORMAL_ADD_ALPHA;

        case BGC_BLEND_NORMAL_FACTOR_ALPHA:
            return GPU_BLEND_NORMAL_FACTOR_ALPHA;

        default:
            return GPU_BLEND_NORMAL;
    }
}

#endif /* BGC_GFX_SDL_GPU */