"""common.c: sines, product, places, bearings and ranges, and the random numbers."""
import ctypes
import random

from common import Pair, Report

p, report, r = Pair(), Report(), random.Random(1)
p.put(p.state())
A, B = 0xBE00, 0xBE40
s8 = lambda v: ((v + 128) & 255) - 128


def pair(name, n, case):
    report.line(name, n, [c for c in (case() for _ in range(n)) if c])


def both(name, got, want, info):
    return None if got == want else (name, 'original', want, 'ours', got, info)


def place(p24):
    return [p24 & 255, p24 >> 8 & 255, p24 >> 16 & 255]


def set_place(at, x, y, gap=2):
    p.m.poke(at + 1, *place(x)); p.m.poke(at + 4 + gap, *place(y))
    for i, v in enumerate(place(x)): p.mem[at + 1 + i] = v
    for i, v in enumerate(place(y)): p.mem[at + 4 + gap + i] = v


def sine():
    h, a, b = r.randrange(65536), ctypes.c_int8(), ctypes.c_int8()
    p.m.call(0xA98E, hl=h)
    p.function('sines', h, ctypes.byref(a), ctypes.byref(b))
    return both('sines', (a.value & 255) | (b.value & 255) << 8, p.m.reg('hl'), h)


def product():
    a, b = r.randrange(-127, 128), r.randrange(-128, 128)
    p.page(0)
    p.m.call(0xF747, a=a & 255, de=b & 255)
    return both('product', p.function('product', a, b, result=ctypes.c_int16) & 65535, p.m.reg('hl'), (a, b))


def island():
    a = r.randrange(-128, 128)
    p.m.call(0xA805, hl=(a & 255) << 8)
    want = p.m.reg('de') | (p.m.reg('bc') & 255) << 16
    return both('island_place', p.function('island_place', a, result=ctypes.c_int32) & 0xFFFFFF, want, a)


def two_places():
    d = [int(2 ** r.uniform(0, 23)) * r.choice((1, -1)) for _ in range(2)]
    if r.random() < .3:
        d[1] = d[0] + r.randrange(-3, 4)
    x, y = r.randrange(-900000, 900000), r.randrange(-900000, 900000)
    return x, y, x + d[0], y + d[1]


def bearing():
    x, y, x2, y2 = two_places()
    p.page(6)
    set_place(A, x, y)
    if r.random() < .5:
        set_place(B, x2, y2)
        p.m.call(0xED6D, ix=A, hl=B)
        got = p.function('bearing_to', p.thing(A), p.thing(B))
    else:
        set_place(B, x2, y2, 0)
        p.m.call(0xED77, ix=A, hl=B)
        got = p.function('bearing_to_point', p.thing(A), p.thing(B))
    return both('bearing', got, p.m.reg('a'), (x, y, x2, y2))


def angle():
    d = [r.choice((r.randrange(65536), r.randrange(300), 0x8000, 0)) for _ in range(2)]
    p.page(0)
    p.m.call(0xE84E, hl=d[0], de=d[1])
    s = [ctypes.c_int16(v).value for v in d]
    return both('angle_of', p.function('angle_of', *s), p.m.reg('a'), s)


def near():
    limit = r.choice((30, 1000, 3500, 7000, 28000, r.randrange(1, 30000)))
    x, y = r.randrange(-900000, 900000), r.randrange(-900000, 900000)
    x2, y2 = (v + r.choice((r.randrange(-limit - 3, limit + 4), r.choice((-1, 1)) * (limit + r.randrange(-1, 2)),
                            r.randrange(-90000, 90000))) for v in (x, y))
    p.page(6)
    set_place(A, x, y)
    if r.random() < .5:
        set_place(B, x2, y2)
        p.m.call(0xEBFA, ix=A, hl=B, de=limit)
        got = p.function('near_thing', p.thing(A), p.thing(B), limit)
    else:
        set_place(B, x2, y2, 0)
        p.m.call(0xEC08, ix=A, hl=B, de=limit)
        got = p.function('near_point', p.thing(A), p.thing(B), limit)
    return both('near', got, p.m.reg('f') & 1, (x, y, x2, y2, limit))


def rnd():
    p.set_r(r.randrange(256))
    p.m.call(0xA864)
    return both('rnd', p.function('rnd'), p.m.reg('a'), '') or (p.differences() or None)


for name, n, case in (('sines', 4000, sine), ('product', 6000, product), ('island_place', 1000, island),
                      ('bearings', 12000, bearing), ('angle_of', 12000, angle), ('ranges', 12000, near), ('rnd', 4000, rnd)):
    pair(name, n, case)
report.exit()
