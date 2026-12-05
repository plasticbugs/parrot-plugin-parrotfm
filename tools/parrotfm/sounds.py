#!/usr/bin/env python3
"""sounds.py [BANK] -- a script for test/render.c: every FM sound of a bank (1, 2, and on: the card's) from the list, a few notes
each. Its length in seconds goes to stderr, and where the first note is."""
import sys
b = int(sys.argv[1]) if len(sys.argv) > 1 else 1; t = 1500; ev = []
def do(w, ms): global t; ev.append(f"{t}:{w}"); t += ms
do("joy1=a", 600); do("joy1=", 200)
for i in range(3 * b - 2): do("joy1=r", 60); do("joy1=", 140)               # (the first bank has one column, the others three)
t0 = t
for n in range(32):
    if n: do("joy1=" + ("d" if n % 11 else "r"), 60); do("joy1=", 60)
    if n and not n % 11: do("joy1=d", 60); do("joy1=", 60)          # (right goes to the same row; down from the last is the first)
    for k, ms in (("1", 230), ("3", 230), ("6", 900)): do(f"key1={k}", ms - 30); do("key1=-", 30)
    do("key1=-", 260)
print(" ".join(ev)); print(t / 1000 + 1, t0 / 1000, file=sys.stderr)
