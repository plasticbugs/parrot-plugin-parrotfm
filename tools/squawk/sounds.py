#!/usr/bin/env python3
"""sounds.py [BANK] -- a script for test/render.c: every FM sound of a bank (1, 2) from the list, a few notes each."""
import sys
b = int(sys.argv[1]) if len(sys.argv) > 1 else 1; t = 1500; ev = []
def do(w, ms): global t; ev.append(f"{t}:{w}"); t += ms
do("joy1=a", 600); do("joy1=", 200)
for c in "r" if b == 1 else "lll": do("joy1=" + c, 60); do("joy1=", 140)               # (left goes round to the last bank's last column)
for n in range(32):
    if n: do("joy1=" + ("d" if n % 11 else "r"), 60); do("joy1=", 60)
    if n and not n % 11: do("joy1=d", 60); do("joy1=", 60)          # (right goes to the same row; down from the last is the first)
    for k, ms in (("1", 230), ("3", 230), ("6", 900)): do(f"key1={k}", ms - 30); do("key1=-", 30)
    do("key1=-", 260)
print(" ".join(ev)); print(t / 1000 + 1, file=sys.stderr)
