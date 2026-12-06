#!/bin/sh
# test/parrotfm.sh -- this plugin's own tests, after a build (test/run.sh's model only knows the SDK's kernels, and this
# plugin has its own): the FM voice against theory, the sound banks from a card, the cart's loop against a stand-in
# console, and core 1's bus loop against the kernel's bus cycles. With ARM_PY (tools/armcount's python), what the lists
# cost the cart too.
set -e
cd "$(dirname "$0")/.."; S=sdk/firmware/revc; o=${TMPDIR:-/tmp}/parrotfm-test; mkdir -p "$o/inc"; SRC="src/app.c src/sq.c src/song.c src/dac.c src/fm6.c src/rec.c"
printf '#pragma once\n#include <stdint.h>\n#include <stdbool.h>\nbool cvpsram_init(void);\nuint8_t *psram_at(void);\n#define CVPSRAM_CACHED psram_at()\n' > "$o/inc/cvpsram.h"
cp build/synthkernel/synthkernel.h "$o/inc/"

# the FM voice, and that the banks built in are the ones in banks/*.txt
cc -g -O1 -fsanitize=address,undefined -Wall -Wextra -Isrc -o "$o/fmtest" test/fmtest.c src/fm6.c -lm
"$o/fmtest" > "$o/fmtest.txt" || { grep FAIL "$o/fmtest.txt"; exit 1; }; echo "fmtest: $(grep -c '^ok' "$o/fmtest.txt") ok"
python3 tools/parrotfm/bank.py --header "$o/fmbanks.h" banks/fm1.txt banks/fm2.txt; cmp "$o/fmbanks.h" src/fmbanks.h
for b in 1 2; do python3 tools/parrotfm/bank.py banks/fm$b.txt "$o/b$b.syx" >/dev/null; cmp "$o/b$b.syx" banks/parrotfm$b.syx; done

loop() { want=$1; shift
    cc -O2 -ffast-math -Wall -I"$o/inc" -Itest/host/include -Isrc -I$S/sdk -I$S/midihello -DCVUSB_PADS=1 -DCVUSB_MIDI_IN=1 -DCVF_CTRL2 -DAPP_TEST "$@" \
        -o "$o/cart" test/cart.c $SRC src/card.c $S/sdplayer/fsro.c -lm
    r=$("$o/cart"); echo "$r"; case $r in *"$want"*" 0 bad lists"*) ;; *) echo "FAIL: not \"$want\""; exit 1 ;; esac; }
loop 'LATE 0 182.04T'
loop 'LATE 0 179.30T' -DPER=179.3
loop 'LATE 0 176.30T' -DPER=176.3                  # (a console that was measured)
loop 'LATE 4 182.04T' -DSTALL_AT=12

# a card: a bank, two in a file, one with nothing round it, single sounds, and things that aren't banks
rm -rf "$o/card"; mkdir -p "$o/card/PARROTFM/more" "$o/card/elsewhere"
python3 - "$o" <<'PY'
import sys; o = sys.argv[1]; a = open(o + '/b1.syx', 'rb').read(); b = open(o + '/b2.syx', 'rb').read(); c = o + '/card/PARROTFM/'
def w(n, d): open(n, 'wb').write(d)
def single(p):                                          # a sound out of a bank, as one by itself: 155 bytes
    v = b''
    for k in range(6): q = p[17 * k:17 * k + 17]; v += q[:11] + bytes([q[11] & 3, q[11] >> 2, q[12] & 7, q[13] & 3, q[13] >> 2, q[14], q[15] & 1, q[15] >> 1, q[16], q[12] >> 3])
    q = p[102:]; v += q[:9] + bytes([q[9] & 7, q[9] >> 3]) + q[10:14] + bytes([q[14] & 1, q[14] >> 1 & 7, q[14] >> 4]) + q[15:26]; assert len(v) == 155
    return b'\xF0\x43\x00\x00\x01\x1B' + v + bytes([-sum(v) & 127, 0xF7])
w(c + 'zebra.syx', a); w(c + 'A long name for a bank.SYX', b + a); w(c + 'raw.syx', b[6:6 + 4096]); w(c + 'one.syx', single(a[6 + 128 * 9:6 + 128 * 10]) + single(a[6:6 + 128]))
w(c + 'notes.txt', b'hello'); w(c + 'junk.syx', bytes(range(256)) * 40); w(c + '._zebra.syx', b); w(c + 'empty.syx', b''); w(c + 'cut.syx', a[:3000]); w(o + '/card/elsewhere/mine.syx', b)
PY
ours=' PARROT FM (LEAD to DRUMS) FM KEYS+BAND (TINE PIANO to STEEL PAN) FM STRANGE (GLASS PAD to PARROT FM)'
rest=' A LONG NAME (GLASS PAD to PARROT FM) A LONG NA 2 (TINE PIANO to STEEL PAN) ONE (BRASS HIT to BRASS HIT) RAW (GLASS PAD to PARROT FM)'; z=' ZEBRA (TINE PIANO to STEEL PAN)'
for t in fat32 exfat; do
    rm -f "$o/card.$t"; tools/mkcard.sh "$o/card" "$o/card.$t" $t >/dev/null 2>&1 || { echo "no $t image here: left out"; continue; }; export CARD="$o/card.$t"
    loop "banks: *${ours# }$rest$z"
    export OPEN=/elsewhere/mine.syx; loop "banks:$ours *MINE (GLASS PAD to PARROT FM)$rest$z"
    export OPEN=/PARROTFM/zebra.syx; loop "banks:$ours *ZEBRA (TINE PIANO to STEEL PAN)$rest"; unset OPEN
done; unset CARD

cc -O2 -ffast-math -DAPP_TEST -Isrc -I$S/midihello -o "$o/render" test/render.c $SRC -lm

# Every rate the cart takes (170 to 200 T a sample): nothing runs past its buffer, and once a performance is over, or
# with nothing played, the volumes hold still. (A console at 176 T, 20,304 samples a second, ran past the chorus's.)
cc -O1 -ffast-math -DAPP_TEST -fsanitize=bounds,address -fno-sanitize-recover=all -Isrc -I$S/midihello -o "$o/render-b" test/render.c $SRC -lm
for per in 170.5 176.3 182.04 199.5; do
    "$o/render-b" "$(python3 tools/parrotfm/perform.py)" 52 "$o/b.lists" $per > "$o/b.log" 2>&1 || { tail -5 "$o/b.log"; echo "FAIL: render at $per T"; exit 1; }
    n=$(python3 test/still.py "$o/b.lists" $per 49); [ "$n" = 0 ] || { echo "FAIL: $n volume changes after the performance at $per T"; exit 1; }
    "$o/render-b" "" 6 "$o/b.lists" $per > "$o/b.log" 2>&1 || { tail -5 "$o/b.log"; echo "FAIL: idle at $per T"; exit 1; }
    n=$(python3 test/still.py "$o/b.lists" $per 1); [ "$n" = 0 ] || { echo "FAIL: $n volume changes idle at $per T"; exit 1; }
done; echo "rates 170.5 to 199.5 T: in bounds, still when silent"

# Your songs: rec.c by itself; the app records a pattern as it's played and saves it when it stops, then loads it from
# the SONG page and saves it as new (the same bytes); then on a card as the cart does it (FAT32 and exFAT): a new
# folder, a song the menu opened saved over, a save that was cut off (NAME.NEW alone) loaded and saved whole again,
# and a name too long for the list left out. The card is whole after each (fsck, on a Mac).
cc -g -O1 -Wall -Wextra -fsanitize=address,undefined -fno-sanitize-recover=all -Isrc -I$S/midihello -o "$o/rectest" test/rectest.c src/rec.c -lm
"$o/rectest"
want() { grep -q "$1" "$o/r.log" || { cat "$o/r.log"; echo "FAIL: not \"$1\""; exit 1; }; }
rm -rf "$o/songs"; mkdir -p "$o/songs"
SONGS="$o/songs" "$o/render-b" "$(python3 test/record.py)" 26 "$o/b.lists" > "$o/r.log" 2>&1 || { cat "$o/r.log"; exit 1; }
want 'song: "SONG1" 24 notes, tracks DRUMS LEAD - - - - - -, saved; songs: SONG1'
python3 tools/parrotfm/pfm.py "$o/songs/SONG1.PFM" > "$o/r.log"; want 'CRC right'; want '0: 1.1.1 KICK v120, 1.2.1 KICK'; want '4.3.3 79 v115'
SONGS="$o/songs" SONG_FILES=SONG1 "$o/render-b" "1500:joy1=a 2000:joy1= 2300:joy1=a 2800:joy1= 3000:joy1=u 3100:joy1= 3300:joy1=u 3400:joy1= 3600:joy1=b 3700:joy1= 6000:joy1=u 6100:joy1= 6300:joy1=b 6400:joy1=" 8 "$o/b.lists" > "$o/r.log" 2>&1
want 'job load SONG1.PFM: 1732'; want 'job save SONG2.PFM: 0'; cmp "$o/songs/SONG1.PFM" "$o/songs/SONG2.PFM"
cc -O1 -ffast-math -fsanitize=address,undefined -fno-sanitize-recover=all -I"$o/inc" -Itest/host/include -Isrc -I$S/sdk -I$S/midihello -DCVUSB_PADS=1 -DCVUSB_MIDI_IN=1 -DCVF_CTRL2 -DAPP_TEST -DSECONDS=24 \
    -o "$o/cart-s" test/cart.c $SRC src/card.c $S/sdplayer/fsro.c -lm
whole() { command -v hdiutil >/dev/null 2>&1 || return 0
    out=$(hdiutil attach -imagekey diskimage-class=CRawDiskImage -readonly -nomount -nobrowse "$1") || return 0; d=$(echo "$out" | sed -n 2p | awk '{print $1}'); r=0
    case $2 in fat32) fsck_msdos -n "$d" > "$o/fsck.log" 2>&1 || r=1 ;; exfat) fsck_exfat -n "$d" > "$o/fsck.log" 2>&1 || r=1 ;; esac
    hdiutil detach "$(echo "$out" | head -1 | awk '{print $1}')" >/dev/null; [ $r = 0 ] || { cat "$o/fsck.log"; echo "FAIL: $1 isn't whole"; exit 1; }; }
rm -rf "$o/card2"; mkdir -p "$o/card2/PARROTFM/SONGS"; cp "$o/songs/SONG1.PFM" "$o/card2/PARROTFM/SONGS/CUT.NEW"; cp "$o/songs/SONG1.PFM" "$o/card2/PARROTFM/SONGS/A name far too long for it.pfm"
to_load="2:joy1=a 2.5:joy1= 2.8:joy1=a 3.3:joy1= 3.5:joy1=u 3.6:joy1= 3.8:joy1=u 3.9:joy1= 4.1:joy1=b 4.2:joy1="
for t in fat32 exfat; do
    tools/mkcard.sh "$o/card" "$o/s.$t" $t >/dev/null 2>&1 || continue; export CARD="$o/s.$t"
    INPUT="$(python3 test/record.py --seconds --start 2000 --beats 8 --note 8500)" "$o/cart-s" > "$o/r.log"; want 'song: "SONG1" 9 notes, tracks DRUMS LEAD - - - - - -, saved; songs: SONG1$'; want 'LATE 0 '; whole "$CARD" $t
    OPEN=/PARROTFM/SONGS/SONG1.PFM INPUT="$(python3 test/record.py --seconds --start 2000 --beats 8 --note 9000)" "$o/cart-s" > "$o/r.log"; want 'song: "SONG1" 10 notes, tracks DRUMS LEAD - - - - - -, saved; songs: SONG1$'; whole "$CARD" $t
    tools/mkcard.sh "$o/card" "$o/s.$t" $t >/dev/null 2>&1; INPUT="$(python3 test/record.py --seconds --start 2000 --beats 8 --midi)" "$o/cart-s" > "$o/r.log"
    want 'song: "SONG1" 16 notes, tracks DRUMS LEAD - - - - - -, saved; songs: SONG1$'; whole "$CARD" $t      # (the notes from a computer)
    tools/mkcard.sh "$o/card2" "$o/s.$t" $t >/dev/null 2>&1; INPUT="$to_load" "$o/cart-s" > "$o/r.log"; want 'song: "CUT" 24 notes, tracks DRUMS LEAD - - - - - -, saved; songs: CUT$'; whole "$CARD" $t
    if command -v hdiutil >/dev/null 2>&1; then mkdir -p "$o/mnt"; hdiutil attach -imagekey diskimage-class=CRawDiskImage -readonly -nobrowse -mountpoint "$o/mnt" "$CARD" >/dev/null
        ls "$o/mnt/PARROTFM/SONGS" | grep -v '^\._' > "$o/r.log"; hdiutil detach "$o/mnt" >/dev/null; want '^CUT.PFM$'; ! grep -q 'CUT.NEW' "$o/r.log" || { echo "FAIL: CUT.NEW left"; exit 1; }; fi
    echo "songs on a $t card: saved, opened, saved over, recorded from a computer, a cut-off save loaded and saved whole"
done; unset CARD
"$o/render" "$(python3 tools/parrotfm/perform.py)" 20 "$o/play.lists"
for m in "" "--bounce" "--model early" "--model slow"; do python3 test/bus.py build/parrotfm.elf build/synthkernel/synthkernel.bin "$o/play.lists" --seeds 1 $m | tail -3; done
if [ -n "$ARM_PY" ]; then
    for d in "-DPICK=3" "-DFM=1 -DPICK=0" "-DFM=2 -DPICK=7 -DSONG=2" "-DFM=1 -DPICK=12 -DSONG=2" "-DFM=1 -DPICK=0 -DSONG=3"; do
        tools/armcount/build.sh "$o/bench.elf" test/bench.c --hot $SRC -- -Isrc -I$S/midihello -ffast-math $d
        echo "bench $d"; "$ARM_PY" tools/armcount/armcount.py "$o/bench.elf" --lists 9000 --from 3       # a list is 6.5 ms here, not 16.77
    done
fi
echo "parrotfm.sh: ok"
