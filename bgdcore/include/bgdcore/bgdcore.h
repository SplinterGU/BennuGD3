/*
 * libbgdcore - motor de bajo nivel de BennuGD 3. API publica unica.
 *
 * Se puede usar directamente desde C/C++ (sin DCB ni interprete). La capa BGD (compilador, interprete,
 * modulos libmod_*) se construye encima de esta API.
 */
#ifndef BGDCORE_H
#define BGDCORE_H

#include <stdint.h>
#include <bgdcore/export.h>
#include <bgdcore/config.h>
#include <bgdcore/endian.h>
#include <bgdcore/fmath.h>
#include <bgdcore/math.h>
#include <bgdcore/util.h>
#include <bgdcore/geometry.h>
#include <bgdcore/xctype.h>
#include <bgdcore/list.h>
#include <bgdcore/file.h>
#include <bgdcore/dir.h>
#include <bgdcore/regex.h>
#include <bgdcore/strregex.h>
#include <bgdcore/crypt.h>
#include <bgdcore/paths.h>
#include <bgdcore/text.h>
#include <bgdcore/instance.h>
#include <bgdcore/platform.h>
#include <bgdcore/input.h>
#include <bgdcore/audio.h>
#include <bgdcore/bgload.h>
#include <bgdcore/net.h>
#include <bgdcore/timefmt.h>
#include <bgdcore/timer.h>
#include <bgdcore/gfx.h>
#include <bgdcore/ads.h>
#include <bgdcore/iap.h>

/* Android e iOS: el arranque de SDL llama a SDL_main. Antes lo renombraba SDL.h, que la API ya no incluye. El programa debe
 * declarar int main(int argc, char **argv). */
#if defined(__APPLE__)
#include <TargetConditionals.h>
#endif
#if (defined(__ANDROID__) || (defined(TARGET_OS_IPHONE) && TARGET_OS_IPHONE)) && !defined(BGC_BUILDING) && !defined(main)
#define main SDL_main
__attribute__((visibility("default"))) int main(int argc, char **argv);
#endif

BGC_BEGIN_DECLS

#define BGC_VERSION_MAJOR 3
#define BGC_VERSION_MINOR 0
#define BGC_VERSION_PATCH 0
#define BGC_VERSION_STRING "3.0.0-dev"

/* bgc_config.flags: subsistemas opcionales (necesitan SDL2). Con flags = 0 solo se inicializan base y objetos. */
#define BGC_INIT_PLATFORM  0x00000001u   /* eventos de SDL + hook de bombeo */
#define BGC_INIT_INPUT     0x00000002u   /* teclado, raton, mandos, tactil, sensores (implica PLATFORM) */
#define BGC_INIT_GFX       0x00000004u   /* graficos: video, frame, dibujo (implica PLATFORM; necesita BGC_WITH_GFX) */
/* audio a 44100 Hz, estereo, 16 bits (necesita BGC_WITH_AUDIO). Si no hay dispositivo, bgc_init sigue adelante: se sabe con
 * bgc_audio_is_initialized() y el motivo esta en bgc_last_error(). bgc_shutdown cierra el dispositivo y libera los
 * sonidos y musicas que sigan cargados. */
#define BGC_INIT_AUDIO     0x00000008u

typedef struct bgc_config {
    uint32_t struct_size;   /* poner sizeof(bgc_config); permite ampliar la estructura sin romper la ABI */
    uint32_t flags;         /* BGC_INIT_* */
} bgc_config;

/* Inicializa el core. `cfg` puede ser NULL (valores por defecto). Devuelve 0 si va bien, -1 si no
 * (ver bgc_last_error). Llamar dos veces sin bgc_shutdown() entre medias es un error. */
BGC_API int  bgc_init(const bgc_config *cfg);

/* Destruye los objetos que queden (llamando a on_destroy), borra los hooks y libera todo. */
BGC_API void bgc_shutdown(void);

BGC_API int  bgc_is_initialized(void);
BGC_API const char *bgc_version(void);
/* Ultimo error (cadena estatica, nunca NULL; "" si no hubo). */
BGC_API const char *bgc_last_error(void);

BGC_END_DECLS

#endif
