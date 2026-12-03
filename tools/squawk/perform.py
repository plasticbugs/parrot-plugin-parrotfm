#!/usr/bin/env python3
"""perform.py -- a script for test/render.c: somebody playing over the groove on two controllers."""
S = 60000 / 112 / 4; T0 = 2500.0; ev = []
def at(step): i = int(step); return T0 + (i + (.10 if i & 1 else 0) + step - i) * S       # (swung, as the groove is)
def do(t, w): ev.append((t, w))
def key(step, k, n=1.0, c=1): do(at(step), f"key{c}={k}"); do(at(step) + n * S - 25, f"key{c}=-")
def tap(step, j, c=1): do(at(step), f"joy{c}={j}"); do(at(step) + 60, f"joy{c}=")
def right(step, n):
    for i in range(n): tap(step + i, "r")
def riff(b, notes):
    s = b * 16
    for k, n in notes:
        if k != ".": key(s, k, n * .9)
        s += n
for i in range(3): do(T0 - 140 + 50 * i, "joy1=a"); do(T0 - 110 + 50 * i, "joy1=")                         # the songs, then the groove
riff(2, [("6", 3), ("5", 1), ("4", 2), ("3", 2), ("2", 2), ("3", 2), ("4", 4), ("6", 3), ("5", 1), ("7", 2), ("6", 2), ("5", 2), ("4", 2), ("3", 4)])
riff(4, [("6", 2), ("6", 1), ("7", 3), ("8", 2), ("9", 4), ("8", 2), ("7", 2), ("6", 3), ("7", 1), ("6", 2), ("5", 2), ("4", 2), ("5", 2), ("6", 4)])
right(6 * 16 + 1, 3)
for i, k in enumerate("1234"): key((7 + i) * 16, k, 15.5)
do(at(7 * 16 + 4), "joy1=u"); do(at(8 * 16 + 4), "joy1="); do(at(9 * 16 + 8), "joy1=d"); do(at(10 * 16), "joy1=")
right(11 * 16 + 1, 1)
for s in range(32): key(11 * 16 + 4 + s * .999, "135798647531468*"[(s * 5) % 16 if s > 15 else s], .8)
do(at(13 * 16 - 6), "joy2=r"); do(at(13 * 16 + 6), "joy2=")
right(13 * 16 + 5, 2)
for b in (14, 15):
    for s, k in ((3, "2"), (6, "2"), (11, "1"), (14, "3")): key(b * 16 + s, k, 1.2)
for s, k in ((0, "9"), (8, "*"), (24, "7"), (25, "7"), (26, "6"), (28, "2"), (29, "2"), (30, "2")): key(14 * 16 + s, k, .6, 2)
do(at(16 * 16 + 2), "joy2=d"); do(at(17 * 16 + 4), "joy2="); do(at(17 * 16 + 8), "joy1=b"); do(at(18 * 16), "joy1=")
key(18 * 16, "9", 1, 2); key(18 * 16 + 4, "#", 1, 2); key(18 * 16 + 12, "*", 1, 2); key(19 * 16 + 12, "#", 1, 2)
do(at(19 * 16 + 14), "joy1=a"); do(at(19 * 16 + 15), "joy1=")
ev.sort(key=lambda e: e[0]); print(" ".join(f"{t:.0f}:{w}" for t, w in ev))
