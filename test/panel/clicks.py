#!/usr/bin/env python3
"""panel_click beside the original's 2:8A78: each page, random states, random places.
usage: clicks.py [SEED] [CLICKS] [KEY]   KEY: s or a, the game to start from"""
import ctypes
import random
import sys
import time

from common import Ours, differences, seed, show, started

seed()
count = int(sys.argv[2]) if len(sys.argv) > 2 else 4000
m, o = started(sys.argv[3] if len(sys.argv) > 3 else 's'), Ours()
m.reg('iff', 0)
m.quiet()
m.poke(0x8D0B, 0xC9)                    # the pause has a test of its own
m.poke(0xFD50, 0xC9, bank=6)            # the shot is another part
calls = m.array('calls', ctypes.c_uint32, 65536)
fires = ctypes.c_int.in_dll(o.lib, 'fires')
START = m.save()


def click(x, y):
    m.poke(0xB731, x, y)
    m.poke(0xB751, m.peek(0xB751) | 1)
    m.poke(0xA771, 1)
    m.call(0x8A78)
    m.reg('iff', 0)


def open_page(page):
    """Through the original's own icons, so its lists and colours are right."""
    view, sub = divmod(page, 5)
    if m.peek(0xB753) != view:
        click(12, 12 + 24 * view)
    click(236, 12 + 24 * sub)
    return m.peek(0xB755) == page


pages = {}
for page in list(range(4)) + [5, 6, 7, 8, 9, 10, 11] + list(range(15, 25)):
    m.restore(START)
    m.poke(0xB936, 0)
    if open_page(page):
        pages[page] = m.save()
    else:
        print('no page', page, m.peek(0xB755))


def cells(page):
    """{icon: its first cell} of the bottom part."""
    if page < 5:
        return {}
    p, out = m.word(0xB93F), {}
    n = m.peek(p)
    p += 1
    for _ in range(n):
        icon, c = m.peek(p), m.peek(p + 1)
        out[icon] = m.bytes(p + 2, c)
        p += 2 + c
    return out


def lights():
    """The icons that the original's colours show as lit."""
    out = set()
    for icon, c in cells(m.peek(0xB755)).items():
        # icons that share their cells with the first one of the list
        if m.peek(0x5A00 + c[0]) == 0x4F:
            out.add(icon)
    for i in range(10):
        if m.peek(0x5821 + 28 * (i // 5) + 96 * (i % 5)) == 0x4F:
            out.add(8 + i)
    return out


def unit_states():
    """Six vehicles: their states, and records for those that are outside or aboard."""
    free = list(range(5, 22))
    random.shuffle(free)
    used = 0
    for k in range(6):
        s = random.choice((0, 0, 1, 2, 2, 3, 4, 4))
        m.poke(0xBB77 + k, s)
        t = 0xBD00 + 32 * free.pop()
        m.poke((0xBB69 if k < 3 else 0xBB70) + 2 * (k % 3), t & 255, t >> 8)
        r = [random.randrange(256) for _ in range(32)]
        if random.random() < .5:                        # near the carrier, for the cone
            r[2:4] = [(m.peek(0xBD22) + random.randrange(-40, 41)) & 255, m.peek(0xBD23)]
            r[7:9] = [(m.peek(0xBD27) + random.randrange(-40, 41)) & 255, m.peek(0xBD28)]
        flies = k > 2
        r[0] = 1 | (8 if flies else random.choice((0, 2)))
        r[13] = 10 if flies else 12
        r[25] = (r[25] & 0xFC) | (k % 3 + 1)
        if random.random() < .5:
            r[25] &= 0xBF
        r[26] = random.choice((0, 0, 1, 2, 3, 3, 3, 4, 5, 6))
        if random.random() < .3:
            r[29] = random.choice((0x86, 0x87, 0x06))
        m.poke(t, *r)
        used += s in (0, 2)
    m.poke(0xBB68, random.choice((used, 4, 3, 2)))
    for n in free:
        m.poke(0xBD00 + 32 * n, random.choice((0, 0, 1, 1, 1)))
        m.poke(0xBD00 + 32 * n + 13, random.choice((8, 13, 13, 16, 20)))
        m.poke(0xBD00 + 32 * n + 27, random.randrange(200))
    for g, last in ((0xB800, 8), (0xB80C, 4)):
        for k in range(3):
            m.poke(g + 4 * k, *(random.choice((255, random.randrange(last))) for _ in range(3)), random.randrange(200 if last == 8 else 76))


def randomise():
    unit_states()
    live = random.choice((0xBD20, 0xBD20) + tuple(m.word(a) for a in (0xBB69, 0xBB6B, 0xBB6D, 0xBB70, 0xBB72, 0xBB74)))
    m.poke(0xBB4C, random.choice((0, 1, 1, 1)))
    page = m.peek(0xB755)
    if page in (5, 10):
        live = 0xBD20
    m.poke(0xBD35, random.choice((0, 3, 12, 13, 40, 256 - 5, random.randrange(256))))
    m.poke(0xBD2C, random.choice((0, 2, 3, 253, 254, random.randrange(256))))
    m.poke(0xBD29, random.choice((0, 28, 29, 256 - 29, 256 - 28, random.randrange(256))))
    m.poke(0xBD2A, random.randrange(256), random.randrange(256))
    m.poke(0xBD39, random.randrange(256))
    for a, n in ((0xBB4D, 3), (0xBB4E, 3), (0xBB51, 3), (0xBB52, 3), (0xBB6F, 3), (0xBB76, 3), (0xBB95, 3), (0xBB96, 3), (0xBB53, 2)):
        m.poke(a, random.randrange(n) + 1)
    if page in (15, 20):                                # the unit of the view is the live one when it is there
        kind = page == 20
        n = m.peek(0xBB76 if kind else 0xBB6F) - 1
        if m.peek((0xBB7A if kind else 0xBB77) + n) in (0, 2):
            live = m.word((0xBB70 if kind else 0xBB69) + 2 * n)
    m.poke(0xB8F9, live & 255, live >> 8)
    unit = m.peek(0xBB95 if m.peek(0xB753) == 3 else 0xBB96)
    places = (0xB800 if m.peek(0xB753) == 3 else 0xB80C) + 4 * (unit - 1)
    m.poke(0xB90E, places & 255, places >> 8)
    m.poke(0xB8DC, random.randrange(5))
    m.poke(0xB8FF, random.randrange(4), random.randrange(2))
    m.poke(0xB93A, random.randrange(2))
    m.poke(0xB938, random.randrange(16), random.randrange(8))
    m.poke(0xB93D, random.randrange(4))
    m.poke(0xB990, random.choice((0,) * 9 + (1,)))
    m.poke(0xB913, random.randrange(21))
    text = random.choice((0xE2E1, 0xB914, 0xDF9C, 0xDEB3))
    m.poke(0xB911, text & 255, text >> 8)
    m.poke(0xB967, *(random.choice((0, 5, 13, 14, 20, 35, 36, 30, 31, 236, 220, 225, random.randrange(256))) for _ in range(4)))
    m.poke(0xB972, random.randrange(3), random.randrange(3))
    m.poke(0xB97D, random.randrange(3), random.randrange(4), random.randrange(4))
    m.poke(0xB970, random.randrange(19), random.choice((5, 15, 16, 30)))
    m.poke(0xBB00, *(random.choice((0, 9, 49, 50, 99, 100, random.randrange(101))) for _ in range(8)))
    m.poke(0xBB10, *(random.choice((0, 120, 40, 0x81, 0x80)) for _ in range(32)))
    m.poke(0xBB30, *(random.choice((0, 1, 4, 10, 98, 99)) if random.random() < .3 else random.randrange(6) for _ in range(4)))
    m.poke(0xBB34, *(random.randrange(100) for _ in range(3)), *(random.randrange(256) for _ in range(3)))
    m.poke(0xB818, *(random.choice((0, 1, 5, 98, 99)) for _ in range(57)))
    m.poke(0xB8D2, *(random.randrange(33) for _ in range(6)))
    m.poke(0xB993, *(random.randrange(101) for _ in range(6)))
    m.poke(0xBB5B, random.randrange(4), random.randrange(8), random.randrange(2))
    m.poke(0xB908, random.randrange(32))
    m.poke(0xBB3D, random.choice((m.peek(0xB908), 0, random.randrange(32))))
    m.poke(0xBB3B, 8 * m.peek(0xBB3D))
    m.poke(0xB906, random.choice((255, m.peek(0xBB3D), random.randrange(32))))
    for n in range(32):
        m.poke(0xBC02 + 8 * n, random.choice((0x81, 0x82, 0x01, 0x80, random.randrange(256))))
    for a in (0xBB54, 0xBB5E, 0xBB63):
        m.poke(a, random.randrange(8), *(b for v in (random.randrange(-0x3000, 0x3001), random.randrange(-0x1800, 0x1801)) for b in (v & 255, v >> 8 & 255)))
    view = m.peek(0xB753)
    place = {1: 0xBB54, 3: 0xBB5E, 4: 0xBB63}.get(view, 0xBB54)
    m.poke(0xBB59, place & 255, place >> 8)
    zoom = m.peek(place)
    m.poke(0xB941, random.randrange(256), 1 << (7 - zoom), m.peek(0xB943), zoom, *(random.randrange(256) for _ in range(4)))
    m.poke(0xB89D, *(random.choice((0, 1, 2)) if i % 7 == 0 else random.randrange(256) for i in range(49)))
    if m.peek(0xBD2A) < 20:                             # -1 on the map becomes 0
        m.poke(0xBD21, *(random.choice(((255, 255, 255), (200, 255, 255), (170, 255, 255), (0, 0, 0)))))


def places():
    r = random.random()
    icons = cells(m.peek(0xB755))
    if icons and r < .6:
        c = random.choice(icons[random.choice(list(icons))])
        return ((c & 31) * 8 + random.randrange(8), 128 + (c >> 5) * 8 + random.randrange(8))
    if r < .9:
        return random.randrange(30, 226), random.randrange(14, 114)
    return random.choice((random.randrange(8, 248), random.randrange(8, 24), random.randrange(232, 248))), random.randrange(8, 176)


bad = done = other = 0
seen = {}
began = time.time()
while done < count and time.time() - began < 300:
    page = random.choice(list(pages))
    m.restore(pages[page])
    randomise()
    # the colours of icons that a page shows as lit: some are off, so that each can be clicked
    if page >= 5:
        for icon, c in cells(page).items():
            if icon > 18 and random.random() < .9 and icon not in (64, 18, 19) or icon < 7:
                for b in c:
                    if m.peek(0x5A00 + b) == 0x4F:
                        m.poke(0x5A00 + b, 0x70)
    o.load(m)
    lit = lights()
    for i in range(9):
        o.lights[i] = sum(1 << (n & 7) for n in lit if n >> 3 == i)
    for step in range(random.choice((1, 1, 3))):
        x, y = places()
        m.poke(0xB731, x, y)
        m.poke(0xB751, 1)
        m.poke(0xB758, 1)
        o.mem[0xB731], o.mem[0xB732], o.mem[0xB751], o.mem[0xB758] = x, y, 1, 1
        m.poke(0xA771, 1)
        o.byte('pointer_shown').value = 1
        left = m.peek(0xB755) < 4 and 32 <= x < 224 and 16 <= y < 112     # this click is for the front part
        shots = calls[0xFD50], fires.value
        before = m.peek(0xB755)
        m.call(0x8A78)
        m.reg('iff', 0)
        pause = o.lib.click()
        d = differences(o.state(), m.state())
        icon = m.peek(0xB750)
        if left:
            d = [c for c in d if c not in ((0xB751, 1, 0), (0xB758, 1, 0))] + [(0xB751, 0, 1)] * (o.mem[0xB751] != 1)
            o.mem[0xB751] = o.mem[0xB758] = 0
        if calls[0xFD50] - shots[0] != fires.value - shots[1]:
            d.append((0xFD50, 1, 0))
        text = m.word(0xB911)
        if 0x8000 <= text < 0xB700:                     # put together: the letters must be the same
            a = o.orig(2, text, 40).split(b'\0')[0]
            b = m.bytes(text, 40).split(b'\0')[0]
            if a != b:
                d.append((text, a[-1] if a else 0, b[-1] if b else 0))
                other += 1
        lit = lights() - {7}
        ours = {n for n in range(72) if o.lights[n >> 3] >> (n & 7) & 1} - {7}
        show_all = set(cells(m.peek(0xB755))) | set(range(8, 18))
        if (ours & show_all) != lit:
            d += [(n, n in ours, n in lit) for n in (ours & show_all) ^ lit]
        done += 1
        seen[before, icon] = seen.get((before, icon), 0) + 1
        if d:
            bad += 1
            if bad <= 25:
                print('page', before, 'icon', icon, 'at', x, y, 'text %04X' % text, show(d))
            break
        if pause:
            break
print(f'{done} clicks, {len(seen)} pairs of page and icon: {bad} differ, {time.time() - began:.0f} s')
sys.exit(bad != 0 or done < count)
