# Appendix: constants and variables of `libmod_sound`

See [sound](02-sound.md) for the functions.

## Global variables

Read when the audio device opens: set them before.

| BGDScript | C | Default | Contents |
|---|---|---|---|
| `sound.freq` | `bgc_audio_init(freq, mode, channels): freq` | 44100 | Sampling rate: 11025, 22050, 44100 or 48000 |
| `sound.mode` | `bgc_audio_init(freq, mode, channels): mode` | `MODE_STEREO` (BGDScript) / `BGC_AUDIO_MODE_STEREO` (C) | Speakers (`MODE_MONO` (BGDScript) / `BGC_AUDIO_MODE_MONO` (C), `MODE_STEREO` (BGDScript) / `BGC_AUDIO_MODE_STEREO` (C), `MODE_STEREO_2_1` (BGDScript) / `BGC_AUDIO_MODE_STEREO_2_1` (C), `MODE_SURROUND_4_1` (BGDScript) / `BGC_AUDIO_MODE_SURROUND_4_1` (C), `MODE_SURROUND_5_1` (BGDScript) / `BGC_AUDIO_MODE_SURROUND_5_1` (C), `MODE_SURROUND_7_1` (BGDScript) / `BGC_AUDIO_MODE_SURROUND_7_1` (C)) |
| `sound.channels` | `bgc_audio_init(freq, mode, channels): channels` | 32 | Sounds at once, 1 to 32 |

The module has no local variables.

## Constants

| BGDScript | C | Value | Meaning | Used with |
|---|---|---|---|---|
| `MODE_MONO`, `MODE_STEREO`, `MODE_STEREO_2_1` | `BGC_AUDIO_MODE_MONO`, `BGC_AUDIO_MODE_STEREO`, `BGC_AUDIO_MODE_STEREO_2_1` | 1, 2, 3 | Output speakers; also `SOUND_MODE_MONO` (BGDScript) / `BGC_AUDIO_MODE_MONO` (C), `SOUND_MODE_STEREO` (BGDScript) / `BGC_AUDIO_MODE_STEREO` (C), `SOUND_MODE_STEREO_2_1` (BGDScript) / `BGC_AUDIO_MODE_STEREO_2_1` (C), `SOUND_MODE_SURROUND_4_1` (BGDScript) / `BGC_AUDIO_MODE_SURROUND_4_1` (C), `SOUND_MODE_SURROUND_5_1` (BGDScript) / `BGC_AUDIO_MODE_SURROUND_5_1` (C), `SOUND_MODE_SURROUND_7_1` (BGDScript) / `BGC_AUDIO_MODE_SURROUND_7_1` (C) | `sound.mode` |
| `MODE_SURROUND_4_1`, `MODE_SURROUND_5_1`, `MODE_SURROUND_7_1` | `BGC_AUDIO_MODE_SURROUND_4_1`, `BGC_AUDIO_MODE_SURROUND_5_1`, `BGC_AUDIO_MODE_SURROUND_7_1` | 5, 6, 8 | same | same |
| `MUSIC_TYPE_NONE`, `MUSIC_TYPE_CMD`, `MUSIC_TYPE_WAV`, `MUSIC_TYPE_MOD`, `MUSIC_TYPE_MID`, `MUSIC_TYPE_OGG`, `MUSIC_TYPE_MP3` | `BGC_MUSIC_TYPE_NONE`, `BGC_MUSIC_TYPE_CMD`, `BGC_MUSIC_TYPE_WAV`, `BGC_MUSIC_TYPE_MOD`, `BGC_MUSIC_TYPE_MID`, `BGC_MUSIC_TYPE_OGG`, `BGC_MUSIC_TYPE_MP3` | 0 to 6 | Format of a music | `music_get_type` |
| `MUSIC_TYPE_FLAC`, `MUSIC_TYPE_OPUS` (`MUSIC_TYPE_OPU`) | `BGC_MUSIC_TYPE_FLAC`, `BGC_MUSIC_TYPE_OPUS` | 8, 10 | same | same |
| `MUSIC_TYPE_MP3_MAD_UNUSED`, `MUSIC_TYPE_MODPLUG_UNUSED` | `BGC_MUSIC_TYPE_MP3_MAD_UNUSED`, `BGC_MUSIC_TYPE_MODPLUG_UNUSED` | 7, 9 | Not returned | |
| `MIX_NO_FADING`, `MIX_FADING_OUT`, `MIX_FADING_IN` | `BGC_MIX_NO_FADING`, `BGC_MIX_FADING_OUT`, `BGC_MIX_FADING_IN` | 0, 1, 2 | State of a fade | `music_is_fading`, `sound_is_fading` |
| `ALL_SOUND` | `BGC_ALL_SOUND` | -1 | Every channel | functions that take a channel |
