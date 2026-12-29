#!/usr/bin/env python3
"""The colours of the game: writes the set `game`, gfx/palettes/game.nxp.

usage: palette.py             writes the file
       palette.py sheet FILE  a picture of all colours with their indexes. Needs Pillow

docs/engine.md says who has which indexes. Each part of the game has a line in PARTS: its first
index and its colours in order. A colour is three digits from 0 to 7: red, green, blue. A ramp goes
from dark to light, with the steps between its stops. An index with no part is black.
"""
import os
import sys

TOP = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..')
OUT = os.path.join(TOP, 'gfx', 'palettes', 'game.nxp')
CLEAR = 227                     # transparent. No other index may have its colour


def ramp(*stops, n=8):
    """n colours through the stops."""
    out = []
    for i in range(n):
        t = i * (len(stops) - 1) / (n - 1)
        k = min(int(t), len(stops) - 2)
        out.append(''.join(str(int(int(a) + (int(b) - int(a)) * (t - k) + .5)) for a, b in zip(stops[k], stops[k + 1])))
    return out


PARTS = [
    # the Spectrum's
    (0, ['000', '005', '500', '505', '050', '055', '550', '555', '222', '007', '700', '707', '070', '077', '770', '777']),
    # the view
    (16, ramp('013', '025', '136', '257', '467', '677', n=16)),                 # sky, from the top to the horizon
    (32, ramp('467', '356', '245', '135', '124', '024', '023', n=14) + ['467', '777']),       # sea, from the horizon to near. Foam
    (48, ['653', '542', '241', '251', '141', '131', '352', '452']),             # beach, grass
    (56, ['222', '333', '665', '750', '111', '444', '555', '666']),             # asphalt, its marks
    (64, ramp('110', '221', '331', '442', '552', '653')),                       # earth
    (72, ramp('111', '222', '333', '444', '555', '777')),                       # rock
    (80, ramp('112', '223', '334', '445', '556', '777')),                       # walls
    (88, ramp('200', '310', '420', '530', '641', '752')),                       # roofs
    (96, ramp('011', '122', '233', '344', '455', '677')),                       # the player's hull
    (104, ramp('111', '222', '333', '444', '555', '666')),                      # and its deck
    (112, ramp('100', '200', '300', '411', '522', '633')),                      # the enemy's hull
    (120, ramp('100', '111', '211', '322', '433', '544')),                      # and its deck
    (128, ramp('112', '223', '335', '446', '557', '777')),                      # the player's machines
    (136, ramp('002', '013', '024', '036', '147', '367')),                      # and their wings and trim
    (144, ramp('200', '300', '410', '520', '630', '762')),                      # the enemy's machines
    (152, ramp('100', '200', '400', '600', '710', '743')),                      # and their wings and trim
    (160, ['750', '720', '776', '760', '530', '400', '333', '555']),            # fire, smoke
    (168, ['774', '777', '013', '111', '000', '777', '700', '445']),            # shots, glass, doors, lines
    # the panel. An icon that is lit has the index + 8
    (176, ['001', '112', '123', '345', '444', '665', '777', '731']),            # a steel plate with an ivory sign
    (184, ['002', '015', '027', '257', '467', '677', '777', '760']),            # and lit: blue
    (192, ['001', '112', '123', '345', '530', '750', '763', '711']),            # a steel plate with an amber sign
    (200, ['010', '030', '141', '474', '464', '675', '777', '772']),            # and lit: green
    (208, ['111', '122', '233', '344', '455', '777']),                          # the metal of the console
    (214, ['010', '373', '030']),                                               # green screens: glass, letters, lines
    (217, ['161', '750', '710', '001']),                                        # gauges: good, low, bad, glass
    (221, ['577', '554', '157']),                                               # score, marks, height
    # the pages in the window
    (224, ['002', '013', '025']),                                               # deep sea, its grid, shallow water
    (228, ['135', '131', '362', '026', '257', '400', '732', '653']),            # links; land of nobody, player, enemy; sand
    (236, ['001', '012', '113', '124', '235', '345']),                          # ground, panel, stripe, heading, edge, dim text
    (242, ['272', '750', '711', '031', '420', '301']),                          # good, low, bad, and dark
    (248, ['137', '556', '334', '122', '677', '763', '267', '014']),            # chosen; steel; text, amber, cyan; own links
]


def colours():
    """{index: (red, green, blue)}, each from 0 to 7."""
    out = {}
    for first, part in PARTS:
        for i, c in enumerate(part):
            if first + i in out:
                raise ValueError(f'index {first + i} is in two parts')
            if c == '707' and first + i != 11:
                raise ValueError(f'index {first + i} has the transparent colour')
            out[first + i] = tuple(int(d) for d in c)
    # The Spectrum's bright magenta has the colour that Layer 2 hides, so it is a step less.
    out[11] = 7, 1, 7
    out[CLEAR] = 7, 0, 7
    return out


def for_png():
    c = colours()
    return [v * 255 // 7 for i in range(256) for v in c.get(i, (0, 0, 0))]


def main():
    c = colours()
    if sys.argv[1:2] == ['sheet']:
        from PIL import Image, ImageDraw
        im = Image.new('RGB', (16 * 40, 16 * 28))
        d = ImageDraw.Draw(im)
        p = for_png()
        for i in range(256):
            x, y, rgb = i % 16 * 40, i // 16 * 28, tuple(p[3 * i:3 * i + 3])
            d.rectangle((x, y, x + 39, y + 27), fill=rgb)
            d.text((x + 2, y + 1), str(i), fill=(0, 0, 0) if sum(rgb) > 380 else (255, 255, 255))
        im.save(sys.argv[2])
        return
    data = bytearray()
    for i in range(256):
        r, g, b = c.get(i, (0, 0, 0))
        data += bytes([r << 5 | g << 2 | b >> 1, b & 1])
    with open(OUT, 'wb') as f:
        f.write(data)


if __name__ == '__main__':
    main()
