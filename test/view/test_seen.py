#!/usr/bin/env python3
"""On the Next: seen.c against the same C code on this computer, byte for byte, in random scenes (seen.py compares that with
the original), and view_title: the same picture as on this computer, over what is there, and only in rows 64 to 111.
Prints the time of each. usage: test_seen.py [scenes] [seed] [--sheet FILE.png]"""
import random
import sys

import seen
from nextview import LINE, PICTURE_B, Script
from viewhost import View, image

STATE, LENGTH, GROUND = seen.STATE, seen.LENGTH, 0x5A


def main():
    args = sys.argv[1:]
    sheet = args[args.index('--sheet') + 1] if '--sheet' in args else None
    numbers = [int(a) for a in args if a.isdigit()]
    count = numbers[0] if numbers else 60
    r = random.Random(numbers[1] if len(numbers) > 1 else 1)
    b, v, s = seen.Both(), View(), Script()
    want, angles, bad = [], [0, 0x1000, 0x2345, 0x4000, 0x6123, 0x8000, 0xA777, 0xC000, 0xEEEE], 0
    for _ in range(count):
        state = seen.scene(r, b.start)
        b.set(state)
        b.lib.view_seen()
        hit = bool(b.lib.seen_sight())
        want.append((bytes(b.mem[STATE:STATE + LENGTH]), hit))
        s.poke(STATE, state)
        s.work(4)
        s.work(5)
        s.dump(5, STATE - 0xA000, LENGTH)
        s.dump(4, s.map['_value'] - 0x8000, 1)
    s.poke('view_page', [PICTURE_B])
    titles = []
    for a in angles:
        s.fill(PICTURE_B, 6, GROUND)
        s.poke('angle', a.to_bytes(2, 'little'))
        s.work(3)
        s.dump(PICTURE_B, 0, 0xC000)
        for i in range(len(v.screen)):
            v.screen[i] = GROUND
        v.lib.host_title(a)
        titles.append(bytes(v.screen))
    got, times = s.run('seen', 40)
    for i, (w, hit) in enumerate(want):
        g, value = got[2 * i:2 * i + 2]
        wrong = [STATE + k for k in range(LENGTH) if g[k] != w[k]]
        if wrong or bool(value[0]) != hit:
            bad += 1
            print(f'scene {i}: hit {value[0]}/{hit}', ' '.join('%04X' % k for k in wrong[:12]))
    cells = []
    for a, w, g in zip(angles, titles, got[2 * count:]):
        wrong = sum(p != q for p, q in zip(w[16 * 256:112 * 256], g[16 * 256:]))
        out = sum(g[y * 256 + x] != GROUND for y in range(192) for x in range(256) if not (64 <= y < 112 and 32 <= x < 224))
        colours = {c for c in g if c != GROUND}
        if wrong or out or not colours <= {*range(16), *range(96, 112)}:
            bad += 1
            print(f'title {a:04X}: {wrong} pixels differ, {out} outside rows 64 to 111, colours {sorted(colours)}')
        cells.append(b''.join(g[y * 256 + 32:y * 256 + 224] for y in range(16, 112)))
    if sheet:
        from PIL import Image
        im = Image.new('RGB', (3 * 388, 3 * 196))
        for i, c in enumerate(cells):
            im.paste(image(c, 2), (i % 3 * 388, i // 3 * 196))
        im.save(sheet)
    t = [x / LINE for x in times]
    a, c, d = t[0:2 * count:2], t[1:2 * count:2], t[2 * count:]
    print(f'view_seen {sum(a) / count:.0f} lines, at most {max(a):.0f}. seen_sight at most {max(c):.0f}. view_title {sum(d) / len(d):.0f}, at most {max(d):.0f}')
    print('the same as on this computer' if not bad else f'{bad} faults')
    return bad != 0


if __name__ == '__main__':
    sys.exit(main())
