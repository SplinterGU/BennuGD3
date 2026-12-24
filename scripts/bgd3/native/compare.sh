#!/bin/bash
# Compara la salida de bgdi (DCB) con la del programa generado por `bgd3c -t c`. Uso: compare.sh <dir de trabajo> [prg...]
# (por defecto, scripts/bgd3/native/tests/*.prg). Temporales en <dir de trabajo>.
# BGD_BUILD=<dir de build> usa otro build (p. ej. tmp/build_multidraw con BGDCORE_MULTIDRAW=ON) en lugar de build/linux-gnu.
R=$(cd "$(dirname "$0")/../../.." && pwd); B=${BGD_BUILD:-$R/build/linux-gnu}; W=${1:?uso: compare.sh <dir de trabajo>}; shift
mkdir -p "$W"; W=$(cd "$W" && pwd); fail=0; n=0
# los programas pueden abrir ventana y usar audio: siempre sin display real (xvfb) y con el driver de audio dummy
# cabeceras de SDL: las que anoto la libreria al compilarse
SDLINC=$(sed -n 's/.*DEP_INCLUDE_DIRS "\(.*\)")/\1/p' "$B/bgdcore/include/bgdcore/deps.cmake" | tr ';' '\n' | sed '/^$/d;s/^/-I/')
XV=(); command -v xvfb-run >/dev/null && XV=(env -u WAYLAND_DISPLAY SDL_VIDEODRIVER=x11 SDL_AUDIODRIVER=dummy xvfb-run -a -s "-screen 0 1024x768x24")
export SDL_AUDIODRIVER=dummy
export BGD_ROOT=$R   # los tests que necesitan recursos del arbol (examples/...) los leen con getenv("BGD_ROOT")
for f in "${@:-$R/scripts/bgd3/native/tests/*.prg}"; do for p in $f; do
  b=$(basename "$p" .prg)
  [[ $b == s40_onerror_null ]] && grep -q "BGD3_NULL_CHECK:BOOL=OFF" "$B/CMakeCache.txt" 2>/dev/null && continue
  cp "$p" "$W/$b.prg"; n=$((n+1))
  (cd "$W" && LD_LIBRARY_PATH=$B/bin $B/bin/bgd3c "$b.prg" >/dev/null 2>&1 && LD_LIBRARY_PATH=$B/bin $B/bin/bgd3c -t c "$b.prg" >/dev/null 2>"$b.cerr") || { echo "NO COMPILA $b"; head -3 "$W/$b.cerr"; fail=1; continue; }
  gcc -O2 -fwrapv -fno-delete-null-pointer-checks -w -I$R/bgdcore/include -I$B/bgdcore/include $SDLINC "$W/$b.c" -o "$W/$b.nat" -L$B/bin -lbgd3core -lm -Wl,-rpath,$B/bin 2>"$W/$b.gcc" || { echo "GCC FALLA $b"; head -3 "$W/$b.gcc"; fail=1; continue; }
  (cd "$W" && LD_LIBRARY_PATH=$B/bin timeout 20 "${XV[@]}" $B/bin/bgd3i "$W/$b.dcb3" 2>&1) | grep -v "not found, ignored\|^INFO:\|xvfb-run: l.nea [0-9]*: kill:" > "$W/$b.ref"
  (cd "$W" && timeout 20 "${XV[@]}" "$W/$b.nat" 2>&1) | grep -v "xvfb-run: l.nea [0-9]*: kill:" > "$W/$b.out"   # el "kill: no existe el proceso" de xvfb-run al cerrar es ruido intermitente
  if diff -q "$W/$b.ref" "$W/$b.out" >/dev/null; then echo "IGUAL $b"; else echo "DIFIERE $b"; diff "$W/$b.ref" "$W/$b.out" | head -5; fail=1; fi
done; done
echo "$n programas, fallos=$fail"; exit $fail
