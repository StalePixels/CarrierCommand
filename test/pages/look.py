"""Makes one picture of every page: look.py OUT.png [scale]. The colours are those of tools/art/palette.py."""
import os
import random
import sys

from pageslib import Original, Ours, ROOT, random_state
from colours import light

import ctypes  # noqa: E402
from PIL import Image  # noqa: E402


def image(ours):
    im = Image.new('RGB', (192, 96))
    im.putdata([light(v) for row in ours.picture() for v in row])
    return im


def main(out, scale=3):
    original = Original()
    ours = Ours([bytes(original.start[n * 16384:(n + 1) * 16384]) for n in range(8)])
    base = original.state()
    pages = []

    def show(mode, seed, *pokes):
        s = bytearray(random_state(random.Random(seed), base, mode))
        for a, *v in pokes:
            s[a - 0xB700:a - 0xB700 + len(v)] = bytes(x & 255 for x in v)
        ours.state(bytes(s))
        ours.lib.page_facts()
        if mode in (5, 10, 15, 18, 20, 23):
            ours.lib.window_fill(24)
        ours.lib.page_make()
        ours.lib.page_over()
        pages.append(image(ours))

    game = [(0xBC00, *base[0x500:0x600]), (0xBD20, *base[0x620:0x640]), (0xBD80, *base[0x680:0x6A0]), (0xB89D, 0)]
    import json  # the islands of an action game: some of each
    r = random.Random(5)
    isl = bytearray(base[0x500:0x600])
    for n in range(32):
        o = 1 if n < 14 else 2 if n > 17 else 4
        isl[8 * n + 2] = isl[8 * n + 2] & 0x18 | o | (r.randrange(1, 4) if n % 31 else 0) << 5 | (0x80 if o != 4 else 0)
        isl[8 * n + 3] = isl[8 * n + 3] & 0x20 | (0x9F if o != 4 else 0x50)
        isl[8 * n + 4:8 * n + 6] = bytes((0x9F, 0xBF)) if o != 4 else bytes((0x50, 0x50))
    game[0] = (0xBC00, *isl)
    ship = bytearray(base[0x620:0x640])
    ship[1:4] = (-130000 & 0xFFFFFF).to_bytes(3, 'little')
    ship[6:9] = (10000).to_bytes(3, 'little')
    ship[10:12] = bytes((0, 60))
    game[1] = (0xBD20, *ship)
    enemy = bytearray(base[0x680:0x6A0])
    enemy[1:4] = (60000).to_bytes(3, 'little')
    enemy[6:9] = (-20000 & 0xFFFFFF).to_bytes(3, 'little')
    game[2] = (0xBD80, *enemy)
    game.append((0xB86C, 2))
    game[3] = (0xB89D, 1, *(-60000 & 0xFFFFFF).to_bytes(3, 'little'), *(30000).to_bytes(3, 'little'))
    for z in range(8):
        cx, cy = ((0, 0), (0, 0), (-400, 0), (-1000, 0), (-1920, -100), (-1920, -384), (0, 0), (0, 0))[z]
        show(6, 1, *game, (0xBB5D, 0), (0xBB54, z, cx & 255, cx >> 8, cy & 255, cy >> 8))
    show(6, 1, *game, (0xBB5D, 1), (0xBB54, 6, 0, 0, 0, 0))
    show(6, 1, *game, (0xBB5D, 1), (0xBB54, 7, 0x80, 0xF8, 0x80, 0xFE))
    show(16, 3, (0xBB5E, 5), (0xBB5E, 5))
    show(21, 4, *game)
    show(7, 3, (0xB938, 0, 5, 0), (0xBB00, 90, 20, 50, 100, 80, 100, 40))
    show(7, 3, (0xB938, 0, 2, 0), (0xBB00, 20, 90, 100, 10, 50, 60, 90))
    show(7, 5, (0xB938, 0, 5, 1))
    for k in range(5):
        show(8, k, (0xB8DC, k))
    show(9, 1, (0xBB10, *[(i * 37) % 121 if i % 3 == 0 else 0 for i in range(32)]))
    show(9, 1, (0xBB10, *bytes(32)))
    show(11, 2)
    for k in range(8):
        show(17, k, (0xBB77, 4, 4, 4), (0xBB5C, k))
    for k in range(4):
        show(22, k, (0xBB7A, 4, 4, 4), (0xBB5B, k))
    show(17, 3, (0xBB77, 3, 3, 3))
    show(19, 2, (0xBB77, 4, 2, 1))
    show(24, 6, (0xBB7A, 4, 3, 4))
    show(10, 1, (0xB757, 1))
    show(15, 1, (0xB757, 1), (0xB901, 5), (0xB8F9, 0xA0, 0xBD), (0xBDA0 + 26, 1))
    show(15, 1, (0xB757, 1), (0xB901, 12), (0xB8F9, 0xA0, 0xBD), (0xBDA0 + 26, 1))
    show(0, 1, (0xB954, 0), (0xB93C, 16))
    show(2, 1)
    show(3, 1, (0xB764, 0))
    show(6, 1, *game, (0xBB54, 3), (0xB990, 1))
    across = 4
    sheet = Image.new('RGB', (across * 196, (len(pages) + across - 1) // across * 100), (90, 90, 90))
    for n, im in enumerate(pages):
        sheet.paste(im, (n % across * 196 + 2, n // across * 100 + 2))
    sheet.resize((sheet.width * scale, sheet.height * scale), 0).save(out)
    print(len(pages), 'pages')


if __name__ == '__main__':
    main(sys.argv[1], int(sys.argv[2]) if len(sys.argv) > 2 else 3)
