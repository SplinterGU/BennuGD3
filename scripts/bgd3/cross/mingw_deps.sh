#!/bin/bash
# mingw_deps.sh <triplete> <carpeta>
# Copia en <carpeta> (que ya contiene .exe/.dll de BGD3) todas las DLL que necesitan, de forma transitiva, tomadas del
# sysroot de mingw-w64 (/usr/<triplete>/bin) y de dependencies/<triplete> (libSDL2_gpu.dll y similares del repo).
# Las DLL del sistema Windows (kernel32, user32, api-ms-win-*, opengl32...) no se copian. No sobrescribe nada.
# Ejemplo: scripts/bgd3/cross/mingw_deps.sh x86_64-w64-mingw32 tmp/cross/win64_run
set -e
T=${1:?triplete (x86_64-w64-mingw32 | i686-w64-mingw32)}; D=${2:?carpeta con los binarios}
ROOT="$(cd "$(dirname "$0")/../../.." && pwd)"
OBJDUMP=${T}-objdump
SRC=("$ROOT/build/$T/bin" "/usr/$T/bin" "$ROOT/dependencies/$T" "$ROOT/vendor/sdl-gpu/build/$T/SDL_gpu-MINGW/bin")
sistema='^(api-ms-win-.*|kernel32|user32|gdi32|shell32|ole32|oleaut32|advapi32|ws2_32|winmm|imm32|version|setupapi|opengl32|glu32|msvcrt|ntdll|comdlg32|comctl32|shlwapi|crypt32|iphlpapi|bcrypt|ucrtbase|dwmapi|cfgmgr32|hid|wldap32|normaliz|secur32|mswsock|uxtheme|dnsapi|winspool|rpcrt4|userenv|d3d9|d3d11|dxgi|dinput8|dsound|xinput.*)\.dll$'
cambiado=1
while [ $cambiado = 1 ]; do
    cambiado=0
    for f in "$D"/*.dll "$D"/*.exe; do
        [ -f "$f" ] || continue
        for dep in $($OBJDUMP -p "$f" 2>/dev/null | awk '/DLL Name:/ {print $3}'); do
            low=$(echo "$dep" | tr 'A-Z' 'a-z')
            [[ "$low" =~ $sistema ]] && continue
            [ -e "$D/$dep" ] && continue
            for s in "${SRC[@]}"; do
                if [ -f "$s/$dep" ]; then cp -n "$s/$dep" "$D/"; echo "copiada $dep (de $s)"; cambiado=1; break; fi
            done
            [ -e "$D/$dep" ] || echo "AVISO: no se encuentra $dep (necesaria para $(basename "$f"))" >&2
        done
    done
done
