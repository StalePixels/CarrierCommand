#!/usr/bin/env python3
"""Plays the scenes of scenes.py on the Next, PICTURES pictures to a pass, in turn on both Layer 2 pictures.

- Each picture that is saved is the same as that of the C code on this computer, so the assembly is right and
  nothing is left behind from the picture before.
- No pixel outside the window changes.
- Time: lines of the display (312 are a frame at 50 Hz) for a picture, and for view_keep.

usage: test_next.py [--sheet FILE.png] [--parts] [scene ...]   --parts: the time of each part of a picture"""
import sys

from nextview import LINE, PICTURE_A, PICTURE_B, Script, window
from scenes import scenes
from viewhost import View, image

PICTURES = 4                    # of a pass
AROUND = 0xA5                   # what is outside the window before the first picture
PARTS = ('place_all', 'ship_put', 'land_make', 'pass_make', 'scene_make', 'piece_put', 'node_draw', 'model_draw', 'deck_draw', 'ways_make', 'points_make', 'points_flat', 'points_middle', 'faces_make', 'face_cut', 'cut_near', 'place_make',
         'turn_level', 'turn_flier', 'smalls_put', 'back_make', 'bands_tilted', 'crests_make', 'crests_put', 'fill_make', 'cover_find', 'cover_beach', 'crests', 'large', 'edge', 'rows', 'line', 'pages_out')


def main():
    args, sheet, parts = sys.argv[1:], None, ()
    if args[:1] == ['--sheet']:
        sheet, args = args[1], args[2:]
    if args[:1] == ['--parts']:
        parts, args = PARTS, args[1:]
    all_scenes = {n: s for n, s in scenes().items() if not args or n in args}
    s, v, want, marks = Script(), View(), [], []
    for page in (PICTURE_A, PICTURE_B):
        s.fill(page, 6, AROUND)
    for name, states in all_scenes.items():
        for i, state in enumerate(states):
            s.keep(state, i == 0)
            v.state(state, i == 0)
            marks.append((name, 'keep', None))
            for k in range(PICTURES):
                part, page = 256 * k // PICTURES, (PICTURE_A, PICTURE_B)[k & 1]
                s.make(part, page)
                marks.append((name, 'make', None))
                drawn = v.make(part)
                if (i + k) % 5 == 4 or k == 3 and i in (2, 8):
                    s.picture(page)
                    want.append((name, i, part, drawn))
    for page in (PICTURE_A, PICTURE_B):
        s.dump(page, 0, 0xC000)
    got, times = s.run('scenes_' + '_'.join(args)[:20].replace(' ', '_'), 60, parts)
    bad, cells = 0, []
    for (name, i, part, w), g in zip(want, got):
        g = window(g)
        wrong = sum(a != b for a, b in zip(w, g))
        if wrong:
            bad += 1
            print(f'{name}, pass {i}, part {part}: {wrong} pixels differ')
        cells.append((name, w, g, wrong))
    for data in got[-2:]:
        around = sum(data[y * 256 + x] != AROUND for y in range(192) for x in range(256) if not (16 <= y < 112 and 32 <= x < 224))
        if around:
            bad += 1
            print(f'outside the window {around} pixels change')
    for name in all_scenes:
        t = [x / LINE for (n, what, _), x in zip(marks, times) if n == name and what == 'make']
        k = [x / LINE for (n, what, _), x in zip(marks, times) if n == name and what == 'keep']
        print(f'{name:18} {sum(t) / len(t):5.0f} lines a picture, at most {max(t):4.0f}. A pass {max(k):4.0f}')
        if parts:
            cost, count = {}, {}
            for (n, what, _), x, e in zip(marks, times, s.entered):
                if n == name and what == 'make':
                    e = e + [('', x)]
                    for (f, a), (_, b) in zip(e, e[1:]):
                        cost[f] = cost.get(f, 0) + (b - a) / LINE / len(t)
                        count[f] = count.get(f, 0) + 1 / len(t)
            print('   ' + ', '.join(f'{f} {c:.0f} ({count[f]:.0f})' for f, c in cost.items()))
    if sheet:
        from PIL import Image
        cells = [c for c in cells if c[3]] or cells
        cells = cells[:24]
        out = Image.new('RGB', (2 * 780, (len(cells) + 1) // 2 * 196), (60, 60, 60))
        for n, (_, w, g, _) in enumerate(cells):
            out.paste(image(w, 2), (n % 2 * 780, n // 2 * 196))
            out.paste(image(g, 2), (n % 2 * 780 + 388, n // 2 * 196))
        out.save(sheet)
    print('the same as on this computer' if not bad else f'{bad} faults')
    return bad != 0


if __name__ == '__main__':
    sys.exit(main())
