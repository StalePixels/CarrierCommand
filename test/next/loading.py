"""Compares Layer 2, from a `layer2 T load` step of a run, with the loading screen of the original.
usage: loading.py RUN_FOLDER. With a mask, the indexes are those of art/loading/screen.png."""
import os
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.join(ROOT, 'tools', 'map'))
import memory

run = sys.argv[1]
ram = open(os.path.join(run, 'dump-load-ram.bin'), 'rb').read()
pal = open(os.path.join(run, 'dump-load-pal.bin'), 'rb').read()
if os.path.exists(os.path.join(ROOT, 'gfx', 'masks', 'loading', 'screen.msk')):
    from PIL import Image
    want = Image.open(os.path.join(ROOT, 'art', 'loading', 'screen.png')).tobytes()
    bad = sum(a != b for a, b in zip(want, ram))
else:
    screen = memory.load()[0][5]
    bad = 0
    for y in range(192):
        line = (y & 7) << 8 | (y & 56) << 2 | (y & 192) << 5
        for x in range(256):
            attribute = screen[6144 + (y >> 3) * 32 + (x >> 3)]
            on = screen[line + (x >> 3)] << (x & 7) & 128
            colour = attribute & 7 if on else attribute >> 3 & 7
            level = pal[2 * ram[y * 256 + x]]
            got = (level >> 1 & 1) | (level >> 7 & 1) << 1 | (level >> 4 & 1) << 2
            bad += got != colour
print('loading screen:', 'the same' if not bad else f'{bad} pixels differ')
sys.exit(bad != 0)
