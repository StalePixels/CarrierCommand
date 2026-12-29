"""page_facts against the page code of the original: all of 0xB700 to 0xBFFF after it, for random states."""
import random
import sys

from pageslib import Original, Ours, STATE, WORLD, page_code, random_state

PAGES = (0, 5, 6, 7, 8, 9, 10, 11, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24)
# the paged bank is the original's own
NOT_OURS = {0xB8F1}


def main(count):
    original = Original()
    ours = Ours([bytes(original.start[n * 16384:(n + 1) * 16384]) for n in range(8)])
    base = original.state()
    r = random.Random(1)
    bad = 0
    for n in range(count):
        mode = PAGES[n % len(PAGES)]
        s = random_state(r, base, mode)
        original.state(s)
        # 0x87AA leaves at once when the world is not ready
        for bank, address in page_code(mode) if mode not in WORLD or s[0xB757 - STATE] else ():
            original.bank(bank)
            original.reg('sp', 0x81F0)
            original.call(address)
        ours.state(s)
        ours.lib.page_facts()
        a, b = original.state(), bytes(ours.mem[0xB700:0xC000])
        wrong = [STATE + i for i in range(len(a)) if a[i] != b[i] and STATE + i not in NOT_OURS]
        if wrong:
            bad += 1
            if bad < 6:
                print('page %d, state %d:' % (mode, n), *['%04X %02X is %02X' % (w, a[w - STATE], b[w - STATE])
                                                         for w in wrong[:12]])
    print('facts: %d states, %d different' % (count, bad))
    return bad != 0


if __name__ == '__main__':
    sys.exit(main(int(sys.argv[1]) if len(sys.argv) > 1 else 3600))
