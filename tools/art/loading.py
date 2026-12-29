#!/usr/bin/env python3
"""Paints the loading screen: art/loading/screen.png, in 256 colours.

It reads the pixels and colours of the original from original/, so it has no
shape of it. Needs Pillow. After it:

    tools/masks.py palette loading art/loading/screen.png
    tools/masks.py make loading

The original has a pattern of pixels where it wants a tone between two colours.
A pixel in such a pattern gets the tone; a pixel of a line or a flat area keeps
its own. Then each region has a ramp of colours, and its form gives the light,
which comes from above and the left. The horizon is not level, so the sky, the
sea and the deck have their bands along its slope.
"""
import math
import os
import sys

from PIL import Image

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..')
sys.path.insert(0, os.path.join(ROOT, 'tools', 'map'))
sys.dont_write_bytecode = True
import memory  # noqa: E402

W, H = 256, 192
FRAME = 54, 22, 193, 177        # the outer edge of the red frame
K, B, R, C, Y, G = 0, 1, 2, 5, 6, 7     # the Spectrum's colours; G is white or grey
SLOPE = .27                     # of the horizon: it rises to the right


def original():
    s = memory.load()[0][5][:6912]
    out = [[0] * W for _ in range(H)]
    for y in range(H):
        for x in range(W):
            bit = s[(y & 192) << 5 | (y & 7) << 8 | (y & 56) << 2 | x >> 3] >> (7 - (x & 7)) & 1
            attr = s[6144 + (y >> 3) * 32 + (x >> 3)]
            out[y][x] = attr & 7 if bit else attr >> 3 & 7
    return out


def ramp(*stops, n=8):
    """n colours of 3 bits a channel through the stops, given as three digits."""
    stops = [tuple(int(c) for c in s) for s in stops]
    out = []
    for i in range(n):
        t = i * (len(stops) - 1) / (n - 1)
        k = min(int(t), len(stops) - 2)
        out.append(tuple(int(a + (b - a) * (t - k) + .5) for a, b in zip(stops[k], stops[k + 1])))
    return out


# Each ramp goes from dark to light, or from the top to the bottom.
RAMPS = {
    'night': ramp('002', '001', '001', n=3),
    'sky': ramp('025', '036', '147', '257', '367', '477', '577', '677', n=15),
    'cloud': ramp('577', '677', '777', n=5),
    'sea': ramp('356', '245', '135', '025', '024', '013', n=11),
    'wave': ramp('013', '024', '135', '246', '357', '467', n=8),
    'foam': ramp('135', '246', '357', '467', '567', '677', '777', n=12),
    'metal': ramp('001', '112', '223', '334', '445', '556', '666', '777', n=16),
    'glass': ramp('001', '002', '013', '025', '147', '577', n=8),
    'fin': ramp('200', '300', '400', '500', '600', '710', '721', '743', n=10),
    'fire': ramp('530', '640', '751', '762', '774', '776', '777', n=9),
    'deck': ramp('112', '223', '334', '445', '556', n=5),
    'paint': ramp('444', '554', '665', '776', '777', n=7),
    'hull': ramp('000', '001', '112', '122', '223', '234', '345', '456', n=10),
    'spray': ramp('112', '223', '334', '446', '567', '677', n=8),
    'glow': ramp('100', '200', '300', '500', '700', '710', n=9),
    'rock': ramp('100', '210', '311', '421', '531', '642', '753', '764', '775', n=14),
    'grass': ramp('010', '020', '130', '240', '350', '461', '572', n=8),
    'far': ramp('245', '345', '344', '454', '564', '665', n=7),
    'shoal': ramp('024', '035', '145', '255', '465', '665', '764', '775', n=10),
    'skin': ramp('210', '321', '431', '542', '653', '753', '764', n=9),
    'vest': ramp('100', '210', '420', '630', '740', '750', '762', '774', n=10),
    'helmet': ramp('001', '112', '123', '234', '345', '567', n=7),
    'frame': ramp('300', '500', '700', '732', n=5),
    'steel': ramp('777', '677', '567', '457', '347', '236', '125', n=11),
    'low': ramp('014', '025', '036', '147', '257', '467', '677', n=11),
    'gold': ramp('777', '775', '773', '761', '750', '740', '630', '520', '410', n=9),
    'text': ramp('777', '667', '556', '445', n=6),
    'logo': ramp('677', '477', '267', '157', '046', '035', n=8),
    'bird': ramp('012', '013', '124', '246', '357', '567', '777', n=8),
}


class Canvas:
    def __init__(self):
        self.steps, self.pal = {}, [(0, 0, 0)]
        for name, colours in RAMPS.items():
            used = list(dict.fromkeys(colours))
            if len(self.pal) <= 227 < len(self.pal) + len(used):
                self.pal += [(0, 0, 0)] * (228 - len(self.pal))     # 227 is transparent
            self.steps[name] = [len(self.pal) + used.index(q) for q in colours]
            self.pal += used
        if len(self.pal) > 256:
            raise SystemExit('too many colours')
        self.pal += [(0, 0, 0)] * (256 - len(self.pal))
        self.pal[227] = (7, 0, 6)
        self.im = Image.new('P', (W, H), 0)
        self.px = self.im.load()

    def put(self, x, y, name, v):
        """v from 0 to 1 is the place in the ramp."""
        steps = self.steps[name]
        self.px[x, y] = steps[max(0, min(len(steps) - 1, int(v * len(steps))))]


class Picture:
    """The original's pixels, and the questions that the painter asks."""

    def __init__(self):
        self.c = original()

    def at(self, x, y):
        return self.c[max(0, min(H - 1, y))][max(0, min(W - 1, x))]

    def pattern(self, x, y):
        """Is the pixel in a square of 2 by 2 with equal diagonals?"""
        for i in (x - 1, x):
            for j in (y - 1, y):
                a, b = self.at(i, j), self.at(i + 1, j)
                if a != b and self.at(i + 1, j + 1) == a and self.at(i, j + 1) == b:
                    return True
        return False

    def share(self, x, y, colours):
        """How much of the 3 by 3 round the pixel has the colours. A chequered area gives one half."""
        return sum((2 - abs(i)) * (2 - abs(j)) * (self.at(x + i, y + j) in colours)
                   for i in (-1, 0, 1) for j in (-1, 0, 1)) / 16

    def streak(self, x, y, sky):
        """How much of the sky along the slope of the horizon, 13 pixels long, is white."""
        total = have = 0
        for i in range(-6, 7):
            for j in (-1, 0, 1):
                q = x + i, y + j - round(i * SLOPE)
                if q in sky:
                    w = (7 - abs(i)) * (2 - abs(j))
                    total += w
                    have += w * (self.at(*q) == G)
        return have / total

    def tone(self, x, y, light):
        """0 for dark, 1 for light, and the share in a pattern."""
        if self.pattern(x, y):
            return self.share(x, y, light)
        return float(self.at(x, y) in light)


def flood(seeds, inside):
    out, todo = set(), list(seeds)
    while todo:
        x, y = todo.pop()
        if (x, y) not in out and 0 <= x < W and 0 <= y < H and inside(x, y):
            out.add((x, y))
            todo += [(x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)]
    return out


def within(box):
    x0, y0, x1, y1 = box
    return lambda x, y: x0 <= x <= x1 and y0 <= y <= y1


def horizon(x):
    return 105 - SLOPE * (x - 56)


def regions(p):
    """{(x, y): name} for all that is inside the frame, and the aircraft."""
    reg = {}
    inner = within((56, 24, 191, 175))
    around = [(i, j) for i in (-1, 0, 1) for j in (-1, 0, 1)]

    def give(name, pixels):
        for q in pixels:
            reg.setdefault(q, name)

    # The deck: all that joins the pattern in its middle, and the paint on it.
    box = within((56, 96, 191, 156))
    deck = flood([(120, 115), (121, 115)], lambda x, y: box(x, y) and p.pattern(x, y)
                 and not (79 < x < 92 and 107 < y < 120))
    rows = {}
    for x, y in deck:
        a, b = rows.get(y, (x, x))
        rows[y] = min(a, x), max(b, x)
    give('deck', deck)
    person = within((80, 80, 104, 128))
    give('paint', [(x, y) for y, (a, b) in rows.items() for x in range(a, b + 1)
                   if p.at(x, y) == G and (not person(x, y) or x > 92 and y > 112)
                   and any(p.at(x + i, y + j) == G for i, j in ((1, 0), (-1, 0), (0, 1), (0, -1)))])
    give('notch', flood([(162, 107)], lambda x, y: p.at(x, y) == K and y < 118 and x > 150))
    give('hull', flood([(130, 152)], lambda x, y: p.at(x, y) == K and y > 118 and (x, y) not in reg))

    # The person at the left.
    for y in range(80, 129):
        for x in range(80, 105):
            c = p.at(x, y)
            if (x, y) in reg or y > 111 and x > 92 and c == G:
                continue
            if y < 104 and (c == K and not (y > 87 and p.share(x, y, (G,)) > .3)
                            or c == C and x > 94 and y > 92 and p.pattern(x, y)):
                reg[x, y] = 'helmet'
            elif y < 104 and x > 84 and c == C and 91 <= y <= 99 and x < 90:
                reg[x, y] = 'goggles'
            elif 88 <= y < 108 and (c == G or y < 104 and c == K) and x > 82:
                reg[x, y] = 'face'
            elif 104 <= y < 121 and c in (K, G) and x + y < 211 or c == B and x > 94 and 102 < y < 105:
                reg[x, y] = 'vest'
    give('side', [(x, y) for y in range(110, 131) for x in range(62, 90)
                  if p.at(x, y) == K or p.pattern(x, y) or p.at(x, y) == G and y in range(120, 127) and x > 70])

    # The aircraft: what the sky cannot reach. The sky keeps one pixel away from
    # a dark line, so it does not go through the corners of one.
    air = within((100, 16, 162, 81))
    sky = lambda x, y: 56 <= x <= 191 and (24 if x > 135 else 26) <= y <= 110
    line = {(x, y) for y in range(14, 112) for x in range(56, 192)
            if p.at(x, y) in (K, R) or p.at(x, y) == B and y < 60}
    core = flood([(70, 40), (170, 32), (150, 82)],
                 lambda x, y: sky(x, y) and p.at(x, y) in (C, G, Y)
                 and not any((x + i, y + j) in line for i, j in around))
    edge = {(x + i, y + j) for x, y in core for i, j in around} - line
    core |= {(x, y) for x, y in edge if p.at(x, y) in (C, G, Y)}
    plume = flood([(112, 86)], lambda x, y: p.at(x, y) == G and 72 <= y < 99 and 103 < x < 128
                  and (y > 79 or x < 112))
    give('plume', plume)
    for y in range(16, 81):
        for x in range(100, 163):
            c = p.at(x, y)
            if (x, y) in reg or not air(x, y) or y < 26 and x < 136 or x > 150 and y > 66:
                continue
            if c == C and x < 110 and 38 < y < 52 and p.share(x, y, (R,)) > .4:
                reg[x, y] = 'mark'
            elif c == R and (x < 113 or 118 < x < 130):
                reg[x, y] = 'fin' if x < 113 else 'number'
            elif c == K and x < 161 or c == C and (x, y) not in core and (y > 23 or x > 142):
                reg[x, y] = 'air'
            elif c == B and (y < 24 and x > 142 and p.pattern(x, y) or 28 < y < 33):
                reg[x, y] = 'air'
    # The land, the sea and the sky are what is left.
    for y in range(24, 176):
        for x in range(56, 192):
            if (x, y) in reg or not inner(x, y):
                continue
            c = p.at(x, y)
            above = y < horizon(x) + 3
            if y < 26 and x < 136:
                continue
            if c == Y and (140 < x < 159 and y < 80 or 158 < x < 163 and y < 66):
                reg[x, y] = 'sky'
            elif c == C and x > 150 and y > 84:
                reg[x, y] = 'sea'
            elif c == G and 96 < y < 156 and x < rows.get(y, (0, 0))[1] and (x > 92 and y > 106 or x < 66 and y > 148):
                reg[x, y] = 'deck'
            elif c == R:
                reg[x, y] = 'port'
            elif c == Y and x > 180 and y > 99:
                reg[x, y] = 'foam'
            elif c == K and (x < 150 or y > 96):
                reg[x, y] = 'hull'
            elif c in (Y, K) or c in (C, B, G) and x > 140 and p.share(x, y, (Y,)) > .3 and p.pattern(x, y):
                reg[x, y] = 'land'
            elif c == C or c == G and above:
                reg[x, y] = 'sky'
            else:
                reg[x, y] = 'sea' if c == B else 'foam'
    return reg


def paint_sky(cv, p, sky, x, y):
    t = (y + SLOPE * (x - 56) - 26) / 80
    cloud = p.streak(x, y, sky)
    if p.at(x, y) == G and p.share(x, y, (G,)) > .7:
        cloud = max(cloud, .75)
    if cloud > .3:
        cv.put(x, y, 'cloud', (cloud - .3) / .5)
    else:
        cv.put(x, y, 'sky', t * .8 + min(.4, cloud * 1.4))


def paint_sea(cv, p, x, y):
    far = y - horizon(x)
    white = p.share(x, y, (G,))
    if y > 96 and white > .1 and p.at(x, y) == B:
        cv.put(x, y, 'foam', white * .75)
        return
    t = min(1, far / 62) ** .7
    # Crests: long and close at the horizon, larger near the ship.
    size = 3 + far / 9
    row = far / size
    crest = row % 1 < 1.2 / size and math.sin(x / (3 + far / 14) + int(row) * 2.4) > .35
    if crest and far > 3:
        cv.put(x, y, 'wave', .85 - t * .6)
    else:
        cv.put(x, y, 'sea', t)


def main():
    p, cv = Picture(), Canvas()
    reg = regions(p)
    sky = {q for q, name in reg.items() if name == 'sky'}

    def same(x, y, i, j):
        return reg.get((x + i, y + j)) == reg.get((x, y))

    def depth(x, y, i, j, most):
        """The steps in one direction to the edge of the region."""
        for n in range(1, most + 1):
            if not same(x, y, i * n, j * n):
                return n - 1
        return most

    for y in range(H):
        for x in range(W):
            c = p.at(x, y)
            name = reg.get((x, y))
            along = y + SLOPE * (x - 56)
            if name is None:
                border(cv, p, reg, x, y, c)
            elif name == 'sky':
                paint_sky(cv, p, sky, x, y)
            elif name == 'sea':
                if x > 151 and y > 165:
                    cv.put(x, y, 'bird', p.tone(x, y, (G,)) * .9)
                elif p.share(x, y, (Y,)) > .1:
                    cv.put(x, y, 'shoal', p.share(x, y, (Y,)) * .65 + .25)
                else:
                    paint_sea(cv, p, x, y)
            elif name in ('hull', 'foam') and y > 158 and x < 153 and .1 < p.share(x, y, (G,)) < .9 and p.share(x, y, (K,)) > 0:
                cv.put(x, y, 'spray', p.share(x, y, (G,)))
            elif name == 'foam':
                if x > 151 and y > 165:
                    cv.put(x, y, 'bird', p.tone(x, y, (G,)) * .9 + .1 * (c == G))
                else:
                    deep = min(depth(x, y, 0, -1, 9), depth(x, y, 1, 0, 9), depth(x, y, -1, 0, 9), depth(x, y, 0, 1, 5) + 2)
                    v = .45 + .3 * p.share(x, y, (G,)) + deep * .035
                    v -= .16 * (math.sin(along / 2.3 + 1.6 * math.sin(x / 9)) > .55)
                    cv.put(x, y, 'foam', v)
            elif name == 'land':
                land(cv, p, x, y, c)
            elif name == 'plume':
                left, right = depth(x, y, -1, 0, 12), depth(x, y, 1, 0, 12)
                core = min(left, right) / max(1, (left + right) / 2)
                cv.put(x, y, 'fire', .1 + core * .75 + (y - 74) / 60)
            elif name in ('deck', 'paint'):
                far = (along - 112) / 48
                if name == 'paint':
                    cv.put(x, y, 'paint', .55 + far * .5 - .35 * (not same(x, y, 0, 1)))
                else:
                    v = .74 - far * .3
                    w = 1 / (along - 88)
                    side = (x - 117) * w * 3.2
                    seam = w < .055 and (abs(w * 260 % 1 - .5) < 130 * w * w or abs(side % 1 - .5) < 1.6 * w)
                    v -= .2 * seam
                    v += .16 * max(0, 1 - math.hypot((x - 111) / 26, (y - 98) / 12))
                    cv.put(x, y, 'deck', v)
            elif name == 'notch':
                cv.put(x, y, 'hull', .15 + .35 * (not same(x, y, 0, -1)) + .03 * depth(x, y, 0, 1, 6))
            elif name == 'hull' and 57 < x < 190 and y < 175 and p.share(x, y, (R,)) > .1 or name == 'port':
                cv.put(x, y, 'glow', p.share(x, y, (R,)) * .9 + .2 * (c == R))
            elif name == 'hull':
                up = depth(x, y, 0, -1, 40)
                v = .78 if up == 0 else .55 if up == 1 else .42 - up * .012
                if up > 3 and (up == 9 or up == 20):
                    v -= .14
                elif up > 3 and (x + up // 11 * 9) % 22 == 0:
                    v -= .14
                cv.put(x, y, 'hull', v)
            elif name == 'helmet':
                v = .1
                if y > 86:
                    v = .3 + .4 * p.tone(x, y, (C, G)) + .4 * (not same(x, y, 0, -1)) - .03 * (x - 92)
                cv.put(x, y, 'helmet', v)
            elif name == 'goggles':
                cv.put(x, y, 'glass', .75 - (y - 91) * .05)
            elif name == 'face':
                cv.put(x, y, 'skin', .35 + .6 * p.tone(x, y, (G,)) - .025 * max(0, x - 86) - .15 * (y > 102))
            elif name == 'vest':
                cv.put(x, y, 'vest', .1 + .75 * p.tone(x, y, (G,)) - .008 * (y - 108))
            elif name == 'side':
                top = y < 121
                v = .5 - (y - 110) * .01 if top else .12 + .5 * p.tone(x, y, (G,))
                cv.put(x, y, 'deck', v)
            elif name == 'fin':
                v = .62 - (x - 101) * .035 + .25 * (not same(x, y, -1, 0)) - .2 * (not same(x, y, 1, 0))
                cv.put(x, y, 'fin', .8 if 102 < x < 110 and p.pattern(x, y) and p.share(x, y, (C,)) > .3 else v)
            elif name == 'mark':
                cv.put(x, y, 'fin', .8)
            elif name == 'number':
                cv.put(x, y, 'fin', .45)
            elif name == 'air':
                aircraft(cv, p, x, y, c)
    cv.im.putpalette([round(v * 255 / 7) for q in cv.pal for v in q])
    to = os.path.join(ROOT, 'art', 'loading', 'screen.png')
    os.makedirs(os.path.dirname(to), exist_ok=True)
    cv.im.save(to)
    return reg


def aircraft(cv, p, x, y, c):
    glass = 116 < x < 130 and 34 < y < 45 or 150 < x < 158 and 18 < y < 31
    solid = c == K and not p.pattern(x, y)
    if glass and solid:
        cv.put(x, y, 'glass', .55 - (y - (34 if x < 131 else 18)) * .05)
        return
    tone = p.tone(x, y, (C,)) + .5 * p.share(x, y, (R,)) * p.pattern(x, y)
    across = (x - 112) * .83 + (y - 80) * .55        # from the lit side to the other
    if solid or p.at(x - 1, y) == R and x < 114:
        v = .06
    else:
        v = .3 + .5 * tone - across * .009
        if p.at(x - 1, y - 1) == K and not p.pattern(x - 1, y - 1):
            v += .14            # the lit side of a joint
    cv.put(x, y, 'metal', v)


def land(cv, p, x, y, c):
    if x < 80 and y > 105 and p.share(x, y, (B,)) > .1:
        cv.put(x, y, 'shoal', .25 + .65 * p.share(x, y, (Y,)))
        return
    if x < 80:
        cv.put(x, y, 'grass', .75 - (y - 99) * .08)
        return
    dark, light = p.share(x, y, (K,)), p.share(x, y, (Y,))
    if y > 87:
        cv.put(x, y, 'shoal', .3 + .65 * light)
    elif y < 57 and dark == 0:
        cv.put(x, y, 'far', .95 - (x - 176) * .05 - .12 * ((x * 2 + y) % 9 < 2))
    elif dark == 0 and y < 75 and any(p.at(x, y - n) in (C, G) for n in (1, 2, 3)):
        cv.put(x, y, 'grass', .85 - .12 * sum(p.at(x, y - n) == Y for n in (1, 2, 3)))
    else:
        cv.put(x, y, 'rock', .9 - dark * .85 - (c == K and not p.pattern(x, y)) * .1 - (x - 160) * .006)


def border(cv, p, reg, x, y, c):
    x0, y0, x1, y1 = FRAME
    frame = c == R or c == B and y in (22, 23) and 135 < x < 150 or c == C and x < 60 and y > 20
    if frame:
        lit = x == x0 or y == y0 or x == x1 - 1 or y == y1 - 1
        cv.put(x, y, 'frame', .7 if lit else .3)
    elif c == C and x < 62 and y > 23 or c == C and y > 20 and x < 136 and p.at(x - 1, y) == B == p.at(x + 1, y):
        cv.put(x, y, 'night', .9)
    elif c == C and y < 26 and any(p.at(x + i, y + j) == Y for i in (-1, 0, 1) for j in (-1, 0, 1)):
        cv.put(x, y, 'night', .9)       # the shadow of one word on the other
    elif c == C and y < 26:
        if y < 14:
            cv.put(x, y, 'steel', (y - 3) / 11)
        else:
            cv.put(x, y, 'low', (y - 14) / 11)
    elif c == Y:
        cv.put(x, y, 'gold', (y - 8) / 8)
    elif c == C:
        cv.put(x, y, 'logo', (y - 184) / 8)
    elif c in (G, B) and 160 < x < 176 and 176 <= y < 184 and p.share(x, y, (G,)) > .3:
        cv.put(x, y, 'bird', p.tone(x, y, (G,)) - (y - 176) * .05)
    elif c == G:
        if x > 195:
            cv.put(x, y, 'text', (x - 200) / 6)
        else:
            cv.put(x, y, 'text', (y - 180) / 14)
    else:
        near = any(p.at(x - i, y - i) in (C, Y, G, R) for i in (1, 2))
        cv.put(x, y, 'night', .5 if near else 0)


if __name__ == '__main__':
    main()
