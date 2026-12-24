# 2. Referencia: sonido

Música y efectos de sonido. En BGDScript vienen de `libmod_sound`; en C están en `<bgdcore/audio.h>`.

| Función | Qué hace |
|---|---|
| [`soundsys_init`, `soundsys_quit`](#soundsys_init-soundsys_quit) | Abrir y cerrar el dispositivo de audio |
| [`music_load`, `music_unload`](#music_load-music_unload) | Archivos de música |
| [`music_play`, `music_stop`, ...](#reproducir-música) | Reproducir, pausar y fundir la música |
| [`music_set_volume`, `music_get_volume`](#music_set_volume-music_get_volume) | Volumen de la música |
| [`music_get_duration`, ...](#posiciones-de-la-música) | Posiciones y duraciones |
| [`music_get_title`, ...](#información-de-la-música) | Etiquetas y decodificadores |
| [`sound_load`, `sound_unload`](#sound_load-sound_unload) | Efectos de sonido |
| [`sound_play`, `sound_stop`, ...](#reproducir-sonidos) | Reproducir, pausar y fundir sonidos |
| [`sound_set_volume`, `channel_set_volume`, ...](#volumen) | Volumen de sonidos y canales |
| [`set_panning`, `set_position`, ...](#efectos-de-canal) | Izquierda y derecha, distancia |
| [`sound_group_...`](#grupos-de-canales) | Grupos de canales |

## Conceptos comunes

Hay **una música** a la vez, que se lee del archivo mientras suena, y **hasta 32 sonidos** a la vez, cada uno en un *canal* (0 a 31). Los sonidos se cargan enteros en memoria.

Se admiten archivos WAV, OGG, MP3, FLAC, MOD y MIDI, en la medida en que el SDL_mixer de la plataforma incluya su decodificador.

Un archivo cargado es un entero, 0 si no se pudo cargar. Los volúmenes van de 0 a 128, y un canal -1 significa todos. `loops` es cuántas veces repetir: 0 suena una vez, -1 para siempre.

En BGDScript el dispositivo de audio se abre con la primera carga. En C arranca con `BGC_INIT_AUDIO`; si no hay dispositivo, el programa sigue y todas las cargas devuelven 0. En C los identificadores son `int64_t`, y los nombres de las funciones son los de BGDScript con `bgc_audio_` delante, salvo donde esta página diga otra cosa.

## Ejemplo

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

`soundsys_init` abre el dispositivo con los valores de la estructura `sound`, cerrándolo antes si estaba abierto. Devuelve 0, o -1. Solo hace falta para usar otros valores:

| Campo | Predeterminado | Significado |
|---|---|---|
| `sound.freq` | 44100 | 11025, 22050, 44100 o 48000; los demás valores se suben al siguiente |
| `sound.mode` | `MODE_STEREO` (BGDScript) / `BGC_AUDIO_MODE_STEREO` (C) | `MODE_MONO` (BGDScript) / `BGC_AUDIO_MODE_MONO` (C), `MODE_STEREO` (BGDScript) / `BGC_AUDIO_MODE_STEREO` (C), `MODE_STEREO_2_1` (BGDScript) / `BGC_AUDIO_MODE_STEREO_2_1` (C), `MODE_SURROUND_4_1` (BGDScript) / `BGC_AUDIO_MODE_SURROUND_4_1` (C), `MODE_SURROUND_5_1` (BGDScript) / `BGC_AUDIO_MODE_SURROUND_5_1` (C), `MODE_SURROUND_7_1` (BGDScript) / `BGC_AUDIO_MODE_SURROUND_7_1` (C) |
| `sound.channels` | 32 | Sonidos a la vez, de 1 a 32 |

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

Con `result`, el archivo se carga en segundo plano: `result` vale `LOAD_WAITING` (BGDScript) / `BGC_LOAD_WAITING` (C) (-2) mientras carga y después la música, o 0. Esta forma no abre el dispositivo de audio por sí sola. En C usa `bgc_load_async` (`<bgdcore/bgload.h>`).

`music_unload` con un puntero también pone la variable a 0, y devuelve -1 si ya valía -1. Descargar cualquier música detiene la que esté sonando.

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

## Reproducir música

```
BGDScript   int music_play(int music)                          para siempre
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

En la música, `loops` es el número de veces que suena: 1 la reproduce una vez y -1 para siempre. `music_play` devuelve 0, o -1 si no puede. `music_is_fading` devuelve `MIX_NO_FADING` (BGDScript) / `BGC_MIX_NO_FADING` (C), `MIX_FADING_IN` (BGDScript) / `BGC_MIX_FADING_IN` (C) o `MIX_FADING_OUT` (BGDScript) / `BGC_MIX_FADING_OUT` (C). `position` va en segundos. Una música en pausa sigue contando como sonando.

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

`music_get_volume` necesita SDL_mixer 2.6; con uno anterior devuelve -1.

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

## Posiciones de la música

```
BGDScript   int music_set_playback_position(double seconds)     también: music_set_time_position
            double music_get_playback_position(int music)       también: music_get_time_position
            double music_get_duration()           double music_get_duration(int music)
            double music_get_loop_start()           double music_get_loop_start(int music)
            double music_get_loop_end()           double music_get_loop_end(int music)
            double music_get_loop_len()           double music_get_loop_len(int music)
C           int bgc_audio_set_music_playback_position(double position);
            double bgc_audio_get_music_playback_position(int64_t id);
            double bgc_audio_get_music_duration(int64_t id);      0 = la actual
            double bgc_audio_get_music_loop_start_time(int64_t id);
            double bgc_audio_get_music_loop_end_time(int64_t id);
            double bgc_audio_get_music_loop_length_time(int64_t id);
```

Todo en segundos. Sin número se refieren a la música que está sonando. Los puntos de bucle son los guardados en el archivo; si no los hay son 0 o negativos. Lo que puede leerse o fijarse depende del formato. Necesitan SDL_mixer 2.6 y devuelven -1 con uno anterior.

```bgd
int m = music_load("sample.ogg");
say(music_get_duration(m) > 0);           // 1
```

```c
int64_t m = bgc_audio_load_music("sample.ogg");
printf("%d\n", bgc_audio_get_music_duration(m) > 0);    // 1
```

## Información de la música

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
            // id 0: la música actual
```

`music_get_title` da la etiqueta del título, o el nombre del archivo si no la hay. Los tipos son los de la tabla de abajo.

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

Las formas son las de [`music_load`](#music_load-music_unload).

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

## Reproducir sonidos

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

`sound_play` devuelve el canal usado, o -1 si no hay ninguno libre. Sin canal, o con -1, se toma el primero libre. Con `ms`, el sonido se detiene pasado ese tiempo; `channel_set_expire` lo fija para un sonido que ya está sonando.

`sound_stop`, `sound_pause` y `sound_resume` devuelven -1 si ahí no suena nada. Con el canal -1, `sound_is_playing` y `sound_is_paused` cuentan los canales.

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

## Volumen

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

Lo que se oye combina el volumen del sonido, el de su canal y el volumen general. Las funciones de sonido y canal devuelven el volumen que había antes; para todos los canales, la media. `set_master_volume` devuelve 0, y no hace nada en PS4 ni en Switch.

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

## Efectos de canal

```
BGDScript   int set_panning(int channel, int left, int right)          también: channel_set_panning
            int set_position(int channel, int angle, int distance)     también: sound_set_location, sound_set_spatial_position
            int set_distance(int channel, int distance)                también: channel_set_distance
            int reverse_stereo(int channel, int flip)
            int reserve_channels(int count)
C           int bgc_audio_set_panning(int channel, int left, int right);
            int bgc_audio_set_position(int channel, int angle, int distance);
            int bgc_audio_set_distance(int channel, int distance);
            int bgc_audio_reverse_stereo(int channel, int flip);
            int bgc_audio_reserve_channels(int count);
```

Los efectos se aplican a un canal **mientras está sonando**, y devuelven -1 en otro caso. `left`, `right` y `distance` van de 0 a 255; `angle` en grados, 0 delante y 90 a la derecha. `reserve_channels` deja los primeros `count` canales fuera de la elección automática de `sound_play`, y devuelve cuántos reservó.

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

## Grupos de canales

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

Un grupo es un número que el programa da a algunos canales. `sound_group_available` devuelve un canal libre del grupo, o -1; `sound_group_oldest` y `sound_group_newer`, el canal que lleva más y menos tiempo sonando. `count` es el número de canales del grupo, y -1 significa todos los canales.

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
