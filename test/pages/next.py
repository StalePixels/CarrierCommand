"""next.py [ROUNDS [SEED]]: the pages on the Next in the emulator: each picture against the host's, pixel for pixel, and the time of each page.
Needs CC_HARNESS and PINESY_HARNESS_IMAGES (test/next/run.sh), and the build of test/pages/part.sh release."""
import collections
import os
import random
import subprocess
import sys

from pageslib import Original, Ours, ROOT, WORK, random_state

HERE = os.path.dirname(os.path.abspath(__file__))
PAGES = (0, 3, 5, 6, 7, 8, 9, 10, 11, 15, 16, 17, 19, 20, 21, 22, 24)
PART = os.path.join(ROOT, 'build', 'parts', 'pages', 'build', os.environ.get('CC_BUILD', 'release'))


def main(rounds, seed):
    original = Original()
    ours = Ours([bytes(original.start[n * 16384:(n + 1) * 16384]) for n in range(8)])
    base = original.state()
    r = random.Random(seed)
    cases = []
    for n in range(rounds):
        for mode in PAGES:
            s = bytearray(random_state(r, base, mode))
            if mode in (6, 16, 21):             # each zoom comes up
                for g in range(4):
                    s[0xBB54 - 0xB700 + 5 * g] = (n + rounds * (seed - 1)) % 8
            s[0x57] = 1
            cases.append((mode, bytes(s)))
    names = {k: os.path.join(WORK, 'next%d.%s' % (seed, k)) for k in ('banks', 'cases', 'out')}
    open(names['banks'], 'wb').write(original.start)
    open(names['cases'], 'wb').write(b''.join(s for _, s in cases))
    environment = dict(os.environ, PAGES_BANKS=names['banks'], PAGES_CASES=names['cases'], PAGES_OUT=names['out'],
                       CC_NEX=os.path.join(PART, 'CarrierCommand.nex'),
                       CC_MAP=os.path.join(PART, 'tmp', 'CarrierCommand.map'))
    for k in ('', '.time'):
        if os.path.exists(names['out'] + k):
            os.unlink(names['out'] + k)
    run = subprocess.run([os.path.join(ROOT, 'test', 'next', 'run.sh'), 'pages%d' % seed, '100',
                          os.path.join(HERE, 'next.lua')], env=environment, capture_output=True, text=True)
    times = [list(map(int, line.split())) for line in open(names['out'] + '.time')]
    pictures = open(names['out'], 'rb').read()
    if len(times) != len(cases) or len(pictures) != len(cases) * 96 * 192:
        print('the run ended after %d of %d cases: %s' % (len(times), len(cases), run.stdout))
        return 1
    bad = collections.Counter()
    most = collections.defaultdict(lambda: [0, 0, 0])
    # A page of the world keeps what is under it, so the host starts from the picture that the Next had.
    before = [bytes(192)] * 96
    for n, (mode, s) in enumerate(cases):
        ours.state(s)
        for y in range(96):
            p = 32 * 8192 + (y + 16) * 256 + 32
            ours.pictures[p:p + 192] = before[y]
        ours.lib.page_facts()
        ours.lib.page_make()
        ours.lib.page_over()
        got = [pictures[(n * 96 + y) * 192:(n * 96 + y + 1) * 192] for y in range(96)]
        if n and got != ours.picture():
            bad[mode] += 1
            where = [(x, y, ours.picture()[y][x], got[y][x]) for y in range(96) for x in range(192)
                     if ours.picture()[y][x] != got[y][x]]
            if sum(bad.values()) < 6:
                print('page %d, case %d: %d pixels, first x, y, host, Next: %s' % (mode, n, len(where), where[:4]))
        before = got
        key = (mode, s[0xBB54 - 0xB700]) if mode in (6, 16, 21) else (mode,)
        most[key] = [max(a, b) for a, b in zip(most[key], times[n])]
    for key in sorted(most):
        print('page %s: facts %.1f ms, make %.1f ms, over %.1f ms at most'
              % ('%d zoom %d' % key if len(key) > 1 else key[0], *(t / 1000 for t in most[key])))
    print('next: %d pictures, different: %s' % (len(cases), dict(bad) or 'none'))
    return bool(bad)


if __name__ == '__main__':
    sys.exit(main(int(sys.argv[1]) if len(sys.argv) > 1 else 8, int(sys.argv[2]) if len(sys.argv) > 2 else 1))
