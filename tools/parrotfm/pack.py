#!/usr/bin/env python3
"""pack.py samples.h OUT.h -- the samples as 8-bit mu-law (half the size),
which the plugin unpacks into the PSRAM when it starts. Prints each one's
signal over the packing's noise."""
import re, sys, math
def dec(b):                                             # as src/song.c's ulaw()
    b = ~b & 255; v = (((b & 15) << 3) + 132 << (b >> 4 & 7)) - 132
    return -v if b & 128 else v
TAB = sorted((dec(b), b) for b in range(256)); VAL = [v for v, _ in TAB]
def enc(x):
    import bisect
    i = bisect.bisect_left(VAL, x); c = [j for j in (i - 1, i) if 0 <= j < 256]
    return TAB[min(c, key=lambda j: abs(VAL[j] - x))][1]
src = open(sys.argv[1]).read(); h = open(sys.argv[2], "w")
h.write("// made by tools/parrotfm/pack.py from mksamples.py's samples (all of them made from nothing)\n#pragma once\n#include \"sq.h\"\n"); names = []
for name, n, data in re.findall(r"static const int16_t (\w+)_d\[(\d+)\] = \{([^}]*)\}", src):
    x = [int(v) for v in data.split(",")]; b = [enc(v) for v in x]; names.append(name)
    e = sum((dec(c) - v) ** 2 for c, v in zip(b, x)); print(f"{name}: {n} bytes, {10 * math.log10(sum(v * v for v in x) / max(e, 1)):.1f} dB")
    h.write(f"static const uint8_t {name}_p[{n}] = {{{','.join(map(str, b))}}};\n")
    init = re.search(rf"static const sq_sample_t {name} = \{{\w+, (.*)\}};", src).group(1)
    h.write(f"static sq_sample_t {name} = {{NULL, {init}}};\n")
h.write("static const struct { sq_sample_t *s; const uint8_t *p; } samples[] = {" + ", ".join(f"{{&{n}, {n}_p}}" for n in names) + "};\n")
