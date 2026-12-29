"""Scenes of real play for the tests of the view: the state after each of some passes of the original's own rules,
in the Z80 core. scenes() gives {name: [state, ...]}, each state the 0x900 bytes from 0xB700."""
import os
import pickle
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, os.path.join(ROOT, 'test', 'core'))
from machine import Machine                                     # noqa: E402

STATE, LENGTH, PASSES = 0xB700, 0x900, 10


class Play:
    def __init__(self):
        m = self.m = Machine()
        m.run(0xC008)
        m.reg('pc', 0xC0FB)
        m.reg('f', 0)
        m.poke(0xC0FB, 0xC9, bank=7)
        m.poke(0xB755, 5)
        m.frames(150)
        m.tap('a', 10, 60)
        m.reg('iff', 0)
        m.poke(0x8709, 0xF3, 0x01, 0xFD, 0x7F, 0x3E, 0x16, 0xED, 0x79, 0xC9)     # bank 6
        m.call(0x8709)
        m.poke(0xB8F1, 6)

    def rules(self, passes=1):
        for _ in range(passes):
            self.m.reg('iff', 0)
            self.m.call(0xC79C)

    def put(self, n, **fields):
        """b9=5 is a byte at 9 of record n, w a word, t three bytes."""
        for f, v in fields.items():
            for j in range({'b': 1, 'w': 2, 't': 3}[f[0]]):
                self.m.poke(0xBD00 + 32 * n + int(f[1:]) + j, v >> 8 * j & 255)

    def add(self, kind, c, parent=1, b=0, **fields):
        m = self.m
        m.call(0xEA04)
        a = m.reg('hl')
        m.poke(a, *m.bytes(0xBD00 + 32 * parent, 14))
        m.call(0xDAA0, iy=a, a=kind, bc=b << 8 | c)
        n = (a - 0xBD00) // 32
        self.put(n, **fields)
        return n

    def manta(self, x, height, y, heading, speed=80, **fields):
        """The player's Manta 1, free, with its stick."""
        n = self.add(10, 1, b24=200, b30=100, b26=3)
        self.put(n, t1=x, w4=height, t6=y, b10=0, b11=heading, b21=speed, b23=speed, b25=1, b0=11, **fields)
        self.m.poke(0xBB7A, 2)
        self.m.poke(0xBB70, *(0xBD00 + 32 * n).to_bytes(2, 'little'))
        self.look(n, 20)
        return n

    def ship_near(self, x, y):
        """The player's carrier within the range of its machines."""
        self.put(1, t1=x + 5000, t6=y - 7000)

    def look(self, n, mode):
        self.m.poke(0xB8F9, *(0xBD00 + 32 * n).to_bytes(2, 'little'))
        self.m.poke(0xB753, mode // 5, mode % 5, mode)

    def island(self, base, *levels):
        """The island of record 0, with its levels. Gives its place."""
        at = self.m.word(0xB95A)
        self.m.poke(at + 2, base, *levels)
        return self.place(0)

    def place(self, n):
        b = self.m.bytes(0xBD00 + 32 * n, 9)
        return int.from_bytes(b[1:4], 'little', signed=True), int.from_bytes(b[6:9], 'little', signed=True)

    def state(self):
        return self.m.bytes(STATE, LENGTH)


def start(p):
    p.rules(4)


def turret(p):
    p.look(1, 10)
    p.m.poke(0xB8FF, 1)
    p.m.poke(0xBB4F, 0, 8)
    p.rules(3)


def on_the_deck(p):
    n = p.add(10, 1, b27=0x1E, b24=100, b30=100, b23=40, b26=1, b28=10, w4=153)
    p.m.poke(0xBB7A, 1)
    p.m.poke(0xBB70, *(0xBD00 + 32 * n).to_bytes(2, 'little'))
    p.m.call(0xD32C, ix=0xBD00 + 32 * n)
    p.look(n, 20)
    p.put(n, b0=11)
    p.rules(3)


FULL = 0xA0, 0xA0, 0x80        # a finished island


def over_an_island(p):
    x, y = p.island(0xE1, *FULL)
    p.ship_near(x, y)
    p.manta(x + 700, 800, y - 4200, 0xF8, b9=1)
    p.rules(2)


def along_the_island(p):
    """Low, in the direction of the runway, the buildings and the mountain in view."""
    x, y = p.island(0xC1, *FULL)
    p.ship_near(x, y)
    p.manta(x + 3300, 300, y + 1500, 0xC2, 40, b9=0)
    p.rules(2)


def both_carriers(p):
    x, y = p.place(1)
    p.put(4, t1=x + 900, t6=y + 2600, b10=0, b11=0x30, b21=10, b0=1, b30=250)
    p.manta(x - 500, 420, y - 1500, 4, 40, b9=4)
    p.rules(3)


def turning(p):
    x, y = p.place(1)
    p.manta(x + 1700, 330, y + 1500, 0x98, 60, b9=2, b12=30)
    p.rules(2)


def missiles(p):
    x, y = p.place(1)
    p.put(4, t1=x + 200, t6=y + 3000, b10=0, b11=0x40, b21=10, b0=1, b30=250)
    n = p.manta(x, 300, y - 900, 0, 30)
    for i, (dx, dz, dy) in enumerate(((-160, 40, 500), (150, -30, 700), (40, 120, 1100), (-60, 0, 1500))):
        s = p.add(16 if i & 1 else 13, 0xC0, n)
        p.put(s, t1=x + dx, w4=300 + dz, t6=y - 900 + dy, b9=0, b10=0, b11=250 + 4 * i, b0=9, b27=5, b21=75, b22=0, b23=0)
    for i, (dx, dz, dy) in enumerate(((-300, 100, 900), (260, 160, 1300))):
        s = p.add(11, 1, 4)
        p.put(s, t1=x + dx, w4=300 + dz, t6=y - 900 + dy, b9=0, b10=0, b11=0x50 + 90 * i, b12=20, b0=9, b21=80, b23=80, b30=100)
    p.rules(1)
    for i in range(7):                          # one of the machines comes apart
        s = p.add(8, 0, n)
        p.put(s, t1=x + 300 + 25 * i, w4=360 + 9 * i, t6=y + 10 * i, b9=37 * i, b11=61 * i, b12=17 * i, b0=9, b22=40 + 5 * i,
              b21=(i * 40 - 120) >> 2, b23=(i * 90 & 127) - 60, b24=7 * i - 20, b25=5 * i - 15, b27=1)


def walrus_ashore(p):
    x, y = p.island(0xA1, 0xA5, 9, 6)
    p.ship_near(x, y)
    n = p.add(12, 1, b24=200, b30=100, b26=3)
    p.put(n, t1=x + 2700, w4=60, t6=y - 900, b10=0, b11=0xD8, b21=15, b23=15, b25=1, b0=3)
    p.m.poke(0xBB77, 2)
    p.m.poke(0xBB69, *(0xBD00 + 32 * n).to_bytes(2, 'little'))
    p.look(n, 15)
    for i, k in enumerate((15, 11, 12)):
        s = p.add(k, 1, 0)
        p.put(s, t1=x + 1900 - 300 * i, w4=20 if k == 15 else 60 + 200 * (k == 11), t6=y - 500 + 250 * i, b11=0x40 * i + 0x20, b30=100)
    p.rules(2)


ALL = start, turret, on_the_deck, over_an_island, along_the_island, both_carriers, turning, missiles, walrus_ashore


def scenes():
    keep = os.path.join(ROOT, 'build', 'test', 'view_scenes.pickle')
    if os.path.exists(keep) and os.path.getmtime(keep) > os.path.getmtime(__file__):
        with open(keep, 'rb') as f:
            return pickle.load(f)
    out = {}
    for f in ALL:
        p = Play()
        f(p)
        states = [p.state()]
        for _ in range(PASSES - 1):
            p.rules()
            states.append(p.state())
        out[f.__name__.replace('_', ' ')] = states
    with open(keep, 'wb') as f:
        pickle.dump(out, f)
    return out
