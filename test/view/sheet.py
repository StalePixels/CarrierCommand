#!/usr/bin/env python3
"""All models of the view beside the original's own drawing of the same scene. usage: sheet.py OUT.png"""
import sys

from viewhost import LENGTH, STATE, View, image
from machine import Machine                                     # noqa: E402  viewhost has its folder


def b2(v): return [v & 255, v >> 8 & 255]
def b3(v): return [v & 255, v >> 8 & 255, v >> 16 & 255]


class Scene:
    """A state with nothing in it. The camera is a thing with record 23."""

    def __init__(self, x=0, height=300, y=0, pitch=0, heading=0, roll=0, flies=True, mode=20):
        self.s = bytearray(LENGTH)
        self.put(0xB8F9, *b2(0xBFE0))
        self.put(0xB735, 96, 0)
        self.put(0xB753, mode // 5, mode % 5, mode)
        self.put(0xB95A, *b2(0xBC00))
        self.thing(23, 10, x, height, y, pitch, heading, roll, 0xE9 if flies else 0xE1)
        self.put(0xB723, *self.s[0xBFE0 - STATE:0xBFEE - STATE])

    def put(self, a, *v):
        self.s[a - STATE:a - STATE + len(v)] = bytes(x & 255 for x in v)

    def thing(self, n, kind, x, height, y, pitch=0, heading=0, roll=0, flags=9, side=0):
        self.put(0xBD00 + 32 * n, flags, *b3(x), *b2(height), *b3(y), pitch, *b2(heading), roll, kind)
        self.put(0xBD00 + 32 * n + 25, side)

    def island(self, *levels):
        """Bytes 2 to 5 of its record. It lies at 0, 0 with a building for each level."""
        self.put(0xBC02, *levels)
        self.thing(0, 0, 0, 0, 0, flags=1)
        self.thing(2, 3, -1403, 0, 1403, flags=0x11)
        if levels[0] >> 5 & 3:
            self.thing(3, 3 + (levels[0] >> 5 & 3), 1403, 0, 0, flags=0x11)
        self.thing(5, 2, -1403, 0, -1403, flags=0x11)


class Original:
    def __init__(self):
        m = self.m = Machine()
        m.run(0xC008)
        m.reg('pc', 0xC0FB)
        m.reg('f', 0)
        m.poke(0xC0FB, 0xC9, bank=7)
        m.poke(0xB755, 5)
        m.poke(0x8585, 0xFB, 0xED, 0x4D)        # the interrupt does nothing
        m.frames(150)
        m.tap('a', 10, 60)
        m.run(0x8715)
        m.poke(0x4000, 0xF3, 0x01, 0xFD, 0x7F, 0x3E, 0x10, 0xED, 0x79, 0xC9)
        m.reg('sp', 0x7F80)
        m.call(0x4000)

    def picture(self, state, sea=False, camera=False):
        """192 x 96, black ink on the paper of the game."""
        from PIL import Image
        m = self.m
        m.poke(STATE, *state)
        m.poke(0xB8F1, 0)                       # bank 0 stays
        m.poke(0x6000, *[0] * 2304)
        if camera:                              # the thing at (0xB8F9) has it
            m.poke(0xB757, 1)
            m.poke(0xA2E9, 0xC9)
            page, live = m.peek(0xB754), m.peek(0xBB4C)
            m.poke(0xB754, 0)
            m.poke(0xBB4C, 1)
            m.reg('sp', 0x7F80)
            m.reg('iff', 0)
            m.call(0xA209)
            m.poke(0xB754, page)
            m.poke(0xBB4C, live)
        for a in (0xF6C0, *((0xE253,) if sea else ()), 0xC004):
            m.reg('sp', 0x7F80)
            m.reg('iff', 0)
            m.call(a, tstates=70908 * 60)
        b = m.bytes(0x6000, 2304)
        im = Image.new('RGB', (192, 96), (0, 255, 255))
        px = im.load()
        for i in range(96 * 192):
            if b[i >> 3] << (i & 7) & 128:
                px[i % 192, i // 192] = 0, 0, 0
        return im


RADIUS = {8: 32, 9: 67, 10: 73, 11: 73, 12: 67, 13: 99, 14: 67, 15: 73, 16: 40, 17: 46, 18: 26, 19: 21, 20: 63}


def scenes():
    for t in range(8, 21):
        for heading in (0x1800, 0x7400):
            d = max(RADIUS[t] * 4.6, 110)
            s = Scene(pitch=14)
            s.thing(6, t, 0, 300 - int(d * .33), int(d * .94), heading=heading)
            yield f'type {t}', s
    for t in (10, 11, 12):
        s = Scene(height=60)
        s.thing(6, t, 0, 160, 330, pitch=5 if t < 12 else 0, heading=0x5000, roll=20 if t < 12 else 0)
        yield f'type {t} from below', s
    for t in (10, 11, 12):                      # and from far away, as the picture has them there
        for d, heading in ((1300, 0x1800), (1300, 0x7400), (1300, 0xC000)):
            s = Scene(pitch=8)
            s.thing(6, t, 0, 300 - d // 6, d, heading=heading)
            yield f'type {t} far', s
    for name, levels in (('defence', (0xBF, 0x80, 0x80, 0)), ('growing', (0xA0, 5, 5, 0)), ('resource', (0xC0, 0xA0, 0x80, 0x24)),
                         ('factory', (0xE0, 0xA0, 0x80, 0x80)), ('growing', (0xE0, 9, 9, 0)), ('growing', (0xC0, 0x12, 0x5, 0))):
        for x, h, y, heading, p in ((-1403, 260, 300, 0, 6), (3200, 900, -3200, 0xE000, 8), (1403, 200, -900, 0, 5)):
            s = Scene(x, h, y, p, heading)
            s.island(*levels)
            yield name, s
    for side in (0, 1):
        for x, h, y, heading, p in ((900, 40, -900, 0xE000, 0), (900, 300, -900, 0xE000, 9), (-300, 200, 1500, 0x7000, 4), (0, 500, -1600, 0, 12)):
            s = Scene(x, h, y, p, heading)
            s.thing(4 if side else 1, 1, 0, 48, 0, side=side, flags=1)
            yield ('enemy' if side else 'own') + ' carrier', s


def main():
    from PIL import Image, ImageDraw
    v, o, cells = View(), Original(), []
    for name, s in scenes():
        v.state(s.s, True)
        cells.append((name, image(v.make()), o.picture(s.s)))
    across = 4
    out = Image.new('RGB', (across * 392, (len(cells) + across - 1) // across * 112), (60, 60, 60))
    d = ImageDraw.Draw(out)
    for i, (name, a, b) in enumerate(cells):
        x, y = i % across * 392 + 2, i // across * 112
        d.text((x, y + 1), name, fill=(255, 255, 255))
        out.paste(a, (x, y + 13))
        out.paste(b, (x + 195, y + 13))
    out.save(sys.argv[1])


if __name__ == '__main__':
    main()
