"""The tune against the original's own code: the registers at the end of each of its ticks, and the writes of the
envelope's shape. Then all of our tune, and a second start."""
import ctypes
import sys

from common import Original, Ours

TICK, PLAY = 0xC08A, 0xD0C0
bad = 0


def fail(*what):
    global bad
    bad += 1
    if bad < 10:
        print('FAULT', *what)


def original():
    o = Original()
    o.keys()
    o.value('p7ffd', ctypes.c_uint8).value = 0x14
    o.lib.repage()
    sp = o.reg('sp') - 2
    o.poke(sp, 0x34, 0x12)
    o.reg('sp', sp)
    o.reg('pc', PLAY)
    assert o.run(TICK)
    out = []
    shape = 0
    while True:
        o.ay[13] = 0xEE                 # no shape: it shows a write
        if not o.run(TICK, 70908 * 3):
            return out
        again = o.ay[13] != 0xEE
        shape = o.ay[13] if again else shape
        out.append((bytes(o.ay)[:13] + bytes([shape]), again))


def side(ours, chip, channel):
    """Period, volume, tone, noise."""
    r = ours.chips[chip]
    return r[2 * channel] | r[2 * channel + 1] << 8, r[8 + channel], not r[7] >> channel & 1, not r[7] >> 3 + channel & 1


def compare(i, a, ours):
    want = [(a[2 * c] | a[2 * c + 1] << 8, a[8 + c], not a[7] >> c & 1, not a[7] >> 3 + c & 1) for c in range(3)]
    have = [side(ours, 2, c) for c in (1, 0, 2)]
    if want != have or a[6] != ours.chips[2][6] or a[11:14] != bytes(ours.chips[2][11:14]):
        fail('tick', i, want, have, a[6], a[11:14].hex(), bytes(ours.chips[2])[:14].hex())
    for c, n in ((1, 2), (2, 0)):
        q = side(ours, 1, n)
        w = want[c]
        if q != (w[0], max(0, w[1] - 3), w[2], w[3]):
            fail('quiet side', i, w, q)


theirs = original()
o = Original()
ours = Ours(o)
state = ours.state()
first = None
for again in range(2):
    ours.lib.tune_start()
    log, n, before = [], 0, ours.shapes[2]
    while ours.lib.tune_tick():
        ours.lib.sound_tick() if n % 3 == 0 else None
        if n < len(theirs):
            compare(n, theirs[n][0], ours)
            if (ours.shapes[2] != before) != theirs[n][1]:
                fail('restart of the envelope', n)
        before = ours.shapes[2]
        log.append(bytes(ours.chips[2])[:14] + bytes(ours.chips[1])[:14])
        n += 1
    if n != 19456:
        fail('length', n)
    if ours.sounds():
        fail('not silent at the end')
    if first and first != log:
        fail('the second time is another tune')
    first = log
if ours.lib.tune_tick():
    fail('goes on after its end')
ours.lib.tune_start()
for i in range(500):
    ours.lib.tune_tick()
ours.lib.tune_stop()
if ours.sounds() or ours.lib.tune_tick():
    fail('tune_stop')
if ours.value('bad').value or ours.lib.selected():
    fail('ports')
print('ticks of the original', len(theirs), 'of all', len(first), 'faults', bad)
sys.exit(bad != 0)
