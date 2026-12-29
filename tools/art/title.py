#!/usr/bin/env python3
"""Paints the sea behind the title. The original draws its title page with commands, so this picture is all our own.

It writes art/title/scene.png, 256x192, with all 256 indexes of the set `title`, and data/title1.bin to title3.bin,
the same picture in 16K banks. The program draws the name, the texts and the plates over it. Needs Pillow. After it:

    tools/masks.py palette title art/title/scene.png

The horizon is at y 64, where the view of the carrier has it. Indexes 0 to 15 and 96 to 111 are those of the
set `game`, for the texts and the carrier. src/front/inside.h names 112 to 144. 227 is transparent.
"""
import math
import os
import random

from PIL import Image

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..')
W, H, HORIZON = 256, 192, 64
SUN = 196, 57


def ramp(*stops, n):
    """n colours of 3 bits a channel through the stops, given as three digits."""
    stops = [tuple(int(c) for c in s) for s in stops]
    out = []
    for i in range(n):
        t = i * (len(stops) - 1) / (n - 1)
        k = min(int(t), len(stops) - 2)
        out.append(tuple(int(a + (b - a) * (t - k) + .5) for a, b in zip(stops[k], stops[k + 1])))
    return out


# Fixed places: the start of each ramp.
FIXED = {
    0: [(0, 0, 0), (0, 0, 5), (5, 0, 0), (5, 0, 5), (0, 5, 0), (0, 5, 5), (5, 5, 0), (5, 5, 5),
        (2, 2, 2), (0, 0, 7), (7, 0, 0), (7, 0, 7), (0, 7, 0), (0, 7, 7), (7, 7, 0), (7, 7, 7)],
    96: ramp('000', '112', '223', '334', '445', '556', '667', '777', n=16),
    112: ramp('124', '123', '013', '013', '012', '012', '002', '001', n=8),
    120: ramp('777', '467', '346', '753', '620', n=11),
    131: [(2, 1, 0), (0, 0, 1), (3, 4, 5), (7, 7, 7)],
    135: [(7, 7, 7), (7, 7, 6), (7, 7, 4), (7, 6, 3), (7, 5, 2)],
    140: [(7, 7, 7), (7, 7, 7), (6, 7, 7), (5, 7, 7), (4, 6, 7)],
}
RAMPS = {
    'sky': ramp('001', '002', '013', '113', '224', '334', '534', '643', '752', '763', n=30),
    'cloud': ramp('112', '223', '323', '433', '543', '653', '763', '774', n=16),
    'sun': ramp('752', '763', '774', '776', '777', n=6),
    'sea': ramp('653', '643', '543', '533', '433', '434', '424', '324', '224', '124', '114', '113', '013', '012', '002', '001', n=16),
    'crest': ramp('013', '124', '235', '346', '456', '567', n=10),
    'gold': ramp('323', '433', '543', '653', '763', '774', '777', n=12),
    'land': ramp('101', '112', '212', '223', '323', n=6),
}


class Palette:
    def __init__(self):
        self.colours = [None] * 256
        self.colours[227] = (7, 0, 6)
        for first, colours in FIXED.items():
            self.colours[first:first + len(colours)] = colours
        self.fit_game()
        self.steps = {}
        free = [i for i in range(16, 256) if self.colours[i] is None]
        for name, colours in RAMPS.items():
            place = {}
            for c in colours:
                if c not in place:
                    place[c] = free.pop(0)
                    self.colours[place[c]] = c
            self.steps[name] = [place[c] for c in colours]
        self.colours = [c or (0, 0, 0) for c in self.colours]

    def fit_game(self):
        """The carrier and the texts have the colours that they have in the game."""
        path = os.path.join(ROOT, 'gfx', 'palettes', 'game.nxp')
        if not os.path.exists(path):
            return
        data = open(path, 'rb').read()
        if not any(data[2 * 96:2 * 112]):
            return                      # the set has no carrier yet
        for i in list(range(16)) + list(range(96, 112)):
            high, low = data[2 * i:2 * i + 2]
            self.colours[i] = high >> 5, high >> 2 & 7, (high & 3) << 1 | low & 1

    def at(self, name, v):
        steps = self.steps[name]
        return steps[max(0, min(len(steps) - 1, int(v * len(steps))))]


# Clouds, each a few flat ovals: middle x, y, half the width, half the height.
CLOUDS = [
    [(30, 13, 44, 4), (52, 10, 24, 5), (8, 15, 30, 3)],
    [(150, 9, 40, 3), (168, 6, 22, 4), (128, 11, 24, 2)],
    [(228, 17, 38, 4), (242, 14, 20, 5)],
    [(88, 27, 46, 3), (72, 24, 22, 4), (112, 29, 30, 2)],
    [(196, 31, 34, 2), (208, 29, 16, 3)],
    [(14, 37, 30, 3), (28, 35, 14, 3)],
    [(140, 41, 40, 2), (124, 39, 16, 3), (164, 43, 26, 1)],
    [(236, 43, 26, 2), (244, 41, 12, 2)],
    [(78, 49, 30, 1), (66, 48, 14, 2)],
    [(172, 52, 36, 1), (160, 51, 12, 1)],
    [(238, 54, 24, 1)],
]
# Islands at the horizon: the points of the ridge, x and height.
ISLANDS = [
    [(-8, 3), (6, 7), (14, 12), (20, 11), (30, 18), (36, 14), (44, 9), (52, 8), (62, 3), (76, 0)],
    [(104, 0), (112, 2), (119, 5), (126, 3), (136, 0)],
    [(222, 0), (230, 4), (238, 10), (243, 8), (252, 13), (264, 6)],
]


class Scene:
    def __init__(self):
        self.p = Palette()
        self.im = Image.new('P', (W, H))
        self.px = self.im.load()

    def put(self, x, y, name, v):
        if 0 <= x < W and 0 <= y < H:
            self.px[x, y] = self.p.at(name, v)

    def sky(self):
        """Bands from night to the light round the sun."""
        for y in range(HORIZON):
            for x in range(W):
                far = math.hypot(x - SUN[0], (y - SUN[1]) * 1.6)
                glow = max(0, 1 - far / 120)
                self.put(x, y, 'sky', min(.999, (y / HORIZON) ** 1.3 * .72 + glow ** 2 * .42))

    def cloud(self, ovals):
        """The sun is low, so the light is on the lower edge, and more of it near the sun."""
        inside = set()
        for cx, cy, rx, ry in ovals:
            for y in range(cy - ry, cy + ry + 1):
                half = rx * math.sqrt(1 - ((y - cy) / (ry + .5)) ** 2)
                inside |= {(x, y) for x in range(round(cx - half), round(cx + half) + 1)}
        for x, y in inside:
            above = below = 0
            while (x, y - above - 1) in inside:
                above += 1
            while (x, y + below + 1) in inside:
                below += 1
            near = max(0, 1 - math.hypot(x - SUN[0], (y - SUN[1]) * 2) / 170)
            v = .06 + .3 * y / HORIZON + .3 * near
            if not below:
                v += .3
            elif below == 1:
                v += .16
            elif not above:
                v += .06
            self.put(x, y, 'cloud', min(.999, v))

    def sun(self):
        for y in range(SUN[1] - 9, HORIZON):
            for x in range(SUN[0] - 10, SUN[0] + 11):
                far = math.hypot(x - SUN[0], y - SUN[1])
                if far < 9.4:
                    self.put(x, y, 'sun', .1 if far > 7.6 else .3 if far > 6.4 else .6 if far > 4 else .95)

    def island(self, ridge):
        """Faces of rock: the ones that look to the sun have the light."""
        for (x0, h0), (x1, h1) in zip(ridge, ridge[1:]):
            for x in range(x0, x1):
                high = h0 + (h1 - h0) * (x - x0) / (x1 - x0)
                lit = (h1 < h0) == (x < SUN[0])
                for up in range(round(high)):
                    # A spur runs down from each point of the ridge.
                    spur = up < high - 2 and (x - x0) * 2 < high - up
                    self.put(x, HORIZON - 1 - up, 'land', (.75 if lit else .4) - .3 * spur - .1 * (up < 2))

    def shadow(self, ridge):
        for (x0, h0), (x1, h1) in zip(ridge, ridge[1:]):
            for x in range(x0, x1):
                high = (h0 + (h1 - h0) * (x - x0) / (x1 - x0)) * .4
                for down in range(math.ceil(high)):
                    if not (down & 1 and down > high - 2):
                        self.put(x, HORIZON + down, 'land', .2)

    def crest(self, x, y, half, high, name, light):
        """A wave: thick in the middle, light above and darker below."""
        for i in range(-half, half + 1):
            thick = max(1, round(high * (1 - (i / (half + 1)) ** 2)))
            rise = round(high * .6 * (1 - (i / (half + 1)) ** 2))
            for j in range(thick):
                self.put(x + i, y - rise + j, name, max(0, light - .28 * j / max(1, thick - 1)))

    def sea(self):
        for y in range(HORIZON, H):
            for x in range(W):
                self.put(x, y, 'sea', min(.999, ((y - HORIZON) / (H - HORIZON)) ** .6))
        # Where two bands meet, the lower one starts with strokes.
        edges = [y for y in range(HORIZON + 6, H - 1) if self.px[0, y] != self.px[0, y + 1]]
        for y in edges:
            below = self.px[0, y + 1]
            for x in range(-(y * 7 % 20), W, 20):
                for i in range(9):
                    if 0 <= x + i < W:
                        self.px[x + i, y] = below
        place = random.Random(11)
        y, row = HORIZON + 2.0, 0
        while y < H + 4:
            down = y - HORIZON
            size = 1 + down / 26
            half, high = round(2 + size * 2.6), max(1, round(size * .75))
            gap = round(14 + size * 13)
            x = -(row * 17 % gap) - half
            while x < W + half:
                at = x + place.randrange(-gap // 4, gap // 4 + 1)
                self.crest(at, round(y) + place.randrange(0, high + 1), half + place.randrange(-half // 3, half // 3 + 1), high,
                           'crest', .85 - down / 260)
                x += gap
            y += 1.6 + size * 1.15
            row += 1
        self.path(place)

    def path(self, place):
        """The light of the sun on the waves: strokes that get wider and further apart."""
        y = HORIZON + 0.0
        while y < H + 3:
            down = y - HORIZON
            size = 1 + down / 40
            half = round(2.5 + down * .07)
            shift = round(math.sin(down * .8) * (1 + down * .05))
            self.crest(SUN[0] + shift, round(y), half, max(1, round(size * .8)), 'gold', .99 - down / 330)
            if place.random() < .6:
                side = place.choice((-1, 1))
                self.crest(SUN[0] + shift + side * round(half * 1.9), round(y), max(1, half // 3), 1, 'gold', .6 - down / 400)
            y += 1.3 + size * .9


def main():
    s = Scene()
    s.sky()
    s.sun()
    for ovals in CLOUDS:
        s.cloud(ovals)
    s.sea()
    for ridge in ISLANDS:
        s.shadow(ridge)
        s.island(ridge)
    s.im.putpalette([round(v * 255 / 7) for c in s.p.colours for v in c])
    for name in 'art/title', 'data':
        os.makedirs(os.path.join(ROOT, name), exist_ok=True)
    s.im.save(os.path.join(ROOT, 'art', 'title', 'scene.png'))
    raw = s.im.tobytes()
    for n in range(3):
        with open(os.path.join(ROOT, 'data', f'title{n + 1}.bin'), 'wb') as f:
            f.write(raw[16384 * n:16384 * n + 16384])


if __name__ == '__main__':
    main()
