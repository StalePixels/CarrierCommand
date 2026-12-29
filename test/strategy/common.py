"""The strategy of the engine beside the original's own code in the core.

A test puts one state in both, runs a routine in both, and compares 0xB700 to 0xBFFF.
The R register is a fixed byte in both. The original's interrupt does nothing here."""
import ctypes
import glob
import os
import random
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, os.path.join(ROOT, 'test', 'core'))
from machine import Machine, memory

STATE, LENGTH = 0xB700, 0x900
STATE_END = STATE + LENGTH
# Not compared: the display under the pointer and its address, the paged bank.
SKIP = [*range(0xB700, 0xB710), 0xB75F, 0xB760, 0xB8F1]


def library():
    folder = os.path.join(ROOT, 'build', 'test', 'strategy')
    os.makedirs(folder, exist_ok=True)
    out = os.path.join(folder, f'strategy-{os.getpid()}.dylib')
    src = os.path.join(ROOT, 'src')
    files = [os.path.join(src, *n.split('/')) for n in (
        'game/rnd.c', 'draw/draw.c', 'panel/shared.c', 'rules/common.c', 'rules/helpers.c', 'rules/start.c')]
    files += [f for f in sorted(glob.glob(os.path.join(src, 'rules', 'strategy_*.c'))
                                + glob.glob(os.path.join(src, 'rules', 'objects_*.c')))]
    subprocess.run(['cc', '-std=c99', '-O1', '-DHOST', '-Wall', '-Wextra', '-Werror', '-fno-strict-aliasing', '-fno-common', '-I' + src,
                    '-shared', '-fPIC', '-Wl,-undefined,dynamic_lookup', '-o', out,
                    os.path.join(HERE, 'host.c'), *files], check=True)
    lib = ctypes.CDLL(out)
    os.unlink(out)
    return lib


class Pair:
    """The original in the core, and the engine."""

    def __init__(self, key='s', frames=60):
        m = self.m = Machine()
        assert m.run(0xC008)                    # past the word check of the manual
        m.poke(0xC0FB, 0xC9, bank=7)
        m.reg('pc', 0xC0FB)
        m.poke(0xB755, 5)
        m.frames(150)
        if key:
            m.tap(key, 10, frames)
        self.lib = library()
        self.mem = (ctypes.c_uint8 * 65536).in_dll(self.lib, 'mem')
        self.rnd_byte = ctypes.c_uint8.in_dll(self.lib, 'rnd_byte')
        self.shown = ctypes.c_uint8.in_dll(self.lib, 'pointer_shown')
        banks = ((ctypes.c_uint8 * 8192) * 128).in_dll(self.lib, 'host_banks')
        for n, content in memory.load()[0].items():
            if n == 1:
                continue                        # empty, and no page has it
            for half in range(2):
                page = 48 + 2 * (n and n - 1) + half
                ctypes.memmove(banks[page], bytes(content[half * 8192:(half + 1) * 8192]), 8192)
        m.poke(0x8585, 0xFB, 0xC9)              # the interrupt: EI, RET
        self.set_r(0)

    def set_r(self, value):
        self.m.poke(0xA87F, 0x3E, value)        # LD A,R becomes LD A,value
        self.rnd_byte.value = value

    def page(self, bank):
        m = self.m
        m.value('p7ffd', ctypes.c_uint8).value = 0x10 | bank
        m.lib.repage()
        m.poke(0xB8F1, bank)

    def state(self):
        return self.m.bytes(STATE, LENGTH)

    def ours(self):
        return bytes(self.mem[STATE:STATE_END])

    def put(self, state, shown=1):
        """The same state for both."""
        self.m.poke(STATE, *state)
        self.m.poke(0xA771, shown)
        ctypes.memmove(ctypes.byref(self.mem, STATE), bytes(state), LENGTH)
        self.shown.value = shown

    def timer(self, name, bank, address, value=None):
        """A timer that is not in the state: the same in both."""
        ours = ctypes.c_uint8.in_dll(self.lib, name)
        if value is not None:
            ours.value = value
            self.m.poke(address, value, bank=bank)
        return ours.value, self.m.peek(address, bank)

    def original(self, bank, address, **registers):
        self.page(bank)
        self.m.call(address, **registers)

    def function(self, name, *arguments, result=ctypes.c_uint8):
        f = getattr(self.lib, name)
        f.restype = result
        return f(*arguments)

    def thing(self, address):
        return ctypes.byref(self.mem, address)

    def address(self, pointer):
        return pointer - ctypes.addressof(self.mem) if pointer else 0

    def differences(self, skip=()):
        a, b = self.state(), self.ours()
        if a == b:
            return []
        no = {*SKIP, *skip}
        return [(f'{STATE + i:04X}', a[i], b[i]) for i in range(LENGTH) if a[i] != b[i] and STATE + i not in no]


class Report:
    """Counts cases and faults. exit() gives 0 when all is right."""

    def __init__(self):
        self.bad = 0

    def line(self, name, cases, faults):
        self.bad += len(faults)
        print(f'{name:<34}{cases:>7} cases  {"equal" if not faults else str(len(faults)) + " DIFFERENT"}')
        for f in faults[:3]:
            print('    ', f)

    def exit(self):
        sys.exit(self.bad != 0)


def real_states(p, seed, count=24):
    """States of played games: keys pressed at random, both starts."""
    r = random.Random(seed)
    out = []
    for key in 'sa':
        m = Machine()
        assert m.run(0xC008)
        m.poke(0xC0FB, 0xC9, bank=7)
        m.reg('pc', 0xC0FB)
        m.poke(0xB755, 5)
        m.frames(150)
        m.tap(key, 10, 60)
        for _ in range(count // 2):
            for _ in range(6):
                m.tap(r.choice(('q', 'a', 'o', 'p', ' ', 'z', 'x', 'c', '1', '2')), r.randrange(4, 40), 10)
            out.append(m.bytes(STATE, LENGTH))
    return out
