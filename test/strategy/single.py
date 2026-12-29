"""Each routine alone, against the original, on random states made from states of played games.
usage: single.py [SEED [NAME ...]]"""
import random
import sys

from common import Pair, Report, real_states
from states import State, CARRIER, ENEMY, ISLANDS, THINGS

seed = int(sys.argv[1]) if len(sys.argv) > 1 else 1
p, report, r = Pair(), Report(), random.Random(seed)
real = real_states(p, seed)


def fresh():
    s = State(r.choice(real), r)
    s.seeds()
    s[0xB990] = r.random() < .05
    return s


def compare(name, cases, prepare, original, ours, skip=(), result=None):
    """prepare(state) gives the registers and the arguments; ours gets them as things or numbers."""
    faults = []
    for case in range(cases):
        s = fresh()
        registers, arguments, shown = prepare(s)
        p.set_r(r.randrange(256))
        p.put(s.b, shown)
        p.original(*original, **registers)
        got = p.function(ours, *(p.thing(a) if a >= 0xB700 else a for a in arguments))
        d = p.differences(skip)
        if p.m.peek(0xA771) != p.shown.value:
            d.append(('pointer', p.m.peek(0xA771), p.shown.value))
        if result:
            a, b = result(got)
            if a != b:
                d.append(('result', a, b))
        if d:
            faults.append((case, registers, d[:12]))
    report.line(name, cases, faults)


def plain(change=None):
    def prepare(s):
        if change:
            change(s)
        return {}, (), 1
    return prepare


def timers(s):
    p.timer('build_timer', 3, 0xC4F8, r.randrange(1, 3))
    p.timer('repair_timer', 3, 0xD9CE, r.randrange(1, 3))
    p.timer('hangar_timer', 7, 0xCB2E, r.randrange(1, 3))


def network(s):
    s.network()
    timers(s)


def repair(s):
    timers(s)
    for n in range(8):
        s[0xBB00 + n] = r.choice((100, 99, 98, r.randrange(101)))
        s[0xBB08 + n] = r.randrange(3)
    s[0xB8CE], s[0xB8D0] = r.randrange(8), 8 + r.randrange(8)
    s[0xB8F0] = r.choice((0, 1, r.randrange(33)))
    s[0xBB27] = r.choice((0, 5))


def hangar(s):
    timers(s)
    for n in range(6):
        s[0xBB77 + n], s[0xB993 + n] = r.randrange(5), r.choice((74, 75, 76, 99, 100, r.randrange(101)))


def stick(s):
    view = r.choice((1, 2, 3, 4))
    s[0xB753], s[0xB754] = view, r.choice((0, 0, r.randrange(5)))
    s[0xB755] = view * 5 + s[0xB754]
    v = CARRIER if view < 3 or r.random() < .2 else THINGS + 32 * 5
    s.things(1)
    s.word(0xB8F9, v)
    s[v + 13] = 1 if v == CARRIER else (12, 10)[view - 3] if view > 2 else 10
    s[v + 25] = r.randrange(256)
    s[v + 24] = r.choice((0, 50))
    s[0xBB36], s[0xBB39] = r.choice((0, 9)), r.choice((0, 3))
    s[0xB97D] = r.choice((0, 0, 1, 2))
    for a in (0xB72F, 0xB72C, 0xB8FB):
        s[a] = r.choice((0, r.randrange(-28, 28), r.randrange(-13, 14)))
    s[0xB743], s[0xB744] = (r.choice((0, r.randrange(-8, 9), r.randrange(-128, 128))) for _ in range(2))
    s[0xB9B9] = r.choice((0, 255))
    s.word(0xB9CA, THINGS + 32 * r.randrange(6, 9))
    return {}, (), r.random() < .3


def killed(s):
    v = CARRIER if r.random() < .1 else ENEMY if r.random() < .2 else THINGS + 32 * 7
    if v > ENEMY:
        s[v + 13] = r.randrange(3, 21)
    near_island(s)
    s.word(0xB92D, r.randrange(10000))
    return {'ix': v}, (v,), 1


def near_island(s):
    s.islands()
    n = r.randrange(32)
    s[0xB908], s[0xB95A] = n, n << 3
    s[0xB95B] = 0xBC
    return n


def two(s):
    s.things(r.random())
    kind = r.choice((10, 12))
    return {'a': kind}, (kind,), 1


def two_result(got):
    carry = p.m.reg('f')
    n = 0 if carry & 2 else 1
    from ctypes import c_uint16
    found = (c_uint16 * 2).in_dll(p.lib, 'two_found')
    if n and got == 2:
        return (p.m.reg('hl'), p.m.reg('de')), (found[0], found[1])
    return (n, p.m.reg('hl') if n else 0), (got, found[0] if got else 0)


def turrets(s):
    n = near_island(s)
    s.things(r.choice((.3, .9, 1)))
    s.near(THINGS, CARRIER + 1, 20000)
    return {'iy': ISLANDS + 8 * n, 'ix': THINGS}, (n,), 1


def hunter(s):
    s.enemy()
    s.things(r.choice((.2, .5, 1)))
    at = r.choice((ENEMY, THINGS + 32 * 6))
    limit = r.choice((20, 40, 0xBD20))
    for n in range(5, 22):                                  # near the edge of the range
        if r.random() < .5 and at != THINGS + 32 * n:
            a = THINGS + 32 * n
            for k in (2, 7):
                s.word(a + k, (s[at + k] | s[at + k + 1] << 8) + r.choice((-1, 1)) * r.choice((min(limit, 9000) + r.randrange(-2, 3), 3)))
    return {'ix': at, 'hl': limit}, (at, limit), 1


def hunter_call(got):
    return (p.m.reg('hl') if p.m.reg('f') & 1 else 0), 0


def manta(s):
    s.enemy()
    s.things(r.choice((.3, .3, .8, 1)))
    v = THINGS + 32 * r.randrange(5, 22)
    s[v] = 9
    s[v + 13] = 11
    at = r.choice((CARRIER, ENEMY, THINGS + 32 * r.randrange(5, 22)))
    s.word(v + 22, at)
    s[v + 31] = s[at + 13] if r.random() < .8 else 3
    s.near(v, r.choice((at, ENEMY)) + 1, r.choice((25, 25, 1500, 5000, 15000)))
    s.word(v + 4, r.choice((60, 62, 156, 160, 165, 200, 450, r.randrange(2000))))
    s.put(v + 9, r.randrange(-20, 21), r.randrange(256), r.randrange(256), r.randrange(-3, 4))
    s[v + 26] = r.randrange(7)
    s[v + 21] = r.choice((60, 125, 126, 127, r.randrange(128)))
    s[v + 24] = r.choice((3, 1, 20, 22, 100))
    s[v + 25] = r.choice((0, 0x80)) | r.randrange(1, 4)
    s[v + 27] = r.randrange(1, 14)
    s[v + 28] = r.choice((0, 5))
    if s[v + 26] == 5 and r.random() < .6:
        s[v + 11], s[v + 12] = s[ENEMY + 11], 0
    s[0xB990] = 0
    s.word(0xB8F9, r.choice((CARRIER, v)))
    return {'ix': v}, (v,), 1


def gone(s):
    s.things(.9)
    v = THINGS + 32 * r.randrange(5, 24)
    s[v] = 1 | r.choice((0, 8))
    s[v + 13] = r.choice((9, 10, 11, 12, 13, 14, 16, 20))
    s[v + 25] = r.randrange(256) & ~3 | r.randrange(0, 3 if s[v + 13] in (9, 14) else 4)    # 0: a shot in a full pool
    s[v + 23] = r.choice((255, 0))
    s.word(0xB8F9, r.choice((CARRIER, v)))
    s[0xB97D] = r.randrange(1, 3)
    for n in range(32):
        s[0xBB10 + n] = r.choice((0, 40))
    return {'ix': v}, (v,), r.random() < .5


def enemy(s, islands=True):
    if islands:
        s.islands()
    s.enemy()
    return {'ix': ENEMY}, (ENEMY,), 1


def products(s):
    enemy(s)
    return {'ix': ENEMY, 'hl': 0xBB00}, (ENEMY,), 1


def ladder(s):
    enemy(s)
    d = r.choice((28000, 14000, 7000, 3500, 1000, 56000))
    for k in (1, 6):
        s.place(ENEMY + k, s.where(CARRIER + k) + r.choice((-1, 1)) * r.choice((d + r.randrange(-3, 4), r.randrange(d))))
    s[ENEMY + 29] = r.randrange(16) << 4 | r.choice((0, 1, 3, 7, 15, 15, r.randrange(16)))
    s[0xB730] = r.choice((1, 10))
    s.things(r.choice((.3, 1)))
    near_island(s)
    return {'ix': ENEMY}, (ENEMY,), 1


def chooses(s):
    enemy(s)
    if r.random() < .5:                                     # much of the map is the enemy's
        for n in range(32):
            if r.random() < r.choice((.8, 1)):
                s[ISLANDS + 8 * n + 2] = s[ISLANDS + 8 * n + 2] & 0xF8 | 2
    if r.random() < .3:
        s[0xB999] = r.choice((0, 1, 30, 31))
    return {'ix': ENEMY}, (ENEMY,), 1


def arrives(s):
    enemy(s)
    if r.random() < .2:
        s[0xB9A7] = 0
    s[0xBB2D] = r.choice((0, 9))
    return {'ix': ENEMY}, (ENEMY,), 1


def flees(s):
    enemy(s)
    s[0xBBBE] = r.choice((0, 1, 1, 1, 1, 2, 3))
    s[ENEMY + 29] = r.choice((0, 1, 1, 3, 3, 15))
    if s[0xBBBE] == 1:                                      # the remembered island is the nearest one, mostly
        best = min(range(32), key=lambda n: (sum((s.where(ENEMY + k) * 6 // 65536 - (s[ISLANDS + 8 * n + j] ^ 128) + 128) ** 2
                                                 for j, k in ((0, 1), (1, 6))), -n))
        s[0xBBBF] = best if r.random() < .8 else r.randrange(32)
    if r.random() < .05:
        s[0xBBBF] = 255
    return {'ix': ENEMY}, (ENEMY,), 1


def smokes(s):
    n = near_island(s)
    s[ISLANDS + 8 * n + 2] |= 0x10
    s.things(r.choice((.3, .9, 1)))
    v = THINGS + 32 * 9
    s.near(v, CARRIER + 1, 5000)
    s[v], s[v + 13] = 0x11, 2
    return {'ix': v}, (v,), 1


TESTS = {
    'start, strategic': lambda n: compare('start, strategic', 20, plain(), (3, 0xCA26), 'start_strategic', COUNTERS),
    'start, action': lambda n: compare('start, action', n // 4, plain(), (3, 0xCA32), 'start_action', COUNTERS),
    'stick': lambda n: compare('stick to vehicle', 4 * n, stick, (3, 0xD9CF), 'stick_to_vehicle'),
    'islands': lambda n: compare('islands_pass', 2 * n, plain(network), (3, 0xC3F6), 'islands_pass'),
    'hangar': lambda n: compare('hangar_repair', n, plain(hangar), (7, 0xCB05), 'hangar_repair'),
    'repair': lambda n: compare('carrier_repair', n, plain(repair), (3, 0xD95A), 'carrier_repair'),
    'points': lambda n: compare('points_for', n, killed, (3, 0xC3AF), 'points_for'),
    'two': lambda n: compare('find_two', n, two, (3, 0xC758), 'find_two', result=two_result),
    'turrets': lambda n: compare('turrets_rise', n, turrets, (3, 0xC794), 'turrets_rise'),
    'hunter': lambda n: hunters(2 * n),
    'manta': lambda n: compare('enemy_manta', 6 * n, manta, (7, 0xC786), 'enemy_manta'),
    'gone': lambda n: compare('thing_gone', 2 * n, gone, (7, 0xC99D), 'thing_gone'),
    'products': lambda n: compare('enemy_products', n, products, (7, 0xCA93), 'enemy_products'),
    'friendly': lambda n: compare('friendly_islands', n, plain(State.islands), (7, 0xCAF3), 'friendly_islands',
                                  result=lambda got: (p.m.reg('a'), got)),
    'ladder': lambda n: compare('range_level', 2 * n, ladder, (7, 0xCB2F), 'range_level'),
    'volcano': lambda n: compare('volcano', 4 * n, smokes, (7, 0xCBAF), 'volcano'),
    'arrives': lambda n: compare('enemy_arrives', n, arrives, (7, 0xCC0A), 'enemy_arrives'),
    'chooses': lambda n: compare('enemy_chooses', 2 * n, chooses, (7, 0xCC65), 'enemy_chooses'),
    'flees': lambda n: compare('enemy_flees', 3 * n, flees, (7, 0xCD09), 'enemy_flees'),
}
COUNTERS = (0xB93B, 0xB93C)                                 # of the interrupt: the file has 0, the copy of the original 2


def hunters(cases):
    """Its result is an address of the host, so it has its own loop."""
    import ctypes
    faults = []
    for case in range(cases):
        s = fresh()
        registers, (at, limit), _ = hunter(s)
        p.set_r(r.randrange(256))
        p.put(s.b)
        p.original(7, 0xC5E1, **registers)
        got = p.address(p.function('random_target', p.thing(at), limit, result=ctypes.c_void_p))
        want = p.m.reg('hl') if p.m.reg('f') & 1 else 0
        d = p.differences()
        if d or got != want:
            faults.append((case, registers, hex(want), hex(got), d[:8]))
    report.line('random_target', cases, faults)


for name in sys.argv[2:] or TESTS:
    TESTS[name](1000)
report.exit()
