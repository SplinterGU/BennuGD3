# Apéndice: constantes y variables de `libmod_sound`

Ver [sonido](02-sound.md) para las funciones.

## Variables globales

Se leen al abrir el dispositivo de audio: fíjalas antes.

| Variable | Predeterminado | Contenido |
|---|---|---|
| `sound.freq` | 44100 | Frecuencia de muestreo: 11025, 22050, 44100 o 48000 |
| `sound.mode` | `MODE_STEREO` | Altavoces (`MODE_*`) |
| `sound.channels` | 32 | Sonidos a la vez, de 1 a 32 |

El módulo no tiene variables locales.

## Constantes

| Constante | Valor | Significado | Se usa con |
|---|---|---|---|
| `MODE_MONO`, `MODE_STEREO`, `MODE_STEREO_2_1` | 1, 2, 3 | Altavoces de salida; también `SOUND_MODE_*` | `sound.mode` |
| `MODE_SURROUND_4_1`, `_5_1`, `_7_1` | 5, 6, 8 | igual | igual |
| `MUSIC_TYPE_NONE`, `_CMD`, `_WAV`, `_MOD`, `_MID`, `_OGG`, `_MP3` | 0 a 6 | Formato de una música | `music_get_type` |
| `MUSIC_TYPE_FLAC`, `MUSIC_TYPE_OPUS` (`_OPU`) | 8, 10 | igual | igual |
| `MUSIC_TYPE_MP3_MAD_UNUSED`, `_MODPLUG_UNUSED` | 7, 9 | No se devuelven | |
| `MIX_NO_FADING`, `MIX_FADING_OUT`, `MIX_FADING_IN` | 0, 1, 2 | Estado de un fundido | `music_is_fading`, `sound_is_fading` |
| `ALL_SOUND` | -1 | Todos los canales | funciones que reciben un canal |
