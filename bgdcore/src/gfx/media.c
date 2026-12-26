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
#ifdef BGC_GFX_SDL_GPU
    #include <SDL_gpu.h>
#endif
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#if defined(__lv2ppu__) || defined(__ORBIS__)
#include "../internal.h"
#endif

/* --------------------------------------------------------------------------- */

/**
 * @brief Updates media playback and texture.
 *
 * This function checks if the media playback needs to be paused or resumed based
 * on the system's hold state. It updates the texture if required.
 *
 * @param what Pointer to the bgc_media structure.
 * @param bbox Pointer to a bgc_region structure for bounding box information.
 * @param z Pointer to an int64_t variable for depth information.
 * @param drawme Pointer to an int64_t variable for draw flag.
 * @return 0 on success.
 */
static int __media_info(void *what, bgc_region *bbox, int64_t *z, int64_t *drawme) {
    bgc_media *mh = (bgc_media *)what;

    int hold = bgc__gfx_hold();
    if (hold != mh->in_hold_state) {
        if (hold) {
            // Need pause
            mh->is_paused = bgc_gfx_media_get_status(mh) == BGC_MEDIA_STATUS_PAUSED;
            if (!mh->is_paused) bgc_gfx_media_pause(mh);
        } else {
            // Need resume
            if (!mh->is_paused) bgc_gfx_media_resume(mh);
        }
        mh->in_hold_state = hold;
    }

    int ret = !hold && bgc_gfx_thr_update(mh->m);
    if (ret || mh->texture_must_update) {
#ifdef BGC_GFX_SDL_RENDERER
        /* el fotograma va a la RAM del grafico; la textura se sube cuando se use */
        if (!bgc_gfx_create_image_for_graph(mh->graph)) {
            SDL_BlitSurface(mh->surface, NULL, mh->graph->surface, NULL);
            mh->graph->texture_must_update = 1;
            mh->graph->dirty = 0;
        }
#endif
#ifdef BGC_GFX_SDL_GPU
        bgc_gfx_texture_sync(mh->graph);
        GPU_UpdateImage(mh->graph->tex, NULL, mh->surface, NULL);
        mh->graph->dirty = 1;
#endif
        mh->texture_must_update = 0;
    }
    *drawme = 0;
    return 0;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Initializes media subsystem.
 *
 * This function initializes the SDL audio subsystem if it is not already initialized.
 *
 * @return None.
 */
void bgc_gfx_media_init() {

    if (!SDL_WasInit(SDL_INIT_AUDIO)) SDL_InitSubSystem(SDL_INIT_AUDIO);
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Exits media subsystem.
 *
 * This function cleans up and shuts down the SDL audio subsystem if it was initialized.
 *
 * @return None.
 */
void bgc_gfx_media_exit() {
    if (SDL_WasInit(SDL_INIT_AUDIO)) SDL_QuitSubSystem(SDL_INIT_AUDIO);
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Loads media file and initializes media structure.
 *
 * This function creates a bgc_media structure, opens the media file, and initializes
 * related resources.
 *
 * @param media Path to the media file.
 * @param graph_id Pointer to an int64_t variable to receive the graph ID.
 * @param timeout Timeout value in milliseconds.
 * @return Pointer to the initialized bgc_media structure, or NULL if an error occurs.
 */
bgc_media *bgc_gfx_media_load(const char *media, int64_t *graph_id, int timeout) {
    int vw, vh;

    if (!media) return NULL;

    bgc_media *mh = calloc(1, sizeof(bgc_media));
    if (!mh) return NULL;

    mh->media = strdup(media);
    if (!mh->media) {
        free(mh);
        return NULL;
    }

    mh->timeout = timeout;
    mh->m = bgc_gfx_thr_open(mh->media, mh->timeout);
    if (!mh->m) {
        free(mh->media);
        free(mh);
        return NULL;
    }

    mh->volume = bgc_gfx_thr_get_volume(mh->m);
    mh->is_muted = bgc_gfx_thr_get_mute(mh->m);

    if (bgc_gfx_thr_get_video_size(mh->m, &vw, &vh) != -1) {
        /* the masks say which bytes the decoder writes. Little endian: B,G,R (the SSE2 converter's order), no alpha mask.
           Big endian (PS3): R,G,B,A, the order of the texture, or SDL_gpu converts the whole frame on every upload */
#if SDL_BYTEORDER == SDL_BIG_ENDIAN
        mh->surface = SDL_CreateRGBSurface(0, vw, vh, 32, 0xff000000, 0x00ff0000, 0x0000ff00, 0x000000ff);
#else
        mh->surface = SDL_CreateRGBSurface(0, vw, vh, 32, 0x00ff0000, 0x0000ff00, 0x000000ff, 0);
#endif
        if (!mh->surface) {
            bgc_gfx_thr_close(mh->m);
            free(mh->media);
            free(mh);
            return NULL;
        }
        SDL_SetColorKey(mh->surface, SDL_FALSE, 0);

        mh->graph = bgc_gfx_bitmap_new(0, vw, vh, mh->surface);
        if (!mh->graph) {
            bgc_gfx_thr_close(mh->m);
            SDL_FreeSurface(mh->surface);
            free(mh->media);
            free(mh);
            return NULL;
        }

        *graph_id = (int64_t)(mh->graph->code = bgc_gfx_bitmap_next_code());

        bgc_gfx_grlib_add_map(0, mh->graph);

        mh->objectid = bgc_gfx_new_object(INT64_MIN + 10, __media_info, NULL, (void *)mh);

        bgc_gfx_thr_set_shadow_surface(mh->m, mh->surface);
    }

    return mh;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Unloads media and releases resources.
 *
 * This function frees all resources associated with the bgc_media structure and
 * closes the media file.
 *
 * @param mh Pointer to the bgc_media structure to unload.
 * @return None.
 */
void bgc_gfx_media_unload(bgc_media *mh) {
    if (mh) {
        if (mh->objectid) bgc_gfx_destroy_object(mh->objectid);

        bgc_gfx_thr_close(mh->m);
        if (mh->surface) SDL_FreeSurface(mh->surface);
        if (mh->graph) bgc_gfx_grlib_unload_map(0, mh->graph->code);

        free(mh->media);
        free(mh);
    }
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Starts or restarts media playback.
 *
 * This function opens the media file if it is not already opened and starts playback.
 *
 * @param mh Pointer to the bgc_media structure.
 * @return 0 on success, or -1 if an error occurs.
 */
int bgc_gfx_media_play(bgc_media *mh) {
    if (!mh) return -1;
    if (bgc_gfx_thr_get_state(mh->m) == BGC_MEDIA_STATUS_ENDED) {
        bgc_gfx_thr_close(mh->m);
        mh->m = NULL;
    }
    if (!mh->m) {
        mh->m = bgc_gfx_thr_open(mh->media, mh->timeout);
        if (!mh->m) return -1;
        bgc_gfx_thr_set_shadow_surface(mh->m, mh->surface);
        bgc_gfx_thr_set_volume(mh->m, mh->volume);
        bgc_gfx_thr_set_mute(mh->m, mh->is_muted);
    }
    bgc_gfx_thr_pause(mh->m, 0);
    return 0;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Pauses or resumes media playback.
 *
 * This function pauses or resumes media playback based on the provided flag.
 *
 * @param mh Pointer to the bgc_media structure.
 * @param do_pause Flag indicating whether to pause (non-zero) or resume (zero).
 * @return None.
 */
void bgc_gfx_media_pause_action(bgc_media *mh, int do_pause) {
    if (!mh) return;
    bgc_gfx_thr_pause(mh->m, do_pause);
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Pauses media playback.
 *
 * This function pauses the media playback.
 *
 * @param mh Pointer to the bgc_media structure.
 * @return None.
 */
void bgc_gfx_media_pause(bgc_media *mh) {
    if (!mh) return;
    bgc_gfx_thr_pause(mh->m, 1);
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Resumes media playback.
 *
 * This function resumes the media playback.
 *
 * @param mh Pointer to the bgc_media structure.
 * @return None.
 */
void bgc_gfx_media_resume(bgc_media *mh) {
    if (!mh) return;
    bgc_gfx_thr_pause(mh->m, 0);
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Stops media playback.
 *
 * This function stops media playback and closes the media file.
 *
 * @param mh Pointer to the bgc_media structure.
 * @return None.
 */
void bgc_gfx_media_stop(bgc_media *mh) {
    if (!mh) return;
    if (mh->m) bgc_gfx_thr_close(mh->m);
    mh->m = NULL;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Retrieves the current playback time.
 *
 * This function returns the current playback time in milliseconds.
 *
 * @param mh Pointer to the bgc_media structure.
 * @return Playback time in milliseconds, or -1 if the bgc_media structure is NULL.
 */
int64_t bgc_gfx_media_get_time(bgc_media *mh) {
    if (!mh) return -1;
    return (int64_t)bgc_gfx_thr_get_time(mh->m);
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Retrieves the current playback status of the media.
 *
 * This function returns the status of the media playback, such as whether it is
 * playing, paused, stopped, or ended.
 *
 * @param mh Pointer to the bgc_media structure.
 * @return Playback status, which could be BGC_MEDIA_STATUS_PLAYING, BGC_MEDIA_STATUS_PAUSED,
 *         BGC_MEDIA_STATUS_STOPPED, BGC_MEDIA_STATUS_ENDED, or BGC_MEDIA_STATUS_ERROR. Returns
 *         BGC_MEDIA_STATUS_ERROR if the bgc_media structure is NULL.
 */
int bgc_gfx_media_get_status(bgc_media *mh) {
    if (!mh) return BGC_MEDIA_STATUS_ERROR;
    if (!mh->m) return BGC_MEDIA_STATUS_STOPPED;
    return bgc_gfx_thr_get_state(mh->m);
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Retrieves the current mute status of the media.
 *
 * This function returns whether the media playback is currently muted or not.
 *
 * @param mh Pointer to the bgc_media structure.
 * @return Non-zero if the media is muted, 0 if it is not muted. Returns -1 if the
 *         bgc_media structure is NULL.
 */
int bgc_gfx_media_get_mute(bgc_media *mh) {
    if (!mh) return -1;
    return bgc_gfx_thr_get_mute(mh->m);
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Mutes or unmutes media playback.
 *
 * This function sets the mute state for media playback.
 *
 * @param mh Pointer to the bgc_media structure.
 * @param mute Flag indicating whether to mute (non-zero) or unmute (zero).
 * @return None.
 */
void bgc_gfx_media_set_mute(bgc_media *mh, int mute) {
    if (!mh) return;
    mh->is_muted = mute;
    bgc_gfx_thr_set_mute(mh->m, mute);
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Retrieves the current volume level.
 *
 * This function retrieves the current volume level for media playback.
 *
 * @param mh Pointer to the bgc_media structure.
 * @return Current volume level, or -1 if the bgc_media structure is NULL.
 */
int bgc_gfx_media_get_volume(bgc_media *mh) {
    if (!mh) return -1;
    return bgc_gfx_thr_get_volume(mh->m);
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Sets the volume for media playback.
 *
 * This function sets the volume for media playback.
 *
 * @param mh Pointer to the bgc_media structure.
 * @param volume Volume level to set.
 * @return None.
 */
int bgc_gfx_media_set_volume(bgc_media *mh, int volume) {
    if (!mh) return -1;
    mh->volume = volume;
    return bgc_gfx_thr_set_volume(mh->m, volume);
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Checks if media is currently muted.
 *
 * This function returns whether the media playback is muted.
 *
 * @param mh Pointer to the bgc_media structure.
 * @return Non-zero if muted, 0 otherwise. Returns -1 if the bgc_media structure is NULL.
 */
int bgc_gfx_media_is_muted(bgc_media *mh) {
    if (!mh) return -1;
    return mh->is_muted;
}

/* --------------------------------------------------------------------------- */
/* Duracion de un Ogg: el decodificador no la da. Sale de las cabeceras de Theora y Vorbis (al principio) y de la
   posicion (granulepos) de la ultima pagina de cada flujo (al final), sin decodificar nada. */

typedef struct {
    int has_video, has_audio;
    uint32_t video_serial, audio_serial, fps_num, fps_den, rate;
    int shift, old_count;
    int64_t video_granule, audio_granule;
} ogg_info;

static uint32_t ogg_le32(const uint8_t *p) { return p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24); }
static uint32_t ogg_be32(const uint8_t *p) { return p[3] | ((uint32_t)p[2] << 8) | ((uint32_t)p[1] << 16) | ((uint32_t)p[0] << 24); }

static void ogg_scan(const uint8_t *buf, size_t len, ogg_info *o) {
    size_t i = 0;
    while (i + 27 <= len) {
        const uint8_t *p = buf + i;
        if (memcmp(p, "OggS", 4) || p[4]) { i++; continue; }
        size_t head = 27 + p[26], body = 0;
        if (i + head > len) break;
        for (int s = 0; s < p[26]; s++) body += p[27 + s];
        const uint8_t *d = p + head;
        size_t avail = len - i - head;
        uint32_t serial = ogg_le32(p + 14);
        if (p[5] & 0x02) {      /* primera pagina de un flujo: cabecera de identificacion */
            if (!o->has_video && avail >= 42 && !memcmp(d, "\x80theora", 7)) {
                o->has_video = 1;
                o->video_serial = serial;
                o->fps_num = ogg_be32(d + 22);
                o->fps_den = ogg_be32(d + 26);
                o->shift = ((d[40] & 3) << 3) | (d[41] >> 5);
                o->old_count = d[7] == 3 && d[8] == 2 && d[9] == 0; /* 3.2.0 cuenta desde 0 */
            } else if (!o->has_audio && avail >= 16 && !memcmp(d, "\x01vorbis", 7)) {
                o->has_audio = 1;
                o->audio_serial = serial;
                o->rate = ogg_le32(d + 12);
            }
        }
        int64_t g = (int64_t)(ogg_le32(p + 6) | ((uint64_t)ogg_le32(p + 10) << 32));
        if (g > 0) {
            if (o->has_video && serial == o->video_serial) o->video_granule = g;
            if (o->has_audio && serial == o->audio_serial) o->audio_granule = g;
        }
        i += head + body;
    }
}

static int64_t ogg_duration_ms(const char *fname) {
    ogg_info o;
    memset(&o, 0, sizeof(o));
#if defined(__lv2ppu__) || defined(__ORBIS__)
    char resolved[BGC_MAX_PATH];
    if (bgc__ps3_resolve_path(fname, resolved, sizeof(resolved))) fname = resolved;
#endif
    FILE *fp = fopen(fname, "rb");
    if (!fp) return -1;

    long size = -1;
    if (!fseek(fp, 0, SEEK_END)) size = ftell(fp);

    /* el final: se agranda la ventana hasta ver una pagina de cada flujo */
    for (long win = 0x20000; size > 0; win *= 4) {
        long len = win < size ? win : size;
        uint8_t *buf = malloc(len);
        if (!buf) break;
        o.video_granule = o.audio_granule = 0;
        if (!o.has_video && !o.has_audio && !fseek(fp, 0, SEEK_SET)) {
            size_t n = fread(buf, 1, len < 0x10000 ? len : 0x10000, fp);
            ogg_scan(buf, n, &o);
            o.video_granule = o.audio_granule = 0;
        }
        if (!fseek(fp, size - len, SEEK_SET)) ogg_scan(buf, fread(buf, 1, len, fp), &o);
        free(buf);
        if (len == size || (!o.has_video && !o.has_audio)) break;
        if ((!o.has_video || o.video_granule) && (!o.has_audio || o.audio_granule)) break;
    }
    fclose(fp);

    int64_t ms = -1;
    if (o.video_granule && o.fps_num) {
        int64_t frames = (o.video_granule >> o.shift) + (o.video_granule & (((int64_t)1 << o.shift) - 1)) + o.old_count;
        ms = frames * 1000 * o.fps_den / o.fps_num;
    }
    if (o.audio_granule && o.rate) {
        int64_t audio = o.audio_granule * 1000 / o.rate;
        if (audio > ms) ms = audio;
    }
    return ms;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Retrieves the duration of the media.
 *
 * This function returns the total duration of the media in milliseconds. If the
 * duration cannot be determined, it returns -1.
 *
 * @param mh Pointer to the bgc_media structure.
 * @return Duration of the media in milliseconds. Returns -1 if the duration cannot
 *         be determined or if the bgc_media structure is NULL.
 */
int64_t bgc_gfx_media_get_duration(bgc_media *mh) {
    if (!mh) return -1;
    if (!mh->duration) mh->duration = ogg_duration_ms(mh->media);
    return mh->duration;
}

/* --------------------------------------------------------------------------- */
