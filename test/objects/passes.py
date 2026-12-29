#!/usr/bin/env python3
"""Whole passes in lockstep: scenes with launches, fights, landings and hits. After each pass 0xB700 to 0xBFFF is
the same as in the original. The scenes run side by side.
usage: passes.py [cases of each scene] [seed] [scene]"""
import multiprocessing
import random
import sys

from common import Pair, Report
from scenes import Scene, CARRIER, ENEMY, BUILDING, ISLAND, LISTS


def island_scene(s, r, distance=9000):
    n = s.carrier(None, distance)
    s.base_here(n)
    return n


def launches(s, r):
    s.carrier(None, 40000)
    for i in range(3):
        kind = r.choice((10, 12))
        number = r.randrange(1, 4)
        if s[{10: 0xBB7A, 12: 0xBB77}[kind] + number - 1] == 4:
            a = s.vehicle(5 + i, kind, number, s.around(CARRIER, 20), r.randrange(4), 0x60)
            s[0xB9B7] = number | (0x80 if kind == 10 else 0)
    if s[s.record(5)] & 1:
        s.live(a)
    s[0xB9B8] = r.choice((0, 1, 2, 65))
    s[0xB904] = r.randrange(2)
    s[0xB905] = r.randrange(256)
    if r.random() < .7:
        s.view(r.choice((3, 4)), 3)
    s[0xB901] = r.choice((0, 15, 0x80, 0x8F, 3))
    return 45


def vehicles(s, r):
    n = island_scene(s, r)
    for i in range(r.randrange(1, 4)):
        kind = r.choice((10, 12))
        number = r.randrange(1, 4)
        if s[{10: 0xBB7A, 12: 0xBB77}[kind] + number - 1] != 4:
            continue
        a = s.vehicle(5 + i, kind, number, s.around(CARRIER, r.choice((200, 3000, 9500, 12500, 18000))),
                      r.choice((2, 3, 3, 3, 4, 4, 5, 6)), r.choice((0, 0x10, 0x20, 0x60, 0x20)) | r.randrange(4) << 2)
        if r.random() < .5:
            s.live(a)
    return 40


def returns(s, r):
    s.carrier(None, 40000)
    s[CARRIER + 12] = r.choice((0, 0, 1, 3))
    s[CARRIER + 21] = s[CARRIER + 23] = r.choice((0, 3, 12, 13, -2))
    s[CARRIER + 26] = 0
    s[CARRIER + 25] = 0
    kind = r.choice((10, 12))
    a = s.vehicle(7, kind, 2, s.around(CARRIER, r.choice((30, 100, 1200))), r.choice((4, 4, 5)), 0x60)
    s[a + 27] = 1
    if kind == 12:
        s.word(a + 4, 30)
    if r.random() < .3:
        s.vehicle(6, kind, 1, s.around(CARRIER, 10), 0, 0x60)
    return 260 if r.random() < .3 else 60


def runway(s, r):
    s.carrier(None, 9000)
    n = (s[0xBB3D] + r.randrange(32)) % 32
    n = s.carrier(None, 7000)
    s.base_here(n)
    a = 0xBC00 + 8 * n
    s[a + 3] |= 0x20
    s[a + 5] = r.choice((0x80, 0x80, 0x80, 0x0F, 0x40, 0))
    s[CARRIER + 21] = s[CARRIER + 23] = 0
    x, y = int((s[a] - 256 * (s[a] > 127)) * 65536 / 6), int((s[a + 1] - 256 * (s[a + 1] > 127)) * 65536 / 6)
    s.island_at = x, y
    phase = r.randrange(11)
    b = s.vehicle(6, 10, r.randrange(1, 4), (x + 3300 + r.randrange(-250, 250), y + 2290 + r.randrange(-250, 250), r.choice((70, 300, 499, 60, r.randrange(60, 520)))), 3)
    s[b + 21] = s[b + 23] = r.randrange(20, 41)
    s[b + 9], s[b + 12], s[b + 11] = r.randrange(5), r.randrange(-5, 6), 0xC0 + r.randrange(-4, 5)
    if r.random() < .75:
        s[b + 25] |= 0x60
        s[b + 29] = 0x80 | phase
        s[b + 31] = r.randrange(1, 40)
        s[b + 22] = r.choice((0, 3, 0x83, 0x81))
        if phase == 1 and r.random() < .7:
            s.place(b + 1, x + r.randrange(-90, 90))
            s.place(b + 6, y + 2290 + r.randrange(-50, 50))
        if phase == 3:
            s[b + 21] = s[b + 23] = 8
            s[b + 11] = r.choice((0xC0, 0x84))
        if phase == 5:
            s[b + 21] = s[b + 23] = 0
            s[b + 11] = r.choice((0x80, 4))
        if phase == 8:
            s[b + 11] = r.choice((0, 0x3C))
        s.word(b + 4, 60)
    s.live(b)
    return 60


def fights(s, r):
    """Fighters, turrets, missiles and shots over an island."""
    n = island_scene(s, r, r.choice((6000, 9000, 20000)))
    k = 5
    for i in range(r.randrange(1, 3)):
        kind = r.choice((10, 12))
        if s[{10: 0xBB7A, 12: 0xBB77}[kind] + i] == 4:
            a = s.vehicle(k, kind, i + 1, s.around(CARRIER, 5000), 3, r.choice((0, 0x20)))
            k += 1
            if r.random() < .6:
                s.live(a)
    s[0xB9B5] = r.randrange(1, 4)
    fighters = r.randrange(4)
    s[0xB9B6] = fighters
    for i in range(fighters):
        a = s.new(k, 20, s.around(CARRIER, r.choice((1000, 4000, 8000))), (n if r.random() < .8 else r.randrange(32)) << 3 | r.randrange(1, 4) << 1 | r.randrange(2), r.randrange(10))
        s.aim(a, r.choice((CARRIER, ENEMY, 0xBDA0)), r.random() < .9)
        s[a + 24] = r.choice((250, 250, 1, 0))
        if r.random() < .3:
            s[a + 9], s[a + 12] = r.choice((0x80, 0x80, 0x84, 0x7D)), r.choice((0x80, 0x84, 0x7D, r.randrange(-9, 10)))
        k += 1
    for i in range(r.randrange(3)):
        a = s.new(k, r.choice((13, 16, 17, 18, 19, 16)), s.around(CARRIER, r.choice((300, 1500))), r.randrange(4), r.randrange(1, 8))
        s[a + 29] = r.randrange(4) | (0x40 if s[a + 13] == 13 else 0)
        s.aim(a, r.choice((CARRIER, 0xBDA0, ENEMY)), r.random() < .9)
        k += 1
    return 35


def bombs(s, r):
    """Shots, pods and vehicles on the buildings, the mountain, the runway and the carriers."""
    n = island_scene(s, r, 6500)
    a = 0xBC00 + 8 * n
    x, y = (int((s[a + i] - 256 * (s[a + i] > 127)) * 65536 / 6) for i in (0, 1))
    where = ((-1400, 1400), (1400, 0), (-1400, -1400), (0, 2290), (-2300, 1940), (0, 0))
    for k in range(5, 5 + r.randrange(2, 8)):
        dx, dy = r.choice(where)
        kind = r.choice((12, 13, 16, 16, 17, 17, 18, 18, 19, 19, 20, 11, 9))
        z = r.choice((60, 60, 20, 100, 150, 5, 700))
        spot = x + dx + r.randrange(-300, 300), y + dy + r.randrange(-250, 250), z
        if kind == 12:
            if s[0xBB77] != 4:
                continue
            b = s.vehicle(k, 12, 1, spot, 3)
        else:
            b = s.new(k, kind, spot, r.randrange(1, 4), r.randrange(256) if kind in (13, 17) else 0)
        if kind in (11, 20):
            s.aim(b, CARRIER)
        if kind == 18:
            s[b + 11], s[b + 21] = 0xC0 + r.randrange(-9, 10), 50
            s.place(b + 6, y + 1400 + r.randrange(-90, 90))
        if kind == 16:
            s[b + 23] = 0
            s[b + 9] = r.randrange(30)
        if kind == 19:
            s[b + 28] = r.choice((50, -80))
        s[b + 29] = r.randrange(4)
        if kind == 9:
            s[0xB972], s[0xB97D] = 1, 1
    if r.random() < .4:
        s[0xBC03 + 8 * n] = s[0xBC03 + 8 * n] & 0xBF | 0x20
        s[0xBC05 + 8 * n] = r.choice((0x80, 0, 0, 1, 7))
        s[ISLAND + 30] = r.randrange(30)
    return 12


def rams(s, r):
    """Hits on the two carriers, from all sides."""
    s.carrier(None, 100000)
    if r.random() < .6:
        s.near(ENEMY, CARRIER + 1, r.choice((3000, 8000, 700)))
    s[ENEMY + 30] = r.choice((250, 40, 120, 200, 3))
    s[ENEMY + 29] = r.choice((0x80, 0x9F, 0x81, 0x83, 0x87))
    for k in range(5, 5 + r.randrange(2, 9)):
        ship = r.choice((CARRIER, CARRIER, ENEMY))
        kind = r.choice((8, 9, 10, 11, 11, 12, 12, 13, 13, 14, 15, 16, 16, 17, 18, 19, 20))
        spot = s.around(ship, r.choice((300, 900)), r.choice((20, 60, 100, 126, 127, 150, 200, 221, 222)))
        if kind in (10, 12):
            number = k % 3 + 1
            if s[{10: 0xBB7A, 12: 0xBB77}[kind] + number - 1] != 4:
                continue
            a = s.vehicle(k, kind, number, spot, r.choice((0, 1, 2, 3, 4, 5)), r.choice((0, 0x80, 0x60)))
            if r.random() < .2:
                s[LISTS[kind][0] + number - 1] = 0
            if r.random() < .3:
                s.live(a)
                if r.random() < .5:
                    s[a + 11] = s[ship + 11]
                    s[a + 21] = s[ship + 21]
        else:
            a = s.new(k, kind, spot, r.randrange(4), r.randrange(3 if kind == 15 else 6))
            s[a + 27] = r.randrange(25)
            s[a + 29] = r.randrange(4) | r.choice((0, 0, 0x40, 0x80))
            s.aim(a, r.choice((CARRIER, ENEMY)))
            if kind in (9, 14):
                s[a + 25] = 1 if kind == 9 else 2
                s[0xB972 + (kind == 14)] = 1
                s[0xB97D] = 2
    return 8


def crowd(s, r):
    """Many things in one place, so that all kinds hit each other."""
    s.carrier(None, 100000)
    left = {10: 3, 12: 3, 20: 3}
    for k in range(5, 24):
        kind = r.choice((8, 10, 11, 12, 12, 13, 15, 16, 16, 17, 18, 19, 20)) if k < 22 else 14 if k == 22 else 9
        if left.get(kind, 1) == 0:
            kind = 16
        x, y = s.xy(CARRIER)
        spot = x + 3000 + r.randrange(-150, 150), y + r.randrange(-150, 150), r.choice((60, 100, 30))
        if kind in (10, 12):
            s.vehicle(k, kind, left[kind], spot, r.choice((3, 3, 0, 6)), 0)
        else:
            a = s.new(k, kind, spot, r.randrange(4), 0)
            s.aim(a, CARRIER)
            s[a + 29] = r.randrange(4) | r.choice((0, 0, 0x40, 0x80))
            s[a + 27] = r.randrange(9)
            if kind in (9, 14):
                s[a + 25], s[a + 26] = (1 if kind == 9 else 2), 2
                s[a + 30] = r.choice((250, 10, 40))
        if kind in left:
            left[kind] -= 1
    s[0xB972] = s[0xB973] = r.choice((1, 2)); s[0xB97D] = 2
    return 6


def drones(s, r):
    s.carrier(None, r.choice((3000, 60000)))
    for d, n in ((1, 23), (2, 22)):
        if r.random() < .8:
            a = s.new(n, 9 if d == 1 else 14, s.around(CARRIER, 2000, 35), d, r.choice((0, 1, 2)))
            s[a + 27] = r.randrange(1, 13)
            s[0xB971 + d] = r.choice((1, 1, 2))
            s[0xB97D] += 1
        near = r.random() < .5
        for a in (0xB973 + 2 * d, 0xB977 + 2 * d):
            s.put(a, *(r.randrange(-45, 46) if near else r.randrange(-64, 65) for _ in range(2)))
    s[0xB974] = r.randrange(2) and s[0xB97D] < 2
    s[0xBB53] = r.randrange(1, 3)
    for k in range(r.randrange(3)):
        a = s.new(5 + k, r.choice((16, 16, 12)), s.around(0xBFE0 if s[0xBFE0] & 1 else 0xBFC0, 500, 60), 1, 3)
        s.aim(a, CARRIER)
    return 60


def enemy(s, r):
    """The enemy carrier: how it sails, takes islands, and attacks."""
    s.islands()
    s.enemy()
    n = s[0xB999]
    if r.random() < .5:                             # both there
        s.carrier(n, 20000)
        s[ISLAND + 26] = 1
    else:
        s.carrier(None, 100000)
    if r.random() < .5:
        s.near(ENEMY, CARRIER + 1, r.choice((900, 3000, 9000, 29000)))
    s[ENEMY + 26] = r.randrange(7)
    s.put(ENEMY + 12, r.choice((1, 2, 200)))
    s[ENEMY + 27] = r.choice((1, 2, 254, 255))
    s[ENEMY + 29] = r.choice((0x80, 0x9F, 0x90, 0x81, 0xA3, 0x87, 0x8F)) & 0xFF
    s[ENEMY + 30] = r.choice((255, 250, 49, 129, 100, 240))
    here = 0xBC00 + 8 * n
    for k, i in ((0xB9A0, 0), (0xB9A3, 1)):
        s.place(k, int((s[here + i] - 256 * (s[here + i] > 127)) * 65536 / 6))
    goal = 0xBC00 + 8 * s[0xB9A7]
    for k, i, e in ((0xB99A, 0, 1), (0xB99D, 1, 6)):
        s.place(k, int((s[goal + i] - 256 * (s[goal + i] > 127)) * 65536 / 6))
        if s[ENEMY + 26] == 3 and r.random() < .8:
            s.place(ENEMY + e, s.where(k) + int(r.uniform(-1, 1) * 15000))
    for i in range(4):
        s[0xB9AE + i] = r.randrange(8)
    s[0xBB3D] = r.choice((n, 5))
    s[0xBB97], s[0xBB98] = r.choice((1, 232)), r.choice((0, 3))
    s[0xBB9B] = r.choice((0, 0, 1, 20))
    s[0xBB9D] = r.choice((1, 5))
    s[0xBB99], s[0xBB9A] = r.choice((0, 1, 10)), r.choice((0, 6))
    s[0xBBBE] = r.randrange(4)
    if r.random() < .6:
        kind = r.choice((10, 12))
        a = s.vehicle(5, kind, 1, s.around(ENEMY, 4000), 3)
        if r.random() < .7:
            s.live(a)
        s[0xBB4C] = r.randrange(2)
    for k in range(r.randrange(3)):
        a = s.new(8 + k, 11, s.around(ENEMY, 1500), r.randrange(1, 4) | r.choice((0, 0x80)), r.randrange(7))
        s.aim(a, r.choice((CARRIER, 0xBDA0)))
        s[0xBB9C] += 1
    s[0xB98E] = r.choice((0, 0, 0, 25))
    return 25


def shore(s, r):
    """The player's carrier runs aground and comes off, or meets a new island."""
    n = s.carrier(None, 1)
    s.base_here(n)
    x, y = s.xy(CARRIER)
    d = r.choice((5120, 5300, 5380, 5700, 9000, 40000))
    s.place(CARRIER + 1, x + r.choice((-1, 1)) * d); s.place(CARRIER + 6, y + r.randrange(-5000, 5000))
    s[CARRIER + 21] = r.randrange(-16, 47)
    s[CARRIER + 23] = s[CARRIER + 21]
    s[0xBB00] = r.choice((100, 34, 35))
    s[0xB98E] = r.choice((0, 0, 25))
    if r.random() < .5:
        for k in range(5, 24):                      # full of things: who gives way?
            a = s.new(k, r.choice((8, 8, 13, 16)) if r.random() < .8 else 13, s.around(CARRIER, 9000))
            s[a + 22] = s[a + 23] = 20
            if r.random() < .1:
                s[a] |= 0x10
    else:
        for i in range(3):
            s.view(1, 0)
    return 50


def turret_view(s, r):
    """The laser turret and its missiles."""
    s.carrier(None, 60000)
    s[CARRIER + 25] = r.choice((4, 8))
    s.word(0xBB4F, r.randrange(65536))
    s.new(5, 10, s.around(CARRIER, 3000), 1, 3)
    s.word(0xBB70, s.record(5)); s[0xBB7A] = 2
    s.live(CARRIER)
    s.view(2, 0)
    s[0xB9BA] = r.choice((10, 10, 5))
    s[0xB8F0] = r.choice((0, 20, 31, 32))
    for i in (3, 4):
        s[0xBB00 + i] = r.choice((100, 26, 27, 45, 44, 2, 1))
    s[0xBB30] = r.choice((1, 2, 10))
    return 10


def arms(s, r):
    """All weapons of the vehicles."""
    n = s.carrier(None, 9000)
    s.base_here(n)
    kind = r.choice((10, 12))
    number = r.randrange(1, 4)
    a = s.vehicle(5, kind, number, s.around(CARRIER, 4000), 3, r.choice((0x20, 0)) | r.randrange(1, 4) << 2)
    s[a + 21] = s[a + 23] = r.choice((10, 50, 60, 75, 100))
    s.new(6, 16, s.around(CARRIER, 4000), 0, 0)
    s[s.record(6) + 23] = 255
    s.live(a)
    s.view(4 if kind == 10 else 3, 0)
    s[0xB9BA] = s[0xB755]
    s[0xB9D3 + number] = r.choice((0, 1, 40))
    for i in range(3):
        s[LISTS[kind][3] + 4 * (number - 1) + i] = r.choice((255, 0, 1, 1, 2, 3)) if kind == 10 else r.choice((255, 0, 1, 1, 2, 3, 4, 5, 6))
    return 12


def full(s, r):
    """The player fires while no record is free."""
    arms(s, r)
    for k in range(7, 22):
        a = s.new(k, r.choice((8, 8, 13, 16, 17, 10, 12, 20, 15)) if k == 21 or r.random() < .4 else 13, s.around(CARRIER, 9000, 1500), 0, 1)
        s[a + 22] = s[a + 23] = 0
        if s[a + 13] in (10, 12):
            s[a + 25] = 3
            for lists in LISTS.values():
                s.word(lists[1] + 4, a)
        if s[a + 13] == 20:
            s.aim(a, CARRIER)
    s[0xB9B9], s[0xB7C5] = 12, 0
    return 3


def docks(s, r):
    """A Walrus or a Manta is a few units from its place at the carrier, and others wait there."""
    from math import cos, pi, sin
    s.carrier(None, 40000)
    s[CARRIER + 12], s[CARRIER + 26], s[CARRIER + 25] = r.choice((0, 0, 0, 3)), 0, 0
    s[CARRIER + 21] = s[CARRIER + 23] = r.choice((0, 0, 0, 12, 13, 40, -2))
    x, y = s.xy(CARRIER)
    h = s[CARRIER + 11] * pi / 128
    kind = r.choice((10, 12, 12))
    d = 952 if kind == 12 else 0
    a = s.vehicle(7, kind, 2, (int(x - d * sin(h)) + r.randrange(-12, 13), int(y - d * cos(h)) + r.randrange(-12, 13), 30 if kind == 12 else 250), 4, 0x60)
    s[a + 21], s[a + 27] = r.choice((0, 1)), 1
    if r.random() < .2:
        s.vehicle(6, kind, 1, s.around(CARRIER, 10), 0, 0x60)
    return 300 if r.random() < .2 else 30


def homing(s, r):
    """A fighter comes home, or finds no home."""
    n = s.carrier(None, 9000)
    s.base_here(n)
    a = 0xBC00 + 8 * n
    s[a + 2] = s[a + 2] & 0x18 | 0xA0 | r.choice((1, 2))
    s[a + 4] = 0x80 if r.random() < .85 else 5
    x, y = (int((s[a + i] - 256 * (s[a + i] > 127)) * 65536 / 6) for i in (0, 1))
    d = r.choice((1050, 320, 40, 20))
    s[0xB9B6] = 1
    s.new(6, r.choice((13, 16, 10)), s.around(CARRIER, 9000), 1, 3)
    if s[s.record(6) + 13] == 10:
        s.word(0xBB70, s.record(6)); s[0xBB7A] = 2
    s.aim(s.record(6), CARRIER)
    b = s.new(7, 20, (x + 1400 + r.randrange(-d, d + 1), y + r.randrange(-d, d + 1), r.choice((190, 210, 390, 500, 100))), n << 3 | 6 | r.randrange(2), r.choice((6, 7, 8, 8)))
    s.aim(b, CARRIER)
    s[b + 21], s[b + 24], s[b + 12] = r.choice((20, 30, 34, 60)), 250, r.randrange(-6, 7)
    s[BUILDING + 21] = 3
    return 12


def takes(s, r):
    """The enemy carrier takes an island."""
    s.islands()
    s.enemy()
    n = r.choice((0, 31, r.randrange(32), r.randrange(32)))
    s.carrier(n if r.random() < .5 else None, 20000)
    s[0xB999] = n
    s[0xBC02 + 8 * n] = s[0xBC02 + 8 * n] & 0x78 | r.choice((1, 1, 4)) | 0x80
    s[ENEMY + 26] = 5
    s[ENEMY + 12] = s[ENEMY + 27] = 1
    s[ENEMY + 29] = 0x80
    k = r.randrange(5)
    s.put(0xB9AE, 1, r.choice((k // 2, k // 2 + 1, 0)), k, r.choice((2 * k, 2 * k, 2 * k + 1, 1)))
    s[0xBB3D] = r.choice((n, 5)); s[0xBB3B] = s[0xBB3D] << 3
    return 2


def hunts(s, r):
    """The enemy carrier looks for a target for its missiles."""
    s.carrier(None, 100000)
    s.near(ENEMY, CARRIER + 1, r.choice((3000, 12000)))
    s[ENEMY + 26], s[ENEMY + 29], s[ENEMY + 30] = 0, r.choice((0x83, 0x87, 0x8F)), 250
    s[ENEMY + 12] = 200
    s.put(0xBB99, r.choice((1, 10)), r.choice((0, 6)), 0)
    a = s.vehicle(5, r.choice((10, 12)), 1, s.around(ENEMY, 3000), 3)
    s.vehicle(6, r.choice((10, 12)), 2, s.around(ENEMY, 3000), 3)
    s.live(a)
    s[0xBB4C] = r.randrange(2)
    return 60


def circling(s, r):
    """Orders of the vehicles, from any bank."""
    s.carrier(None, 100000)
    for i in range(3):
        kind = r.choice((10, 12))
        if s[{10: 0xBB7A, 12: 0xBB77}[kind] + i] == 4:
            a = s.vehicle(5 + i, kind, i + 1, s.around(CARRIER, 5000), 3, 0x60)
            s[a + 12] = r.randrange(-128, 128)
    return 40


def voyage(s, r):
    """A long run of a game: vehicles and drones out with orders, the enemy on its way to the player."""
    s.carrier(None, 12000)
    s[CARRIER + 25], s[CARRIER + 26] = 0x60, 0
    s[0xBB36], s[0xB86C] = 90, 2
    s[ISLAND + 26] = 1
    for i, kind in enumerate((10, 12, 10, 12)):
        a = s.vehicle(5 + i, kind, i // 2 + 1, s.around(CARRIER, 20), 1, 0x60)
        s[a + 24], s[a + 30], s[a + 27] = 255, 100, 25
        s[LISTS[kind][2] + 7 * (i // 2)] = r.randrange(3)
    s.near(ENEMY, CARRIER + 1, 25000)
    s[ENEMY + 26], s[ENEMY + 27] = r.choice((0, 1)), 1
    s[0xB974], s[0xBB53], s[0xB97D] = 1, 1, 1
    s[0xB972] = 1
    s.put(0xB979, 0, 50)
    return 1200 if r.random() < .15 else 60


SCENES = (voyage, turret_view, arms, full, docks, homing, takes, hunts, circling, launches, vehicles, returns, runway, fights, bombs, rams, crowd, drones, enemy, shore)


def things(state, faults):
    """The records with a fault, as they were before the pass."""
    out = []
    for n in range(24):
        at = 0xBD00 + 32 * n
        if any(at <= int(f[0], 16) < at + 32 for f in faults if f[0][0] == 'B'):
            out.append(f'{n} type {state[at - 0xB700 + 13]}: {state[at - 0xB700:at - 0xB700 + 32].hex(" ")}')
    return out


class Case:
    """One case of a scene: its state is in both, and `count` passes follow."""

    def __init__(self, p, starts, name, seed, case):
        scene = next(f for f in SCENES if f.__name__ == name)
        r = self.r = random.Random(f'{seed} {name} {case}')
        s = Scene(r.choice(starts), r)
        s.clear()
        s.view(1, 0)
        s.seeds()
        self.count = scene(s, r)
        self.shown = int(r.random() < .3)
        p.put(bytes(s.b), self.shown)
        for at, bank, most in ((0xCAFB, 6, 5), (0xD7DC, 6, 4), (0xCB2E, 7, 20), (0xD9CE, 3, 50), (0xC4F8, 3, 15)):
            p.m.poke(at, r.randrange(1, most + 1), bank=bank)
        x, y = s.island_at or s.xy(ISLAND)
        p.same_outside([v for q in (x, y + 2290) for v in (q & 255, q >> 8 & 255, q >> 16 & 255)])

    def numbers(self):
        """For the next pass: the byte for the random numbers, the answer of the sight, is there a click."""
        r = self.r
        return r.randrange(256), int(r.random() < .5), r.random() < .3


def play(job):
    """One scene: its name, the number of passes and cases, the faults, and which code of the original ran."""
    name, cases, seed = job
    first = Pair('s').state()
    p = Pair('a')
    starts = first, p.state()
    ran = p.m.array('ran')
    ran[:] = bytes(131072)
    faults, passes = [], 0
    for case in range(cases):
        c = Case(p, starts, name, seed, case)
        for n in range(c.count):
            byte, sight, click = c.numbers()
            p.set_r(byte)
            p.set_sight(sight)
            before = p.state()
            p.original(6, 0xC79C)
            p.function('objects_pass', result=None)
            if click:
                p.m.poke(0xB751, 1)
                p.mem[0xB751] = 1
                p.original(6, 0xFD3E)
                p.function('fire_pass', result=None)
            passes += 1
            d = p.differences() + p.outside_differences()
            if d:
                faults.append((case, 'pass', n, 'fire' if click else '', d[:14], things(before, d)))
                break
            if p.m.peek(0xB990):
                break
    return name, passes, cases, faults, bytes(ran)


def main():
    cases = int(sys.argv[1]) if len(sys.argv) > 1 else 100
    seed = int(sys.argv[2]) if len(sys.argv) > 2 else 1
    names = [f.__name__ for f in SCENES if len(sys.argv) < 4 or sys.argv[3] == f.__name__]
    report = Report()
    ran = bytearray(131072)
    with multiprocessing.Pool(6) as pool:
        for name, passes, count, faults, code in pool.imap(play, [(n, cases, seed) for n in names]):
            report.line(f'{name}, {passes} passes', count, faults)
            ran = bytearray(a | b for a, b in zip(ran, code))
    return ran, report


if __name__ == '__main__':
    main()[1].exit()
