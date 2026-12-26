/*
 * libbgdcore - procesos en C: BEGIN / FRAME / END.
 *
 * Permiten escribir FRAME en cualquier punto de la logica de `exec` u `on_exit` (dentro de bucles, if, switch...).
 * Cada FRAME retorna al dispatcher y la siguiente ejecucion continua en la linea de despues.
 *
 *     static int bola(bgc_instance *me) {
 *         vars *v = me->user;             // antes de BEGIN: se ejecuta en CADA llamada
 *         BEGIN(me);
 *         for (v->i = 0; v->i < 10; v->i++) {
 *             mover(me);
 *             FRAME(100);
 *         }
 *         END;                            // terminado (BGC_END)
 *     }
 *
 * Reglas:
 *   - Las variables locales de C NO conservan su valor tras un FRAME: lo que deba sobrevivir va en la memoria de la
 *     instancia (me->user).
 *   - Un solo BEGIN por funcion y un solo FRAME por linea. FRAME solo en el propio callback, no en funciones llamadas
 *     por el (para eso se crea otra instancia).
 *   - Usa la extension "labels as values" (goto *): GCC y clang. No compila con MSVC.
 *
 * No lo incluye bgdcore.h: hay que pedirlo (define nombres cortos).
 */
#ifndef BGDCORE_PROCESS_H
#define BGDCORE_PROCESS_H

#if !defined(__GNUC__)
#error "bgdcore/process.h necesita GCC o clang (labels as values)"
#endif
#pragma GCC system_header   /* sin avisos de -pedantic en las expansiones */

#include <bgdcore/instance.h>

#define BGC__JOIN_(a, b) a##b
#define BGC__JOIN(a, b)  BGC__JOIN_(a, b)
#define BGC__LABEL       BGC__JOIN(bgc__frame_, __LINE__)

/* La tabla estatica con una direccion de etiqueta impide que el compilador clone o expanda en linea la funcion, lo que
 * invalidaria las direcciones guardadas en `resume`. */
#ifdef __wasm__
/* wasm has no computed gotos: LLVM turns `goto *` into a switch, but only while it stays an indirect jump. With one
 * possible target it becomes a direct one and the label address is left over (error in the backend). Two label addresses
 * that cannot be removed keep the jump indirect. */
#define BEGIN(me)                                                                   \
    bgc_instance *bgc__me = (me);                                                   \
    static void *const volatile bgc__pin[] __attribute__((unused)) = { &&bgc__begin, &&bgc__trap }; \
    if (bgc__me->resume) goto *bgc__me->resume;                                     \
    goto bgc__begin;                                                                \
    bgc__trap: __builtin_trap();                                                    \
    bgc__begin:;
#else
#define BEGIN(me)                                                                   \
    bgc_instance *bgc__me = (me);                                                   \
    static void *const bgc__pin[] __attribute__((unused)) = { &&bgc__begin };       \
    if (bgc__me->resume) goto *bgc__me->resume;                                     \
    bgc__begin:;
#endif

#define FRAME(x)                                                                    \
    do {                                                                            \
        bgc__me->resume = &&BGC__LABEL;                                             \
        return (x);                                                                 \
        BGC__LABEL:;                                                                \
    } while (0)

#define END return BGC_END

#endif
