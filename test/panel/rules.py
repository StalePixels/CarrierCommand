#!/usr/bin/env python3
"""The helpers of src/rules/helpers.c, the messages, the score, the warnings, the mouse and the pause beside the original."""
import ctypes
import random
import sys

from common import Ours, differences, seed, show, started

seed()
m, o = started('s'), Ours()
m.reg('iff', 0)
m.quiet()
START = m.save()
total = bad = 0


def compare(what, extra=()):
    global total, bad
    d = differences(o.state(), m.state()) + list(extra)
    total += 1
    if d:
        bad += 1
        if bad < 25:
            print(what, show(d))


def u16(a, v):
    m.poke(a, v & 255, v >> 8 & 255)


def things():
    full = random.random() < .5
    for n in range(24):
        r = [random.randrange(256) for _ in range(32)]
        r[0] = r[0] & 0xFE | (full or random.random() < .8)
        r[13] = random.choice((8, 8, 13, 13, 10, 12, 16, 20, 15)) if random.random() < .5 else random.choice((10, 12, 16, 20))
        r[27] = random.choice((0, 1, random.randrange(256)))
        m.poke(0xBD00 + 32 * n, *r)


BANKS = {0xEA04: 6, 0xDAA0: 6, 0xE36E: 6, 0xEB8B: 6, 0xFA3C: 0}


def call(at, **registers):
    if at in BANKS:
        m.value('p7ffd', ctypes.c_uint8).value = 0x10 | BANKS[at]
        m.lib.repage()
    m.call(at, **registers)
    m.reg('iff', 0)


def free():
    things()
    o.load(m)
    call(0xEA04)
    ours = o.lib.free_at()
    compare('free record', [] if ours == m.reg('hl') else [(m.reg('hl'), ours & 255, 0)])


def setup():
    things()
    r = random.randrange(256)
    at = m.bytes(0xA864, 40).index(b'\xed\x5f')
    m.poke(0xA864 + at, 0x3E, r)
    o.byte('random_value').value = r
    m.poke(0xB737, *(random.randrange(256) for _ in range(2)))
    live, t, by = (0xBD00 + 32 * n for n in random.sample(range(5, 22), 3))
    u16(0xB8F9, live)
    m.poke(0xBD94, random.randrange(256))
    kind = random.randrange(8, 21)
    value = random.randrange(1, 4) if kind in (10, 12) and random.random() < .5 else random.randrange(256)
    island = random.randrange(32)
    o.load(m)
    m.reg('ix', by)
    m.reg('iy', t)
    call(0xDAA0, a=kind, bc=island << 8 | value)
    o.lib.setup_at(t, kind, value, island, by)
    compare(f'set up of type {kind}')


def fuel():
    m.poke(0xB753, random.choice((3, 4)))
    m.poke(0xBB34, *(random.choice((0, 1, 50, 99, random.randrange(100))) for _ in range(3)), *(random.randrange(256) for _ in range(3)))
    level = 0xB8D2 + random.randrange(6)
    now = random.randrange(33)
    m.poke(level, now)
    change = random.randrange(33) - now
    o.load(m)
    call(0xE36E, a=change & 255, hl=level)
    o.lib.fuel_at(level, change)
    compare(f'fuel {change}')


def fit():
    m.poke(0xBD35, random.choice((0, 12, 13, 255, random.randrange(256))))
    m.poke(0xBD2C, random.choice((0, 2, 3, 253, 254, 128, random.randrange(256))))
    o.load(m)
    call(0xEB8B)
    yes = m.reg('f') & 1
    compare('carrier test', [] if o.lib.carrier_fit() == yes else [(0, 1 - yes, yes)])


def line():
    m.poke(0xB913, random.choice((0, 0, 1, 2, 20)))
    m.poke(0xB990, random.choice((0, 0, 0, 1)))
    m.poke(0xB929, random.randrange(4), random.randrange(4))
    u16(0xB92B, random.choice((0, 0, 1, 12, 9999, 10000, random.randrange(65536))))
    u16(0xB92D, random.choice((0, 5, 80, 9999, random.randrange(10000))))
    u16(0xB911, random.choice((0xB914, 0xDF9C)))
    m.poke(0xB91B, *(random.randrange(48, 58) for _ in range(14)))
    m.poke(0xBC02, random.randrange(256))
    u16(0xB95A, 0xBC00)
    o.load(m)
    for _ in range(random.randrange(1, 6)):
        k = random.randrange(6)
        v = random.choice((10, 50, 1000, 10000, random.randrange(10001)))
        if k == 0:
            call(0xAB5B, hl=v)
            o.lib.score_add(v)
        elif k == 1:
            call(0xAB51, hl=v)
            o.lib.score_add_island(v)
        elif k == 2:
            text = random.choice((0xDF9C, 0xE2E1, 0xDEB3))
            call(random.choice((0xAAC4,)), hl=text)
            o.lib.message(text)
        elif k == 3 and random.random() < .2:
            call(0xAAB6, hl=0xE1E1)
            o.lib.message_last(0xE1E1)
        else:
            call(0xAAEF)
            o.lib.message_pass()
        compare(f'message line, step {k}')


def warn():
    m.poke(0xBB10, *(random.choice((0, 128, 120, 200, random.randrange(256))) for _ in range(32)))
    age = 0xBB10 + random.randrange(32)
    for text in (0xAE6A, 0xAE6C, 0xAEA0):
        m.poke(text, 0xE0 + random.randrange(4))
    o.load(m)
    if random.random() < .5:
        call(0xAC92, hl=age)
        new = m.reg('f') & 1
        compare('warning', [] if o.lib.warning(age) == new else [(age, 1 - new, new)])
        return
    k = random.randrange(3)
    text, age, island = (0xAE6A, 0xAE6C, 0xAEA0)[k], (0xBB2B, 0xBB2C, 0xBB2F)[k], random.randrange(4)
    call(0xAC5D, a=island, hl=age, de=text)
    o.lib.warning_island(island, age, text)
    compare('warning about an island', [(0xAE00, 0, 0)] * (o.orig(2, 0xAE60, 80) != m.bytes(0xAE60, 80)))


def mouse():
    """The core has no mouse: its four reads get a value in their place."""
    m.poke(0xB748, 2)
    m.keys('')
    (ctypes.c_uint8 * 8).in_dll(o.lib, 'rows')[:] = m.rows[:]
    m.poke(0xB733, random.randrange(8, 248), random.randrange(8, 176))
    m.poke(0xB936, 0)
    m.poke(0xB753, 3, 0, 15)
    m.poke(0xB758, 1)
    m.poke(0xBB4C, 1)
    m.poke(0xB751, random.choice((0, 2, 4)))
    x, y, buttons = random.randrange(256), random.randrange(256), random.randrange(4) | 0xFC
    for at, v in ((0xA1C6, x), (0xA1CF, y), (0xA095, buttons), (0xA0C9, buttons)):
        m.poke(at, 0x3E, v)
    m.poke(0x8D68, 0xC9)
    m.poke(0xA6E9, 0xC9)
    m.poke(0xA6BD, 0xC9)
    m.poke(0x8585, 0xED, 0x73)
    m.poke(0x8706, 0x00, 0xC9)
    m.poke(0xA771, random.randrange(2))
    o.load(m)
    o.byte('warning_wait').value = m.peek(0xA980)
    for name, v in (('mouse_x', x), ('mouse_y', y), ('mouse_buttons', buttons)):
        o.byte(name).value = v
    call(0x8585)
    o.lib.panel_tick()
    compare('mouse', [] if o.byte('pointer_shown').value == m.peek(0xA771) & 1 else [(0xA771, 0, 0)])


def readout():
    page = random.choice((5, 10, 15, 20, 6))
    m.poke(0xB753, page // 5, page % 5, page)
    live = random.choice((0xBD20, 0xBDA0))
    u16(0xB8F9, live)
    m.poke(live, *(random.randrange(256) for _ in range(12)))
    u16(0xBB4F, random.randrange(65536))
    m.poke(0xB92F, random.choice((1, 6, 11, 0, random.randrange(16))))
    turn = (m.peek(0xB92F) - 1) & 15
    m.poke(0xA771, 0)
    o.load(m)
    call(0xFA3C)
    o.lib.panel_readout()
    extra = []
    if page % 5 == 0 and turn in (0, 5, 10):
        if turn == 0:
            h = ctypes.c_uint16.in_dll(o.lib, 'readout_heading').value
            ours, theirs = '%03d' % (h + (h >> 2) + (h >> 3) + (h >> 5) >> 8), m.bytes(0xAD8B, 3).decode()
        else:
            v = ctypes.c_int16.in_dll(o.lib, 'readout_x' if turn == 5 else 'readout_y').value
            ours, theirs = '%s%04d' % ('-' if v < 0 else '+', abs(v) % 10000), m.bytes(0xAD8F, 5).decode()
        if ours != theirs:
            extra = [(turn, 0, 0)]
            print(ours, theirs)
    compare('position', extra)


for _ in range(int(sys.argv[2]) if len(sys.argv) > 2 else 3000):
    for check in (free, setup, setup, fuel, fit, line, warn, mouse, readout):
        m.restore(START)
        m.poke(0xB990, 0)
        check()
print(f'{total} cases: {bad} differ')
sys.exit(bad != 0)
