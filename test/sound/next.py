"""next.py 50|60: runs next_main.c on the Next (build.sh makes it) and compares the AY chips after each tick
with the same code on the host, which effects.py and tune.py compare with the original. Prints how long a tick takes.
Set CC_HARNESS and PINESY_HARNESS_IMAGES as for test/next/run.sh."""
import os
import subprocess
import sys

from common import *  # noqa: F403

LINE = 1824 / 28e6                      # seconds of a video line
START_AT = [18, 32, 128, 7, 30, 0, 0, 1, 30, 35, 31, 96]
hz = sys.argv[1]
part = os.path.join(ROOT, 'build', 'parts', 'sound', 'build', 'release')
log = os.path.join(ROOT, 'build', 'test', f'sound-next-{hz}.log')
if os.path.exists(log) and '-again' not in sys.argv:
    os.unlink(log)
env = dict(os.environ, CC_NEX=os.path.join(part, 'CarrierCommand.nex'), CC_MAP=os.path.join(part, 'tmp', 'CarrierCommand.map'),
           CC_HZ=hz, SOUND_LOG=log)
if '-again' not in sys.argv:            # -again: the last log
    subprocess.run([os.path.join(ROOT, 'test', 'next', 'run.sh'), 'sound' + hz, '100', os.path.join(HERE, 'probe.lua')], env=env)
events = [(k, float(t), int(v)) for k, t, v in (x.split() for x in open(log))]

ours = Ours(Original())
ours.mem[0xB700:0xC000] = bytes(0x900)
chips = [[0] * 14 for _ in range(3)]
chip = number = bad = 0
stage, falling = 100, False
times = {}
counts = {}
begin = 0.0
mode = after = None


def poke(a, *v):
    ours.mem[a:a + len(v)] = bytes(v)


def vehicle(kind, speed):
    for k, v in ((13, kind), (21, speed), (24, 1), (26, 2)):
        poke(VEHICLE + k, v)
    poke(0xB753, 4)


def on_stage(n):
    if n == 100:
        poke(0xB949, 1)
        poke(0xBB4C, 1)
        poke(0xB8F9, VEHICLE & 255, VEHICLE >> 8)
        poke(0xBB36, 1)
    elif n <= 12:
        poke(0xB9F1 + n, START_AT[n - 1])
    elif n in (13, 14, 15):
        vehicle(12 if n == 14 else 10, 20 if n == 14 else 60)
        if n == 15:
            poke(0xB9F2, *START_AT)
            poke(0xB9F7, 0, 0)
    elif n == 19:
        poke(HIT, 32, 128)
        poke(SCRAPE, 17)
        poke(ALARM, 96)
    elif n == 16:
        poke(0xB753, 0)
        ours.lib.tune_start()
    elif n == 18:
        ours.lib.sound_stop()
        poke(0xB9F8, 1)


for k, t, v in events:
    if k == 'R':
        mode = v
    elif k == 'T':
        after = v
    elif k == 'P':
        if v >= 0x80:
            chip = 0xFF - v
        else:
            number = v
    elif k == 'D':
        chips[chip][number] = v
    elif k == 'S':
        stage = v
        on_stage(v)
        if v == 18 and (any(any(c[8:11]) for c in chips) or chip):
            bad += 1
            print('FAULT sound_stop', chips)
    elif k == 'M' and v in (1, 3):
        begin = t
        falling = bool(ours.mem[FALLING])
    elif k == 'M':
        kind = 'tune_tick' if v == 4 else 'sound_tick, all effects at once' if stage == 15 else 'sound_tick, a crash' if stage == 19 else 'the first sound_tick' if not times else 'sound_tick'
        times.setdefault(kind, []).append((t - begin) / LINE)
        ours.lib.sound_tick() if v == 2 else ours.lib.tune_tick()
        counts[stage] = counts.get(stage, 0) + 1
        want = [list(c)[:14] for c in ours.chips]
        have = [list(c) for c in chips]
        if falling:                     # another random number: its low half is 0 in both
            for c in want + have:
                c[0] &= 15
                c[2] &= 15
                c[4] &= 15
            ours_now = [list(c)[:14] for c in chips]
            for n in range(3):
                ours.chips[n][:14] = ours_now[n]
        if want != have:
            bad += 1
            if bad < 5:
                print('FAULT stage', stage, 'tick', counts[stage], '\n want', want, '\n have', have)
if events[-1][0] != 'E':
    sys.exit(f'FAULT: the run stops in stage {stage}, after {counts} ticks')
if events[-1][2]:
    bad += 1
    print('FAULT: slot 2 is not put back')
if mode != after:
    bad += 1
    print('FAULT: NextReg 0x08 was', mode, 'and is', after)
for kind, x in times.items():
    print(f'{hz} Hz, {kind}: {len(x)} ticks, mean {sum(x) / len(x):.2f} lines, most {max(x):.2f}, {100 * sum(v > 10 for v in x) / len(x):.1f}% above 10')
print('faults:', bad)
sys.exit(bad != 0)
