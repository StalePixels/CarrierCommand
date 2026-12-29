"""Random cases for the code on the Next, and what the host's code leaves after each. The host's code is what the other
tests compare with the original."""
import ctypes
import random

import common
from common import Ours
from pictures_ram import pictures_load

NAMES = (('pointer_shown', 1), ('message_new', 1), ('readout_blank', 1), ('readout_x', 2), ('readout_y', 2),
         ('readout_heading', 2), ('radar_noise', 1))
KINDS = {1: 'click', 2: 'tick', 3: 'keys', 4: 'message', 5: 'position', 6: 'picture', 7: 'picture again'}
PAGES = (0, 1, 2, 3, 5, 6, 7, 8, 9, 10, 11, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24)
SKIP = range(0xB8F2, 0xB8F8)                            # the random numbers: the Next has its R register in them


def u16(o, a, v):
    o.mem[a], o.mem[a + 1] = v & 255, v >> 8 & 255


def scene(r, o, start):
    """A state in which each part has something to do."""
    ctypes.memmove(ctypes.addressof(o.mem) + 0xB700, start, 0x900)
    m = o.mem
    page = r.choice(PAGES)
    m[0xB753], m[0xB754], m[0xB755] = page // 5, page % 5, 255
    things = r.sample(range(5, 22), 6)
    for k in range(6):
        t = 0xBD00 + 32 * things[k]
        for i in range(32):
            m[t + i] = r.randrange(256)
        m[t] = 1 | (8 if k > 2 else r.choice((0, 2))) | r.choice((0, 0x44, 0x45))
        m[t + 13], m[t + 25], m[t + 26] = 10 if k > 2 else 12, m[t + 25] & 0xBC | k % 3 + 1, r.randrange(7)
        u16(o, (0xBB69 if k < 3 else 0xBB70) + 2 * (k % 3), t)
        m[0xBB77 + k] = r.choice((0, 0, 1, 2, 2, 3, 4))
    m[0xBD00] = 0x45 | r.choice((0, 0x40))
    for a in (0xBB4D, 0xBB4E, 0xBB51, 0xBB52, 0xBB6F, 0xBB76, 0xBB95, 0xBB96):
        m[a] = r.randrange(1, 4)
    m[0xBB53] = r.randrange(1, 3)
    u16(o, 0xB8F9, 0xBD20)
    m[0xBB4C] = 1
    for a, n in ((0xB748, 5), (0xB8DC, 5), (0xB8FF, 4), (0xB900, 2), (0xB93A, 2), (0xB939, 8), (0xB93D, 4), (0xBB5B, 4), (0xBB5C, 8), (0xBB5D, 2),
                 (0xB908, 32), (0xB971, 32), (0xB8F0, 33), (0xB8EF, 47), (0xBB68, 5), (0xBB3D, 32), (0xB971, 32), (0xB954, 2)):
        m[a] = r.randrange(n)
    for i in range(8):
        m[0xBB00 + i] = r.randrange(101)
    for a in range(0xB800, 0xB818):
        m[a] = r.choice((255, r.randrange(4)))
    for a in range(0xB818, 0xB851):
        m[a] = r.randrange(100)
    for a in range(0xB89D, 0xB8CE):
        m[a] = r.randrange(256)
    for a in range(0xBB30, 0xBB3A):
        m[a] = r.randrange(100)
    for a in range(0xBD21, 0xBD2D):
        m[a] = r.randrange(256)
    m[0xBD2C] = r.choice((0, 0, 1, 5))
    m[0xBD35] = r.choice((0, 5, 12, 20, 40, 250))
    m[0xB906] = r.choice((255, r.randrange(32)))
    for a in (0xBB54, 0xBB5E, 0xBB63):
        m[a] = r.randrange(8)
        u16(o, a + 1, r.randrange(-0x3000, 0x3001))
        u16(o, a + 3, r.randrange(-0x1800, 0x1801))
    u16(o, 0xBB59, {3: 0xBB5E, 4: 0xBB63}.get(page // 5, 0xBB54))
    m[0xB942], m[0xB944] = 1 << r.randrange(8), r.randrange(8)
    m[0xB92F] = r.choice((1, 6, 11, 0))
    m[0xB913], m[0xB929], m[0xB92A], m[0xB92C] = r.choice((0, 0, 1, 20)), r.randrange(2), r.randrange(2), r.randrange(30)
    u16(o, 0xB92D, r.randrange(10000))
    for i in range(9):
        o.lights[i] = 0
    o.lib.light(8 + page // 5, 1)
    o.byte('pointer_shown').value = 1
    o.byte('message_new').value = r.randrange(256)
    for name in ('readout_x', 'readout_y'):
        ctypes.c_int16.in_dll(o.lib, name).value = r.randrange(-32768, 32768)
    ctypes.c_uint16.in_dll(o.lib, 'readout_heading').value = r.randrange(65536)
    o.byte('readout_blank').value = r.random() < .1
    o.lib.page_enter(page % 5)
    # the same page with other lights
    for icon in (1, 2, 3, 4, 5, 6, 18, 19, *range(32, 42), *range(46, 63)):
        if r.random() < .2:
            o.lib.light(icon, r.randrange(2))
    m[0xB733], m[0xB734] = r.randrange(8, 248), r.randrange(8, 176)
    m[0xB990] = r.random() < .05


def other_values(r, o):
    """The next pass on the same page: some of what the panel shows is new."""
    for a in (0xBD35, 0xBD38, 0xBD24, 0xBD25, 0xB8F0, 0xB971, 0xB8EF, 0xBB34, 0xBB35, 0xBB36, 0xB908, 0xB900, 0xBD0B, 0xBD2B, 0xB72E):
        if r.random() < .4:
            o.mem[a] = r.randrange({0xB900: 2, 0xB908: 32, 0xB8F0: 33, 0xB971: 32}.get(a, 100))
    if r.random() < .5:
        o.byte('message_new').value = (o.byte('message_new').value + 1) & 255
        u16(o, 0xB911, r.choice((0xDF9C, 0xE2E1, 0xDEB3)))
    for name in ('readout_x', 'readout_y', 'readout_heading'):
        if r.random() < .4:
            ctypes.c_uint16.in_dll(o.lib, name).value = r.randrange(65536)
    o.byte('readout_blank').value = r.random() < .2
    for icon in (1, 2, 3, 4, 5, 6, 18, 19, *range(32, 42), *range(46, 63)):
        if r.random() < .2:
            o.lib.light(icon, r.randrange(2))


def variables(o):
    out = bytes(o.lights)
    for name, n in NAMES:
        out += bytes((ctypes.c_uint8 * n).in_dll(o.lib, name))
    return out + bytes([o.byte('warning_wait').value])


def make(seed, path):
    """Writes the cases. Gives [(kind, page, what is left, picture)]."""
    r = random.Random(seed)
    o = Ours(screen=True)
    file = common.machine.memory.load()[0]
    at = ctypes.addressof(o.banks)
    for n, b in file.items():
        if n != 1:
            ctypes.memmove(at + (n and n - 1) * 16384, bytes(b), 16384)
    pictures_load(o, file)
    o.byte('picture').value = 32
    o.lib.panel_start()
    start = bytes(file[2][0x3700:])
    rows = (ctypes.c_uint8 * 8).in_dll(o.lib, 'rows')
    screen = (ctypes.c_uint8 * 49152).from_buffer((ctypes.c_uint8 * (96 * 8192)).in_dll(o.lib, 'host_picture'), 18 * 8192)
    out, wanted = b'', []
    calls = {1: o.lib.click, 2: o.lib.panel_tick, 3: o.lib.panel_keys, 4: o.lib.message_pass, 5: o.lib.panel_readout}
    for n in range(4000):
        kind = 6 if n % 40 == 0 else 7 if n % 40 < 3 else r.choice((1, 1, 1, 1, 1, 2, 2, 3, 4, 5))
        if kind == 7:
            other_values(r, o)
        else:
            scene(r, o, start)
        page = o.mem[0xB755]
        o.byte('warning_wait').value = r.choice((1, 7))
        for i in range(8):
            rows[i] = 0xFF
        if r.random() < .8:
            for _ in range(r.randrange(1, 3)):
                rows[r.randrange(8)] &= ~(1 << r.randrange(5)) & 255
        stick, mouse = r.choice((0, 1, 2, 4, 8, 16, 5)), [r.randrange(256) for _ in range(3)]
        o.byte('joystick').value = stick
        for name, v in zip(('mouse_x', 'mouse_y', 'mouse_buttons'), mouse):
            o.byte(name).value = v
        if kind == 1:
            o.mem[0xB751] |= 1
            if r.random() < .7:
                x, y = r.choice((r.randrange(24, 248), r.randrange(8, 24), r.randrange(232, 248))), r.randrange(136, 176)
            else:
                x, y = r.randrange(8, 248), r.randrange(8, 128)
            o.mem[0xB731], o.mem[0xB732] = x, y
        if kind == 6 and o.mem[0xB912] in (0x99, 0xAD):
            u16(o, 0xB911, 0xDF9C)                      # a text that is put together in RAM, which the Next has not done
        if kind == 5:
            o.mem[0xBB01] = 60                          # no random number
        out += bytes([kind, *rows, stick, *mouse]) + bytes(o.mem[0xB700:0xC000]) + variables(o)
        answer, picture = 0, None
        if kind > 5:
            o.byte('picture').value = 18
            if kind == 6:
                o.lib.panel_forget()
                o.byte('page_new').value = (o.byte('page_new').value + 1) & 255
            else:
                for name in ('panel_change', 'radar_new'):
                    o.byte(name).value = (o.byte(name).value + 1) & 255
            o.lib.panel_show()
            picture = bytes(screen)
        elif kind == 1:
            answer = calls[1]() & 255
        else:
            calls[kind]()
        wanted.append((kind, page, bytes(o.mem[0xB700:0xC000]) + variables(o) + bytes([answer]), picture))
    with open(path, 'wb') as f:
        f.write(out)
    return wanted


def compare(wanted, path):
    with open(path, 'rb') as f:
        got = f.read()
    at = bad = done = 0
    pictures = 0
    for kind, page, want, picture in wanted:
        have = got[at:at + len(want)]
        if len(have) < len(want):
            print(f'the Next ended after {done} of {len(wanted)} cases')
            return True
        at += len(want)
        d = [(i + 0xB700, a, b) for i, (a, b) in enumerate(zip(want, have)) if a != b and i + 0xB700 not in SKIP]
        # the damage message is in one of two places in turn, and the host has made more of them: its place, and so
        # whether it counts as a new text, can differ
        if want[0x212] == 0x99:
            d = [x for x in d if x[0] != 0xC00A and not (x[0] == 0xB911 and {x[1], x[2]} == {0x5C, 0x5D})]
        if picture:
            pictures += 1
            shown = got[at:at + 49152]
            at += 49152
            d += [((i & 255) << 8 | i >> 8, a, b) for i, (a, b) in enumerate(zip(picture, shown)) if a != b][:3]
        done += 1
        if d:
            bad += 1
            if bad < 16:
                print(KINDS[kind], 'page', page, ' '.join(f'{a:04X}:{x:02X}/{y:02X}' for a, x, y in d[:8]))
    print(f'the code on the Next: {done} cases, {pictures} of them whole pictures: {bad} differ from the host')
    return bad > 0
