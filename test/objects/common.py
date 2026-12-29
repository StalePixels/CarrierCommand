"""The rules of the things beside the original's own code in the core. The pair of the two is
that of test/strategy. The test of what is in the sight has a fixed answer in both."""
import ctypes
import glob
import importlib.util
import os
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))


def load(name, *path):
    spec = importlib.util.spec_from_file_location(name, os.path.join(ROOT, *path))
    module = importlib.util.module_from_spec(spec)
    sys.modules[name] = module
    spec.loader.exec_module(module)
    return module


base = load('strategy_common', 'test', 'strategy', 'common.py')
states = load('strategy_states', 'test', 'strategy', 'states.py')
Report, STATE, LENGTH, SKIP = base.Report, base.STATE, base.LENGTH, base.SKIP


def library():
    folder = os.path.join(ROOT, 'build', 'test', 'objects')
    os.makedirs(folder, exist_ok=True)
    out = os.path.join(folder, f'objects-{os.getpid()}.dylib')
    src = os.path.join(ROOT, 'src')
    files = [os.path.join(src, *n.split('/')) for n in (
        'game/rnd.c', 'draw/draw.c', 'panel/shared.c', 'rules/common.c', 'rules/helpers.c', 'view/seen.c')]
    files += sorted(glob.glob(os.path.join(src, 'rules', 'objects_*.c')))
    files += [f for f in sorted(glob.glob(os.path.join(src, 'rules', 'strategy_*.c'))) if not f.endswith('_main.c')]
    subprocess.run(['cc', '-std=c99', '-O1', '-DHOST', '-Wall', '-Wextra', '-fno-strict-aliasing', '-fno-common', '-I' + src,
                    '-I' + os.path.join(src, 'view'), '-shared', '-fPIC', '-Wl,-undefined,dynamic_lookup', '-o', out,
                    os.path.join(HERE, 'host.c'), *files], check=True)
    lib = ctypes.CDLL(out)
    os.unlink(out)
    return lib


base.library = library

# Timers and other bytes outside the state: name here, bank and address there.
OUTSIDE = (('fuel_wait', 6, 0xCAFB), ('runway_wait', 6, 0xD7DC),
           ('build_timer', 3, 0xC4F8), ('repair_timer', 3, 0xD9CE), ('hangar_timer', 7, 0xCB2E))
SCENE = (0xDD, 0x2A, 0xBF, 0xB9, 0x3E, 0, 0xA7, 0xC9)       # 0:C62C: LD IX,(B9BF); LD A,n; AND A; RET


class Pair(base.Pair):
    def __init__(self, key='s', frames=60):
        super().__init__(key, frames)
        self.m.poke(0xC62C, *SCENE, bank=0)
        self.sight = ctypes.c_uint8.in_dll(self.lib, 'in_sight')
        self.landing = (ctypes.c_uint8 * 7).in_dll(self.lib, 'landing')
        table = (ctypes.c_uint8 * 1536).in_dll(self.lib, 'seen_table')
        table[:] = self.m.bytes(0x6B00, 768) + self.m.bytes(0x5D00, 768)
        self.same_outside()

    def same_outside(self, landing=None):
        for name, bank, address in OUTSIDE:
            self.timer(name, bank, address, self.m.peek(address, bank))
        if landing:
            self.m.poke(0xD5C1, *landing, bank=6)
        self.landing[1:7] = list(self.m.bytes(0xD5C1, 6, 6))

    def set_sight(self, found):
        self.sight.value = found
        self.m.poke(0xC62C + 5, found, bank=0)

    def outside_differences(self):
        out = [(n, *self.timer(n, b, a)[::-1]) for n, b, a in OUTSIDE if len(set(self.timer(n, b, a))) > 1]
        theirs = self.m.bytes(0xD5C1, 6, 6)
        if bytes(self.landing[1:7]) != theirs:
            out.append(('landing', theirs.hex(), bytes(self.landing[1:7]).hex()))
        return out
