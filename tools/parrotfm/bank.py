#!/usr/bin/env python3
"""bank.py FILE.txt OUT.syx -- a bank of six-operator sounds, from text to the keyboards' own format.
bank.py --header OUT.h A.txt B.txt ... -- the banks as C, for the plugin.

A sound is a line "= NAME alg=5 fb=6 ..." and a line for each operator that does something:
    1  f=1 d=+2  r=96,28,24,66 l=99,78,0,0  ol=99 v=2 rs=3  a=0  ks=39,0,20,+lin,-lin
f: the ratio (0.5, 1, 1.01 ... 31 x 1.99) or a frequency (f=440hz); d: detune -7 to 7; r, l: the envelope's rates and
levels; ol: the output level; v: how much velocity does; rs: how much faster up the keyboard; a: how much the LFO's
amplitude part does; ks: the break point, depths below and above it, and their curves. On the "=" line too: lfo=speed,delay,
pitch,amp,wave pms=0-7 sync=1 peg=r1,r2,r3,r4/l1,l2,l3,l4 tr=-24..24 osc=0.
"""
import math, sys
CURVE = {'-lin': 0, '-exp': 1, '+exp': 2, '+lin': 3}; WAVE = {'tri': 0, 'down': 1, 'up': 2, 'square': 3, 'sine': 4, 'sh': 5}

def freq(s):
    if s.endswith('hz'):
        x = math.log10(float(s[:-2])); c = int(x); return 1, c, min(99, round((x - c) * 100))
    x = float(s); best = None
    for c in range(32):
        b = c or .5; f = round((x / b - 1) * 100)
        if 0 <= f <= 99:
            e = abs(b * (1 + f / 100) - x)
            if best is None or e < best[0] - 1e-9 or (abs(e - best[0]) < 1e-9 and f == 0): best = (e, c, f)
    if best is None or best[0] > .01 * x: raise ValueError('ratio ' + s)
    return 0, best[1], best[2]

def parse(path):
    out = []; cur = None
    for n, raw in enumerate(open(path), 1):
        line = raw.split(' #')[0].strip()
        if not line or line.startswith('#'): continue
        try:
            if line.startswith('='):
                body = line[1:].strip(); i = body.find(' alg='); name = body[:i].strip(); kw = dict(x.split('=') for x in body[i:].split())
                if len(name) > 10: raise ValueError('name too long')
                lfo = kw.pop('lfo', '35,0,0,0,tri').split(','); peg = kw.pop('peg', '99,99,99,99/50,50,50,50').split('/')
                cur = dict(name=name, alg=int(kw.pop('alg')) - 1, fb=int(kw.pop('fb', 0)), osc=int(kw.pop('osc', 1)), lfo=[int(x) for x in lfo[:4]], wave=WAVE[lfo[4]], pms=int(kw.pop('pms', 3)), sync=int(kw.pop('sync', 0)),
                           pr=[int(x) for x in peg[0].split(',')], pl=[int(x) for x in peg[1].split(',')], tr=int(kw.pop('tr', 0)) + 24, op={})
                if kw: raise ValueError(str(kw))
                out.append(cur); continue
            k, *w = line.split(); kw = dict(x.split('=') for x in w)
            fix, c, f = freq(kw.pop('f', '1')); ks = kw.pop('ks', '39,0,0,+lin,+lin').split(',')
            o = dict(fix=fix, c=c, f=f, d=int(kw.pop('d', 0)) + 7, r=[int(x) for x in kw.pop('r', '99,99,99,99').split(',')], l=[int(x) for x in kw.pop('l', '99,99,99,0').split(',')], ol=int(kw.pop('ol', 99)), v=int(kw.pop('v', 0)), rs=int(kw.pop('rs', 0)), a=int(kw.pop('a', 0)),
                     bp=int(ks[0]), ld=int(ks[1]), rd=int(ks[2]), lc=CURVE[ks[3]], rc=CURVE[ks[4]])
            if kw: raise ValueError(str(kw))
            assert len(o['r']) == len(o['l']) == 4 and all(0 <= x <= 99 for x in o['r'] + o['l'] + [o['ol']]) and 0 <= o['d'] <= 14 and 0 <= o['v'] <= 7 and 0 <= o['rs'] <= 7 and 0 <= o['a'] <= 3
            cur['op'][int(k)] = o
        except Exception as e: sys.exit(f'{path}:{n}: {e}: {line}')
    return out

OFF = dict(fix=0, c=1, f=0, d=7, r=[99] * 4, l=[99, 99, 99, 0], ol=0, v=0, rs=0, a=0, bp=39, ld=0, rd=0, lc=3, rc=3)
def pack(p):
    b = bytearray()
    for k in range(6, 0, -1):
        o = p['op'].get(k, OFF)
        b += bytes(o['r'] + o['l'] + [o['bp'], o['ld'], o['rd'], o['lc'] | o['rc'] << 2, o['rs'] | o['d'] << 3, o['a'] | o['v'] << 2, o['ol'], o['fix'] | o['c'] << 1, o['f']])
    b += bytes(p['pr'] + p['pl'] + [p['alg'], p['fb'] | p['osc'] << 3] + p['lfo'] + [p['sync'] | p['wave'] << 1 | p['pms'] << 4, p['tr']]) + p['name'].ljust(10).encode()
    assert len(b) == 128 and max(b) < 128; return bytes(b)

INIT = dict(name='INIT VOICE', alg=0, fb=0, osc=1, lfo=[35, 0, 0, 0], wave=0, pms=3, sync=1, pr=[99] * 4, pl=[50] * 4, tr=24, op={1: dict(OFF, ol=99)})
def bank(path): ps = parse(path); assert len(ps) <= 32, len(ps); return ps, b''.join(pack(p) for p in ps + [INIT] * (32 - len(ps)))
def main():
    if sys.argv[1] == '--header':
        with open(sys.argv[2], 'w') as f:
            f.write(f'// made by tools/parrotfm/bank.py from banks/*.txt: the plugin\'s banks, 32 sounds of 128 bytes each\n#pragma once\n#include "song.h"\nconst uint8_t fm_banks[{len(sys.argv) - 3}][4096] = {{\n')
            for a in sys.argv[3:]: d = bank(a)[1]; f.write('{\n' + ''.join(','.join(map(str, d[i:i + 64])) + ',\n' for i in range(0, 4096, 64)) + '},\n')
            f.write('};\n')
        return
    ps, d = bank(sys.argv[1]); open(sys.argv[2], 'wb').write(b'\xF0\x43\x00\x09\x20\x00' + d + bytes([-sum(d) & 127, 0xF7]))
    print(len(ps), 'sounds:', ', '.join(p['name'] for p in ps))
main()
