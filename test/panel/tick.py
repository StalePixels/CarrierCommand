#!/usr/bin/env python3
"""panel_tick and panel_keys beside the original's interrupt and 2:905F, over random keys, sticks and states.
A run ends where the cursor keys are down on page 1: there the front part has rules of its own."""
import ctypes
import random
import sys

from common import Ours, differences, seed, show, started

seed()
m, o = started('s'), Ours()
m.reg('iff', 0)
m.poke(0x8D68, 0xC9)                    # the sound is another part
m.poke(0x86DB, 0x18, 0x0B)              # and so is the copy of the picture
m.poke(0xA6E9, 0xC9)                    # the picture of the pointer: 0xA771 is what counts
m.poke(0xA6BD, 0xC9)
joystick = o.byte('joystick')
our_rows = (ctypes.c_uint8 * 8).in_dll(o.lib, 'rows')
start = m.save()
bad = done = 0
kinds = {}


def randomise():
    v = random.randrange(5)
    s = random.randrange(5 if v != 2 else 2)
    m.poke(0xB753, v, s, 5 * v + s)
    m.poke(0xB748, random.choice((0, 1, 3, 4)))
    m.poke(0xB936, random.choice((0, 0, 0, 0, 1)))
    m.poke(0xB758, random.randrange(2))
    m.poke(0xBB4C, random.choice((0, 1, 1)))
    live = random.choice((0xBD20, 0xBDA0, 0xBDC0))
    m.poke(0xB8F9, live & 255, live >> 8)
    m.poke(live + 13, random.choice((1, 10, 12)))
    m.poke(live + 25, random.randrange(256))
    m.poke(live + 23, random.choice((random.randrange(256), 124, 23, 22, 46, 45, 0, 249, 242)))
    m.poke(0xB733, random.randrange(8, 248), random.randrange(8, 176))
    m.poke(0xB954, random.choice((0, 0, 0, 1, 2)))
    m.poke(0xBB3A, 5)
    m.poke(0xB9E1, 0xDC, 0xB9)
    m.poke(0xA771, random.randrange(2))
    m.poke(0xBB10, *(random.choice((0, 120, 1, 0x81, 0x80, random.randrange(256))) for _ in range(32)))


KEYS = '^zxcvasdfgqwert1234509876poiuy\nlkjh $mnb'
for run in range(int(sys.argv[2]) if len(sys.argv) > 2 else 500):
    m.restore(start)
    randomise()
    o.load(m)
    o.byte('warning_wait').value = m.peek(0xA980)
    held, stick = '', 0
    for tick in range(random.choice((20, 60, 150))):
        if random.random() < .12:
            held = ''.join(random.sample(KEYS, random.choice((0, 1, 1, 2, 3))))
            if random.random() < .5:
                held += random.choice(('6', '7', '8', '9', '0', '5', ' ', 'c', '^0', 'opaq'[random.randrange(4)]))
            stick = random.choice((0, 0, 1, 2, 4, 8, 5, 16, 17, 3, 12, 0x80))
        if random.random() < .1:
            m.poke(0xB751, m.peek(0xB751) & 0xFE)
            o.mem[0xB751] &= 0xFE
        if m.peek(0xB755) == 1 and '^' in held and set(held) & set('5678'):
            break
        m.keys(held)
        our_rows[:] = m.rows[:]
        m.value('joystick', ctypes.c_uint8).value = joystick.value = stick
        # the interrupt returns with EI and RETI, so the call ends as one of a routine
        m.poke(0x8706, 0x00, 0xC9)
        m.call(0x8585)
        m.reg('iff', 0)
        o.lib.panel_tick()
        d = differences(o.state(), m.state())
        if o.byte('pointer_shown').value != m.peek(0xA771) & 1:
            d.append((0xA771, o.byte('pointer_shown').value, m.peek(0xA771)))
        done += 1
        if not d and random.random() < .2:
            kinds['keys'] = kinds.get('keys', 0) + 1
            # With "faster" down on a Walrus the original reads the unit keys at port 0xF701, where the core has the stick
            m.value('joystick', ctypes.c_uint8).value = 0xFF
            m.call(0x905F)
            m.reg('iff', 0)
            o.lib.panel_keys()
            d = differences(o.state(), m.state())
        if d:
            bad += 1
            if bad < 12:
                print('run', run, 'tick', tick, 'device', m.peek(0xB748), 'page', m.peek(0xB755), repr(held), stick, show(d))
            break
print(f'{done} ticks, {kinds.get("keys", 0)} passes of the keys: {bad} runs differ')
sys.exit(bad != 0)
