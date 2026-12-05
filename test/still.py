#!/usr/bin/env python3
# still.py LISTS PER FROM -- how often the three volumes change in render.c's lists from FROM seconds on (the tone
# periods sent again in a volume's place left out). Silence must hold them still: any change is the DAC's hiss.
import sys
N, FREE = 128, 105; L = FREE * 5 + (N - FREE) * 3
d = open(sys.argv[1], 'rb').read(); ms = N * float(sys.argv[2]) / 3579.545
ch = 0; prev = None
for k in range(int(float(sys.argv[3]) * 1000 / ms), len(d) // L):
    b = d[k * L:(k + 1) * L]; o = 0
    for i in range(N):
        v = list(b[o:o + 3]); o += 5 if i < FREE else 3
        if v[0] & 0xF0 != 0x90 and prev: v[0] = prev[0]
        ch += prev is not None and v != prev; prev = v
print(ch)
