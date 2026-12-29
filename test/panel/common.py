"""The panel's own code as a library for Python, and the original beside it."""
import ctypes
import os
import random
import shutil
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, os.path.join(ROOT, 'test', 'core'))
sys.dont_write_bytecode = True
import machine  # noqa: E402

LOW, HIGH = 0xB700, 0xC000
# Where the picture under the original's pointer is, and its place on the display. Nothing else reads them.
POINTER_BYTES = set(range(0xB700, 0xB710)) | {0xB75F, 0xB760}
SOURCES = ['src/panel/shared.c', 'src/panel/input.c', 'src/panel/click.c', 'src/panel/window.c', 'src/rules/helpers.c', 'src/game/rnd.c', 'test/panel/host.c']


SCREEN = ['src/panel/show.c', 'src/panel/radar.c', 'src/panel/setup.c', 'src/draw/draw.c', 'test/panel/screen.c']


def headers():
    """The numbers of the pictures, and the packed console as C."""
    where = os.path.join(ROOT, 'build', 'test', f'panel_{os.getpid()}')
    os.makedirs(os.path.join(where, 'disk'), exist_ok=True)
    subprocess.run([sys.executable, 'tools/pack.py', 'headers', os.path.join(where, 'disk')], check=True, cwd=ROOT)
    with open(os.path.join(where, 'console.h'), 'w') as f:
        for name in ('console0.zx7', 'console1.zx7', 'console2.zx7', 'radar.bin'):
            with open(os.path.join(ROOT, 'src', 'panel', name), 'rb') as data:
                f.write(f"uint8_t {name.replace('.', '_')}[] = {{{','.join(map(str, data.read()))}}};\n")
    return where


def build(name='panel', screen=False):
    more = []
    if screen:
        where = headers()
        more = [f'-I{where}', '-DWITH_DRAW', '-Wno-implicit-fallthrough', *SCREEN]
    out = os.path.join(ROOT, 'build', 'test', f'{name}_{os.getpid()}.dylib')
    os.makedirs(os.path.dirname(out), exist_ok=True)
    subprocess.run(['cc', '-O1', '-std=c99', '-Wall', '-Wextra', '-Werror', '-Wno-parentheses', '-DHOST', '-shared', '-fPIC', '-Wl,-w', *more[:1], '-Isrc',
                    '-o', out, *more[1:], *SOURCES], check=True, cwd=ROOT)
    if screen:
        shutil.rmtree(where)
    lib = ctypes.CDLL(out)
    os.unlink(out)
    return lib


class Ours:
    def __init__(self, screen=False):
        self.lib = build(screen=screen)
        self.mem = (ctypes.c_uint8 * 65536).in_dll(self.lib, 'mem')
        self.banks = (ctypes.c_uint8 * (7 * 16384)).from_buffer((ctypes.c_uint8 * (128 * 8192)).in_dll(self.lib, 'host_banks'), 48 * 8192)
        self.lights = (ctypes.c_uint8 * 9).in_dll(self.lib, 'lights')

    def byte(self, name):
        return ctypes.c_uint8.in_dll(self.lib, name)

    def load(self, m):
        """Takes the state and the banks of the original."""
        at = ctypes.addressof(self.banks)               # bank 1 is empty and has no pages
        ctypes.memmove(at, m.ram, 16384)
        ctypes.memmove(at + 16384, ctypes.addressof(m.ram) + 2 * 16384, 6 * 16384)
        ctypes.memmove(ctypes.addressof(self.mem) + LOW, ctypes.addressof(m.ram) + 2 * 16384 + LOW - 0x8000, HIGH - LOW)
        self.byte('pointer_shown').value = m.peek(0xA771) & 1

    def orig(self, bank, address, length):
        p = (bank and bank - 1) * 16384 + (address & 0x3FFF)
        return bytes(self.banks[p:p + length])

    def state(self):
        return bytes(self.mem[LOW:HIGH])


class Original(machine.Machine):
    """The original, ready for calls: its interrupt does nothing but return."""

    def quiet(self):
        self.poke(0x8585, 0xFB, 0xED, 0x4D)

    def save(self):
        return bytes(self.ram), {r: self.reg(r) for r in ('sp', 'ix', 'iy')}, self.paging()

    def restore(self, saved):
        ctypes.memmove(self.ram, saved[0], 131072)
        for r, v in saved[1].items():
            self.reg(r, v)
        self.value('p7ffd', ctypes.c_uint8).value = saved[2]
        self.lib.repage()

    def state(self):
        return self.bytes(LOW, HIGH - LOW)


def started(key):
    """A new game: 's' strategic, 'a' action. It stands at the end of a pass."""
    m = Original()
    assert m.run(0xC008)
    m.reg('pc', 0xC0FB)                 # past the question about the manual
    m.reg('f', 0)
    m.poke(0xC0FB, 0xC9, bank=7)
    m.poke(0xB755, 5)
    m.frames(150)
    m.tap(key, 10, 150)
    assert m.run(0x877A)
    return m


def differences(ours, original):
    return [(LOW + i, a, b) for i, (a, b) in enumerate(zip(ours, original)) if a != b and LOW + i not in POINTER_BYTES]


def show(d):
    return ' '.join(f'{a:04X}:{x:02X}/{y:02X}' for a, x, y in d[:12])


def seed(default=1):
    random.seed(int(sys.argv[1]) if len(sys.argv) > 1 else default)
