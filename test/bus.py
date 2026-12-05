#!/usr/bin/env python3
"""bus.py PARROTFM.elf synthkernel.bin LISTS [--frames N] [--seeds N] [--bounce] [--hit P] [--model M] [--first N]
-- core 1's bus loop as this plugin's build has it, against synthkernel.asm's own bus cycles and the app's lists
(test/render.c): the SDK's cvframes_sim.py, taught the instructions this kernel uses."""
import argparse, os, sys
here = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(here, '..', 'sdk', 'firmware', 'revc', 'sdk', 'test'))
import cvframes_sim as cf
ap = argparse.ArgumentParser()
ap.add_argument('elf'); ap.add_argument('kernel'); ap.add_argument('lists')
ap.add_argument('--frames', type=int, default=3); ap.add_argument('--seeds', type=int, default=2); ap.add_argument('--first', type=int, default=900)
ap.add_argument('--bounce', action='store_true'); ap.add_argument('--hit', type=float, default=1.0); ap.add_argument('--model', default='nominal')
a = ap.parse_args()
image = open(a.kernel, 'rb').read(); data = open(a.lists, 'rb').read(); L = 594
START = image.index(bytes([0xaf, 0x32, 0x04, 0x70])) + 0x8000       # xor a : ld (SEQ),a -- the VDP and PSG are set up
class Kernel(cf.Kernel):
    def __init__(self, *k, **kw):
        super().__init__(*k, **kw); self.pc = START; self.next_vbl = 1e18; self.list_at = 0x9000; self.list_end = 0xa000; self.sp = 0x7300; self.psg_t = []
    def io_out(self, hi, port, v):
        if port == 0xff and v >> 4 == 9: self.psg_t.append(self.bus.t)
        super().io_out(hi, port, v)
    def step(self):
        op = self.img[self.pc - 0x8000]; bus = self.bus
        if op == 0x4e: self.m1(); self.c = self.rd(self.hl())
        elif op == 0x16: self.m1(); self.d = self.imm()
        elif op == 0x1a: self.m1(); self.a = self.rd(self.d << 8 | self.e)
        elif op == 0x00: self.m1()
        elif op == 0xaf: self.m1(); self.a = 0; self.z = True
        elif op in (0x33, 0x3b): self.m1(); bus.idle(2); self.sp = self.sp + (1 if op == 0x33 else -1) & 0xffff
        elif op == 0x18: self.m1(); d = self.imm(); bus.idle(5); self.pc = self.pc + (d - 256 if d > 127 else d) & 0xffff
        elif op == 0xe6 or op == 0xf6: self.m1(); v = self.imm(); self.a = self.a & v if op == 0xe6 else self.a | v
        else: super().step()
keep = []
def make(*k, **kw): keep.append(Kernel(*k, **kw)); return keep[-1]
cf.Kernel_, cf.Kernel = cf.Kernel, make
cf.cs.set_mhz(150); fails = 0
for s in range(a.seeds):
    n0 = a.first + s * a.frames * 50
    lists = [data[(n0 + i) * L:(n0 + i + 1) * L] for i in range(a.frames)]
    ok, nbad, missed, extra, worst, reads, bad, new = cf.run(a.elf, image, lists, s, a.hit if a.bounce else 0.0, 300, False, slack=30.0 if a.bounce else 0.0, model=a.model)
    t = keep[-1].psg_t; g = [round((y - x) / cf.T) for x, y in zip(t, t[1:])]
    print('     samples: %d, %s T apart' % (len(t), ', '.join('%d (%d times)' % (v, g.count(v)) for v in sorted(set(g))))); fails += not ok
print('bus.py: ' + ('%d run(s) FAILED' % fails if fails else 'ok')); sys.exit(fails > 0)
