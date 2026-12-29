"""Writes a WAV of each effect, of the engines, of effects together and of the tune to build/sound_wav/, from the
registers that our code gives the three chips. The names with -original have the registers of the original's one chip."""
import multiprocessing
import os
import sys
import wave

import numpy as np

from common import *  # noqa: F403

RATE = 44100
CLOCK = 1773400 / 8                     # of the counters: a tone changes sides each `period` of these
OVER = 5                                # so many of our samples for one of the file
OUT = os.path.join(ROOT, 'build', 'sound_wav')
LEVEL = np.array([0] + [2 ** ((v - 15) / 2) for v in range(1, 16)])     # 3 dB a step
PAN = ((1, 0), (0.5, 0.5), (0, 1))
TICK, TUNE_TICK = 1 / 50, 10 / 1318


class Chip:
    """Keeps its counters from one tick to the next."""
    def __init__(self):
        self.tone = [0.0] * 3
        self.noise = 0.0
        self.envelope = 0.0
        bits, s = [], 1
        for _ in range(131071):
            bits.append(s & 1)
            s = s >> 1 | ((s ^ s >> 3) & 1) << 16
        self.bits = np.array(bits)

    def play(self, r, restart, count, rate):
        """Three channels of `count` samples."""
        step = np.arange(count) * CLOCK / rate
        if restart:
            self.envelope = 0.0
        noise = self.noise + step / (2 * max(r[6] & 31, 1))
        self.noise = noise[-1] + CLOCK / rate / (2 * max(r[6] & 31, 1))
        noise = self.bits[noise.astype(np.int64) % 131071]
        slow = 2 * max(r[11] | r[12] << 8, 1)
        at = (self.envelope + step / slow).astype(np.int64)
        self.envelope += count * CLOCK / rate / slow
        shape = r[13]
        up = bool(shape & 4)
        if shape < 8 or shape in (9, 15):
            env = np.where(at < 16, at if up else 15 - at, 0)
        elif shape in (11, 13):
            env = np.where(at < 16, at if up else 15 - at, 15)
        elif shape in (8, 12):
            env = at % 16 if up else 15 - at % 16
        else:
            env = np.where((at // 16 % 2 == 0) == up, at % 16, 15 - at % 16)
        out = []
        for c in range(3):
            period = max(r[2 * c] | (r[2 * c + 1] & 15) << 8, 1)
            phase = self.tone[c] + step / period
            self.tone[c] = (phase[-1] + CLOCK / rate / period) % 2
            if period * rate < CLOCK * 2:       # above what a file can have: its mean
                on = 0.5
            else:
                on = phase.astype(np.int64) & 1
            gate = (1 if r[7] >> c & 1 else on) * (1 if r[7] >> (3 + c) & 1 else noise)
            level = LEVEL[env] if r[8 + c] & 16 else LEVEL[r[8 + c] & 15]
            out.append(gate * level * np.ones(count))
        return out


def write(name, ticks, tick):
    """ticks: for each one, (registers, restart) of each chip. One chip is the original's: both sides the same."""
    chips = [Chip() for _ in ticks[0]]
    parts = []
    done = 0
    for i, now in enumerate(ticks):
        end = round((i + 1) * tick * RATE)
        count = (end - done) * OVER
        done = end
        both = np.zeros((2, count))
        for chip, (r, restart) in zip(chips, now):
            for c, wave_ in enumerate(chip.play(r, restart, count, RATE * OVER)):
                for side in (0, 1):
                    both[side] += wave_ * (0.5 if len(now) == 1 else PAN[c][side])
        parts.append(both.reshape(2, -1, OVER).mean(axis=2))
    data = np.concatenate(parts, axis=1)
    data -= np.apply_along_axis(lambda x: np.convolve(np.pad(x, (1000, 1000), 'edge'), np.ones(2001) / 2001, 'valid'), 1, data)
    data = np.clip(data * 0.6, -1, 1)
    with wave.open(os.path.join(OUT, name + '.wav'), 'wb') as f:
        f.setnchannels(2)
        f.setsampwidth(2)
        f.setframerate(RATE)
        f.writeframes((data.T * 32767).astype('<i2').tobytes())
    return name, data.shape[1] / RATE, float(np.abs(data).max())


def effect(job):
    """Effects that start together, with a vehicle or none: ours, and the original's."""
    name, starts, vehicle, length = job
    o = Original()
    ours = Ours(o)
    for a, v in [*((a, START[a]) for a in starts), *vehicle]:
        o.poke(a, v)
        ours.mem[a] = v
    mine, theirs = [], []
    before = [0] * 3
    for i in range(length):
        for a in starts:
            if a == FALLING and i and i % 9 == 0 and i < 630:   # one for each pass
                o.poke(a, 1)
                ours.mem[a] = 1
        ours.value('more').value = o.tick()
        ours.lib.sound_tick()
        again = [ours.shapes[n] != before[n] for n in range(3)]
        before = list(ours.shapes)
        mine.append([(bytes(ours.chips[n]), again[n]) for n in range(3)])
        theirs.append([(bytes(o.ay), o.peek(0x8FB7) != 11)])
    return write(name, mine, TICK), write(name + '-original', theirs, TICK)


def tune(_):
    ours = Ours(Original())
    ours.lib.tune_start()
    out = []
    before = list(ours.shapes)
    while ours.lib.tune_tick():
        out.append([(bytes(ours.chips[n]), ours.shapes[n] != before[n]) for n in range(3)])
        before = list(ours.shapes)
    return (write('tune', out, TUNE_TICK),)


def run(job):
    return tune(job) if job[0] == 'tune' else effect(job)


def flying(kind, speed):
    return [(0xB754, 0), (0xB753, 4), (0xBB4C, 1), (VEHICLE + 13, kind), (VEHICLE + 21, speed), (VEHICLE + 24, 1),
            (VEHICLE + 26, 2), (0xBB36, 1)]


if __name__ == '__main__':
    os.makedirs(OUT, exist_ok=True)
    jobs = [('tune',)]
    jobs += [(NAMES[a], (a,), [], 640 if a == FALLING else START[a] + 8) for a in START]
    jobs += [('engine-manta', (), flying(10, 60), 100), ('engine-walrus', (), flying(12, 20), 100), ('engine-carrier', (), flying(1, 20), 100),
             ('together-crash', (HIT, EXPLOSION, SCRAPE, ALARM), flying(10, 60), 150),
             ('together-battle', (LASER, HIT, EXPLOSION, MISSILE, CLICK), flying(10, 60), 150)]
    with multiprocessing.Pool(4) as pool:
        for result in pool.imap(run, jobs):
            for name, seconds, peak in result:
                print(f'{name:26} {seconds:7.2f} s, peak {peak:.2f}')
                if not 0.003 < peak < 1:
                    sys.exit('FAULT: silent, or too loud')
