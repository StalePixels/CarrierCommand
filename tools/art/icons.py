#!/usr/bin/env python3
"""Paints the icons of the panel: art/icons/*.png and art/icons2/*.png.

usage: icons.py [--tables FILE] [--art DIR] [--sheet PNG]

It reads the shape of each icon from the player's file in original/, so it has none of its own. A sign is raised from its
plate: light on its upper left edges, dark on the lower right, with a shadow on the plate. Some parts of an icon have the
accent colour: ACCENTS has their boxes. What the lines of a machine shut in is its body and gets the dark tone of the sign,
but for the icons of OPEN. An icon has the format of the original, 8x8 cells one under the other, and the
program puts them side by side when it has loaded them.

After it:  tools/masks.py make icons icons2
--sheet makes a picture of each icon: the original, the icon off, and lit."""
import argparse
import os
import sys

from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.join(HERE, '..', '..')
sys.path[:0] = [os.path.join(ROOT, 'tools', 'map'), HERE]
sys.dont_write_bytecode = True
import memory  # noqa: E402
import palette  # noqa: E402

# name: address, columns, rows, plate. Plate A is lit blue, B green.
ICONS = {
    'disk': (0x64C0, 2, 2, 'A'), 'turret-view': (0x64E0, 2, 2, 'A'),
    'radar': (0x6F00, 2, 2, 'A'), 'stores': (0x6F20, 2, 2, 'A'), 'missile': (0x6F40, 2, 2, 'B'),
    'walrus': (0x6F60, 2, 2, 'A'), 'manta': (0x6F80, 2, 2, 'A'), 'save': (0x6FA0, 2, 2, 'A'), 'load': (0x6FC0, 2, 2, 'A'),
    'surrender': (0x6FE0, 2, 2, 'A'), 'format': (0x7000, 2, 2, 'A'), 'sound': (0x7020, 2, 2, 'B'),
    'messages': (0x7040, 2, 2, 'A'), 'view': (0x7060, 2, 2, 'A'), 'map': (0x7080, 2, 2, 'A'), 'fitting': (0x70A0, 2, 2, 'A'),
    'dock': (0x70C0, 2, 2, 'A'), 'time': (0x70E0, 2, 2, 'B'), 'laser': (0x7100, 2, 2, 'B'), 'drones': (0x7120, 2, 2, 'A'),
    'damage': (0x7140, 2, 2, 'A'), 'deck': (0x7160, 2, 2, 'A'), 'state': (0x7180, 2, 2, 'A'),
    'smaller': (0x71A0, 2, 2, 'A'), 'larger': (0x71C0, 2, 2, 'A'), 'empty': (0x71E0, 2, 2, 'A'),
    'arrows': (0x7200, 5, 5, 'A'), 'pause': (0x72C8, 1, 5, 'B'),
    'engine': (0x7300, 2, 2, 'A'), 'lift': (0x7320, 2, 2, 'A'), 'turret': (0x7340, 2, 2, 'A'), 'level': (0x7360, 2, 2, 'B'),
    'bomb': (0x73A0, 2, 2, 'B'), 'transfer': (0x73C0, 2, 2, 'A'), 'plus': (0x73E0, 2, 2, 'A'),
    'minus': (0x7470, 2, 2, 'A'), 'unload': (0x7490, 2, 2, 'A'), 'program': (0x7400, 3, 2, 'B'), 'clear': (0x7430, 4, 2, 'A'),
    'lift-up': (0x74B0, 5, 2, 'A'), 'lift-down': (0x7500, 5, 2, 'A'), 'dock-out': (0x7550, 5, 2, 'A'),
    'drone-out': (0x75A0, 2, 2, 'A'), 'drone-in': (0x75C0, 2, 2, 'A'), 'drone': (0x75E0, 2, 2, 'A'),
    'dock-in': (0x7600, 5, 2, 'A'), 'replace': (0x7650, 5, 2, 'A'), 'pattern': (0x76A0, 2, 2, 'A'),
    'land': (0x76C0, 2, 2, 'A'), 'start': (0x76E0, 2, 2, 'A'), 'resource': (0x7700, 4, 2, 'A'), 'strategy': (0x7740, 4, 2, 'A'),
    'middle': (0x7780, 2, 2, 'A'), 'stockpile': (0x77A0, 2, 2, 'A'), 'priority': (0x77C0, 2, 2, 'A'), 'repair': (0x77E0, 2, 2, 'A'),
    'autopilot': (0xB765, 2, 2, 'B'), 'walrus-out': (0xB785, 2, 2, 'A'), 'walrus-back': (0xB7A5, 2, 2, 'A'),
    'production': (0xBAC0, 2, 2, 'A'), 'ship': (0xBAE0, 2, 2, 'A'),
}

# x, y, width, height of what has the accent colour.
ACCENTS = {
    'disk': [(7, 7, 2, 2)], 'turret-view': [(2, 4, 13, 6)], 'radar': [(5, 1, 9, 13)], 'missile': [(9, 9, 6, 6)],
    'save': [(0, 9, 16, 7)], 'load': [(0, 9, 16, 7)], 'surrender': [(5, 1, 10, 9)], 'sound': [(9, 1, 7, 15)],
    'messages': [(4, 2, 7, 12)], 'view': [(5, 1, 4, 4)], 'map': [(5, 5, 5, 5)], 'dock': [(2, 7, 8, 8)],
    'time': [(6, 4, 4, 7)], 'laser': [(0, 0, 6, 6), (11, 7, 4, 3)], 'drones': [(12, 1, 4, 4), (0, 11, 5, 4)],
    'damage': [(9, 9, 6, 6)], 'deck': [(5, 1, 5, 6)], 'state': [(6, 1, 3, 15), (2, 6, 13, 3)],
    'smaller': [(0, 0, 16, 5), (0, 11, 16, 5)], 'larger': [(0, 0, 16, 5), (0, 11, 16, 5)],
    'middle': [(5, 4, 6, 9)], 'engine': [(2, 1, 3, 15)], 'lift': [(1, 3, 14, 2)], 'level': [(1, 2, 14, 5)],
    'bomb': [(6, 8, 5, 3)], 'transfer': [(11, 1, 5, 4), (1, 11, 5, 4)], 'drone-out': [(2, 7, 9, 9)],
    'drone-in': [(9, 2, 6, 7)], 'drone': [(4, 7, 4, 4)], 'pattern': [(12, 1, 4, 5), (5, 12, 5, 4)],
    'land': [(5, 1, 6, 8)], 'start': [(5, 1, 6, 8)], 'walrus-out': [(3, 1, 9, 8)], 'walrus-back': [(4, 1, 9, 8)],
    'production': [(9, 2, 6, 12)], 'priority': [(2, 1, 4, 14)], 'repair': [(1, 3, 14, 3)], 'autopilot': [],
    'stockpile': [(12, 3, 3, 5)], 'lift-up': [(17, 0, 7, 7)], 'lift-down': [(17, 3, 7, 7)], 'dock-out': [(1, 8, 9, 6)],
    'dock-in': [(1, 8, 12, 6)], 'replace': [(14, 4, 12, 9)],
}
# Letters and signs with no body.
OPEN = {'save', 'load', 'arrows', 'pause', 'program', 'clear', 'resource', 'strategy', 'radar', 'stores', 'lift', 'autopilot',
        'damage', 'dock', 'state', 'disk'}
PLATES = {'A': 176, 'B': 192}
SHADOW, LOW, HIGH, EDGE, DARK, SIGN, BRIGHT, ACCENT = range(8)
LIT = 8


def shape(banks, name):
    """Rows of 0 and 1."""
    at, w, h, _ = ICONS[name]
    d = banks[5 if at < 0x8000 else 2][at & 0x3FFF:]
    return [[d[(y >> 3) * w * 8 + (x >> 3) * 8 + (y & 7)] >> (7 - (x & 7)) & 1 for x in range(w * 8)] for y in range(h * 8)]


def bodies(s):
    """The places of the plate that no way leads to from the rim."""
    h, w = len(s), len(s[0])
    seen = {(x, y) for y in range(h) for x in range(w) if (x in (0, w - 1) or y in (0, h - 1)) and not s[y][x]}
    todo = list(seen)
    while todo:
        x, y = todo.pop()
        for at in ((x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)):
            if 0 <= at[0] < w and 0 <= at[1] < h and at not in seen and not s[at[1]][at[0]]:
                seen.add(at)
                todo.append(at)
    return {(x, y) for y in range(h) for x in range(w) if not s[y][x]} - seen


def paint(s, name):
    h, w = len(s), len(s[0])
    base = PLATES[ICONS[name][3]]
    accents = ACCENTS.get(name, ())
    body = set() if name in OPEN else bodies(s)

    def on(x, y):
        return 0 <= x < w and 0 <= y < h and s[y][x]
    out = []
    for y in range(h):
        row = []
        for x in range(w):
            if s[y][x]:
                up, down = on(x, y - 1) and on(x - 1, y), on(x, y + 1) and on(x + 1, y)
                c = SIGN if up == down else BRIGHT if down else DARK
                if not up and not down:
                    c = BRIGHT                          # a line of one pixel
                if any(ax <= x < ax + aw and ay <= y < ay + ah for ax, ay, aw, ah in accents):
                    c = ACCENT
            elif (x, y) in body:
                c = DARK
            elif on(x - 1, y - 1):
                c = SHADOW
            elif y == 0 or x == 0:
                c = EDGE
            elif y == h - 1 or x == w - 1:
                c = SHADOW
            else:
                c = HIGH if y < h // 2 else LOW
            row.append(base + c)
        out.append(row)
    return out


def cells(rows):
    """The picture in the order of the original: each cell under the one before."""
    h, w = len(rows), len(rows[0])
    return [rows[y + i][x:x + 8] for y in range(0, h, 8) for x in range(0, w, 8) for i in range(8)]


def save(rows, path):
    im = Image.new('P', (len(rows[0]), len(rows)))
    im.putpalette(palette.for_png())
    im.putdata([v for r in rows for v in r])
    os.makedirs(os.path.dirname(path), exist_ok=True)
    im.save(path)


def pointer(banks):
    """The arrow of the pointer: the pairs of the original are AND, then OR."""
    d = banks[5][0x6ABC & 0x3FFF:]
    out = []
    for y in range(8):
        back, on = d[2 * y], d[2 * y + 1]
        out.append([227 if back << x & 128 else 15 if on << x & 128 else 208 for x in range(8)])
    return out


def group(name):
    return 'icons' if ICONS[name][0] < 0x8000 else 'icons2'


def sheet(shapes, painted, path):
    scale, across = 5, 7
    pal = palette.for_png()
    small = [n for n in ICONS if ICONS[n][1] == 2] + [n for n in ICONS if ICONS[n][1] != 2]
    wide, high = 3 * 18 * scale + 16, 18 * scale + 8
    out, x, y = Image.new('RGB', (across * wide, 2400), (60, 60, 90)), 0, 0
    for n in small:
        w, h = len(shapes[n][0]), len(shapes[n])
        need = 3 * (w + 2) * scale + 16
        if x + need > out.width:
            x, y = 0, y + high
        for k in range(3):
            im = Image.new('RGB', (w, h))
            for j in range(h):
                for i in range(w):
                    v = painted[n][j][i] + (LIT if k == 2 else 0)
                    im.putpixel((i, j), ((0, 0, 0) if shapes[n][j][i] else (255, 255, 0)) if k == 0 else tuple(pal[3 * v:3 * v + 3]))
            out.paste(im.resize((w * scale, h * scale), 0), (x + k * (w + 2) * scale, y))
        x += need
        if h > 16:
            y += (h - 16) * scale
    out.crop((0, 0, out.width, y + high)).save(path)


def main():
    p = argparse.ArgumentParser()
    p.add_argument('--art', default=os.path.join(ROOT, 'art'))
    p.add_argument('--sheet')
    a = p.parse_args()
    banks, _ = memory.load()
    shapes = {n: shape(banks, n) for n in ICONS}
    painted = {n: paint(shapes[n], n) for n in ICONS}
    for n, rows in painted.items():
        save(cells(rows), os.path.join(a.art, group(n), n + '.png'))
    save(pointer(banks), os.path.join(a.art, 'icons', 'pointer.png'))
    if a.sheet:
        sheet(shapes, painted, a.sheet)


if __name__ == '__main__':
    main()
