#!/usr/bin/env python3
"""The scenes of scenes.py as the view draws them: some moments of each, and the original's picture. usage: look.py OUT.png [scale]"""
import sys

from scenes import scenes
from sheet import Original
from viewhost import View, image

MOMENTS = (2, 64), (5, 128), (8, 200)


def main():
    from PIL import Image, ImageDraw
    scale = int(sys.argv[2]) if len(sys.argv) > 2 else 2
    v, rows = View(), []
    for name, states in scenes().items():
        cells = []
        for i, s in enumerate(states):
            v.state(s, i == 0)
            for p, part in MOMENTS:
                if p == i:
                    cells.append(image(v.make(part), scale))
        cells.append(Original().picture(states[8], True, True).resize((192 * scale, 96 * scale), 0))
        rows.append((name, cells))
    w, h = 192 * scale + 6, 96 * scale + 16
    out = Image.new('RGB', (4 * w, len(rows) * h), (60, 60, 60))
    d = ImageDraw.Draw(out)
    for y, (name, cells) in enumerate(rows):
        d.text((2, y * h + 2), name, fill=(255, 255, 255))
        for x, c in enumerate(cells):
            out.paste(c, (x * w, y * h + 14))
    out.save(sys.argv[1])


if __name__ == '__main__':
    main()
