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
            
#include <bgdcore/gfx.h>
#include "../internal.h"
#include "gfx_priv.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>



#include "theora/theoradec.h"
#include "vorbis/codec.h"

#include "theoraplay.h"



/* --------------------------------------------------------------------------- */

// Definition of the audio queue structure
typedef struct AudioQueue {
    const THEORAPLAY_AudioPacket *audio; /**< Pointer to the audio packet. */
    int offset; /**< Offset into the audio packet. */
    struct AudioQueue *next; /**< Pointer to the next item in the queue. */
} AudioQueue;

/* --------------------------------------------------------------------------- */

/**
 * @brief Audio callback function for SDL.
 *
 * This function is called by SDL to provide audio data to the audio device.
 * It processes audio packets from the queue and writes audio samples to the stream.
 *
 * @param userdata Pointer to the bgc_thr_id structure containing playback state.
 * @param stream Pointer to the audio stream buffer.
 * @param len Length of the audio stream buffer in bytes.
 */
static void SDLCALL audio_callback(void *userdata, Uint8 *stream, int len) {
    bgc_thr_id *ctx = (bgc_thr_id *)userdata;
    Uint32 baseticks = ctx->baseticks;
    Sint16 *dst = (Sint16 *)stream;

    if (!ctx->paused) {
        while (ctx->audio_queue && (len > 0)) {
            AudioQueue *item = (AudioQueue *)(ctx->audio_queue);
            AudioQueue *next = item->next;
            const int channels = item->audio->channels;
            const float *src = item->audio->samples + (item->offset * channels);
            int cpy = (item->audio->frames - item->offset) * channels;
            int i;

            if (cpy > (len / sizeof(Sint16)))
                cpy = len / sizeof(Sint16);

            if (ctx->muted || ctx->volume <= 0) {
                memset(dst, '\0', cpy * sizeof(Sint16));
                dst += cpy;
            } else {
                for (i = 0; i < cpy; i++) {
                    float val = *(src++);

                    val = val * ((float)ctx->volume / 128.0);

                    if (val < -1.0f)
                        *(dst++) = -32768;
                    else if (val > 1.0f)
                        *(dst++) = 32767;
                    else
                        *(dst++) = (Sint16)(val * 32767.0f);
                }
            }

            item->offset += (cpy / channels);
            len -= cpy * sizeof(Sint16);

            if (item->offset >= item->audio->frames) {
                THEORAPLAY_freeAudio(item->audio);
                free(item);
                ctx->audio_queue = next;
            }
        }

        if (!ctx->audio_queue)
            ctx->audio_queue_tail = NULL;
    }

    if (len > 0)
        memset(dst, '\0', len);
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Adds audio to the queue.
 *
 * This function creates a new AudioQueue item and adds it to the end of the audio queue.
 *
 * @param ctx Pointer to the bgc_thr_id structure containing playback state.
 * @param audio Pointer to the audio packet to be added to the queue.
 */
static void queue_audio(bgc_thr_id *ctx, const THEORAPLAY_AudioPacket *audio) {
    if (!audio) return;

    AudioQueue *item = (AudioQueue *)malloc(sizeof(AudioQueue));
    if (!item) {
        THEORAPLAY_freeAudio(audio);
        return;
    }

    item->audio = audio;
    item->offset = 0;
    item->next = NULL;

    SDL_LockAudioDevice(ctx->audio_devid);
    if (ctx->audio_queue_tail)
        ((AudioQueue *)ctx->audio_queue_tail)->next = item;
    else
        ctx->audio_queue = item;
    ctx->audio_queue_tail = item;
    SDL_UnlockAudioDevice(ctx->audio_devid);
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Adds more audio to the queue.
 *
 * This function retrieves additional audio packets from the decoder and adds them to the queue.
 * It ensures that the audio queue does not get too far ahead of the current playback time.
 *
 * @param ctx Pointer to the bgc_thr_id structure containing playback state.
 * @param now Current playback time in milliseconds.
 */
static void queue_more_audio(bgc_thr_id *ctx, const Uint32 now) {
    const THEORAPLAY_AudioPacket *audio;
    while ((audio = THEORAPLAY_getAudio(ctx->decoder)) != NULL) {
        const unsigned int playms = audio->playms;
        queue_audio(ctx, audio);
        if (playms >= now + 2000)  // don't let this get too far ahead.
            break;
    }
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Opens the playback context.
 *
 * This function initializes a new playback context, sets up the decoder, and waits
 * for the decoder to be ready. It also retrieves the initial video and audio frames.
 *
 * @param fname Path to the media file to be opened.
 * @param timeout Maximum time to wait for the decoder to initialize in milliseconds.
 * @return Pointer to the bgc_thr_id structure containing the playback context, or NULL if failed.
 */
bgc_thr_id* bgc_gfx_thr_open(const char *fname, const uint32_t timeout) {
    bgc_thr_id *ctx = (bgc_thr_id *)malloc(sizeof(bgc_thr_id));
    if (!ctx) {
        fprintf(stderr, "Failed to allocate context!\n");
        return NULL;
    }

    ctx->has_audio = 0;
    ctx->has_video = 0;
    ctx->opened_audio = 0;
    ctx->audio_starting = 0;
    ctx->audio_queue = NULL;
    ctx->audio_queue_tail = NULL;
    ctx->video = NULL;
    ctx->audio = NULL;     /* a video without sound never sets it, and closing frees it */
    ctx->shadow = NULL;
    ctx->muted = 0;
    ctx->volume = 128;
    ctx->paused = 1;
    ctx->playms = 0;

#ifdef __lv2ppu__
    /* decoded frames are kept whole in RAM: 120 at 720p are 440 MB and the PS3 has 256 */
    const int MAX_FRAMES = 16;
#else
    const int MAX_FRAMES = 120;
#endif

#if defined(__lv2ppu__) || defined(__ORBIS__)
    /* theoraplay abre con fopen(): la ruta relativa hay que resolverla contra el directorio de trabajo, como en file.c */
    char resolved[BGC_MAX_PATH];
    if ( bgc__ps3_resolve_path( fname, resolved, sizeof( resolved ) ) ) fname = resolved;
#endif

    /* see the surface masks in media.c */
#if SDL_BYTEORDER == SDL_BIG_ENDIAN
    const THEORAPLAY_VideoFormat vidfmt = THEORAPLAY_VIDFMT_RGBA;
#else
    const THEORAPLAY_VideoFormat vidfmt = THEORAPLAY_VIDFMT_BGRA;
#endif
    ctx->decoder = THEORAPLAY_startDecodeFile(fname, MAX_FRAMES, vidfmt, NULL, 1);
    if (!ctx->decoder) {
        fprintf(stderr, "Failed to start decoding '%s'!\n", fname);
        free(ctx);
        return NULL;
    }

    Uint32 startticks = SDL_GetTicks();

    // Wait until the decoder has parsed out some basic truths from the
    // file. In a video game, you could choose not to block on this, and
    // instead do something else until the file is ready.
    while (!THEORAPLAY_isInitialized(ctx->decoder)) {
        SDL_Delay(0);
        /* si el decodificador termino sin cabecera, el fichero no se puede reproducir */
        if (!THEORAPLAY_isDecoding(ctx->decoder) || (timeout > 0 && SDL_GetTicks() >= startticks + timeout)) {
            THEORAPLAY_stopDecode(ctx->decoder);
            free(ctx);
            return NULL;   
        }
    } // while

    ctx->has_audio = THEORAPLAY_hasAudioStream(ctx->decoder);
    ctx->has_video = THEORAPLAY_hasVideoStream(ctx->decoder);

    if (!ctx->has_video) {
        THEORAPLAY_stopDecode(ctx->decoder);
        free(ctx);
        return NULL;
    }

    while ((ctx->video = THEORAPLAY_getVideo(ctx->decoder)) == NULL) {
        if (!THEORAPLAY_isDecoding(ctx->decoder) || (timeout > 0 && SDL_GetTicks() >= startticks + timeout)) {
            THEORAPLAY_stopDecode(ctx->decoder);
            free(ctx);
            return NULL;
        }
        SDL_Delay(0);
    }

    if (ctx->has_audio) {
        startticks = SDL_GetTicks();
        while ((ctx->audio = THEORAPLAY_getAudio(ctx->decoder)) == NULL) {
            if (THEORAPLAY_availableVideo(ctx->decoder) >= MAX_FRAMES || (timeout > 0 && SDL_GetTicks() >= startticks + timeout)) break;
            SDL_Delay(0);
        }
    }

    ctx->framems = (((THEORAPLAY_VideoFrame *)ctx->video)->fps == 0.0) ? 0 : ((Uint32)(1000.0 / ((THEORAPLAY_VideoFrame *)ctx->video)->fps));

    ctx->paused_ticks = ctx->baseticks = SDL_GetTicks();

    return ctx;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Updates the playback context.
 *
 * This function processes any new audio and video frames, updates the playback
 * state, and synchronizes audio and video. It also queues additional audio if needed.
 *
 * @param ctx Pointer to the bgc_thr_id structure containing playback state.
 * @return 1 if a video frame was updated, 0 if no update, or -1 on error.
 */
#define AUDIO_START_MS 500

/* Length of the audio waiting in the queue. Only while the device is paused: the callback frees what it plays */
static unsigned int queued_audio_ms(const bgc_thr_id *ctx) {
    const AudioQueue *item;
    unsigned int frames = 0, freq = 0;
    for (item = (const AudioQueue *)ctx->audio_queue; item; item = item->next) {
        frames += item->audio->frames - item->offset;
        freq = item->audio->freq;
    }
    return freq ? (unsigned int)((Uint64)frames * 1000 / freq) : 0;
}

int bgc_gfx_thr_update(bgc_thr_id *ctx) {
    int ret = 0;

    if (!ctx) return -1;

    if (ctx->paused) return 1;

    if (THEORAPLAY_isDecoding(ctx->decoder)) {
        Uint32 now = SDL_GetTicks() - ctx->baseticks;

        if (!ctx->video) ctx->video = THEORAPLAY_getVideo(ctx->decoder);

        if (ctx->has_audio && !ctx->opened_audio) {
            /* the first packet may not have arrived when the file was opened (the video queue fills first): ask again,
               or the device is never opened and the undrained audio keeps the media from ever ending */
            if (!ctx->audio) ctx->audio = (void *)THEORAPLAY_getAudio(ctx->decoder);
            if (ctx->audio) {
                SDL_AudioSpec spec;
                memset(&spec, '\0', sizeof(SDL_AudioSpec));
                spec.freq = ((THEORAPLAY_AudioPacket *)ctx->audio)->freq;
                spec.format = AUDIO_S16SYS;
                spec.channels = ((THEORAPLAY_AudioPacket *)ctx->audio)->channels;
                spec.samples = 2048;
                spec.callback = audio_callback;
                spec.userdata = ctx;

                ctx->audio_devid = SDL_OpenAudioDevice(NULL, 0, &spec, NULL, 0);
                if (ctx->audio_devid) {
                    ctx->opened_audio = 1;
                    queue_audio(ctx, ctx->audio);
                    ctx->audio = NULL;
                    ctx->audio_starting = 1;
                    ctx->audio_start_ticks = SDL_GetTicks();
                } else {
                    fprintf(stderr, "Failed to open audio device: %s\n", SDL_GetError());
//                    THEORAPLAY_stopDecode(ctx->decoder);
//                    free(ctx);
                }
            }
        }

        /* Play only with AUDIO_START_MS of audio queued, or the first buffers come up short and are heard as jumps. The
           clock starts with the sound: meanwhile the video stays on its first frame. The time limit covers a stream with
           less audio than that */
        if (ctx->audio_starting) {
            queue_more_audio(ctx, 0);
            now = 0;
            /* counted in samples: the times of the first packets are not reliable */
            if (queued_audio_ms(ctx) >= AUDIO_START_MS || SDL_GetTicks() - ctx->audio_start_ticks >= 2 * AUDIO_START_MS) {
                ctx->audio_starting = 0;
                ctx->baseticks = SDL_GetTicks();
                SDL_PauseAudioDevice(ctx->audio_devid, 0);
            }
        }

        /* A frame is due from half a period before its time: with the video and the screen at the same rate, asking for
           the time to have passed gave none on one loop and two on the next, and one was dropped */
        if (ctx->video && ((THEORAPLAY_VideoFrame *)ctx->video)->playms <= now + ctx->framems / 2) {
            const THEORAPLAY_VideoFrame *frame = (const THEORAPLAY_VideoFrame *)ctx->video;
            ctx->video = NULL;

            /* con retraso: saltar hasta el ultimo fotograma que ya toca; el siguiente (futuro) se guarda */
            if (ctx->framems && now > frame->playms + 2 * ctx->framems) {
                const THEORAPLAY_VideoFrame *next;
                while ((next = THEORAPLAY_getVideo(ctx->decoder)) != NULL) {
                    if (next->playms + ctx->framems / 2 > now) {
                        ctx->video = (void *)next;
                        break;
                    }
                    THEORAPLAY_freeVideo(frame);
                    frame = next;
                }
            }

            memcpy(ctx->shadow->pixels, frame->pixels, ctx->shadow->h * ctx->shadow->pitch);
            ctx->playms = frame->playms;
            THEORAPLAY_freeVideo(frame);

            ret = 1;
        }

        if (ctx->opened_audio && !ctx->audio) queue_more_audio(ctx, now);

    }

    return ret;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Closes the playback context.
 *
 * This function releases all resources associated with the playback context,
 * including audio and video data, and stops decoding.
 *
 * @param ctx Pointer to the bgc_thr_id structure containing playback state.
 * @return None.
 */
void bgc_gfx_thr_close(bgc_thr_id *ctx) {
    if (!ctx) return;
    if (ctx->opened_audio) {
        SDL_CloseAudioDevice(ctx->audio_devid);
        AudioQueue *aq = (AudioQueue *)ctx->audio_queue;
        ctx->audio_queue = NULL;
        while (aq) {
            AudioQueue *next = aq->next;
            THEORAPLAY_freeAudio(aq->audio);
            free(aq);
            aq = next;
        }
    }

    if (ctx->video) THEORAPLAY_freeVideo(ctx->video);
    if (ctx->audio) THEORAPLAY_freeAudio(ctx->audio);
    if (ctx->decoder) THEORAPLAY_stopDecode(ctx->decoder);
    free(ctx);
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Gets the size of the video.
 *
 * This function retrieves the width and height of the current video frame.
 *
 * @param ctx Pointer to the bgc_thr_id structure containing playback state.
 * @param w Pointer to an integer to receive the width of the video.
 * @param h Pointer to an integer to receive the height of the video.
 * @return 0 on success, or -1 if the context or video is NULL.
 */
int bgc_gfx_thr_get_video_size(bgc_thr_id *ctx, int *w, int *h) {
    if (!ctx || !ctx->video) return -1;

    if (w) *w = ((THEORAPLAY_VideoFrame *)ctx->video)->width;
    if (h) *h = ((THEORAPLAY_VideoFrame *)ctx->video)->height;

    return 0;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Sets the shadow surface for video rendering.
 *
 * This function sets the SDL_Surface that will be used for shadow rendering
 * of the video frames.
 *
 * @param ctx Pointer to the bgc_thr_id structure containing playback state.
 * @param shadow Pointer to the SDL_Surface to be used as the shadow surface.
 * @return None.
 */
void bgc_gfx_thr_set_shadow_surface(bgc_thr_id *ctx, SDL_Surface *shadow) {
    if (ctx) ctx->shadow = shadow;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Gets the current mute status.
 *
 * This function retrieves the current mute status of the audio.
 *
 * @param ctx Pointer to the bgc_thr_id structure containing playback state.
 * @return 1 if muted, 0 if not muted, or -1 if the context is NULL.
 */
int bgc_gfx_thr_get_mute(bgc_thr_id *ctx) {
    if (!ctx) return -1;
    return ctx->muted;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Sets the mute status.
 *
 * This function sets the mute status of the audio.
 *
 * @param ctx Pointer to the bgc_thr_id structure containing playback state.
 * @param status Mute status (non-zero for mute, zero for unmute).
 * @return None.
 */
void bgc_gfx_thr_set_mute(bgc_thr_id *ctx, int status) {
    if (ctx) ctx->muted = (status != 0);
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Gets the current volume level.
 *
 * This function retrieves the current volume level of the audio.
 *
 * @param ctx Pointer to the bgc_thr_id structure containing playback state.
 * @return Volume level (0-128), or -1 if the context is NULL.
 */
int bgc_gfx_thr_get_volume(bgc_thr_id *ctx) {
    if (!ctx) return -1;
    return ctx->volume;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Sets the volume level.
 *
 * This function sets the volume level of the audio.
 *
 * @param ctx Pointer to the bgc_thr_id structure containing playback state.
 * @param volume New volume level (0-128).
 * @return Previous volume level, or -1 if the context is NULL or volume is out of range.
 */
int bgc_gfx_thr_set_volume(bgc_thr_id *ctx, int volume) {
    if (!ctx || volume < 0 || volume > 128) return -1;
    int vol = ctx->volume;
    ctx->volume = volume; 
    return vol;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Pauses or unpauses playback.
 *
 * This function sets the playback state to paused or playing.
 *
 * @param ctx Pointer to the bgc_thr_id structure containing playback state.
 * @param action Action to perform (0 to unpause, 1 to pause).
 * @return None.
 */
void bgc_gfx_thr_pause(bgc_thr_id *ctx, int action) {
    if (!ctx || (action != 0 && action != 1)) return;
    if (action && !ctx->paused) ctx->paused_ticks = SDL_GetTicks();
    if (!action && ctx->paused) {
        ctx->baseticks += SDL_GetTicks() - ctx->paused_ticks;
    }
    ctx->paused = action; 
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Gets the current playback state.
 *
 * This function retrieves the current state of playback.
 *
 * @param ctx Pointer to the bgc_thr_id structure containing playback state.
 * @return Playback state (BGC_MEDIA_STATUS_ERROR, BGC_MEDIA_STATUS_ENDED, BGC_MEDIA_STATUS_PAUSED, or BGC_MEDIA_STATUS_PLAYING).
 */
int bgc_gfx_thr_get_state(bgc_thr_id *ctx) {
    if (!ctx) return BGC_MEDIA_STATUS_ERROR;
    if (!THEORAPLAY_isDecoding(ctx->decoder)) return BGC_MEDIA_STATUS_ENDED;
    if (ctx->paused) return BGC_MEDIA_STATUS_PAUSED;
    return BGC_MEDIA_STATUS_PLAYING;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Gets the current playback time.
 *
 * This function retrieves the current playback time in milliseconds.
 *
 * @param ctx Pointer to the bgc_thr_id structure containing playback state.
 * @return Playback time in milliseconds, or 0 if the context is NULL.
 */
int bgc_gfx_thr_get_time(bgc_thr_id *ctx) {
    if (!ctx) return 0;
    return ctx->playms;
}

/* --------------------------------------------------------------------------- */
