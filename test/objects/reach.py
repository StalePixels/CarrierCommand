#!/usr/bin/env python3
"""Runs the scenes of passes.py, and lists the original's code of the things that none of them reached.
usage: reach.py [cases of each scene] [seed]"""
import os
import sys

from common import ROOT, base
import passes

sys.path.insert(0, os.path.join(ROOT, 'build', 'map'))
from z80dis import dis                                          # noqa: E402

memory = base.memory

# Bank 6: the pass, its types, movement, collisions, fire. Left out: map, stores and drone pages, links, data.
PARTS = ((0xC79C, 0xC7FC), (0xC826, 0xCAFB), (0xCAFC, 0xCD72), (0xCD80, 0xD01A), (0xD01A, 0xD023), (0xD030, 0xD03A), (0xD042, 0xD3FE), (0xD404, 0xD5C0),
         (0xD5C7, 0xD5D2), (0xD5E8, 0xD7DC), (0xD7DD, 0xD89A), (0xD8A0, 0xDAB8), (0xDAD2, 0xDD98), (0xE3D4, 0xE52C),
         (0xE97C, 0xEA54), (0xEB1D, 0xEDD5), (0xEDD9, 0xEFE2), (0xEFF6, 0xF5B7), (0xF5C7, 0xFBED), (0xFC02, 0xFC1F), (0xFC25, 0xFFE7))


def main():
    ran, report = passes.main()
    banks = memory.load()[0]
    read = lambda a: banks[{1: 5, 2: 2, 3: 6}[a >> 14]][a & 16383]
    missed = total = 0
    for first, last in PARTS:
        a, run = first, []
        while a < last:
            text, length, kind, target = dis(read, a)
            total += 1
            if not ran[6 * 16384 + (a & 16383)]:
                run.append(f'{a:04X} {text}')
                missed += 1
            elif run:
                print('; '.join(run)); run = []
            a += length
            if kind in ('call', 'jp') and target == 0x8A08:
                a += 3
        if run:
            print('; '.join(run))
    print(f'{missed} of {total} instructions not reached')
    report.exit()


if __name__ == '__main__':
    main()
