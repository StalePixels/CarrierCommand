#!/usr/bin/env python3
"""Many eyes with all pitches, rolls and headings in random scenes, on the Next.

- Each picture is the same as that of the C code on this computer.
- No byte outside the window changes, in either picture.
- The code and the tables of the view are the same at the end as at the start.
- No picture takes longer than --most lines (312 are a frame at 50 Hz).

usage: test_random.py [pictures] [seed] [--sky] [--most LINES]    --sky: nothing but the sea and the sky"""
import random
import sys

from nextview import LINE, PAGES, PICTURE_A, PICTURE_B, Script, window
from sheet import Scene
from viewhost import View, image

AROUND = 0xA5
SMALL = 9, 10, 11, 12, 14, 15, 16, 17, 18, 19, 20, 8, 13
# What does not change: page, first byte, length. Page fill: its code and tables. Page 24: the models and the tables of numbers
FIXED = (46, 0x0000, 0x0010), (46, 0x1C00, 0x0200), (24, 0x0000, 0x0F38), (24, 0x1100, 0x0100), (24, 0x1C00, 0x0400), (25, 0x0500, 0x0200)


def tilt(r):
    """An angle of 1/256 turn: often level or nearly so, sometimes anything."""
    k = r.random()
    return 0 if k < .15 else r.choice((-1, 1)) * r.randint(1, 6) if k < .5 else r.randint(-45, 45) if k < .85 else r.randint(-128, 127)


def scene(r, sky):
    flies = r.random() < .85
    mode = r.choice((20, 20, 15, 10)) if flies else r.choice((15, 10))
    x, y = r.randint(-30000, 30000), r.randint(-30000, 30000)
    s = Scene(x, r.choice((r.randint(5, 300), r.randint(100, 3000))), y, tilt(r), r.randint(0, 65535), tilt(r), flies, mode)
    s.put(0xB8FF, r.randint(0, 3))
    if sky:
        return s
    near = r.choice((600, 2500, 9000, 22000))
    at = lambda: (x + r.randint(-near, near), y + r.randint(-near, near))
    if r.random() < .6:
        s.island(r.choice((0x81, 0xA1, 0xC2, 0xE1)), r.choice((0xA0, 0x80, r.randint(0, 15) | 0x20, 0x60)), r.choice((0x80, r.randint(0, 15), 0x40)), r.choice((0x80, r.randint(0, 15), 0x40)))
        ix, iy = at()
        s.thing(0, 0, ix, 0, iy, flags=1)
    for n, side in ((1, 0), (4, 1)):
        if r.random() < .5:
            a, b = at()
            s.thing(n, 1, a, 48, b, heading=r.randint(0, 65535), flags=1, side=side)
    for n in range(6, 6 + r.choice((0, 3, 8, 14))):
        a, b = at()
        s.thing(n, r.choice(SMALL), a, r.randint(0, 900), b, r.randint(-128, 127), r.randint(0, 65535), r.randint(-128, 127), r.choice((1, 9)), r.randint(0, 1))
    return s


def main():
    args = sys.argv[1:]
    sky = '--sky' in args
    most = int(args[args.index('--most') + 1]) if '--most' in args else 10000
    numbers = [int(a) for i, a in enumerate(args) if a.isdigit() and args[i - 1] != '--most']
    count = numbers[0] if numbers else 150
    r = random.Random(numbers[1] if len(numbers) > 1 else 1)
    s, v, want = Script(), View(), []
    for page in (PICTURE_A, PICTURE_B):
        s.fill(page, 6, AROUND)
    s.dump(46, 0, 0x2000)
    for f in FIXED[2:]:
        s.dump(*f)
    for i in range(count):
        state, part = scene(r, sky), r.randint(0, 255)
        page = (PICTURE_A, PICTURE_B)[i & 1]
        s.keep(state.s, True)
        v.state(state.s, True)
        s.make(part, page)
        want.append((v.make(part), state))
        s.dump(page, 0, 0xC000)
    s.dump(46, 0, 0x2000)
    for f in FIXED[2:]:
        s.dump(*f)
    for page in (PICTURE_A, PICTURE_B):
        s.dump(page, 0, 0xC000)
    got, times = s.run('random' + ('_sky' if sky else '') + str(numbers[1] if len(numbers) > 1 else 1), 70)
    k, bad, worst = len(FIXED) - 1, 0, 0
    code = min(s.map[n] for n in ('fill_asm_old_pages',)) - 0xC000
    # what the view itself writes there: operands in the code of the fill, and the end of the runway
    own = {(46, s.map['fill_asm_' + n] - 0xC000 + 1) for n in ('row_jump', 'walk_part', 'strip_low', 'strip_high', 'strip_part', 'line_colour', 'line_colour_2')}
    own |= {(46, s.map['fill_asm_' + n] - 0xC000) for n in ('line_short', 'line_long', 'thick_short', 'thick_long', 'line_step_x')}
    own |= {(24, i) for i in range(v.runway(), v.runway() + 2)}
    before, after = got[:k], got[k + count:2 * k + count]
    for (page, at, n), a, b in zip(((46, 0, 0x2000),) + FIXED[2:], before, after):
        parts = ((0, code), (0x1C00, 0x1E00)) if page == 46 else ((0, n),)
        wrong = [i for p, q in parts for i in range(p, q) if a[i] != b[i] and (page, i) not in own]
        if wrong:
            bad += 1
            print(f'page {page}: {len(wrong)} bytes changed, from {at + wrong[0]:04X}')
    for i, ((w, state), g) in enumerate(zip(want, got[k:k + count])):
        e = state.s[0xBFE0 - 0xB700:]
        what = f'picture {i}: height {int.from_bytes(e[4:6], "little")}, pitch {(e[9] ^ 128) - 128}, roll {(e[12] ^ 128) - 128}, mode {state.s[0x55]}'
        out = [(y, x) for y in range(192) for x in range(256) if not (16 <= y < 112 and 32 <= x < 224) and g[y * 256 + x] != AROUND]
        if out:
            bad += 1
            print(what, f'- {len(out)} bytes outside the window, rows {out[0][0]} to {out[-1][0]}')
            break
        wrong = sum(a != b for a, b in zip(w, window(g)))
        if wrong:
            bad += 1
            print(what, f'- {wrong} pixels differ')
        t = times[2 * i + 1] / LINE
        worst = max(worst, t)
        if t > most:
            bad += 1
            print(what, f'- {t:.0f} lines')
        if bad > 25:
            break
    ends = max(a for n, a in s.map.items() if PAGES.get(n) == 46 and a < 0xE000 and not n.startswith(('fill_asm_hole', 'fill_asm_deck_sides', 'fill_asm_reciprocal', 'fill_asm_side', '__')))
    if ends > 0xD900 - 16:
        bad += 1
        print(f'the code of page fill goes on to {ends:04X}, where its tables are')
    print(f'{count} pictures, at most {worst:.0f} lines: ' + ('all right' if not bad else f'{bad} faults'))
    return bad != 0


if __name__ == '__main__':
    sys.exit(main())
