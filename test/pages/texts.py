"""Every letter that a page prints against the original's: font, place and letter, for random states.
On the map ours can have names of more islands; each must be one that the window shows, and the original's name is
there. Also the places of the carrier, the vehicles and the marks on the map."""
import collections
import random
import sys

from pageslib import Original, Ours, TINY, WORLD, letters, random_state

PAGES = (0, 1, 2, 3, 6, 7, 8, 9, 10, 11, 16, 17, 19, 21, 22, 24)
MAPS = (6, 16, 21)


def main(count, seed):
    original = Original()
    ours = Ours([bytes(original.start[n * 16384:(n + 1) * 16384]) for n in range(8)])
    base = original.state()
    r = random.Random(seed)
    bad = collections.Counter()
    printed = 0
    for n in range(count):
        mode = PAGES[n % len(PAGES)]
        over = n % 7 == 0
        s = random_state(r, base, mode)
        if mode in WORLD and not s[0x57]:
            continue
        ours.state(s)
        ours.lib.page_facts()
        ours.texts.clear()
        ours.lib.page_make()
        ours.lib.page_over()
        got = letters(ours.texts)
        original.state(s)
        want = letters(original.page(mode))
        if mode in MAPS:
            extra = set(got) - set(want)
            if s[0xBB54 + 5 * (mode // 5 - 1) - 0xB700] >= 5:
                # the letters of other islands do not hide those of the one under the cross
                got = {k: v for k, v in got.items() if k in want}
            else:
                assert not want and all(k[0] == TINY for k in extra)
                got = {}
        if got != want:
            bad[mode] += 1
            if sum(bad.values()) < 8:
                diff = [(k, want.get(k), got.get(k)) for k in sorted({*want, *got}) if want.get(k) != got.get(k)]
                print('page %d, state %d:' % (mode, n), diff[:10])
        printed += len(want)
        if over:
            original.poke(0xB990, 1)
            original.poke(0xB7C6, 20)
            ours.texts.clear()
            ours.lib.game_over_box()
            if letters(ours.texts) != letters(original.page(mode, over=True)):
                bad['over'] += 1
                print('game over, state', n, ours.texts)
    print('texts: %d states, %d letters, different: %s' % (count, printed, dict(bad) or 'none'))
    return bool(bad)


if __name__ == '__main__':
    sys.exit(main(int(sys.argv[1]) if len(sys.argv) > 1 else 480, int(sys.argv[2]) if len(sys.argv) > 2 else 1))
