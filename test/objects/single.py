#!/usr/bin/env python3
"""Each routine of the things alone against the original, on random states. After each call the whole state is the
same. Each routine is a job of its own, side by side. usage: single.py [cases] [seed] [routine]"""
import ctypes
import multiprocessing
import random
import sys

from common import Pair, Report
from scenes import Scene, CARRIER, ENEMY, ISLAND

A, B = 0xBDC0, 0xBE00


def thing(s, r, at=A, kinds=(1, 10, 11, 12, 13, 16, 17, 18, 19, 20)):
    """A record with any numbers, near something."""
    for i in range(32):
        s[at + i] = r.randrange(256)
    kind = r.choice(kinds)
    s[at + 13] = kind
    s[at] = 1 | r.choice((0, 8))
    s.near(at, r.choice((CARRIER, ENEMY, ISLAND)) + 1, r.choice((300, 3000, 40000)))
    s.word(at + 4, r.choice((r.randrange(-300, 2300), r.randrange(0, 200), r.randrange(1900, 2100))))
    if r.random() < .6:
        s[at + 9], s[at + 12] = r.randrange(-30, 31), r.randrange(-18, 19)
    if r.random() < .5:
        s[at + 21], s[at + 23] = r.randrange(-20, 127), r.randrange(-20, 127)
    if kind in (10, 12):
        s[at + 25] = s[at + 25] & 0xFC | r.randrange(1, 4)
    return at


def target(s, r):
    b = thing(s, r, B, (1, 2, 3, 4, 5, 6, 10, 12, 16, 20))
    s[B] = r.choice((1, 1, 1, 0))
    s.near(B, A + 1, r.choice((300, 9000, 40000)))
    s.word(A + 22, b)
    s[A + 31] = s[B + 13] if r.random() < .8 else r.randrange(21)
    return b


def one(name, address, result=None, kinds=None, **more):
    """A routine with a record in IX."""
    def case(p, s, r):
        thing(s, r, A, kinds) if kinds else thing(s, r)
        p.put(bytes(s.b))
        p.original(6, address, ix=A)
        if result:
            f = p.m.reg('f')
            want = {'carry': f & 1, 'sign': f >> 2 & 1}[result]
            got = p.function(name, p.thing(A))
            return None if got == want else (want, got)
        p.function(name, p.thing(A), result=None)
    return case


def steer(p, s, r):
    thing(s, r)
    p.put(bytes(s.b))
    angle = r.randrange(256) if r.random() < .5 else (s[A + 11] + r.randrange(-22, 23)) & 255
    p.original(6, 0xEB39, ix=A, a=angle)
    p.function('steer', p.thing(A), angle, result=None)


def climb(p, s, r):
    thing(s, r)
    height = r.randrange(2000)
    if r.random() < .6:
        s.word(A + 4, max(0, height + r.randrange(-14, 15)))
        s[A + 9] = r.randrange(-6, 7)
    p.put(bytes(s.b))
    p.original(6, 0xEBB8, ix=A, de=height)
    p.function('climb', p.thing(A), height, result=None)


def speed_limit(p, s, r):
    thing(s, r)
    limit = r.randrange(48)
    p.put(bytes(s.b))
    p.original(6, 0xF3BD, ix=A, bc=limit)
    p.function('speed_limit', p.thing(A), limit, result=None)


def target_lost(p, s, r):
    thing(s, r)
    target(s, r)
    p.put(bytes(s.b))
    p.original(6, 0xF34D, ix=A)
    want, got = ~p.m.reg('f') >> 1 & 1, p.function('target_lost', p.thing(A))
    return None if want == got else (want, got)


def aim_pitch(p, s, r):
    thing(s, r)
    b = target(s, r)
    p.put(bytes(s.b))
    borrow = r.randrange(2)
    p.original(6, 0xF364, ix=A, iy=b, f=borrow)
    want, got = p.m.reg('a') & 255, p.function('aim_pitch', p.thing(A), p.thing(b), borrow)
    return None if want == got else (want, got)


def damage_of(p, s, r):
    thing(s, r, A, range(1, 21))
    p.put(bytes(s.b))
    p.original(6, 0xFABB, iy=A)
    want = p.m.reg('a') & 255, p.m.reg('f') & 1
    got = p.function('damage_of', p.thing(A)), ctypes.c_uint8.in_dll(p.lib, 'mark').value
    return None if want == got else (want, got)


def missile_from(p, s, r):
    s.things(r.choice((.3, 1)))
    thing(s, r)
    p.put(bytes(s.b))
    p.original(6, 0xFD18, ix=A)
    want, got = p.m.reg('iy'), p.address(p.function('missile_from', p.thing(A), result=ctypes.c_void_p))
    return None if want == got else (hex(want), hex(got))


def wreck(p, s, r):
    at = r.choice((CARRIER, ENEMY, 0xBD40, 0xBD60))
    if at in (0xBD40, 0xBD60):
        s[at + 13] = 3 if at == 0xBD40 else r.randrange(4, 7)
    s.islands()
    s[0xB908] = n = r.randrange(32)
    s.word(0xB95A, 0xBC00 + 8 * n)
    s.things(r.choice((.3, 1)))
    p.put(bytes(s.b))
    p.original(6, 0xFB06, ix=B, iy=at)
    p.function('wreck', p.thing(at), result=None)


def missile_lands(p, s, r):
    s.islands()
    s[0xB908] = n = r.randrange(32)
    s.word(0xB95A, 0xBC00 + 8 * n)
    s[0xBC05 + 8 * n] = r.choice((0x80, r.randrange(16), 0))
    s[0xBC03 + 8 * n] |= 0x20
    s[ISLAND + 30] = r.randrange(60)
    thing(s, r, A, (16,))
    s[A] = 9
    x, y = s.xy(ISLAND)
    s.place(A + 1, x + r.choice((-2467, -1850, r.randrange(-2600, 2700))) + r.randrange(-3, 4))
    s.place(A + 6, y + r.choice((2290, 1940)) + r.choice((-177, -176, -175, 175, 176, 177, r.randrange(-200, 200))))
    p.put(bytes(s.b))
    p.original(6, 0xE465, ix=A)
    p.function('missile_lands', p.thing(A), result=None)


def camera(p, s, r):
    """The camera before a pass and the way back, with the vehicle in any state. The original draws a text or noise."""
    view = r.randrange(1, 5)
    s.view(view, r.choice((0, 0, 0, 1, 3)))
    s[0xBB4C] = r.randrange(2)
    live = thing(s, r, A, ({1: 1, 2: 1, 3: 12, 4: 10}[view],))
    if view < 3:
        live = CARRIER
        for i in (9, 10, 11, 12):
            s[live + i] = r.randrange(256)
        s[live + 25] = r.randrange(256) & 0xFE
    s.word(0xB8F9, live)
    s[0xBB6F], s[0xBB76] = r.randrange(1, 4), r.randrange(1, 4)
    for i in range(6):
        s[0xBB77 + i] = r.randrange(5)
    for a in (0xBB4F, 0xBB50, 0xB904, 0xB905, 0xB959):
        s[a] = r.randrange(256) if a != 0xB959 else r.randrange(2)
    s[0xB758] = 0
    p.put(bytes(s.b))
    p.original(0, 0xA209)
    p.function('camera')
    d = p.differences((0xB911, 0xB912, 0xB913))
    if d:
        return d[:8]
    for a in (0xB72C, 0xB72F):
        v = r.randrange(256)
        p.m.poke(a, v)
        p.mem[a] = v
    p.original(0, 0xA31F)
    p.function('camera_back', result=None)
    return p.differences((0xB911, 0xB912, 0xB913))[:8] or None


ROUTINES = {
    'step': one('step', 0xF3FB), 'step_straight': one('step_straight', 0xF3FE), 'step_free': one('step_free', 0xF3E4, 'sign'),
    'gain_speed': one('gain_speed', 0xF3D2), 'destroy': one('destroy', 0xFB6C), 'debris': one('debris', 0xE3D4, None, (8,)),
    'bomb': one('bomb', 0xEDE4, None, (17,)), 'virus': one('virus', 0xEE40, None, (18,)), 'pod': one('pod', 0xEE58, None, (19,)),
    'steer': steer, 'climb': climb, 'speed_limit': speed_limit, 'target_lost': target_lost, 'aim_pitch': aim_pitch,
    'damage_of': damage_of, 'missile_from': missile_from, 'wreck': wreck, 'missile_lands': missile_lands, 'camera': camera}


def play(job):
    name, cases, seed = job
    p = Pair('a')
    start = p.state()
    faults = []
    for case in range(cases):
        r = random.Random(f'{seed} {name} {case}')
        s = Scene(start, r)
        s.clear()
        s.seeds()
        p.set_r(r.randrange(256))
        wrong = ROUTINES[name](p, s, r) or p.differences()[:8]
        if wrong:
            faults.append((case, wrong))
    return name, cases, faults


def main():
    cases = int(sys.argv[1]) if len(sys.argv) > 1 else 5000
    seed = int(sys.argv[2]) if len(sys.argv) > 2 else 1
    names = [n for n in ROUTINES if len(sys.argv) < 4 or sys.argv[3] == n]
    report = Report()
    with multiprocessing.Pool(6) as pool:
        for name, count, faults in pool.imap(play, [(n, cases, seed) for n in names]):
            report.line(name, count, faults)
    report.exit()


if __name__ == '__main__':
    main()
