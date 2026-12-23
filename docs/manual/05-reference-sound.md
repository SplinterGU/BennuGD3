# Appendix: constants and variables of `libmod_sound`

See [sound](02-sound.md) for the functions.

## Global variables

Read when the audio device opens: set them before.

| Variable | Default | Contents |
|---|---|---|
| `sound.freq` | 44100 | Sampling rate: 11025, 22050, 44100 or 48000 |
| `sound.mode` | `MODE_STEREO` | Speakers (`MODE_*`) |
| `sound.channels` | 32 | Sounds at once, 1 to 32 |

The module has no local variables.

## Constants

| Constant | Value | Meaning | Used with |
|---|---|---|---|
| `MODE_MONO`, `MODE_STEREO`, `MODE_STEREO_2_1` | 1, 2, 3 | Output speakers; also `SOUND_MODE_*` | `sound.mode` |
| `MODE_SURROUND_4_1`, `_5_1`, `_7_1` | 5, 6, 8 | same | same |
| `MUSIC_TYPE_NONE`, `_CMD`, `_WAV`, `_MOD`, `_MID`, `_OGG`, `_MP3` | 0 to 6 | Format of a music | `music_get_type` |
| `MUSIC_TYPE_FLAC`, `MUSIC_TYPE_OPUS` (`_OPU`) | 8, 10 | same | same |
| `MUSIC_TYPE_MP3_MAD_UNUSED`, `_MODPLUG_UNUSED` | 7, 9 | Not returned | |
| `MIX_NO_FADING`, `MIX_FADING_OUT`, `MIX_FADING_IN` | 0, 1, 2 | State of a fade | `music_is_fading`, `sound_is_fading` |
| `ALL_SOUND` | -1 | Every channel | functions that take a channel |
