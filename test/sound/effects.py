"""The engine and the effects against the original's own code.

1. Each effect and each kind of engine alone: the same tones, noises and volumes in each tick, and the
   same writes of the envelope's shape.
2. Random states with many effects at a time: the state is the original's, and what sounds is the sum of
   what each one gives alone.
3. While the tune plays: chip 0 has the original's registers."""
import random
import sys

from common import *  # noqa: F403

bad = 0


def fail(*what):
    global bad
    bad += 1
    if bad < 10:
        print('FAULT', *what)


def both(o, ours, *writes):
    for a, v in writes:
        o.poke(a, v)
        ours.mem[a] = v


def tick(o, ours):
    ours.value('more').value = o.tick()
    ours.lib.sound_tick()
    d = compare_state(o, ours)
    if d:
        fail('state', d)
    if ours.value('bad').value:
        fail('ports')


def main_sounds(s):
    """Without the second, quieter one at the other side."""
    out = []
    for x in s:
        twin = [y for y in s if y[0] == x[0] and {y[1], x[1]} == {0, 2} and y[2:4] == x[2:4] and y[4] == x[4] + 2]
        if x[1] == 1 or not twin:
            out.append(x)
    return out


def strip(s):
    return sorted(((x[2], x[3], x[4]) for x in s), key=repr)


def vehicle(R):
    return ((0xB754, R(3) % 2), (0xB753, R(5)), (0xB9E3, (R(6) == 0) * 0xF8), (0xBB4C, R(5) > 0),
            (VEHICLE + 13, (1, 10, 10, 12)[R(4)]), (VEHICLE + 21, R(256) if R(3) else 0), (VEHICLE + 12, R(256) if R(3) else 0),
            (VEHICLE + 24, R(3)), (0xBB36, R(3)), (0xBB39, R(2)), (VEHICLE + 26, R(6) if R(9) else R(256)), (VEHICLE + 27, R(256)),
            (VEHICLE + 29, R(256)))


def alone():
    n = 0
    o = Original()
    ours = Ours(o)
    for a in START:
        starts = {START[a], *({1} if a == CLICK else {17} if a == SCRAPE else {64} if a == ALARM else {5} if a == FALLING else ())}
        for v in sorted(starts) + [200]:
            both(o, ours, *[(x, 0) for x in START], (a, v))
            for i in range(min(v, 130) + 3):
                tick(o, ours)
                n += 1
                if strip(heard(o.ay)) != strip(main_sounds(ours.sounds())):
                    fail(NAMES[a], v, i, heard(o.ay), ours.sounds())
    both(o, ours, *[(x, 0) for x in START])
    R = random.Random(7).randrange
    for i in range(6000):
        if not R(4):
            both(o, ours, *vehicle(R))
        before = ours.shapes[0]
        old = bytes(o.ay)[11:14], o.word(0xB9EF)
        tick(o, ours)
        n += 1
        if strip(heard(o.ay)) != strip(ours.sounds()):
            fail('engine', i, heard(o.ay), ours.sounds())
        if bytes(o.ay)[11:14] != bytes(ours.chips[0][11:14]):
            fail('envelope', i)
        if o.ay[8] == 16 and (ours.shapes[0] == before) != (o.peek(0x8FB7) == 11):
            fail('restart of the envelope', i, old)
    print('alone:', n, 'ticks')


def falling_period(before, r):
    """From the words of the state before the tick, and R."""
    w = [before[0x1F2 + 2 * k] | before[0x1F3 + 2 * k] << 8 for k in range(3)]
    mixed = sum(w) & 0xFFFF
    return ((mixed ^ mixed >> 8) + r) & 0xF0


def each_alone(one, before, ay, running, r):
    """What the original plays in this tick for the engine and for each effect, one at a time."""
    out = []
    for a in [None] + running:
        if a == FALLING:                # the core's R is another one here
            out.append((falling_period(before, r), None, 8))
            continue
        one.poke(0xB700, *before)
        one.poke(0xB9F2, *[0] * 5)
        one.poke(0xB9F9, *[0] * 5)
        if a:
            one.poke(a, before[a - 0xB700])
            one.poke(0xB754, 2)         # no engine on this sub-page
        one.ay[:] = ay
        one.tick()
        out += strip(heard(one.ay))
    return out


def together():
    o, one = Original(), Original()
    ours = Ours(o)
    R = random.Random(8).randrange
    many = lost = most = equal = several = 0
    for i in range(6000):
        both(o, ours, *(vehicle(R) if not R(8) else ()), (0xB9F8, R(40) == 0), (0xB949, R(40) != 0))
        for a in START:
            if not R(14 if i % 1000 < 300 else 90):
                both(o, ours, (a, START[a]))
        running = [a for a in START if o.peek(a)]
        silent = o.peek(0xB9F8) or not o.peek(0xB949)
        before, ay = o.bytes(0xB700, 0x900), bytes(o.ay)
        tick(o, ours)
        if silent:
            if ours.sounds():
                fail('not silent', i)
            continue
        want = sorted(each_alone(one, before, ay, running, ours.value('more').value), key=repr)
        have = strip(main_sounds(ours.sounds()))
        most = max(most, len(want))
        if sum(w[1] is not None for w in want) <= 3 and len(running) <= 8:
            if have != want:
                fail('sum', i, 'want', want, 'have', have, ours.sounds())
            equal += 1
            several += len(want) > 1
            continue
        many += 1                       # noises share a period, or the last ones are lost
        # two noises of one chip can look like one noise and its second side, so this takes all sounds
        left = list(want)
        extra = []
        for h in strip(ours.sounds()):
            same = [w for w in left if w[2] == h[2] and (w[0] == h[0] if h[1] is None else w[1] is not None)]
            if same:
                left.remove(same[0])
            else:
                extra.append(h)
        for h in extra:
            if not any(h[2] + 2 == w[2] for w in want if isinstance(w[2], int)):
                fail('more than the original', i, want, ours.sounds())
        if any(w[1] is None for w in left):
            fail('tone lost', i, want, ours.sounds())
        lost += len(left)
        if len(left) > max(0, len(running) - 8):
            fail('lost', i, want, ours.sounds())
    print('together:', equal, 'ticks equal to the sum,', several, 'of them with two sounds or more;', many, 'with four noises or more than eight effects,', lost, 'sounds lost, at most', most, 'at a time')


def with_tune():
    o = Original()
    ours = Ours(o)
    ours.lib.tune_start()
    R = random.Random(9).randrange
    for i in range(3000):
        if not R(8):
            both(o, ours, *vehicle(R))
        for a in START:
            if not R(30):
                both(o, ours, (a, START[a]))
        ours.lib.tune_tick()
        tick(o, ours)
        if bytes(o.ay)[:14] != bytes(ours.chips[0][:14]):
            fail('with the tune', i, bytes(o.ay).hex(), bytes(ours.chips[0]).hex())
    print('with the tune: 3000 ticks')


def stop():
    o = Original()
    ours = Ours(o)
    both(o, ours, (EXPLOSION, 128), (ALARM, 96))
    for i in range(5):
        tick(o, ours)
    before = ours.state()
    ours.lib.sound_stop()
    if ours.sounds() or ours.value('mode').value != 0x20 or ours.lib.selected() or ours.state() != before:
        fail('sound_stop')
    for i in range(5):
        tick(o, ours)
    if len(main_sounds(ours.sounds())) != 2:
        fail('after sound_stop')


alone()
together()
with_tune()
stop()
print('faults:', bad)
sys.exit(bad != 0)
