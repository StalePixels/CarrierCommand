#!/usr/bin/env python3
"""src/view/seen.c beside the original's own code: random scenes in the Z80 core. The whole
state must be the same after each. usage: seen.py [scenes] [seed]"""
import ctypes
import os
import random
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, os.path.join(ROOT, 'test', 'core'))
from machine import Machine                                     # noqa: E402

STATE, LENGTH = 0xB700, 0x900
# What only the original's drawing uses: angles and sizes of the model in hand, a sine and a cosine.
SCRATCH = {0xB747, 0xB75D, 0xB75E, *range(0xB74C, 0xB750), *range(0xB94A, 0xB950)}
DRAWN = (0, 1, 2, 3, 4, 5, 6, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20)


def library():
    out = os.path.join(ROOT, 'build', 'test', f'seen{os.getpid()}.dylib')
    os.makedirs(os.path.dirname(out), exist_ok=True)
    main = 'uint8_t mem[65536];'
    subprocess.run(['clang', '-x', 'c', '-', '-O2', '-Wall', '-Wextra', '-shared', '-fPIC', '-DHOST', '-fno-common', '-fsanitize=undefined', '-fsanitize-trap=undefined',
                    '-fno-sanitize=alignment', '-I' + os.path.join(ROOT, 'src'), '-I' + os.path.join(ROOT, 'src', 'view'),
                    os.path.join(ROOT, 'src', 'view', 'seen.c'), '-o', out], check=True,
                   input=('#include <stdint.h>\n' + main).encode())
    lib = ctypes.CDLL(out)
    os.unlink(out)
    lib.seen_sight.restype = ctypes.c_void_p
    return lib


class Both:
    def __init__(self):
        self.lib = library()
        self.mem = (ctypes.c_uint8 * 65536).in_dll(self.lib, 'mem')
        self.m = Machine()
        m = self.m
        table = (ctypes.c_uint8 * 1536).in_dll(self.lib, 'seen_table')
        table[:] = m.bytes(0x6B00, 768) + m.bytes(0x5D00, 768)
        # past the word of the manual, to the title page, and into the action game
        m.run(0xC008)
        m.reg('pc', 0xC0FB)
        m.reg('f', 0)
        m.poke(0xC0FB, 0xC9, bank=7)
        m.poke(0xB755, 5)
        m.poke(0x8585, 0xFB, 0xED, 0x4D)        # the interrupt does nothing
        m.frames(150)
        m.tap('a', 10, 60)
        m.run(0x8715)
        self.start = m.bytes(STATE, LENGTH)
        # bank 0 at the top, interrupts off
        m.poke(0x4000, 0xF3, 0x01, 0xFD, 0x7F, 0x3E, 0x10, 0xED, 0x79, 0xC9)
        m.reg('sp', 0x7F80)
        m.call(0x4000)

    def set(self, state):
        self.m.poke(STATE, *state)
        self.mem[STATE:STATE + LENGTH] = list(state)

    def original(self, address):
        self.m.reg('sp', 0x7F80)
        self.m.reg('iff', 0)
        self.m.call(address, tstates=70908 * 60)

    def different(self):
        a, b = self.m.bytes(STATE, LENGTH), bytes(self.mem[STATE:STATE + LENGTH])
        return [(STATE + i, a[i], b[i]) for i in range(LENGTH) if a[i] != b[i] and STATE + i not in SCRATCH]


def b2(v): return [v & 255, v >> 8 & 255]
def b3(v): return [v & 255, v >> 8 & 255, v >> 16 & 255]


def scene(r, start):
    s = bytearray(start)
    def at(a, *v): s[a - STATE:a - STATE + len(v)] = bytes(v)
    near = r.choice((300, 1500, 6000, 15000, 40000))
    cx, cy = r.randint(-300000, 300000), r.randint(-300000, 300000)
    flies = r.random() < .6
    height = r.choice((r.randint(0, 200), r.randint(0, 3000)))
    s[0xBD00 - STATE:0xC000 - STATE] = bytes(768)
    for i in range(24):
        t = r.choice(DRAWN[7:])
        x, y = cx + r.randint(-near, near), cy + r.randint(-near, near)
        h, flags = r.choice((0, r.randint(0, 95), r.randint(0, 2500))), 1 | r.choice((0, 8)) | r.choice((0, 4))
        side = r.randint(0, 255)
        if i == 0: t, h = 0, 0
        elif i == 1: t, h, side = 1, 48, side & ~1
        elif i == 2: t, flags = r.choice((3, 3, 12)), flags
        elif i == 3: t = r.choice((4, 5, 6))
        elif i == 4: t, h, side = 1, 48, side | 1
        elif i == 5: t = r.choice((2, 10))
        elif r.random() < .4:                   # on the player's deck, or near it
            x, y = (int.from_bytes(s[0xBD20 + k - STATE:0xBD20 + k + 3 - STATE], 'little', signed=True) + r.randint(-900, 900) for k in (1, 6))
        if 2 <= t <= 6: flags |= 16
        if r.random() < .15: flags = r.choice((0, 3, flags & ~1))
        at(0xBD00 + 32 * i, flags | r.choice((0, 0xE0)), *b3(x), *b2(h), *b3(y), r.randint(0, 255), *b2(r.randint(0, 65535)),
           r.randint(0, 255), t, *(r.randint(0, 255) for _ in range(11)), side, *(r.randint(0, 255) for _ in range(6)))
    tilt = r.choice((0, 5, 20, 40, 128))
    at(0xB723, (0xE9 if flies else 0xE1), *b3(cx), *b2(height), *b3(cy), r.randint(-tilt, tilt) & 255, *b2(r.randint(0, 65535)),
       r.randint(-tilt, tilt) & 255, r.choice((1, 10, 12)))
    mode = r.choice((5, 10, 15, 18, 20, 23))
    at(0xB753, mode // 5, mode % 5, mode)
    at(0xB735, 96, 0)
    at(0xB8FF, r.randint(0, 3))
    at(0xB904, *b2(r.randint(0, 65535)))
    at(0xBB4F, *b2(r.randint(0, 65535)))
    at(0xB8F9, *b2(0xBD00 + 32 * r.choice((1, 1, r.randint(5, 23)))))
    at(0xB9BB, *b2(r.randint(0, 191)), *b2(r.randint(0, 95)))
    at(0xB96F, r.randint(0, 1))
    at(0xB95A, *b2(0xBC00 + 8 * r.randint(0, 31)))
    for i in range(32):
        at(0xBC02 + 8 * i, r.randint(0, 255), *(r.randint(0, 255) for _ in range(3)))
    return bytes(s)


def main():
    count = int(sys.argv[1]) if len(sys.argv) > 1 else 3000
    r = random.Random(int(sys.argv[2]) if len(sys.argv) > 2 else 1)
    b, bad, hits, nodes, eyes = Both(), 0, 0, 0, 0
    for n in range(count):
        b.set(scene(r, b.start))
        steps = [('view', 0xC004, 'view_seen'), ('sight', 0xC62C, 'seen_sight')]
        if n % 4 == 0:
            steps.insert(0, ('eye', 0xA209, 'seen_eye'))
            b.m.poke(0xB754, 0)                 # only page 0 has a camera of its own
            b.mem[0xB754] = 0
            b.m.poke(0xBB4C, 1)
            b.mem[0xBB4C] = 1
        for name, address, function in steps:
            if name == 'eye':
                keep = b.m.bytes(STATE, 0xB723 - STATE), b.m.bytes(0xB731, 0xC000 - 0xB731)
                b.m.poke(0xA2E9, 0xC9)          # the end of the camera, before the text and the colours
                b.original(address)
                b.m.poke(STATE, *keep[0])
                b.m.poke(0xB731, *keep[1])
                eyes += 1
            else:
                if name == 'view':
                    b.original(0xF6C0)
                b.original(address)
            got = getattr(b.lib, function)()
            if name == 'sight':
                nodes += b.mem[0xB722]
                want = b.m.reg('a') != 0 if b.mem[0xB722] else False
                hits += bool(got)
                if bool(got) != want:
                    print(n, 'sight', got, b.m.reg('a'))
                    bad += 1
            d = b.different()
            if d:
                bad += 1
                print(n, name, ' '.join('%04X:%02X/%02X' % x for x in d[:12]))
                break
        if bad > 12:
            break
    print(f'{n + 1} scenes, {eyes} cameras, {nodes} things in view, {hits} under the sight: {"the same" if not bad else str(bad) + " differ"}')
    return bad != 0


if __name__ == '__main__':
    sys.exit(main())
