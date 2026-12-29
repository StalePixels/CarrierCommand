"""The places of the carrier, the vehicles and the marks on the map, against those that the original draws.
The original gives each as dx, dy from the middle: 2:A92B a mark, 2:A952, 6:E6E3, 6:E758 and 6:E76C a ship or vehicle."""
import ctypes
import random
import sys

from pageslib import Original, Ours, random_state


def main(count):
    original = Original()
    ours = Ours([bytes(original.start[n * 16384:(n + 1) * 16384]) for n in range(8)])
    base = original.state()
    seen = []
    kind = ctypes.CFUNCTYPE(None, ctypes.c_uint8, ctypes.c_int16, ctypes.c_int16)
    hook = kind(lambda mark, x, y: seen.append((mark, x - 96, 48 - y)))
    ctypes.c_void_p.in_dll(ours.lib, 'host_sign').value = ctypes.cast(hook, ctypes.c_void_p).value
    r = random.Random(3)
    bad = signs = 0
    for n in range(count):
        mode = (6, 16, 21)[n % 3]
        s = random_state(r, base, mode)
        original.state(s)
        want = []
        original.bank(6)
        original.reg('sp', 0x81EE)
        original.poke(0x81EE, 0x34, 0x12)
        original.reg('pc', 0xC000)
        # the map itself first, then its signs step by step
        if mode == 6 and s[0xBB5D - 0xB700]:
            continue
        original.run(0xC69B)
        while original.reg('pc') != 0x1234:
            original.lib.run(-1, 1)
            pc = original.reg('pc')
            if pc in (0xA92B, 0xA952) or pc in (0xE6E3, 0xE758, 0xE76C) and original.paging() & 7 == 6:
                hl = original.reg('hl')
                x, y = hl & 255, hl >> 8
                want.append((int(pc == 0xA92B), x - 256 if x > 127 else x, y - 256 if y > 127 else y))
        ours.state(s)
        ours.lib.page_facts()
        seen.clear()
        ours.lib.page_make()
        got = [v for v in seen if -100 < v[1] <= 100 and -52 < v[2] <= 52]
        signs += len(want)
        if sorted(want) != sorted(got):
            bad += 1
            if bad < 6:
                print('page %d, state %d: %s is %s' % (mode, n, sorted(want), sorted(got)))
    print('signs: %d states, %d signs, %d states different' % (count, signs, bad))
    return bad != 0


if __name__ == '__main__':
    sys.exit(main(int(sys.argv[1]) if len(sys.argv) > 1 else 1500))
