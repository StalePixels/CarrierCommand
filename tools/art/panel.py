#!/usr/bin/env python3
"""Paints the console round the window, from nothing: art/console/console.png, 256x192, and the round radar screen.

usage: panel.py [--art DIR] [--out DIR]

The original draws its panel with commands, so this picture is our own. Every place is that of the original, as clicks go
by place: the window (32, 16) to (223, 111), the status line (32, 120) to (223, 127), ten buttons of 16x16 at the sides,
and a plate from line 128 on where the program puts the boxes of each page.

--out writes what is in the program (src/panel/): console0.zx7 to console2.zx7, a third of the picture each, packed with
z88dk-zx7, and radar.bin, 40x40 bytes. The window is 0 in it."""
import argparse
import math
import os
import subprocess
import sys

from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.join(HERE, '..', '..')
sys.path.insert(0, HERE)
sys.dont_write_bytecode = True
import icons  # noqa: E402

W, H = 256, 192
M = 208                         # metal, six tones from dark to light
GLASS, LINE = 214, 216
NIGHT = 220
WINDOW = 32, 16, 192, 96
STATUS = 32, 120, 192, 8


class Plate:
    def __init__(self):
        self.p = [[M + 2] * W for _ in range(H)]

    def dot(self, x, y, c):
        if 0 <= x < W and 0 <= y < H:
            self.p[y][x] = c

    def fill(self, x, y, w, h, c):
        for j in range(y, y + h):
            for i in range(x, x + w):
                self.dot(i, j, c)

    def rim(self, x, y, w, h, light, dark):
        """One pixel round a box: light above and at the left."""
        for i in range(x, x + w):
            self.dot(i, y, light)
            self.dot(i, y + h - 1, dark)
        for j in range(y, y + h):
            self.dot(x, j, light)
            self.dot(x + w - 1, j, dark)
        self.dot(x + w - 1, y, M + 3)
        self.dot(x, y + h - 1, M + 1)

    def raised(self, x, y, w, h, face):
        self.fill(x, y, w, h, face)
        self.rim(x, y, w, h, M + 4, M)

    def sunk(self, x, y, w, h):
        """The rim of a hole, outside of a box."""
        self.rim(x - 1, y - 1, w + 2, h + 2, 0, M + 1)
        self.rim(x - 2, y - 2, w + 4, h + 4, M, M + 4)

    def screw(self, x, y):
        for j, row in enumerate(('.44.', '4321', '4321', '.10.')):
            for i, c in enumerate(row):
                if c != '.':
                    self.dot(x + i, y + j, M + int(c))
        self.dot(x + 1, y + 2, M)
        self.dot(x + 2, y + 1, M)


def console():
    c = Plate()
    # the top of the desk catches the light, and each part below is darker
    c.fill(0, 0, W, 1, M + 5)
    c.fill(0, 1, W, 3, M + 4)
    c.fill(0, 4, W, 2, M + 3)
    c.fill(0, 6, W, 122, M + 2)
    # the two columns, each a plate of its own
    for x in (0, 226):
        c.raised(x, 2, 30, 124, M + 2)
        c.fill(x + 1, 3, 28, 2, M + 3)
        for i in range(5):
            y = 8 + 24 * i
            bx = 8 if x == 0 else 232
            c.raised(bx - 4, y - 4, 24, 23, M + 3)
            c.sunk(bx, y, 16, 16)
            c.fill(bx, y, 16, 16, NIGHT)
    # the frame of the window: a wide bevel of four tones
    x, y, w, h = WINDOW
    for i, (light, dark) in enumerate(((0, 0), (M, M + 5), (M + 1, M + 4), (M + 3, M + 3))):
        c.rim(x - 1 - i, y - 1 - i, w + 2 + 2 * i, h + 2 + 2 * i, light, dark)
    for sx in (34, 80, 126, 172, 218):
        c.fill(sx, 5, 4, 1, M + 1)
        c.fill(sx, 6, 4, 1, M + 4)
    # the status line
    x, y, w, h = STATUS
    c.sunk(x, y, w, h)
    c.fill(x, y, w, h, NIGHT)
    c.fill(x, y + h + 2, w, 1, M + 3)
    # the desk
    c.fill(0, 131, W, 61, M + 2)
    c.fill(0, 131, W, 1, M + 5)
    c.fill(0, 132, W, 1, M + 3)
    c.fill(0, 130, W, 1, M)
    for y in range(140, 184, 8):
        c.fill(4, y, 248, 1, M + 1)                     # the grooves of the metal
        c.fill(4, y + 1, 248, 1, M + 3)
    c.fill(0, 186, W, 6, M + 1)
    c.fill(0, 186, W, 1, M + 4)
    c.fill(0, 189, W, 2, M)
    c.fill(0, 191, W, 1, 0)
    for sy in (133,):
        for sx in (1, 251):
            c.screw(sx, sy)
    for sx in (1, 251):
        c.screw(sx, 181)
    x, y, w, h = WINDOW
    c.fill(x, y, w, h, 0)
    return c.p


def radar():
    """Rings at 6, 12 and 18 pixels, and a cross. The rim is metal. 227 is outside of it: the plate."""
    out = []
    for y in range(40):
        row = []
        for x in range(40):
            dx, dy = x - 19.5, y - 19.5
            r = math.hypot(dx, dy)
            if r > 20.3:
                v = M + 1 if x + y > 40 else M + 2
            elif r > 19.2:
                v = M + 4 if dx + dy > 0 else M
            elif r > 18.4:
                v = 0
            elif any(abs(r - k) < .5 for k in (6, 12)) or x == 20 or y == 20:
                v = LINE
            else:
                v = GLASS
            row.append(v)
        out.append(row)
    return out


def main():
    p = argparse.ArgumentParser()
    p.add_argument('--art', default=os.path.join(ROOT, 'art'))
    p.add_argument('--out', default=os.path.join(ROOT, 'src', 'panel'))
    a = p.parse_args()
    picture, scope = console(), radar()
    icons.save(picture, os.path.join(a.art, 'console', 'console.png'))
    icons.save(scope, os.path.join(a.art, 'console', 'radar.png'))
    flat = bytes(v for r in picture for v in r)
    total = 0
    for n in range(3):
        raw, out = os.path.join(a.art, 'console', 'third.bin'), os.path.join(a.out, f'console{n}.zx7')
        with open(raw, 'wb') as f:
            f.write(flat[16384 * n:16384 * (n + 1)])
        subprocess.run([os.environ.get('ZX7', 'z88dk-zx7'), '-f', raw, out], check=True, stdout=subprocess.DEVNULL)
        os.unlink(raw)
        total += os.path.getsize(out)
    with open(os.path.join(a.out, 'radar.bin'), 'wb') as f:
        f.write(bytes(v for r in scope for v in r))
    print(f'console: {total} bytes')


if __name__ == '__main__':
    main()
