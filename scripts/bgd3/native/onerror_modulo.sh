#!/bin/bash
# Comprueba que un error de ejecucion que sale de una funcion de modulo (bgc_rt_error_raise, ver docs/bgd3/ONERROR.md) lo trata ONERROR:
# handler con goto + ignore, onerror: con terminate, y fatal sin handler. Lo hace con el interprete (bgdi) y con el C generado (bgd3c -t c +
# gcc; libmod_example tiene plantilla .bgdn para EXAMPLE_FAIL), y exige que la salida sea la misma.
# Uso: onerror_modulo.sh <dir de trabajo>   (BGD_BUILD=<dir de build> usa otro build)
R=$(cd "$(dirname "$0")/../../.." && pwd); B=${BGD_BUILD:-$R/build/linux-gnu}; W=${1:?uso: onerror_modulo.sh <dir de trabajo>}
mkdir -p "$W"; W=$(cd "$W" && pwd); cp "$R/scripts/bgd3/native/interp_tests/onerror_modulo.prg" "$W/"
cd "$W" || exit 2
export LD_LIBRARY_PATH=$B/bin SDL_AUDIODRIVER=dummy
fail=0
# SDL headers: the ones the library recorded when it was built
SDLINC=$(sed -n 's/.*DEP_INCLUDE_DIRS "\(.*\)")/\1/p' "$B/bgdcore/include/bgdcore/deps.cmake" | tr ';' '\n' | sed '/^$/d;s/^/-I/')
$B/bin/bgd3c onerror_modulo.prg -o onerror_modulo.dcb3 > cc.log 2>&1 || { echo "NO COMPILA"; cat cc.log; exit 1; }
$B/bin/bgd3i onerror_modulo.dcb3 2>&1 | grep -v "^INFO:" > out.txt; rc=${PIPESTATUS[0]}
$B/bin/bgd3c -t c -o onerror_modulo.c onerror_modulo.prg > ccn.log 2>&1 || { echo "NO GENERA C"; cat ccn.log; exit 1; }
gcc -O2 -fwrapv -w -I$R/bgdcore/include -I$B/bgdcore/include $SDLINC onerror_modulo.c -o onerror_modulo.nat -L$B/bin -lbgd3core -lm -Wl,-rpath,$B/bin 2> gcc.log || { echo "GCC FALLA"; head gcc.log; exit 1; }
./onerror_modulo.nat 2>&1 | grep -v "^INFO:" > out_nat.txt; rcn=${PIPESTATUS[0]}
chk() { grep -q -- "$1" out.txt && echo "ok   $2" || { echo "FALLA $2 (falta: $1)"; fail=1; }; }
chk '^antes$'                                          "se ejecuta hasta la llamada"
chk '^handler: code=7 ERR_OTHER=5 msg=.*EXAMPLE_FAIL' "ON ERROR GOTO: codigo y mensaje del modulo"
chk '^despues: v=1$'                                   "IGNORE reanuda en la sentencia siguiente (v no cambia)"
chk '^onerror: code=3$'                                "ONERROR: con TERMINATE"
chk '^main sigue vivo$'                                "el otro proceso sigue"
chk 'ERROR: Runtime error in MAIN(.*) - EXAMPLE_FAIL' "sin handler es fatal"
grep -q '^main: no se llega' out.txt && { echo "FALLA tras el error fatal se siguio ejecutando"; fail=1; }
[ "$rc" = 0 ] || { echo "FALLA salida=$rc (se esperaba 0, como los demas errores de ejecucion)"; fail=1; }
if diff out.txt out_nat.txt > diff.txt && [ "$rcn" = "$rc" ]; then echo "ok   el C generado da la misma salida que bgdi"; else echo "FALLA el C generado difiere de bgdi (salida $rcn)"; head -20 diff.txt; fail=1; fi
echo "fallos=$fail"; exit $fail
