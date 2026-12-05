#!/usr/bin/env python3
"""pfm.py SONG.PFM -- a Parrot FM song file in words: its settings, sounds and notes (and whether its CRC is right).
pfm.py A.PFM B.PFM: the same, and whether the two are byte for byte the same."""
import struct, sys, zlib

HEAD, SND, CNT, TPS = 1584, 48, 1328, 12
DRUMS = ["KICK", "SNAR", "CLAP", "HAT", "OPEN", "TOM1", "TOM2", "RIM", "CRSH", "HEY", "STAB", "SQWK"]     # app.c's drum_n

def say(path):
    d = open(path, "rb").read()
    if d[:8] != b"PFMSONG\x01": sys.exit(f"{path}: not a song")
    ok = zlib.crc32(d[:-4]) == struct.unpack("<I", d[-4:])[0]
    bpm, swing, tidy, click, song = struct.unpack_from("<HBBBB", d, 8)
    print(f"{path}: {len(d)} bytes, CRC {'right' if ok else 'WRONG'}; {bpm} BPM, swing {swing}%, tidy {['full','half','off'][tidy]}, "
          f"click {'on' if click else 'off'}, plays {'the song' if song else 'this pattern'}")
    for t in range(8):
        o = SND + 160 * t; kind, idx, pads, base = d[o:o + 4]
        if kind: print(f"  track {t}: {d[o+4:o+14].rstrip(b'\0').decode()} ({['free','built-in','fm'][kind]} {idx}), "
                       f"level {struct.unpack_from('<f', d, o + 16)[0]:.2f}, filter {struct.unpack_from('<f', d, o + 20)[0]:.2f}")
    n = struct.unpack_from("<128H", d, CNT); e = HEAD
    for p in range(16):
        if not any(n[p * 8:p * 8 + 8]): continue
        print(f"  pattern {chr(65 + p)}: {d[16 + p]} bars, plays {d[32 + p]} times")
        for t in range(8):
            notes = []
            for _ in range(n[p * 8 + t]):
                at, note, vel, ln = struct.unpack_from("<HBBH", d, e); e += 6
                s = f"{at // (16 * TPS) + 1}.{at % (16 * TPS) // (4 * TPS) + 1}.{at % (4 * TPS) // TPS + 1}"
                s += f"+{at % TPS}" if at % TPS else ""
                notes.append(f"{s} {DRUMS[note] if t == 0 else note} v{vel}" + (f" l{ln}" if t else ""))
            if notes: print(f"    {t}: " + ", ".join(notes))
    return d

if __name__ == "__main__":
    a = [say(p) for p in sys.argv[1:]]
    if len(a) == 2: print("the same" if a[0] == a[1] else "DIFFERENT")
