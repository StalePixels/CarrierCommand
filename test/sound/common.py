"""The sound's own code on the host, and the original's in the core."""
import ctypes
import os
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, os.path.join(ROOT, 'test', 'core'))
from machine import Machine  # noqa: E402

VEHICLE = 0xBDA0
CLICK, HIT, EXPLOSION, LOCK, MISSILE = range(0xB9F2, 0xB9F7)
FALLING, THUD, SCRAPE, LASER, ALARM = range(0xB9F9, 0xB9FE)
NAMES = {CLICK: 'click', HIT: 'hit', EXPLOSION: 'explosion', LOCK: 'lock', MISSILE: 'missile',
         FALLING: 'falling', THUD: 'thud', SCRAPE: 'scrape', LASER: 'laser', ALARM: 'alarm'}
START = {CLICK: 18, HIT: 32, EXPLOSION: 128, LOCK: 7, MISSILE: 30, FALLING: 1, THUD: 30, SCRAPE: 35, LASER: 31, ALARM: 96}
FLAGS = ['-std=c99', '-Wall', '-Wextra', '-Werror', '-O1', '-DHOST', '-I' + os.path.join(ROOT, 'src')]


def library():
    out = os.path.join(ROOT, 'build', 'test', f'sound-{os.getpid()}.dylib')
    os.makedirs(os.path.dirname(out), exist_ok=True)
    src = [os.path.join(ROOT, 'src', p) for p in ('sound/chips.c', 'sound/effects.c', 'sound/tune.c', 'game/rnd.c')]
    subprocess.run(['cc', *FLAGS, '-shared', '-fPIC', '-o', out, *src, os.path.join(HERE, 'host.c')], check=True)
    lib = ctypes.CDLL(out)
    os.unlink(out)
    lib.tune_tick.restype = ctypes.c_void_p
    return lib


class Ours:
    def __init__(self, original):
        self.lib = library()
        self.mem = (ctypes.c_uint8 * 65536).in_dll(self.lib, 'mem')
        self.chips = (ctypes.c_uint8 * 16 * 3).in_dll(self.lib, 'chips')
        self.shapes = (ctypes.c_uint32 * 3).in_dll(self.lib, 'shapes')
        (ctypes.c_uint8 * 16384).in_dll(self.lib, 'bank_4')[:] = original.bytes(0xC000, 16384, bank=4)
        self.copy(original)

    def copy(self, original):
        self.mem[0xB700:0xC000] = original.bytes(0xB700, 0x900)

    def value(self, name, kind=ctypes.c_uint8):
        return kind.in_dll(self.lib, name)

    def state(self):
        return bytes(self.mem[0xB700:0xC000])

    def sounds(self):
        """What is heard: (chip, side, tone period or None, noise period or None, volume), the envelope's too."""
        return [s for n in range(3) for s in heard(self.chips[n], n)]


def heard(r, chip=0):
    out = []
    for c in range(3):
        volume, tone, noise = r[8 + c], not r[7] >> c & 1, not r[7] >> (3 + c) & 1
        if volume and (tone or noise):
            out.append((chip, c, r[2 * c] | r[2 * c + 1] << 8 if tone else None, r[6] if noise else None,
                        (volume, r[11] | r[12] << 8, r[13]) if volume & 16 else volume))
    return out


class Original(Machine):
    """The original's sound routine alone, with its interrupt off. `random` is R at the call of rnd."""
    def __init__(self):
        super().__init__()
        self.reg('iff', 0)
        self.reg('sp', 0x81F0)
        self.poke(0xB8F9, VEHICLE & 255, VEHICLE >> 8)
        self.poke(0xB9E4, *[0] * 26)
        self.poke(0xB949, 1)
        self.poke(0xB753, 0, 2)
        self.r = 0

    def tick(self):
        """One tick. Returns the value of R that its random number had."""
        falls = self.peek(FALLING) and self.peek(0xB949) and not self.peek(0xB9F8)
        sp = self.reg('sp') - 2
        self.poke(sp, 0x34, 0x12)
        self.reg('sp', sp)
        self.reg('pc', 0x8D68)
        r = 0
        if falls:
            assert self.run(0x8F10)
            mixed = self.word(0xB8F6)
            r = (self.reg('a') - (mixed ^ mixed >> 8)) & 255
        assert self.run(0x1234)
        return r


def compare_state(o, ours):
    a, b = o.bytes(0xB700, 0x900), ours.state()
    return [hex(0xB700 + i) for i in range(0x900) if a[i] != b[i]]
