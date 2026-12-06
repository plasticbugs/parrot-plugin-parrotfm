#!/usr/bin/env python3
"""record.py [--seconds] [--start T] [--beats N] [--note T] -- a script of inputs for render.c (ms) or cart.c (seconds):
controller 2's left fire (RECORD, a bar's count-in), its keypad's 1 (the kick) on N beats at 112 BPM, a note on
controller 1's keypad 1-8 on every other off-beat of the first 4 bars, RECORD off before the pattern goes round, and
PLAY/STOP. --note T: one note (key 3) at T instead. --midi: the notes as MIDI from a computer (cart.c), which the
port gave the cart as its MIDI device first."""
import argparse
a = argparse.ArgumentParser(); a.add_argument("--seconds", action="store_true"); a.add_argument("--start", type=float, default=1500)
a.add_argument("--beats", type=int, default=16); a.add_argument("--note", type=float); a.add_argument("--midi", action="store_true"); o = a.parse_args()
beat = 60000 / 112; rec0 = o.start + 4 * beat + 30
ev = [(o.start, "joy2=a"), (o.start + 100, "joy2=")]
for k in range(o.beats): t = rec0 + k * beat; ev += [(t, "key2=1"), (t + 80, "key2=-")]
if o.note is None:
    for k in range(8):
        t = rec0 + (2 * k + .5) * beat
        if o.midi: ev += [(t, "midi=90+%x+64" % (60 + k)), (t + 200, "midi=80+%x+0" % (60 + k))]
        else: ev += [(t, "key1=%d" % (k + 1)), (t + 200, "key1=-")]
else: ev += [(o.note, "key1=3"), (o.note + 200, "key1=-")]
if o.midi: ev += [(300, "usb=asking"), (1200, "usb=computer")]
stop = rec0 + 16 * beat - 200
ev += [(stop, "joy2=a"), (stop + 100, "joy2="), (stop + 1000, "joy2=b"), (stop + 1100, "joy2=")]
ev.sort()
print(" ".join(("%.3f:%s" % (t / 1000, w)) if o.seconds else ("%d:%s" % (t, w)) for t, w in ev))
