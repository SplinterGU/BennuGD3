# 2. Reference: sound

Music and sound effects. In BGDScript they come from `libmod_sound`; in C they are in `<bgdcore/audio.h>`.

| Function | What it does |
|---|---|
| [`soundsys_init`, `soundsys_quit`](#soundsys_init-soundsys_quit) | Open and close the audio device |
| [`music_load`, `music_unload`](#music_load-music_unload) | Music files |
| [`music_play`, `music_stop`, ...](#playing-music) | Play, pause and fade music |
| [`music_set_volume`, `music_get_volume`](#music_set_volume-music_get_volume) | Volume of the music |
| [`music_get_duration`, ...](#music-positions) | Positions and lengths |
| [`music_get_title`, ...](#music-information) | Tags and decoders |
| [`sound_load`, `sound_unload`](#sound_load-sound_unload) | Sound effects |
| [`sound_play`, `sound_stop`, ...](#playing-sounds) | Play, pause and fade sounds |
| [`sound_set_volume`, `channel_set_volume`, ...](#volume) | Volume of sounds and channels |
| [`set_panning`, `set_position`, ...](#channel-effects) | Left and right, distance |
| [`sound_group_...`](#channel-groups) | Groups of channels |

## Common concepts

There is **one music** at a time, read from the file as it plays, and **up to 32 sounds** at once, each one on a *channel* (0 to 31). Sounds are loaded whole in memory.

WAV, OGG, MP3, FLAC, MOD and MIDI files are accepted, as far as the SDL_mixer of the platform includes their decoder.

A loaded file is an integer, 0 if it could not be loaded. Volumes go from 0 to 128, and a channel of -1 means all of them. `loops` is how many times to repeat: 0 plays once, -1 forever.

In BGDScript the audio device opens with the first load. In C start with `BGC_INIT_AUDIO`; if there is no device, the program goes on and every load returns 0. In C the ids are `int64_t`, and the names of the functions are those of BGDScript with `bgc_audio_` in front, except where this page says otherwise.

## Example

```bgd
import "libmod_misc";
import "libmod_sound";

begin
    int s = sound_load("hit.wav");
    say(s != 0);                              // 1
    int channel = sound_play(s);
    say(channel);                             // 0
    say(sound_is_playing(channel));           // 1
    sound_stop(channel);
    sound_unload(&s);                         // s is now 0
end
```

```c
#include <stdio.h>
#include <bgdcore/bgdcore.h>

int main(void) {
    bgc_config cfg = { .struct_size = sizeof(cfg), .flags = BGC_INIT_AUDIO };
    if (bgc_init(&cfg) != 0) return 1;
    int64_t s = bgc_audio_load_sound("hit.wav");
    printf("%d\n", s != 0);                               // 1
    int channel = bgc_audio_play_sound(s, 0, -1);
    printf("%d\n", channel);                              // 0
    printf("%d\n", bgc_audio_is_playing_sound(channel));  // 1
    bgc_audio_stop_sound(channel);
    bgc_audio_unload_sound(s);
    bgc_shutdown();
    return 0;
}
```

## soundsys_init, soundsys_quit

```
BGDScript   int soundsys_init()
C           int bgc_audio_init(int freq, int mode, int channels);

BGDScript   int soundsys_quit()
C           void bgc_audio_quit(void);
```

`soundsys_init` opens the device with the values of the structure `sound`, closing it first if it was open. It returns 0, or -1. It is only needed to use other values:

| Field | Default | Meaning |
|---|---|---|
| `sound.freq` | 44100 | 11025, 22050, 44100 or 48000; other values are raised to the next one |
| `sound.mode` | `MODE_STEREO` (BGDScript) / `BGC_AUDIO_MODE_STEREO` (C) | `MODE_MONO` (BGDScript) / `BGC_AUDIO_MODE_MONO` (C), `MODE_STEREO` (BGDScript) / `BGC_AUDIO_MODE_STEREO` (C), `MODE_STEREO_2_1` (BGDScript) / `BGC_AUDIO_MODE_STEREO_2_1` (C), `MODE_SURROUND_4_1` (BGDScript) / `BGC_AUDIO_MODE_SURROUND_4_1` (C), `MODE_SURROUND_5_1` (BGDScript) / `BGC_AUDIO_MODE_SURROUND_5_1` (C), `MODE_SURROUND_7_1` (BGDScript) / `BGC_AUDIO_MODE_SURROUND_7_1` (C) |
| `sound.channels` | 32 | Sounds at once, 1 to 32 |

```bgd
sound.freq = 22050;
sound.mode = MODE_MONO;
say(soundsys_init());                     // 0
soundsys_quit();
```

```c
printf("%d\n", bgc_audio_init(22050, BGC_AUDIO_MODE_MONO, 32));    // 0
bgc_audio_quit();
```

## music_load, music_unload

```
BGDScript   int music_load(string filename)
            int music_load(string filename, int pointer result)
            int music_unload(int music)
            int music_unload(int pointer music)
C           int64_t bgc_audio_load_music(const char *filename);
            int bgc_audio_unload_music(int64_t id);
```

With `result`, the file is loaded in the background: `result` is `LOAD_WAITING` (BGDScript) / `BGC_LOAD_WAITING` (C) (-2) while loading and then the music, or 0. This form does not open the audio device by itself. In C use `bgc_load_async` (`<bgdcore/bgload.h>`).

`music_unload` with a pointer also sets the variable to 0, and returns -1 if it already was -1. Unloading any music stops the one that is playing.

```bgd
int m = music_load("sample.ogg");
say((m != 0) + " " + music_load("missing.ogg"));    // 1 0
music_unload(&m);
say(m);                                             // 0
```

```c
int64_t m = bgc_audio_load_music("sample.ogg");
printf("%d %d\n", m != 0, (int)bgc_audio_load_music("missing.ogg"));    // 1 0
bgc_audio_unload_music(m);
```

## Playing music

```
BGDScript   int music_play(int music)                          forever
            int music_play(int music, int loops)
            int music_fade_in(int music, int loops, int ms)
            int music_fade_in(int music, int loops, int ms, double position)
            int music_fade_off(int ms)
            int music_stop()     int music_pause()     int music_resume()     int music_rewind()
            int music_is_playing()      int music_is_paused()      int music_is_fading()
C           int bgc_audio_play_music(int64_t id, int loops);
            int bgc_audio_fade_music_in(int64_t id, int loops, int ms);
            int bgc_audio_fade_music_in_pos(int64_t id, int loops, int ms, double position);
            int bgc_audio_fade_music_off(int ms);
            int bgc_audio_stop_music(void);
            int bgc_audio_pause_music(void);
            int bgc_audio_resume_music(void);
            int bgc_audio_music_rewind(void);
            int bgc_audio_is_playing_music(void);
            int bgc_audio_is_paused_music(void);
            int bgc_audio_is_fading_music(void);
```

For music, `loops` is the number of times it plays: 1 plays it once and -1 forever. `music_play` returns 0, or -1 if it cannot. `music_is_fading` returns `MIX_NO_FADING` (BGDScript) / `BGC_MIX_NO_FADING` (C), `MIX_FADING_IN` (BGDScript) / `BGC_MIX_FADING_IN` (C) or `MIX_FADING_OUT` (BGDScript) / `BGC_MIX_FADING_OUT` (C). `position` is in seconds. A paused music still counts as playing.

```bgd
int m = music_load("sample.ogg");
say(music_play(m, 1));                                    // 0
music_pause();
say(music_is_playing() + " " + music_is_paused());        // 1 1
music_resume();
music_stop();
say(music_is_playing());                                  // 0
```

```c
int64_t m = bgc_audio_load_music("sample.ogg");
printf("%d\n", bgc_audio_play_music(m, 1));               // 0
bgc_audio_pause_music();
printf("%d %d\n", bgc_audio_is_playing_music(), bgc_audio_is_paused_music());    // 1 1
bgc_audio_resume_music();
bgc_audio_stop_music();
printf("%d\n", bgc_audio_is_playing_music());             // 0
```

## music_set_volume, music_get_volume

```
BGDScript   int music_set_volume(int volume)
            int music_get_volume(int music)
C           int bgc_audio_set_music_volume(int volume);
            int bgc_audio_get_music_volume(int64_t id);
```

`music_get_volume` needs SDL_mixer 2.6; with an older one it returns -1.

```bgd
int m = music_load("sample.ogg");
say(music_set_volume(64));                // 0
music_play(m);
say(music_get_volume(m));                 // 64
```

```c
int64_t m = bgc_audio_load_music("sample.ogg");
printf("%d\n", bgc_audio_set_music_volume(64));     // 0
bgc_audio_play_music(m, -1);
printf("%d\n", bgc_audio_get_music_volume(m));      // 64
```

## Music positions

```
BGDScript   int music_set_playback_position(double seconds)     also: music_set_time_position
            double music_get_playback_position(int music)       also: music_get_time_position
            double music_get_duration()           double music_get_duration(int music)
            double music_get_loop_start()           double music_get_loop_start(int music)
            double music_get_loop_end()           double music_get_loop_end(int music)
            double music_get_loop_len()           double music_get_loop_len(int music)
C           int bgc_audio_set_music_playback_position(double position);
            double bgc_audio_get_music_playback_position(int64_t id);
            double bgc_audio_get_music_duration(int64_t id);      0 = the current one
            double bgc_audio_get_music_loop_start_time(int64_t id);
            double bgc_audio_get_music_loop_end_time(int64_t id);
            double bgc_audio_get_music_loop_length_time(int64_t id);
```

All in seconds. Without a number they refer to the music that is playing. The loop points are those stored in the file; without them they are 0 or negative. What can be read or set depends on the format. They need SDL_mixer 2.6 and return -1 with an older one.

```bgd
int m = music_load("sample.ogg");
say(music_get_duration(m) > 0);           // 1
```

```c
int64_t m = bgc_audio_load_music("sample.ogg");
printf("%d\n", bgc_audio_get_music_duration(m) > 0);    // 1
```

## Music information

```
BGDScript   int music_get_type()                  int music_get_type(int music)
            string music_get_title()           string music_get_title(int music)
            string music_get_title_tag()       string music_get_title_tag(int music)
            string music_get_artist_tag()      string music_get_artist_tag(int music)
            string music_get_album_tag()       string music_get_album_tag(int music)
            string music_get_copyright_tag()   string music_get_copyright_tag(int music)
            int get_num_music_decoders()
            string get_music_decoder(int index)
            int has_music_decoder(string name)
C           int bgc_audio_get_music_type(int64_t id);
            const char *bgc_audio_get_music_title(int64_t id);
            const char *bgc_audio_get_music_title_tag(int64_t id);
            const char *bgc_audio_get_music_artist_tag(int64_t id);
            const char *bgc_audio_get_music_album_tag(int64_t id);
            const char *bgc_audio_get_music_copyright_tag(int64_t id);
            int bgc_audio_get_num_music_decoders(void);
            const char *bgc_audio_get_music_decoder(int index);
            int bgc_audio_has_music_decoder(const char *name);
            // id 0: the current music
```

`music_get_title` gives the title tag, or the file name if there is none. The types are those of the table below.

| BGDScript | C |
|---|---|
| `MUSIC_TYPE_WAV` | `BGC_MUSIC_TYPE_WAV` |
| `MUSIC_TYPE_OGG` | `BGC_MUSIC_TYPE_OGG` |
| `MUSIC_TYPE_MP3` | `BGC_MUSIC_TYPE_MP3` |
| `MUSIC_TYPE_FLAC` | `BGC_MUSIC_TYPE_FLAC` |
| `MUSIC_TYPE_MOD` | `BGC_MUSIC_TYPE_MOD` |
| `MUSIC_TYPE_MID` | `BGC_MUSIC_TYPE_MID` |
| `MUSIC_TYPE_OPUS` | `BGC_MUSIC_TYPE_OPUS` |
| `MUSIC_TYPE_OPU` | `BGC_MUSIC_TYPE_OPUS` |
| `MUSIC_TYPE_CMD` | `BGC_MUSIC_TYPE_CMD` |
| `MUSIC_TYPE_NONE` | `BGC_MUSIC_TYPE_NONE` |

```bgd
int m = music_load("sample.ogg");
say(music_get_type(m) == MUSIC_TYPE_OGG);             // 1
say(has_music_decoder("OGG"));                        // 1
```

```c
int64_t m = bgc_audio_load_music("sample.ogg");
printf("%d\n", bgc_audio_get_music_type(m) == BGC_MUSIC_TYPE_OGG);    // 1
printf("%d\n", bgc_audio_has_music_decoder("OGG"));                   // 1
```

## sound_load, sound_unload

```
BGDScript   int sound_load(string filename)
            int sound_load(string filename, int pointer result)
            int sound_unload(int sound)
            int sound_unload(int pointer sound)
C           int64_t bgc_audio_load_sound(const char *filename);
            int bgc_audio_unload_sound(int64_t id);
```

The forms are those of [`music_load`](#music_load-music_unload).

```bgd
int s = sound_load("hit.wav");
say((s != 0) + " " + sound_load("missing.wav"));      // 1 0
sound_unload(s);
```

```c
int64_t s = bgc_audio_load_sound("hit.wav");
printf("%d %d\n", s != 0, (int)bgc_audio_load_sound("missing.wav"));    // 1 0
bgc_audio_unload_sound(s);
```

## Playing sounds

```
BGDScript   int sound_play(int sound)
            int sound_play(int sound, int loops)
            int sound_play(int sound, int loops, int channel)
            int sound_play(int sound, int loops, int channel, int ms)
            int sound_fade_in(int sound, int loops, int fade_ms, int channel)
            int sound_fade_in(int sound, int loops, int fade_ms, int channel, int ms)
            int sound_fade_off(int channel, int fade_ms)
            int sound_stop(int channel)     int sound_pause(int channel)     int sound_resume(int channel)
            int sound_is_playing(int channel)      int sound_is_paused(int channel)      int sound_is_fading(int channel)
            int channel_set_expire(int ms)         int channel_set_expire(int channel, int ms)
C           int bgc_audio_play_sound(int64_t id, int loops, int channel);
            int bgc_audio_play_sound_timed(int64_t id, int loops, int channel, int ms);
            int bgc_audio_fade_sound_in(int64_t id, int loops, int fade_ms, int channel);
            int bgc_audio_fade_sound_in_timed(int64_t id, int loops, int fade_ms, int channel, int ms);
            int bgc_audio_fade_channel_off(int channel, int fade_ms);
            int bgc_audio_stop_sound(int channel);
            int bgc_audio_pause_sound(int channel);
            int bgc_audio_resume_sound(int channel);
            int bgc_audio_is_playing_sound(int channel);
            int bgc_audio_is_paused_sound(int channel);
            int bgc_audio_is_fading_channel(int channel);
            int64_t bgc_audio_expire_channel(int64_t channel, int64_t ms);
```

`sound_play` returns the channel used, or -1 if there is none free. Without a channel, or with -1, the first free one is taken. With `ms`, the sound stops after that time; `channel_set_expire` sets it for a sound already playing.

`sound_stop`, `sound_pause` and `sound_resume` return -1 if nothing is playing there. With channel -1, `sound_is_playing` and `sound_is_paused` count the channels.

```bgd
int s = sound_load("hit.wav");
say(sound_play(s, -1));                   // 0
say(sound_play(s, -1));                   // 1
say(sound_play(s, 0, 5));                 // 5
say(sound_is_playing(-1));                // 3
sound_pause(-1);
say(sound_is_paused(0));                  // 1
sound_stop(-1);
say(sound_is_playing(-1));                // 0
```

```c
int64_t s = bgc_audio_load_sound("hit.wav");
printf("%d\n", bgc_audio_play_sound(s, -1, -1));    // 0
printf("%d\n", bgc_audio_play_sound(s, -1, -1));    // 1
printf("%d\n", bgc_audio_play_sound(s, 0, 5));      // 5
printf("%d\n", bgc_audio_is_playing_sound(-1));     // 3
bgc_audio_pause_sound(-1);
printf("%d\n", bgc_audio_is_paused_sound(0));       // 1
bgc_audio_stop_sound(-1);
printf("%d\n", bgc_audio_is_playing_sound(-1));     // 0
```

## Volume

```
BGDScript   int sound_set_volume(int sound, int volume)
            int sound_set_volume(int volume)                  all channels
            int channel_set_volume(int channel, int volume)
            int channel_set_volume(int volume)                all channels
            int set_master_volume(int volume)
C           int bgc_audio_set_sound_volume(int64_t sound, int volume);
            int bgc_audio_set_channel_volume(int channel, int volume);
            int bgc_audio_set_master_volume(int volume);
```

What is heard combines the volume of the sound, that of its channel and the master volume. The sound and channel functions return the volume there was before; for all channels, the average. `set_master_volume` returns 0, and does nothing on PS4 and Switch.

```bgd
int s = sound_load("hit.wav");
say(sound_set_volume(s, 32));             // 128
say(sound_set_volume(s, 64));             // 32
say(channel_set_volume(0, 100));          // 128
```

```c
int64_t s = bgc_audio_load_sound("hit.wav");
printf("%d\n", bgc_audio_set_sound_volume(s, 32));      // 128
printf("%d\n", bgc_audio_set_sound_volume(s, 64));      // 32
printf("%d\n", bgc_audio_set_channel_volume(0, 100));   // 128
```

## Channel effects

```
BGDScript   int set_panning(int channel, int left, int right)          also: channel_set_panning
            int set_position(int channel, int angle, int distance)     also: sound_set_location, sound_set_spatial_position
            int set_distance(int channel, int distance)                also: channel_set_distance
            int reverse_stereo(int channel, int flip)
            int reserve_channels(int count)
C           int bgc_audio_set_panning(int channel, int left, int right);
            int bgc_audio_set_position(int channel, int angle, int distance);
            int bgc_audio_set_distance(int channel, int distance);
            int bgc_audio_reverse_stereo(int channel, int flip);
            int bgc_audio_reserve_channels(int count);
```

The effects apply to a channel **while it is playing**, and return -1 otherwise. `left`, `right` and `distance` go from 0 to 255; `angle` is in degrees, 0 in front and 90 to the right. `reserve_channels` keeps the first `count` channels out of the automatic choice of `sound_play`, and returns how many it reserved.

```bgd
int s = sound_load("hit.wav");
say(set_panning(0, 255, 0));              // -1
say(reserve_channels(4));                 // 4
int c = sound_play(s, -1);
say(c);                                   // 4
say(set_panning(c, 255, 0));              // 0
```

```c
int64_t s = bgc_audio_load_sound("hit.wav");
printf("%d\n", bgc_audio_set_panning(0, 255, 0));    // -1
printf("%d\n", bgc_audio_reserve_channels(4));       // 4
int c = bgc_audio_play_sound(s, -1, -1);
printf("%d\n", c);                                   // 4
printf("%d\n", bgc_audio_set_panning(c, 255, 0));    // 0
```

## Channel groups

```
BGDScript   int sound_group_channel(int channel, int group)
            int sound_group_channels(int from, int to, int group)
            int sound_group_available(int group)      int sound_group_count(int group)
            int sound_group_oldest(int group)         int sound_group_newer(int group)
            int sound_group_halt(int group)
            int sound_group_fade_out(int group, int ms)
C           int64_t bgc_audio_group_channel(int64_t channel, int tag);
            int64_t bgc_audio_group_channels(int64_t from, int64_t to, int tag);
            int64_t bgc_audio_group_available(int tag);
            int64_t bgc_audio_group_count(int tag);
            int64_t bgc_audio_group_oldest(int tag);
            int64_t bgc_audio_group_newer(int tag);
            int64_t bgc_audio_group_stop(int tag);
            int64_t bgc_audio_group_fade_out(int tag, int ms);
```

A group is a number that the program gives to some channels. `sound_group_available` returns a free channel of the group, or -1; `sound_group_oldest` and `sound_group_newer` the channel that has been playing longest and shortest. `count` is the number of channels in the group, -1 meaning all channels.

```bgd
int s = sound_load("hit.wav");
sound_group_channels(8, 11, 1);
say(sound_group_count(1));                // 4
int c = sound_group_available(1);
say(c);                                   // 8
sound_play(s, -1, c);
say(sound_group_oldest(1));               // 8
sound_group_halt(1);
```

```c
int64_t s = bgc_audio_load_sound("hit.wav");
bgc_audio_group_channels(8, 11, 1);
printf("%d\n", (int)bgc_audio_group_count(1));       // 4
int c = (int)bgc_audio_group_available(1);
printf("%d\n", c);                                   // 8
bgc_audio_play_sound(s, -1, c);
printf("%d\n", (int)bgc_audio_group_oldest(1));      // 8
bgc_audio_group_stop(1);
```
