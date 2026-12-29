#!/usr/bin/env python3
"""The drawn panel beside the original's display: the words and numbers, the gauges, the radar, the lit icons.

usage: look.py [SEED] [STATES] [--sheet PNG]
Each page of the original is on its display with a random state, and panel_show draws the same state. A pixel of a letter
or of a gauge must be one in both. The marks of the radar are at the same places; the outline of the island can be two
pixels off, as the original cuts its lines by halves, which bends them. --sheet makes a picture of each page of ours below the original's."""
import ctypes
import os
import random
import sys

import common
from common import Ours, ROOT, seed, started

from pictures_ram import pictures_load

sys.path.insert(0, os.path.join(ROOT, 'tools', 'art'))

path = None
if '--sheet' in sys.argv:
    i = sys.argv.index('--sheet')
    path = sys.argv[i + 1]
    del sys.argv[i:i + 2]
seed()
m, o = started('s'), Ours(screen=True)
m.reg('iff', 0)
START = m.save()
FILE = common.machine.memory.load()[0]
shown = (ctypes.c_uint8 * 8192 * 96).in_dll(o.lib, 'host_picture')
picture = o.byte('picture')


def draw(first):
    picture.value = first
    o.lib.panel_show()
    return b''.join(bytes(shown[first + n]) for n in range(6))


pictures_load(o, FILE)
picture.value = 32
o.lib.panel_start()


def mine(first, x, y):
    return shown[first + (y >> 5)][(y & 31) << 8 | x]


def theirs(x, y):
    a = 0x4000 | (y & 0xC0) << 5 | (y & 7) << 8 | (y & 0x38) << 2 | x >> 3
    return m.peek(a) >> (7 - (x & 7)) & 1


def click(x, y):
    m.poke(0xB731, x, y)
    m.poke(0xB751, m.peek(0xB751) | 1)
    m.poke(0xB936, 0)
    m.poke(0xA771, 1)
    m.call(0x8A78)
    m.reg('iff', 0)


def open_page(page):
    view, sub = divmod(page, 5)
    if m.peek(0xB753) != view:
        click(12, 12 + 24 * view)
    if m.peek(0xB755) != page:
        click(236, 12 + 24 * sub)
    return m.peek(0xB755) == page


def words(x0, y0, w, h):
    return [(x, y) for y in range(y0, y0 + h) for x in range(x0, x0 + w)]


CELLS = {0: 27, 1: 25, 2: 27, 3: 23, 4: 23, 5: 26, 6: 28}
total = bad = marks = 0
faults = {}


def fault(kind, *what):
    global bad
    bad += 1
    faults[kind] = faults.get(kind, 0) + 1
    if faults[kind] < 5:
        print(kind, *what)


def compare(page, first):
    """The letters, the gauges and the lights."""
    global total
    total += 1
    glass = {220, 0, 214}
    for x, y in words(34, 122, 188, 5):
        if theirs(x, y) != (mine(first, x, y) not in glass):
            fault('status line', page, x, y)
            break
    if page < 5:
        return
    if page % 5 == 0:
        for x, y in words(98, 138, 60, 5) + words(98, 144, 60, 5) + words(98, 151, 60, 5) + words(98, 157, 60, 5) + words(98, 164, 60, 5) + words(98, 170, 60, 5):
            if theirs(x, y) != (mine(first, x, y) not in glass):
                fault('position box', page, x, y, bytes(m.bytes(0xB6CC, 50)))
                break
    if page % 5 < 2:
        for g in range(7):
            if m.peek(0xB90B) >> g & 1:
                a = [theirs(8 * CELLS[g] + 2, y) for y in range(139, 172)]
                b = [mine(first, 8 * CELLS[g] + 2, y) != 0 for y in range(139, 172)]
                if a != b:
                    fault('gauge', page, g, sum(a), sum(b))
        at = m.word(0x9410 + 2 * (4 * (page % 5) + page // 5 - 1))
        for n in range(m.peek(at)):
            bx, by, w, h = m.bytes(at + 1 + 6 * n, 4)
            if bx in (24, 96):                          # the radar and the position box
                continue
            for x, y in words(bx, by + 128, 8 * w, 8 * (h & 127)):
                if x >> 3 not in [CELLS[g] for g in range(7) if m.peek(0xB90B) >> g & 1] and theirs(x, y) != (mine(first, x, y) not in glass):
                    fault('scale', page, x, y)
                    break
    if page in (17, 22):
        for x, y in words(145, 162, 72, 5) + words(152, 168, 65, 2):
            if theirs(x, y) != (mine(first, x, y) not in glass):
                fault('tank words', page, x, y)
                break
        row = [theirs(x, 171) for x in range(152, 216)]
        full = next((i // 2 * 2 for i in range(0, 64, 2) if not row[i]), 64)
        got = sum(mine(first, x, 171) != 0 for x in range(152, 216))
        if abs(full - got) > 1:
            fault('tank', page, full, got)
    p = m.word(0xB93F)
    n = m.peek(p)
    p += 1
    for _ in range(n):
        icon, count = m.peek(p), m.peek(p + 1)
        cell = m.peek(p + 2)
        p += 2 + count
        if icon in (7, 1, 2, 3, 4, 5, 6, 18, 19) or 31 < icon < 42 or 45 < icon < 63 and icon not in (52, 53):
            lit = m.peek(0x5A00 + cell) == 0x4F
            c = [mine(first, (cell & 31) * 8 + i, 128 + (cell >> 5) * 8 + j) for i in range(8) for j in range(6, 8)]
            if any((v & 8 != 0) != lit for v in c if 176 <= v < 208):
                fault('light', page, icon, lit)


def radar(first):
    """The marks at the places of the original's."""
    global marks
    disc = [(x, y) for y in range(40) for x in range(40) if (x - 19.5) ** 2 + (y - 19.5) ** 2 < 18.5 ** 2]
    a = {(x, y) for x, y in disc if theirs(24 + x, 136 + y)}
    ours = {(x, y): mine(first, 24 + x, 136 + y) for x, y in disc}
    b = {k for k, v in ours.items() if v not in (214, 216)}
    marks += len(a)

    def near(k, s):
        return any((k[0] + i, k[1] + j) in s for i in range(-2, 3) for j in range(-2, 3))

    def inner(s):                                       # a line that leaves the glass can do so in another row
        return {k for k in s if (k[0] - 19.5) ** 2 + (k[1] - 19.5) ** 2 < 16.5 ** 2}
    points = {k for k in b if ours[k] not in (218,)}
    wrong = [('mark', k, ours[k]) for k in inner(points) if k not in a]
    wrong += [('missing', k) for k in inner(a) if not near(k, b)] + [('too many', k, ours[k]) for k in inner(b) if not near(k, a)]
    if wrong:
        fault('radar', 'range', m.peek(0xB900), wrong[:8])
    exact = sum(k in a for k in points)
    return exact, len(points)


def u16(a, v):
    m.poke(a, v & 255, v >> 8 & 255)


def random_state(page):
    for t in (0xBD20, m.word(0xB8F9)):
        m.poke(t + 21, random.choice((0, random.randrange(-8, 50) & 255, random.randrange(-8, 25) & 255)))
        m.poke(t + 24, random.randrange(256))
        u16(t + 4, random.randrange(2000))
        u16(t + 10, random.randrange(65536))
        u16(t + 2, random.randrange(-12000, 12000))
        u16(t + 7, random.randrange(-12000, 12000))
    m.poke(0xBB36, random.randrange(100))
    m.poke(0xB8F0, random.randrange(33))
    m.poke(0xB971, random.randrange(32))
    m.poke(0xB8DD, *(b for _ in range(3) for b in (random.randrange(256), random.randrange(8))))
    m.poke(0xB8E3, *(random.randrange(125) for _ in range(3)), *(random.randrange(24) for _ in range(3)))
    m.poke(0xB8EF, random.randrange(47))
    m.poke(0xB900, random.randrange(2))


def values():
    """The position box shows all three values at once when a unit icon makes a vehicle live."""
    v = m.word(0xB8F9)
    page = m.peek(0xB755)
    h = m.word(v + 10) + (m.word(0xBB4F) if page == 10 else 0) & 65535
    m.value('p7ffd', ctypes.c_uint8).value = 0x10
    m.lib.repage()
    m.call(0xFA8D)
    m.reg('iff', 0)
    ctypes.c_uint16.in_dll(o.lib, 'readout_heading').value = h
    ctypes.c_uint16.in_dll(o.lib, 'readout_x').value = m.word(v + 2)
    ctypes.c_uint16.in_dll(o.lib, 'readout_y').value = m.word(v + 7)
    o.byte('readout_blank').value = 0


def bump(name):
    v = o.byte(name)
    v.value = (v.value + 1) & 255


ims = []
PAGES = (5, 6, 7, 8, 10, 11, 15, 20, 16, 21, 17, 22, 18, 23, 9, 2)
rounds = int(sys.argv[2]) if len(sys.argv) > 2 else 6
exact = points = 0
for turn in range(rounds):
    for page in PAGES:
        m.restore(START)
        m.poke(0xBB34, random.randrange(100), random.randrange(100))    # the original draws the tank only at the entry
        assert open_page(page), page
        for _ in range(3):
            if page > 14 and page % 5 < 4:
                m.poke(0xB751, 1)
                click(random.choice((26, 50, 74)), 140)
        random_state(page)
        if page % 5 == 0:
            values()
        text = random.choice((0xDF9C, 0xE2E1, 0xDEB3, 0xB914))
        if text == 0xB914:
            m.poke(0xB913, 0)
            m.poke(0xB92B, random.randrange(256), 0, random.randrange(256), random.randrange(20))
            m.poke(0xB929, 1, 1)
            m.call(0xAAEF)
        else:
            m.call(0xAAC4, hl=text)
        m.reg('iff', 0)
        if page == 5:                                   # a pass of the world, then the display as it is
            for n in range(5, 12):
                t = 0xBD00 + 32 * n
                m.poke(t, 1 | random.choice((0, 8)))
                m.poke(t + 13, random.choice((10, 11, 12, 16, 9)))
                for k in (1, 6):
                    c = (m.word(0xBD20 + k) | m.peek(0xBD20 + k + 2) << 16) + random.randrange(-9000, 9000)
                    m.poke(t + k, c & 255, c >> 8 & 255, c >> 16 & 255)
            for k in (1, 6):
                c = (m.word(0xBD20 + k) | m.peek(0xBD20 + k + 2) << 16) + random.randrange(-5000, 5000)
                m.poke(0xBD00 + k, c & 255, c >> 8 & 255, c >> 16 & 255)
            m.poke(0xB757, 1)
            m.poke(0xB92F, 3)                           # no field of the position box
        m.poke(0xB756, 0)
        if page == 5:
            m.call(0xA209)
            m.reg('iff', 0)
            m.poke(0xB757, 1)
            m.call(0x87AA)
            m.reg('iff', 0)
        # the gauges, as the interrupt draws them
        m.value('p7ffd', ctypes.c_uint8).value = 0x14
        m.lib.repage()
        m.call(0xD26A)
        m.reg('iff', 0)
        o.load(m)
        # the original works over a part of its bank 5; ours stays as in the file
        ctypes.memmove(ctypes.addressof(o.banks) + 4 * 16384, bytes(FILE[5]), 16384)
        for i in range(9):
            o.lights[i] = 0
        for i in range(10):
            if m.peek(0x5821 + 28 * (i // 5) + 96 * (i % 5)) == 0x4F:
                o.lib.light(8 + i, 1)
        if page >= 5:
            p, n = m.word(0xB93F) + 1, m.peek(m.word(0xB93F))
            for _ in range(n):
                if m.peek(0x5A00 + m.peek(p + 2)) == 0x4F:
                    o.lib.light(m.peek(p), 1)
                p += 2 + m.peek(p + 1)
        for name in ('page_new', 'message_new', 'panel_change', 'radar_new'):
            bump(name)
        first = random.choice((18, 32))
        draw(first)
        compare(page, first)
        if page == 5:
            e, n = radar(first)
            exact += e
            points += n
        whole = bytes(b for k in range(6) for b in shown[first + k])
        draw(first)
        assert whole == bytes(b for k in range(6) for b in shown[first + k])
        if page % 5 == 0 and page:                      # a vehicle that is lost: no values, and nothing left of the old ones
            o.byte('readout_blank').value = 1
            bump('panel_change')
            draw(first)
            if any(mine(first, x, y) != 214 for x, y in words(97, 143, 30, 7) + words(134, 143, 32, 7) + words(97, 156, 40, 7)):
                fault('position box not blank', page)
        if path and turn == 0:
            ims.append((m.screen(), whole))
if path:
    from PIL import Image
    import palette
    pal = palette.for_png()
    out = Image.new('RGB', (4 * 260, 8 * 196), (90, 90, 90))
    for i, (a, b) in enumerate(ims):
        im = Image.frombytes('P', (256, 192), b)
        im.putpalette(pal)
        x, y = i % 4 * 260, i // 4 * 392
        out.paste(a, (x, y))
        out.paste(im.convert('RGB'), (x, y + 196))
    out.save(path)
print(f'{total} pages, {marks} pixels of radar marks, {exact} of {points} single marks at the very pixel: {bad} faults {faults}')
sys.exit(bad != 0)
