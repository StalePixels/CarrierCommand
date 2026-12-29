#!/usr/bin/env python3
"""The rules of the things on the Next: scenes of passes.py, played by the NEX of build.sh. After each pass the state is
that of the original in the core. Prints the time of a pass.
Runs with other seeds can go side by side. usage: next.py [fast|deep] [cases of each scene] [seed]
Set CC_HARNESS and PINESY_HARNESS_IMAGES as for test/next/run.sh."""
import multiprocessing
import os
import subprocess
import sys

from common import ROOT, HERE, SKIP, base
import passes

FRAME = 28e6 / 50
MOST = 25                               # passes of a case


def record(job):
    """The scene as a file for the probe, from the original alone."""
    name, cases, seed = job
    first = passes.Pair('s').state()
    p = passes.Pair('a')
    starts = first, p.state()
    out = []
    for case in range(cases):
        c = passes.Case(p, starts, name, seed, case)
        out.append(b'S' + p.state() + bytes((c.shown, *(p.m.peek(a, b) for a, b in (
            (0xCAFB, 6), (0xD7DC, 6), (0xD9CE, 3), (0xCB2E, 7), (0xC4F8, 3))), *p.m.bytes(0xD5C1, 6, 6))))
        for n in range(min(c.count, MOST)):
            byte, sight, click = c.numbers()
            p.set_r(byte)
            p.set_sight(sight)
            for number, address in ((1, 0xC79C), (2, 0xFD3E))[:1 + click]:
                if number == 2:
                    p.m.poke(0xB751, 1)
                p.original(6, address)
                label = f'{name} {case} {n} {number}'.encode()
                out.append(b'P' + bytes((len(label), byte, sight, number, number == 2)) + label + p.state())
            if p.m.peek(0xB990):
                break
    return b''.join(out)


def main():
    kind = sys.argv[1] if len(sys.argv) > 1 else 'fast'
    cases = int(sys.argv[2]) if len(sys.argv) > 2 else 6
    seed = int(sys.argv[3]) if len(sys.argv) > 3 else 1
    part = os.path.join(ROOT, 'build', 'parts', 'objects', kind)
    folder = os.path.join(ROOT, 'build', 'test', 'objects')
    os.makedirs(folder, exist_ok=True)
    names = {k: os.path.join(folder, f'{kind}-{seed}.{k}') for k in ('cases', 'banks', 'log')}
    with multiprocessing.Pool(4) as pool:
        scenes = pool.map(record, [(f.__name__, cases, seed) for f in passes.SCENES])
    open(names['cases'], 'wb').write(b''.join(scenes) + b'E')
    banks = base.memory.load()[0]
    open(names['banks'], 'wb').write(b''.join(bytes(banks[n]) for n in (0, 2, 3, 4, 5, 6, 7)))
    if os.path.exists(names['log']):
        os.unlink(names['log'])
    env = dict(os.environ, CC_NEX=os.path.join(part, 'Objects.nex'), CC_MAP=os.path.join(part, 'Objects.map'), CC_DISK='no',
               CASES=names['cases'], BANKS=names['banks'], OUT=names['log'], SKIP=' '.join(map(str, SKIP)))
    run = subprocess.run([os.path.join(ROOT, 'test', 'next', 'run.sh'), f'objects_{kind}_{seed}', '90', os.path.join(HERE, 'probe.lua')],
                         env=env, stdout=subprocess.PIPE, text=True)
    lines = open(names['log']).read().split('\n') if os.path.exists(names['log']) else []
    whole = 'end' in lines
    rows = [x.split(' ', 6) for x in lines if x.count(' ') >= 5]
    bad, seen = 0, set()
    times = {}
    for scene, case, n, number, ticks, wrong, first in rows:
        if int(wrong) and (scene, case) not in seen:
            seen.add((scene, case))
            bad += 1
            if bad < 12:
                print('FAULT', scene, 'case', case, 'pass', n, 'fire' if number == '2' else '', wrong, 'bytes', first)
        times.setdefault((number, scene), []).append((float(ticks), int(case), int(n)))
    for (number, scene), t in sorted(times.items()):
        t.sort()
        print(f'{"pass" if number == "1" else "fire"} {scene:<12}{len(t):>5}  half below {t[len(t) // 2][0] / FRAME:5.2f} frames, '
              f'most {t[-1][0] / FRAME:5.2f} (case {t[-1][1]}, pass {t[-1][2]})')
    print(f'{len(rows)} jobs, {bad} cases differ{"" if whole else ", the run did NOT end: " + run.stdout.strip()}')
    sys.exit(bool(bad) or not whole)


if __name__ == '__main__':
    main()
