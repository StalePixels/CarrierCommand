"""Long runs from the start of a game: the strategic part of each pass in both programs, with the state
compared after each pass and never copied from one to the other. Now and then both get the same event from
outside: a pod on an island, a click on a stores page, damage, the ship at its goal.
usage: passes.py strategic|action [PASSES [SEED]]"""
import random
import sys

from common import Pair, Report
from states import State, CARRIER, ENEMY, ISLANDS, THINGS

start = sys.argv[1]
passes = int(sys.argv[2]) if len(sys.argv) > 2 else 20000
seed = int(sys.argv[3]) if len(sys.argv) > 3 else 1
r = random.Random(seed)
p, report = Pair(), Report()
MANTA = THINGS + 32 * 6
faults, done = [], {}


def both(bank, address, name, thing=None):
    p.original(bank, address, **({'ix': thing} if thing else {}))
    p.function(name, *([p.thing(thing)] if thing else []))
    done[name] = done.get(name, 0) + 1


def poke(at, *values):
    p.m.poke(at, *[v & 255 for v in values])
    for i, v in enumerate(values):
        p.mem[at + i] = v & 255


def place(at, v):
    poke(at, v, v >> 8, v >> 16)


def where(at):
    v = p.mem[at] | p.mem[at + 1] << 8 | p.mem[at + 2] << 16
    return v - (v >> 23 << 24)


def pod():
    """An ACCB pod on an island with no base, or the player's own list of what builds."""
    a = ISLANDS + 8 * r.randrange(1, 31)
    if not p.mem[a + 2] & 0x80:
        poke(a + 2, p.mem[a + 2] & 0x18 | 0x81 | r.randrange(1, 4) << 5)
        poke(a + 3, p.mem[a + 3] | 0x10)
        poke(0xBA00 + (a - ISLANDS) // 2 + 1, 40)
    elif r.random() < .2:                               # lost: nobody's
        poke(a + 2, p.mem[a + 2] & 0xF8 | 4)


def stores():
    i = r.randrange(19)
    poke(0xB82B + i, r.randrange(30))
    poke(0xB83E + i, r.randrange(3))
    if r.random() < .3:
        i = r.randrange(19)
        poke(0xB818 + i, r.randrange(5))                # some are fetched to the ship
    if r.random() < .05:
        n = r.choice([n for n in range(32) if p.mem[ISLANDS + 8 * n + 2] & 1] or [0])
        poke(0xBB3D, n)
        poke(0xBB3B, n << 3)


def damage():
    n = r.randrange(8)
    poke(0xBB00 + n, max(1, p.mem[0xBB00 + n] - r.randrange(60)))
    n = r.randrange(6)
    poke(0xBB77 + n, r.choice((1, 4)))
    poke(0xB993 + n, r.randrange(40, 101))


def launch():
    if p.mem[MANTA] & 1 and p.mem[MANTA + 13] == 11:
        return
    poke(MANTA, *[0] * 32)
    for k in (1, 6):
        place(MANTA + k, where(ENEMY + k))
    poke(MANTA, 9)
    poke(MANTA + 4, 150, 0)
    poke(MANTA + 13, 11)
    poke(MANTA + 21, 8)
    poke(MANTA + 22, CARRIER & 255, CARRIER >> 8, 100, 2, 0, 0, 20, 0, 50, 1)


def ship():
    """The enemy carrier: chooses, is at its goal at once, arrives, and takes the island by the original's own code."""
    state = p.mem[ENEMY + 26]
    if state == 1:
        both(7, 0xCC65, 'enemy_chooses', ENEMY)
        for k, a in ((1, 0xB99A), (6, 0xB99D)):
            place(ENEMY + k, where(a) + r.randrange(-3000, 3000))
        poke(ENEMY + 26, 4)
    elif state == 4:
        both(7, 0xCC0A, 'enemy_arrives', ENEMY)
        poke(ENEMY + 12, 1)
        poke(ENEMY + 27, 1)
    elif state == 5:
        p.original(6, 0xCF04, ix=ENEMY)                 # not a part of the strategy: its result goes to both
        poke(0xB700, *p.state())
    elif state == 6:
        both(7, 0xCD09, 'enemy_flees', ENEMY)
        if p.mem[0xBBBE] == 3:                          # it would stay there for good
            poke(0xBBBE, 0)
            poke(ENEMY + 26, 0)
    else:
        poke(ENEMY + 26, 6 if r.random() < .3 else 1)


def one_pass(n):
    if n % 97 == 0:
        r.choice((pod, pod, stores, stores, damage, launch))()
    if n % 41 == 0:
        ship()
    if n % 701 == 0:                                    # near the player, so that the range has work
        for k in (1, 6):
            place(ENEMY + k, where(CARRIER + k) + r.randrange(-30000, 30000))
    both(3, 0xD95A, 'carrier_repair')
    both(7, 0xCB2F, 'range_level', ENEMY)
    if p.mem[MANTA] & 1 and p.mem[MANTA + 13] == 11:
        both(7, 0xC786, 'enemy_manta', MANTA)
    both(7, 0xCBAF, 'volcano', THINGS + 32 * 2)
    both(3, 0xC3F6, 'islands_pass')
    both(7, 0xCB05, 'hangar_repair')
    # smoke and debris go, as their own rules do it, and a game that ends goes on
    for k in range(7, 22):
        poke(THINGS + 32 * k, 0)
    if p.mem[0xB990]:
        poke(0xB990, 0)


s = State(p.state(), r)
p.put(s.b)
for name, bank, address, value in (('build_timer', 3, 0xC4F8, 1), ('repair_timer', 3, 0xD9CE, 10), ('hangar_timer', 7, 0xCB2E, 1)):
    p.timer(name, bank, address, value)
p.set_r(r.randrange(256))
both(3, 0xCA26 if start == 'strategic' else 0xCA32, f'start_{start}')
poke(0xB93B, 0, 0)                                      # counts of the interrupt
p.put(State(p.ours(), r).b) if p.differences() == [] else faults.append(('start', p.differences()))
for n in range(passes):
    if faults:
        break
    p.set_r(r.randrange(256))
    one_pass(n)
    d = p.differences()
    if d or p.m.peek(0xA771) != p.shown.value:
        faults.append((n, d[:12]))
report.line(f'{start} game, seed {seed}, passes', n + 1, faults)
mine = sum(p.mem[ISLANDS + 8 * k + 2] & 1 for k in range(32))
print('     calls:', ', '.join(f'{k} {v}' for k, v in done.items() if not k.startswith('start')))
print('     at the end: islands of the player', mine, 'stockpile', [p.mem[0xB818 + i] for i in range(19)])
report.exit()
