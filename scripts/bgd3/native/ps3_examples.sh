#!/bin/sh
# Builds the examples as native PS3 programs (after `./build.sh ps3`) and, with RPCS3=<emulator>, runs them one at a
# time, keeping a capture, the program's output and the frame rate. Work folder: tmp/ps3_examples (or $1).
# Usage: ps3_examples.sh [work folder [name...]]. Needs PS3DEV; to run: xdotool, ImageMagick and a free display.
B=$(cd "$(dirname "$0")/../../.." && pwd)
W=${1:-$B/tmp/ps3_examples}; [ $# -gt 0 ] && shift
L=$B/build/linux-gnu/bin
: "${PS3DEV:?define PS3DEV}"
export PSL1GHT=${PSL1GHT:-$PS3DEV}
mkdir -p "$W"
for prg in "$B"/examples/*/*.prg; do
    n=$(basename "$prg" .prg); d=$W/$n
    case $(basename "$(dirname "$prg")") in 2[6-9]-*|3[01]-*) continue ;; esac     # Android only
    [ $# -gt 0 ] && ! echo " $* " | grep -q " $n " && continue
    mkdir -p "$d/src" && cp -r "$(dirname "$prg")/." "$d/src/"
    (cd "$d/src" && LD_LIBRARY_PATH=$L "$L/bgd3c" -t c --project "$d/proj" --platform ps3 --data "$d/src" "$n.prg" > "$d/bgdc.log" 2>&1)
    [ -f "$d/proj/build-ps3.sh" ] && sh "$d/proj/build-ps3.sh" > "$d/build.log" 2>&1
    self=$d/proj/build-ps3/$n.self
    [ -f "$self" ] || { echo "$n NOT-BUILT"; continue; }
    [ -n "$RPCS3" ] || { echo "$n built"; continue; }
    free=$(awk '/MemAvailable/{print int($2/1024)}' /proc/meminfo)
    [ "$free" -lt 6000 ] && { echo "STOPPED: low memory ($free MB)"; break; }
    cache=$HOME/.cache/rpcs3; : > "$cache/TTY.log"
    QT_QPA_PLATFORM=xcb timeout 90 "$RPCS3" --no-gui ${RPCS3_CONFIG:+--config "$RPCS3_CONFIG"} "$self" > "$d/rpcs3.log" 2>&1 &
    pid=$!; title=; i=0
    while [ $i -lt ${WAIT:-45} ]; do
        sleep 5; i=$((i + 5))
        grep -aq '·F ' "$cache/RPCS3.log" && break
        kill -0 $pid 2>/dev/null || break
    done
    win=$(timeout 3 xdotool search --name FPS 2>/dev/null | head -1)
    [ -n "$win" ] && { title=$(timeout 3 xdotool getwindowname "$win" 2>/dev/null | cut -d'|' -f1); timeout 5 import -window "$win" "$d/capture.png" 2>/dev/null; }
    grep -a '·F ' "$cache/RPCS3.log" | head -3 > "$d/fatal.log"
    grep -av 'Got info' "$cache/TTY.log" | head -300 > "$d/tty.log"
    alive=closed; kill -0 $pid 2>/dev/null && alive=alive
    # only what this script started: the AppImage runs the emulator as a child and leaves its mount behind
    for q in $(pgrep -f "AppRun.wrapped.*/$n.self"); do kill "$q"; sleep 3; kill -0 "$q" 2>/dev/null && kill -9 "$q"; done
    kill $pid 2>/dev/null; wait $pid 2>/dev/null
    for m in $(pgrep -af "$(basename "$RPCS3") /tmp/.mount_" | grep -o '/tmp/\.mount_[^ ]*' | sort -u); do fusermount -u "$m" 2>/dev/null; done
    echo "$n $alive fatal=$(wc -l < "$d/fatal.log") | $title"
done
echo END
