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
 * libbgdcore - audio sobre SDL2_mixer. Port de libbgsound de BGD2 (el puente SDL_RWops<->fichero esta en platform.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#include <SDL.h>
#include <SDL_mixer.h>

#include <bgdcore/sdl_interop.h>
#include "../internal.h"

static int audio_initialized = 0;

/* Registro de lo cargado: bgc_shutdown libera lo que el programa no descargo, y un unload solo libera lo que se cargo aqui. */
typedef struct { void * ptr; int is_music; } audio_item;
static audio_item * audio_items = NULL;
static size_t audio_nitems = 0, audio_citems = 0;

static void audio_register( void * ptr, int is_music ) {
    if ( audio_nitems == audio_citems ) {
        size_t nc = audio_citems ? audio_citems * 2 : 16;
        audio_item * n = ( audio_item * ) realloc( audio_items, nc * sizeof( audio_item ) );
        if ( !n ) return;                      /* sin registro: sigue funcionando, solo que no se liberara en shutdown */
        audio_items = n; audio_citems = nc;
    }
    audio_items[ audio_nitems ].ptr = ptr;
    audio_items[ audio_nitems ].is_music = is_music;
    audio_nitems++;
}

/* quita del registro; devuelve 1 si estaba */
static int audio_unregister( void * ptr, int is_music ) {
    size_t i;
    for ( i = 0; i < audio_nitems; i++ )
        if ( audio_items[ i ].ptr == ptr && audio_items[ i ].is_music == is_music ) {
            audio_items[ i ] = audio_items[ --audio_nitems ];
            return 1;
        }
    return 0;
}

void bgc_audio_release_all( void ) {
    size_t i;
    if ( audio_initialized && audio_nitems && Mix_PlayingMusic() ) Mix_HaltMusic();
    for ( i = 0; i < audio_nitems; i++ ) {
        if ( audio_items[ i ].is_music ) Mix_FreeMusic( ( Mix_Music * ) audio_items[ i ].ptr );
        else                             Mix_FreeChunk( ( Mix_Chunk * ) audio_items[ i ].ptr );
    }
    free( audio_items );
    audio_items = NULL; audio_nitems = audio_citems = 0;
}

/* --------------------------------------------------------------------------- */

int bgc_audio_is_initialized(void) {
    return audio_initialized;
}

/* --------------------------------------------------------------------------- */

int bgc_audio_init( int freq, int mode, int channels ) {
    bgc_audio_quit();

    int audio_rate = freq;
    if ( audio_rate > 44100 )  audio_rate = 48000;
    else if ( audio_rate > 22050 )  audio_rate = 44100;
    else if ( audio_rate > 11025 )  audio_rate = 22050;
    else                            audio_rate = 11025;

    Uint16 audio_format = MIX_DEFAULT_FORMAT;
    int audio_channels = mode;

#ifdef __lv2ppu__
    /* With the music volume below the maximum, SDL_mixer takes a buffer of one chunk from the stack of the audio
       thread, which SDL creates with 16 KB: a 4096 sample chunk (16 KB) overflows it */
    int audio_chunk = 1024;
#else
    int audio_chunk = 4096;
#endif

    if ( Mix_OpenAudio( audio_rate, audio_format, audio_channels, audio_chunk ) >= 0 ) {
        Mix_AllocateChannels( channels > 32 ? 32 : (channels > 0 ? channels : 32) );
        audio_initialized = 1;
        return 0;
    }

    audio_initialized = 0;
    return -1;
}

void bgc_audio_quit(void) {
    if ( !audio_initialized ) return;
    Mix_CloseAudio();
    audio_initialized = 0;
}

void bgc_audio_system_init(void) {
    if ( !SDL_WasInit( SDL_INIT_AUDIO ) ) SDL_InitSubSystem( SDL_INIT_AUDIO );
    Mix_Init( MIX_INIT_FLAC | MIX_INIT_MOD | MIX_INIT_MP3 | MIX_INIT_OGG | MIX_INIT_MID );
}

void bgc_audio_system_finalize(void) {
    if ( SDL_WasInit( SDL_INIT_AUDIO ) ) SDL_QuitSubSystem( SDL_INIT_AUDIO );
    Mix_Quit();
}

/* Music */

int64_t bgc_audio_load_music( const char * filename ) {
    Mix_Music *music = NULL;
    bgc_file *fp;

    if ( !audio_initialized ) return ( 0 );
    if ( !( fp = bgc_file_open( filename, "rb" ) ) ) return ( 0 );

    SDL_RWops * rwops = bgc_file_rwops( fp );
    if ( !rwops ) {
        bgc_file_close( fp );
        return( 0 );
    }

    if ( !( music = Mix_LoadMUS_RW( rwops, 1 ) ) ) return ( 0 );
    audio_register( music, 1 );
    return (( int64_t )( intptr_t )music );
}

static Mix_Music * current_music = NULL;  /* the last one started; SDL_mixer does not tell */

int bgc_audio_play_music( int64_t id, int loops ) {
    if ( audio_initialized && id ) return Mix_PlayMusic( current_music = ( Mix_Music * )( intptr_t )id, loops );
    return( -1 );
}

int bgc_audio_fade_music_in( int64_t id, int loops, int ms ) {
    if ( audio_initialized && id ) return( Mix_FadeInMusic( current_music = ( Mix_Music * )( intptr_t )id, loops, ms ) );
    return( -1 );
}

int bgc_audio_fade_music_in_pos( int64_t id, int loops, int ms, double position ) {
    if ( audio_initialized && id ) return( Mix_FadeInMusicPos( current_music = ( Mix_Music * )( intptr_t )id, loops, ms, position ) );
    return( -1 );
}

int bgc_audio_fade_music_off( int ms ) {
    if ( !audio_initialized ) return ( 0 );
    return ( Mix_FadeOutMusic( ms ) );
}

int bgc_audio_is_fading_music(void) {
    if ( audio_initialized ) return Mix_FadingMusic();
    return ( -1 );
}

int bgc_audio_unload_music( int64_t id ) {
    if ( audio_initialized && id && audio_unregister(( void * )( intptr_t )id, 1 ) ) {
        /* halt only if it is this one (and before freeing: Mix_FreeMusic waits for a fade out to end) */
        if ( current_music == ( Mix_Music * )( intptr_t )id ) {
            Mix_HaltMusic();
            current_music = NULL;
        }
        Mix_FreeMusic(( Mix_Music * )( intptr_t )id );
    }
    return ( 0 ) ;
}

int bgc_audio_stop_music( void ) {
    if ( audio_initialized ) Mix_HaltMusic();
    return ( 0 ) ;
}

int bgc_audio_pause_music( void ) {
    if ( audio_initialized ) Mix_PauseMusic();
    return ( 0 ) ;
}

int bgc_audio_is_paused_music( void ) {
    if ( audio_initialized ) return Mix_PausedMusic();
    return ( -1 ) ;
}

int bgc_audio_resume_music( void ) {
    if ( audio_initialized ) Mix_ResumeMusic();
    return( 0 ) ;
}

int bgc_audio_is_playing_music( void ) {
    if ( !audio_initialized ) return ( 0 );
    return Mix_PlayingMusic();
}

int bgc_audio_set_music_volume( int volume ) {
    if ( !audio_initialized ) return ( -1 );
    if ( volume < 0 ) volume = 0;
    if ( volume > 128 ) volume = 128;
    Mix_VolumeMusic( volume );
    return 0;
}

int bgc_audio_get_music_volume( int64_t id ) {
    if ( !audio_initialized || !id ) return ( 0 );
#if (SDL_MIXER_VERSION_ATLEAST(2, 6, 0))
    return Mix_GetMusicVolume(( Mix_Music * )( intptr_t )id );
#else
    return -1;
#endif
}

int bgc_audio_music_rewind(void) {
    if ( audio_initialized ) Mix_RewindMusic();
    return 0;
}

int bgc_audio_set_music_playback_position( double position ) {
    if ( !audio_initialized ) return ( 0 );
    return ( Mix_SetMusicPosition( position ) );
}

double bgc_audio_get_music_playback_position( int64_t id ) {
    if ( !audio_initialized || !id ) return ( 0 );
#if (SDL_MIXER_VERSION_ATLEAST(2, 6, 0))
    return ( Mix_GetMusicPosition(( Mix_Music * )( intptr_t )id ) );
#else
    return -1;
#endif
}

double bgc_audio_get_music_duration( int64_t id ) {
    if ( !audio_initialized ) return 0.0;
#if (SDL_MIXER_VERSION_ATLEAST(2, 6, 0))
    return Mix_MusicDuration(( Mix_Music * )( intptr_t )id );
#else
    return -1;
#endif
}

double bgc_audio_get_music_loop_start_time( int64_t id ) {
    if ( !audio_initialized ) return 0.0;
#if (SDL_MIXER_VERSION_ATLEAST(2, 6, 0))
    return Mix_GetMusicLoopStartTime(( Mix_Music * )( intptr_t )id );
#else
    return -1;
#endif
}

double bgc_audio_get_music_loop_end_time( int64_t id ) {
    if ( !audio_initialized ) return 0.0;
#if (SDL_MIXER_VERSION_ATLEAST(2, 6, 0))
    return Mix_GetMusicLoopEndTime(( Mix_Music * )( intptr_t )id );
#else
    return -1;
#endif
}

double bgc_audio_get_music_loop_length_time( int64_t id ) {
    if ( !audio_initialized ) return 0.0;
#if (SDL_MIXER_VERSION_ATLEAST(2, 6, 0))
    return Mix_GetMusicLoopLengthTime(( Mix_Music * )( intptr_t )id );
#else
    return -1;
#endif
}

/* Sound (Chunk) */

int64_t bgc_audio_load_sound( const char * filename ) {
    Mix_Chunk *sound = NULL;
    bgc_file *fp;

    if ( !audio_initialized ) return ( 0 );
    if ( !( fp = bgc_file_open( filename, "rb" ) ) ) return ( 0 );

    SDL_RWops * rwops = bgc_file_rwops( fp );
    if ( !rwops ) {
        bgc_file_close( fp );
        return( 0 );
    }

    if ( !( sound = Mix_LoadWAV_RW( rwops, 1 ) ) ) return( 0 );
    audio_register( sound, 0 );
    return (( int64_t ) ( intptr_t ) sound );
}

int bgc_audio_play_sound( int64_t id, int loops, int channel ) {
    if ( audio_initialized && id ) return ( ( int ) Mix_PlayChannel( channel, ( Mix_Chunk * )( intptr_t )id, loops ) );
    return ( -1 );
}

int bgc_audio_play_sound_timed( int64_t id, int loops, int channel, int ticks ) {
    if ( audio_initialized && id ) return ( ( int ) Mix_PlayChannelTimed( channel, ( Mix_Chunk * )( intptr_t )id, loops, ticks ) );
    return ( -1 );
}

int bgc_audio_fade_sound_in( int64_t id, int loops, int ms, int channel ) {
    if ( audio_initialized && id ) return( Mix_FadeInChannel( channel, ( Mix_Chunk * )( intptr_t )id, loops, ms ) );
    return( -1 );
}

int bgc_audio_fade_sound_in_timed( int64_t id, int loops, int ms, int channel, int ticks ) {
    if ( audio_initialized && id ) return( Mix_FadeInChannelTimed( channel, ( Mix_Chunk * )( intptr_t )id, loops, ms, ticks ) );
    return( -1 );
}

int bgc_audio_is_fading_channel( int channel ) {
    if ( audio_initialized ) return Mix_FadingChannel( channel );
    return( -1 );
}

int bgc_audio_unload_sound( int64_t id ) {
    if ( audio_initialized && id && audio_unregister(( void * )( intptr_t )id, 0 ) ) Mix_FreeChunk(( Mix_Chunk * )( intptr_t )id );
    return ( 0 );
}

int bgc_audio_stop_sound( int channel ) {
    if ( audio_initialized && Mix_Playing( channel ) ) return( Mix_HaltChannel( channel ) );
    return ( -1 ) ;
}

int bgc_audio_pause_sound( int channel ) {
    if ( audio_initialized && Mix_Playing( channel ) ) {
        Mix_Pause( channel );
        return ( 0 ) ;
    }
    return ( -1 ) ;
}

int bgc_audio_is_paused_sound( int channel ) {
    if ( audio_initialized ) return Mix_Paused( channel );
    return ( -1 ) ;
}

int bgc_audio_resume_sound( int channel ) {
    if ( audio_initialized && Mix_Playing( channel ) ) {
        Mix_Resume( channel );
        return ( 0 ) ;
    }
    return ( -1 ) ;
}

int bgc_audio_is_playing_sound( int channel ) {
    if ( audio_initialized ) return( Mix_Playing( channel ) );
    return ( 0 );
}

int bgc_audio_fade_channel_off( int channel, int ms ) {
    if ( audio_initialized ) return( Mix_FadeOutChannel( channel, ms ) );
    return( -1 );
}

int bgc_audio_set_sound_volume( int64_t sample, int volume ) {
    if ( !audio_initialized ) return ( -1 );
    if ( volume < 0 ) volume = 0;
    if ( volume > 128 ) volume = 128;
    if ( sample ) return( Mix_VolumeChunk(( Mix_Chunk * )( intptr_t )sample, volume ) );
    return -1 ;
}

int bgc_audio_set_channel_volume( int channel, int volume ) {
    if ( !audio_initialized ) return ( -1 );
    if ( volume < 0 ) volume = 0;
    if ( volume > 128 ) volume = 128;
    return( Mix_Volume( channel, volume ) );
}

int bgc_audio_reserve_channels( int channels ) {
    if ( !audio_initialized ) return ( -1 );
    return Mix_ReserveChannels( channels );
}

int bgc_audio_set_panning( int channel, int left, int right ) {
    if ( audio_initialized && Mix_Playing( channel ) ) {
        Mix_SetPanning( channel, ( Uint8 )left, ( Uint8 )right );
        return ( 0 ) ;
    }
    return ( -1 ) ;
}

int bgc_audio_set_position( int channel, int angle, int dist ) {
    if ( audio_initialized && Mix_Playing( channel ) ) {
        Mix_SetPosition( channel, ( Sint16 )angle, ( Uint8 )dist );
        return ( 0 ) ;
    }
    return ( -1 ) ;
}

int bgc_audio_set_distance( int channel, int dist ) {
    if ( audio_initialized && Mix_Playing( channel ) ) {
        Mix_SetDistance( channel, ( Uint8 )dist );
        return ( 0 ) ;
    }
    return ( -1 ) ;
}

int bgc_audio_reverse_stereo( int channel, int flip ) {
    if ( audio_initialized && Mix_Playing( channel ) ) {
        Mix_SetReverseStereo( channel, flip );
        return ( 0 ) ;
    }
    return ( -1 ) ;
}

int bgc_audio_set_master_volume( int volume ) {
    if ( !audio_initialized ) return ( -1 );
    if ( volume < 0 ) volume = 0;
    if ( volume > 128 ) volume = 128;
#if !defined(__SWITCH__) && !defined(__ORBIS__)
    Mix_MasterVolume( volume );
#endif
    return 0;
}

int64_t bgc_audio_expire_channel( int64_t channel, int64_t ticks ) {
    if ( !audio_initialized ) return -1;
    return Mix_ExpireChannel( ( int )channel, ( int )ticks );
}

int64_t bgc_audio_group_channel( int64_t channel, int tag ) {
    if ( !audio_initialized ) return -1;
    return Mix_GroupChannel( ( int )channel, tag );
}

int64_t bgc_audio_group_channels( int64_t from, int64_t to, int tag ) {
    if ( !audio_initialized ) return -1;
    return Mix_GroupChannels( ( int )from, ( int )to, tag );
}

int64_t bgc_audio_group_available( int tag ) {
    if ( !audio_initialized ) return -1;
    return Mix_GroupAvailable( tag );
}

int64_t bgc_audio_group_count( int tag ) {
    if ( !audio_initialized ) return -1;
    return Mix_GroupCount( tag );
}

int64_t bgc_audio_group_oldest( int tag ) {
    if ( !audio_initialized ) return -1;
    return Mix_GroupOldest( tag );
}

int64_t bgc_audio_group_newer( int tag ) {
    if ( !audio_initialized ) return -1;
    return Mix_GroupNewer( tag );
}

int64_t bgc_audio_group_stop( int tag ) {
    if ( !audio_initialized ) return -1;
    return Mix_HaltGroup( tag );
}

int64_t bgc_audio_group_fade_out( int tag, int ms ) {
    if ( !audio_initialized ) return -1;
    return Mix_FadeOutGroup( tag, ms );
}

/* Decoders and metadata */

int bgc_audio_get_num_music_decoders(void) {
    return Mix_GetNumMusicDecoders();
}

const char * bgc_audio_get_music_decoder( int index ) {
    return Mix_GetMusicDecoder( index );
}

int bgc_audio_has_music_decoder( const char * name ) {
#if (SDL_MIXER_VERSION_ATLEAST(2, 6, 0))
    return Mix_HasMusicDecoder( name );
#else
    return 0;
#endif
}

int bgc_audio_get_music_type( int64_t id ) {
    return ( int )Mix_GetMusicType(( Mix_Music * )( intptr_t )id );
}

const char * bgc_audio_get_music_title( int64_t id ) {
#if (SDL_MIXER_VERSION_ATLEAST(2, 6, 0))
    const char * name = Mix_GetMusicTitle(( Mix_Music * )( intptr_t )id );
    return name ? name : "";
#else
    return "";
#endif
}

const char * bgc_audio_get_music_title_tag( int64_t id ) {
#if (SDL_MIXER_VERSION_ATLEAST(2, 6, 0))
    const char * name = Mix_GetMusicTitleTag(( Mix_Music * )( intptr_t )id );
    return name ? name : "";
#else
    return "";
#endif
}

const char * bgc_audio_get_music_artist_tag( int64_t id ) {
#if (SDL_MIXER_VERSION_ATLEAST(2, 6, 0))
    const char * name = Mix_GetMusicArtistTag(( Mix_Music * )( intptr_t )id );
    return name ? name : "";
#else
    return "";
#endif
}

const char * bgc_audio_get_music_album_tag( int64_t id ) {
#if (SDL_MIXER_VERSION_ATLEAST(2, 6, 0))
    const char * name = Mix_GetMusicAlbumTag(( Mix_Music * )( intptr_t )id );
    return name ? name : "";
#else
    return "";
#endif
}

const char * bgc_audio_get_music_copyright_tag( int64_t id ) {
#if (SDL_MIXER_VERSION_ATLEAST(2, 6, 0))
    const char * name = Mix_GetMusicCopyrightTag(( Mix_Music * )( intptr_t )id );
    return name ? name : "";
#else
    return "";
#endif
}
