/*
 *  Ultimo error de ejecucion de un programa BGD (el que dispara ONERROR / ON ERROR). Lo rellena el intérprete y el codigo nativo
 *  antes de entrar en el handler; ERROR_CODE() y ERROR_MESSAGE() del lenguaje lo leen.
 */
#ifndef BGDCORE_RTERROR_H
#define BGDCORE_RTERROR_H

#include <stdint.h>
#include <bgdcore/export.h>

BGC_BEGIN_DECLS

#define BGC_ERR_NONE         0
#define BGC_ERR_DIV_ZERO     1   /* division por cero */
#define BGC_ERR_NO_PROCESS   2   /* acceso a un proceso que no existe (id invalido) */
#define BGC_ERR_UNKNOWN      3   /* funcion o proceso desconocido, tipo invalido, mnemonico no implementado */
#define BGC_ERR_STACK        4   /* pila de ejecucion (desbordamiento, CALL anidado en exceso) */
#define BGC_ERR_OTHER        5   /* cualquier otro */
#define BGC_ERR_NULL_POINTER 6   /* read or write through a null pointer */

/* Errores de ejecucion que salen de una funcion de modulo o del core (no de una instruccion del programa).
   bgc_rt_error_raise() NO termina el proceso: registra el error (ERROR_CODE() / ERROR_MESSAGE()), lo deja "pendiente" y devuelve 1; quien lo
   llama debe abandonar la operacion con un valor neutro y volver. Quien ejecuta el programa lo trata en cuanto puede:
     - el interprete, justo despues de cada llamada a una funcion de modulo: si el proceso tiene handler (ONERROR: / ON ERROR ...) salta a el
       (igual que una division por cero); si no, es fatal ("ERROR: Runtime error in proceso(id) - mensaje", salida 0, como siempre);
     - el codigo nativo, con bgdn_check_error() (bgdcore/native.h) despues de las llamadas a modulos que puedan fallar;
     - en cualquier caso, al final del frame (bgc_run_frame_hooks) lo que siga pendiente es fatal: un error de modulo nunca pasa en silencio. */
BGC_API int         bgc_rt_error_raise(int64_t code, const char *message);
BGC_API int         bgc_rt_error_pending(void);          /* 1 si hay un error sin tratar */
BGC_API void        bgc_rt_error_clear_pending(void);    /* lo llama quien lo trata */
BGC_API void        bgc_rt_error_flush(void);            /* si queda uno pendiente: mensaje por stderr y exit(0) */

/* Error fatal: el mensaje sale por stderr y, si la plataforma puso un destino (PS4: crash.log), tambien alli. No termina. */
BGC_API void        bgc_fatal_message(const char *message);
BGC_API void        bgc_fatal_set_report(void (*report)(const char *message));

BGC_API void        bgc_rt_error_set(int64_t code, const char *message);
BGC_API int64_t     bgc_rt_error_code(void);
BGC_API const char *bgc_rt_error_message(void);

BGC_END_DECLS

#endif
