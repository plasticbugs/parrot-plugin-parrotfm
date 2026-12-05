#!/bin/sh
# test/app.sh NAME "SCRIPT" SECONDS [SNAPS] -- what the app plays and shows for a script of inputs (test/render.c),
# through the real Z80 program in headless MAME: $OUT/NAME.wav and $OUT/NAME/*.png. SNAPS: seconds, joined by commas.
set -e
here=$(cd "$(dirname "$0")/.." && pwd); cd "$here"; OUT=${OUT:-${TMPDIR:-/tmp}/parrotfm-test}; mkdir -p "$OUT/$1"
cc -O2 -ffast-math -Wall -Wextra -Isrc -Isdk/firmware/revc/midihello -DAPP_TEST -o "$OUT/render" test/render.c src/app.c src/sq.c src/song.c src/dac.c src/fm6.c src/rec.c -lm
(cd "$OUT" && sjasmplus --nologo "$here/src/kernel/synthkernel.asm" >/dev/null)
SONGS="$OUT/$1" "$OUT/render" "$2" "$3" "$OUT/$1.lists"
SQ_LISTS=$OUT/$1.lists SQ_LIST=594 SQ_N=128 SQ_OUT=$OUT/$1 SQ_SNAP=$4 SDL_VIDEODRIVER=dummy mame coleco ${MAME_ROMPATH:+-rompath "$MAME_ROMPATH"} -cart "$OUT/synthkernel.bin" \
    -video none -videodriver dummy -window -nomaximize -sound none -nothrottle -skip_gameinfo -seconds_to_run $((${3%.*} + 20)) \
    -cfg_directory "$OUT/$1/cfg" -nvram_directory "$OUT/$1/nv" -snapshot_directory "$OUT/$1" \
    -wavwrite "$OUT/$1.wav" ${AVI:+-aviwrite "$AVI"} -autoboot_script tools/parrotfm/play.lua >/dev/null 2>&1 || true
cat "$OUT/$1/timing.txt"; find "$OUT/$1" -name "*.png" | sort
