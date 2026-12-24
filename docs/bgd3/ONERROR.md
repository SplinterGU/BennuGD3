# ONERROR / ON ERROR (DCB y C nativo)

Un **handler de errores de ejecucion por proceso**. Sin handler, un error sigue siendo fatal (mensaje y salida), como siempre.

## Sintaxis
- `ONERROR:` (etiqueta, como `ONEXIT:`): el codigo que sigue hasta el final del proceso es el handler. Se activa al crear el proceso.
- `ON ERROR GOTO etiqueta;` · `ON ERROR IGNORE;` · `ON ERROR TERMINATE;` · `ON ERROR EXIT;` · `ON ERROR DEFAULT;` (o `GOTO 0`): fijan el handler en ejecucion.
- Dentro de un handler: `IGNORE;` (sigue en la sentencia siguiente a la que fallo), `TERMINATE;` (mata el proceso; ejecuta su `ONEXIT:`),
  `EXIT(...)`, `GOTO etiqueta;`, `CALL etiqueta;`. Llegar al final del handler equivale a `TERMINATE;`.
- `ERROR_CODE()` y `ERROR_MESSAGE()` (libmod_misc), con `ERR_DIV_ZERO`, `ERR_NO_PROCESS`, `ERR_UNKNOWN`, `ERR_STACK`, `ERR_OTHER`, `ERR_NULL_POINTER`.
- `IGNORE` y `TERMINATE` son palabras contextuales (no reservadas); `RESUME` y `NEXT` dejaron de ser identificadores reservados.

## Semantica
- Se aborta la **sentencia** que fallo (`v = p.x` con `p` inexistente deja `v` como estaba); la pila de evaluacion vuelve a su estado de inicio de sentencia.
- Reanudar (`IGNORE`): el compilador emite una marca `MN_STMT` al inicio de cada sentencia **solo si el programa usa ONERROR / ON ERROR**
  (se detecta al cargar los fuentes); el punto de reanudacion es la primera marca posterior en orden de codigo. Si falla la condicion de un
  `IF`/`WHILE`, la siguiente marca es la primera sentencia del cuerpo.
- Ocho errores seguidos sin pasar por un `FRAME` o un `IGNORE` son fatales (evita bucles de errores).
- Mnemonicos: `MN_ERRHNDLR etiqueta`, `MN_ERRACT {0 DEFAULT, 1 IGNORE, 2 TERMINATE, 3 EXIT}`, `MN_RESUME {0 IGNORE, 1 TERMINATE}`, `MN_STMT`.

## Implementacion
- Intérprete: `RT_ERROR_CHECK` -> `error_dispatch` (`interpreter.c`). Nativo: `bgdn_raise` hace `longjmp` al `setjmp` de la funcion del proceso (solo los procesos
  con handler llevan setjmp y la escritura de `stmt` por sentencia).
- Cubre los errores del propio codigo del proceso (division por cero, proceso inexistente, CALL anidado en exceso, funcion desconocida...).
  **Errores de modulo y del core:** una funcion de modulo (o del core) que falla llama a `bgc_rt_error_raise( codigo, mensaje )` (`bgdcore/rterror.h`):
  registra el error (`ERROR_CODE()` / `ERROR_MESSAGE()`), lo deja *pendiente* y devuelve 1 sin terminar; la funcion abandona la operacion con un valor neutro.
  El interprete lo trata justo despues de cada llamada a una funcion de modulo (`RT_MODULE_ERROR_CHECK`): handler del proceso (`ONERROR:` / `ON ERROR ...`) o fatal
  (`ERROR: Runtime error in proceso(id) - mensaje`, salida 0). El codigo nativo tiene `bgdn_check_error( me, "proceso" )` (`bgdcore/native.h`) para llamarlo tras las
  funciones de modulo que puedan fallar (`bgd3c -t c` lo emite tras cada llamada de módulo). En cualquier caso, `bgc_run_frame_hooks` (fin de frame) hace fatal lo que siga
  pendiente: un error de modulo nunca pasa en silencio. Lo usan `scroll.c` y `regex.c`. Ejemplo para terceros: `EXAMPLE_FAIL(codigo)` de `libmod_example`.
  Tests: `ctest` `bgdcore.rterror` (API y camino fatal) y `scripts/bgd3/native/onerror_modulo.sh` (interprete: handler con `goto`, `onerror:` con `terminate` y fatal sin handler).
- **Puntero nulo** (todas las plataformas; se quita compilando BGD3 con `-DBGD3_NULL_CHECK=OFF`): comprobación explícita antes de leer o escribir a través de una dirección; por debajo de
  64 KiB es `ERR_NULL_POINTER` (incluye `p.campo` y `p[n]`). Cubre lectura, escritura, asignación compuesta, `++`/`--`, cadenas,
  cadenas de tamaño fijo y copias de struct y de array. El intérprete comprueba siempre (sin handler es fatal con mensaje); el C
  nativo solo en programas que usan `ONERROR`, y nunca sobre la dirección de una variable (sin `ONERROR`, el programa cae).
  No cubre: punteros nulos pasados a funciones de módulo, desplazamientos negativos (`p[-1]`) o de 64 KiB o más, ni punteros
  inválidos no nulos.
- `ERROR_MESSAGE()` no lleva salto de línea final y es igual en el intérprete y en el C nativo.
- **Detención de un proceso:** el intérprete la comprueba en cada instrucción; el C nativo la comprueba (`bgdn_stopped`) donde puede
  cambiar: tras `EXIT`, `SIGNAL` y las llamadas a procesos y funciones. Un módulo propio que llame a `bgc_quit` o `bgc_signal` sobre
  el proceso actual no se detecta hasta el siguiente `FRAME`. Tras `EXIT` no se ejecuta ningún `ONEXIT`.
- Tests: `scripts/bgd3/native/tests/` `s13_onerror`, `s40_onerror_null`, `s41_stop`, `s42_exit_first_frame`, `s43_errmsg` (DCB y
  nativo dan la misma salida).
