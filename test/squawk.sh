#!/bin/sh
# test/squawk.sh -- this plugin's own tests, after a build (test/run.sh's model only knows the SDK's kernels, and this
# plugin has its own): the cart's loop against a stand-in console, and core 1's bus loop against the kernel's bus cycles.
# With ARM_PY (tools/armcount's python), what the lists cost the cart too.
set -e
cd "$(dirname "$0")/.."; S=sdk/firmware/revc; o=${TMPDIR:-/tmp}/squawk-test; mkdir -p "$o/inc"
printf '#pragma once\n#include <stdint.h>\n#include <stdbool.h>\nbool cvpsram_init(void);\nuint8_t *psram_at(void);\n#define CVPSRAM_CACHED psram_at()\n' > "$o/inc/cvpsram.h"
cp build/synthkernel/synthkernel.h "$o/inc/"
loop() { want=$1; shift
    cc -O2 -ffast-math -Wall -I"$o/inc" -Itest/host/include -Isrc -I$S/sdk -I$S/midihello -DCVUSB_PADS=1 -DCVUSB_MIDI_IN=1 -DCVF_CTRL2 "$@" \
        -o "$o/cart" test/cart.c src/app.c src/sq.c src/song.c src/dac.c -lm
    r=$("$o/cart"); echo "$r"; case $r in *"$want"*" 0 bad lists"*) ;; *) echo "FAIL: not \"$want\""; exit 1 ;; esac; }
loop 'LATE 0 182.04T'
loop 'LATE 0 179.30T' -DPER=179.3
loop 'LATE 4 182.04T' -DSTALL_AT=12
cc -O2 -ffast-math -Isrc -I$S/midihello -o "$o/render" test/render.c src/app.c src/sq.c src/song.c src/dac.c -lm
"$o/render" "$(python3 tools/squawk/perform.py)" 20 "$o/play.lists"
for m in "" "--bounce" "--model early" "--model slow"; do python3 test/bus.py build/squawk.elf build/synthkernel/synthkernel.bin "$o/play.lists" --seeds 1 $m | tail -3; done
if [ -n "$ARM_PY" ]; then
    tools/armcount/build.sh "$o/bench.elf" test/bench.c --hot src/app.c src/sq.c src/song.c src/dac.c -- -Isrc -I$S/midihello -ffast-math
    "$ARM_PY" tools/armcount/armcount.py "$o/bench.elf" --lists 9000 --from 3       # a list is 6.5 ms here, not 16.77
fi
echo "squawk.sh: ok"
