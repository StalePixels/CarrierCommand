#!/usr/bin/env python3
"""The panel on the Next in the emulator: the time of each part, its last picture against the host's, pixel for pixel, and
the Next's own code against the host's over random clicks, ticks, keys, messages and pictures (cases.py).
Needs the build of test/panel/part.sh, CC_HARNESS and PINESY_HARNESS_IMAGES (test/next/run.sh). CC_BUILD: debug or release."""
import ctypes
import os
import subprocess
import sys

import common
from common import Ours, ROOT
from pictures_ram import pictures_load
import cases

HERE = os.path.dirname(os.path.abspath(__file__))
build = os.environ.get('CC_BUILD', 'debug')
part = os.path.join(ROOT, 'build', 'parts', 'panel', 'build', build)
FRAME = 312                                             # lines of the display, 1824 T-states each at 28 MHz
PAGES = [p for p in range(2, 25) if p not in (3, 4, 12, 13, 14)]


def twin():
    """The same work as next_main.c, on the host. Its picture A."""
    o = Ours(screen=True)
    memory = common.machine.memory.load()[0]
    at = ctypes.addressof(o.banks)
    for n, b in memory.items():
        if n != 1:
            ctypes.memmove(at + (n and n - 1) * 16384, bytes(b), 16384)
    ctypes.memmove(ctypes.addressof(o.mem) + 0xB700, bytes(memory[2][0x3700:]), 0x900)
    pictures_load(o, memory)
    picture = o.byte('picture')
    mem = o.mem

    def show(first):
        picture.value = first
        o.lib.panel_show()

    def enter(page):
        mem[0xB753] = page // 5
        for i in range(9):
            o.lights[i] = 0
        o.lib.light(8 + page // 5, 1)
        o.lib.page_enter(page % 5)

    def word(a, v):
        mem[a], mem[a + 1] = v & 255, v >> 8 & 255
    word(0xB8F9, 0xBD20)
    mem[0xB755], mem[0xB908] = 255, 3
    picture.value = 32
    o.lib.panel_start()
    o.lib.panel_reset()
    for page in PAGES:
        enter(page)
        for first in (18, 32, 18):
            show(first)
        mem[0xBD35] = mem[0xB971] = page
        word(0xBD2A, (mem[0xBD2A] | mem[0xBD2B] << 8) + 700)
        mem[0xBB36] -= 2
        word(0xBD22, (mem[0xBD22] | mem[0xBD23] << 8) + 100)
        mem[0xB92F] = 1
        o.lib.message(0xDF9C if page & 1 else 0xDEB3)
        o.lib.panel_readout()
        o.lib.message_pass()
        show(18)
    enter(6)
    show(18)
    show(32)
    mem[0xB731], mem[0xB732], mem[0xB751] = 70, 140, 1
    o.lib.panel_click()
    enter(5)
    o.lib.message(0xDF9C)
    o.lib.message_pass()
    show(32)
    show(18)
    pages = (ctypes.c_uint8 * 8192 * 96).in_dll(o.lib, 'host_picture')
    return b''.join(bytes(pages[18 + n]) for n in range(6))


def main():
    env = dict(os.environ, CC_NEX=os.path.join(part, 'CarrierCommand.nex'), CC_MAP=os.path.join(part, 'tmp', 'CarrierCommand.map'),
               CC_EXTRA='find 30 PANELTIM 256 times\nlayer2 30 last')
    work = os.path.join(ROOT, 'build', 'test', 'panel')
    os.makedirs(work, exist_ok=True)
    env['PANEL_CASES'], env['PANEL_OUT'] = os.path.join(work, 'next.cases'), os.path.join(work, 'next.out')
    wanted = cases.make(int(sys.argv[1]) if len(sys.argv) > 1 else 1, env['PANEL_CASES'])
    r = subprocess.run([os.path.join(ROOT, 'test', 'next', 'run.sh'), 'panel', '100', os.path.join(HERE, 'next.lua')],
                       env=env, capture_output=True, text=True)
    run = r.stdout.strip()
    with open(os.path.join(run, 'dump-times.bin'), 'rb') as f:
        t = f.read()

    def word(n):
        return t[9 + 2 * n] | t[10 + 2 * n] << 8

    def ms(lines):
        return f'{lines * 1824 / 28000:.1f}'
    if not t[9 + 2 * 103]:
        print('the program did not end')
        return 1
    print('page: ms for the first picture, the second, one with no change, one of a new pass')
    for p in PAGES:
        print(f'{p:4}: {ms(word(2 * p)):>6} {ms(word(2 * p + 1)):>6} {ms(word(50 + p)):>6} {ms(word(75 + p)):>6}')
    print(f'click {ms(word(100))} ms, tick {ms(word(101))} ms at most, start {ms(word(102))} ms')
    with open(os.path.join(run, 'dump-last-ram.bin'), 'rb') as f:
        got = f.read()[:49152]
    want = twin()
    # the window is not the panel's
    wrong = [(i & 255, i >> 8) for i in range(49152) if got[i] != want[i] and not (32 <= i & 255 < 224 and 16 <= i >> 8 < 112)]
    print('picture:', 'the same as on the host' if not wrong else f'{len(wrong)} pixels differ, first {wrong[:6]}')
    return bool(wrong) | cases.compare(wanted, env['PANEL_OUT'])


if __name__ == '__main__':
    sys.exit(main())
