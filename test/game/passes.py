#!/usr/bin/env python3
"""Whole games in lockstep: the main loop of the original in the core, and src/game/pass.c with everything it calls.
The same keys, clicks and random bytes go to both; the state is compared after each pass and after each tick.
usage: passes.py [SEED] [GAMES] [PASSES]. The pages 0 to 3 have rules of their own here, so no click goes there."""
import ctypes
import glob
import importlib.util
import os
import random
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
sys.dont_write_bytecode = True


def load(name, *path):
    spec = importlib.util.spec_from_file_location(name, os.path.join(ROOT, *path))
    module = importlib.util.module_from_spec(spec)
    sys.modules[name] = module
    spec.loader.exec_module(module)
    return module


base = load('strategy_common', 'test', 'strategy', 'common.py')
SOURCES = ('game/pass.c', 'game/rnd.c', 'draw/draw.c', 'panel/shared.c', 'panel/input.c', 'panel/click.c', 'panel/window.c',
           'panel/radar.c', 'pages/pages.c', 'pages/facts.c', 'pages/drag.c', 'pages/map.c', 'pages/damage.c', 'pages/fitting.c', 'pages/over.c', 'pages/shape.c', 'pages/tables.c', 'front/over.c', 'view/seen.c', 'sound/effects.c', 'sound/chips.c', 'sound/tune.c',
           'rules/common.c', 'rules/helpers.c', 'rules/start.c')
OUTSIDE = (('fuel_wait', 6, 0xCAFB), ('runway_wait', 6, 0xD7DC),
           ('build_timer', 3, 0xC4F8), ('repair_timer', 3, 0xD9CE), ('hangar_timer', 7, 0xCB2E))
IDLE, RETURN = 0x8181, 0x8706


def library():
    folder = os.path.join(ROOT, 'build', 'test', 'game')
    os.makedirs(folder, exist_ok=True)
    out = os.path.join(folder, f'game-{os.getpid()}.dylib')
    src = os.path.join(ROOT, 'src')
    files = [os.path.join(src, f) for f in SOURCES]
    files += sorted(glob.glob(os.path.join(src, 'rules', 'objects_*.c')) + glob.glob(os.path.join(src, 'rules', 'strategy_*.c')))
    subprocess.run(['cc', '-std=c99', '-O1', '-DHOST', '-w', '-fno-strict-aliasing', '-I' + src,
                    '-shared', '-fPIC', '-Wl,-undefined,dynamic_lookup', '-o', out, os.path.join(HERE, 'host.c'), *files], check=True)
    lib = ctypes.CDLL(out)
    os.unlink(out)
    return lib


base.library = library
# Work bytes of the original's picture, and whether its radar picture has something in it.
base.SKIP = [*base.SKIP, 0xB747, *range(0xB74C, 0xB750), 0xB75D, 0xB75E, 0xB9FE, 0xB9FF, *range(0xB94A, 0xB950), 0xB966]


class Pair(base.Pair):
    def __init__(self, key):
        super().__init__(key, 60)
        m = self.m
        m.poke(0x8300, *[IDLE & 255] * 257)     # an interrupt inside a pass does nothing: the ticks come between
        m.poke(IDLE, 0xFB, 0xED, 0x4D)
        start = bytes(base.memory.load()[0][2][0x585:0x588])
        m.poke(0x8585, *start)
        m.poke(RETURN, 0x00, 0xC9)              # the handler ends as a routine
        m.poke(0x86DB, 0x18, 0x0B)              # it copies no picture
        m.poke(0xACA1, 0xC9)                    # no wait for the ticks, none for the picture
        m.poke(0xA652, 0xC9)
        m.poke(0xB756, 0)                       # it can be in one of the waits now
        m.poke(0xB93B, 9)
        assert m.run(0x877A), hex(m.reg('pc'))  # the end of a pass
        m.reg('iff', 0)
        self.table = (ctypes.c_uint8 * 1536).in_dll(self.lib, 'seen_table')
        self.table[:] = m.bytes(0x6B00, 768) + m.bytes(0x5D00, 768)
        self.rows = (ctypes.c_uint8 * 8).in_dll(self.lib, 'rows')
        for name, bank, address in OUTSIDE:
            ctypes.c_uint8.in_dll(self.lib, name).value = m.peek(address, bank)
        ctypes.c_uint8.in_dll(self.lib, 'warning_wait').value = m.peek(0xA980)
        self.lib.draw_start()
        self.texts = ((ctypes.c_uint8 * 8192) * 128).in_dll(self.lib, 'host_banks')
        self.copy()

    def copy(self):
        for page, bank in ((50, 2), (54, 4)):   # the rules write in some texts
            ctypes.memmove(self.texts[page], ctypes.addressof(self.m.ram) + bank * 16384, 16384)
        self.mem[0xB700:0xC000] = self.state()
        self.shown.value = self.m.peek(0xA771) & 1

    def poke(self, address, *values):
        self.m.poke(address, *values)
        self.mem[address:address + len(values)] = values

    def differences(self):
        a, b = self.ours(), self.state()
        out = [(0xB700 + i, x, y) for i, (x, y) in enumerate(zip(a, b)) if x != y and 0xB700 + i not in base.SKIP]
        if self.shown.value != self.m.peek(0xA771) & 1:
            out.append((0xA771, self.shown.value, self.m.peek(0xA771)))
        return out

    def ticks(self, held):
        m = self.m
        m.keys(held)
        self.rows[:] = m.rows[:]
        kept = {n: m.reg(n) for n in ('pc', 'sp', 'ix', 'iy')}
        for _ in range(9):
            m.call(0x8585)
            m.reg('iff', 0)
            self.lib.sound_tick()
            self.lib.panel_tick()
        for n, v in kept.items():
            m.reg(n, v)

    def first(self):
        """To the place where the original waits for its picture."""
        m = self.m
        m.reg('pc', 0x8715)
        if not m.run(0x874F if self.mem[0xB755] >= 5 else 0x8724):
            return 0                            # it runs away
        self.lib.pass_first()
        return 1

    def rest(self):
        if not self.m.run(0x8780):
            raise RuntimeError('the original does not end its pass: pc %04X, icon %d, click %d,%d, page %d' % (                self.m.reg('pc'), self.m.peek(0xB750), *self.mem[0xB731:0xB733], self.mem[0xB755]))
        self.lib.pass_rest.restype = ctypes.c_uint8
        return self.lib.pass_rest()


ICONS = [(x, y) for x in (0x10, 0xF0) for y in (0x10, 0x28, 0x40, 0x58, 0x70)]


def click_place(r, p):
    if r.random() < .25:
        while True:
            x, y = r.choice(ICONS)
            if (x, y) != (0x10, 0x10):
                return x, y
    if r.random() < .3:
        return r.randrange(0x20, 0xE0), r.randrange(0x10, 0x70)
    while True:
        x, y = r.randrange(0x10, 0xF8), r.randrange(0x88, 0xB0)      # column 1 is PAUSE
        return x, y


def game(seed, passes):
    r = random.Random(seed)
    p = pairs[seed & 1]
    ctypes.memmove(p.m.ram, p.saved[0], 131072)
    for n, v in p.saved[1].items():
        p.m.reg(n, v)
    p.page(0)
    p.m.reg('iff', 0)
    for name, bank, address in OUTSIDE:
        ctypes.c_uint8.in_dll(p.lib, name).value = p.m.peek(address, bank)
    ctypes.c_uint8.in_dll(p.lib, 'warning_wait').value = p.m.peek(0xA980)
    p.lib.lights_off(0, 72)
    (ctypes.c_uint8 * 7).in_dll(p.lib, 'landing')[1:7] = p.m.bytes(0xD5C1, 6, 6)
    # No joystick: with "faster" down on a Walrus the original reads the unit keys at its port
    p.m.value('joystick', ctypes.c_uint8).value = 0xFF
    ctypes.c_uint8.in_dll(p.lib, 'joystick').value = 0xFF
    p.copy()
    p.poke(0xB748, 4)                                   # keys of the player's choice: O P A Q SPACE C Z X S
    held = ''
    if seed % 3 == 2:                                   # a fight, a landing or another scene of test/objects
        make = r.choice(scenes)
        s = object_scenes.Scene(p.state(), r)
        s.clear()
        make(s, r)
        if s[0xB755] < 5 or s[0xB755] % 5 > 1 and s[0xB755] not in (17, 18, 19, 22, 23, 24, 7, 8, 9, 11):
            s.view(1)
        p.poke(0xB700, *s.b)
    lit(p)
    for n in range(passes):
        if r.random() < .3:
            held = ''.join(r.sample('opaqopaqzx  cs123', r.choice((0, 0, 1, 1, 2))))
        if r.random() < .35:
            x, y = click_place(r, p)
            p.poke(0xB731, x, y)
            p.poke(0xB751, p.mem[0xB751] | 1)
        p.set_r(r.randrange(256))
        where = 'first'
        if not p.first():
            return n, ('away', p.mem[0xB755])
        d = p.differences()
        if not d:
            where = 'ticks'
            p.ticks(held)
            x, y = p.mem[0xB731:0xB733]
            if x < 0x18 and (y < 0x18 or (y >= 0x80 and x < 0x10)):     # the disk, and PAUSE
                p.poke(0xB751, p.mem[0xB751] & 0xFE)
            d = p.differences()
        if not d:
            where = 'rest'
            if p.mem[0xB990] and p.mem[0xB7C6] == 0:
                return n, None
            p.rest()
            d = p.differences()
        if d:
            if '-w' in os.environ.get('GAME', ''):
                w = p.m.array('writer', ctypes.c_uint32)
                print('writers', *('%04X by %d:%04X' % (a, w[p.m.place(a)] >> 16, w[p.m.place(a)] & 0xFFFF) for a, x, y in d[:10]))
            return n, (where, p.mem[0xB755], held, tuple(p.mem[0xB731:0xB733]), p.mem[0xB750], d)
        if p.mem[0xB755] < 5:
            return n, ('page', p.mem[0xB755])
    return passes, None


def lit(p):
    """Both open the page of the state again, so the display of the original and our lights show it."""
    m = p.m
    kept = {n: m.reg(n) for n in ('pc', 'sp', 'ix', 'iy')}
    m.poke(0xB755, 0xFF)
    m.call(0x917C, a=p.mem[0xB754])
    m.reg('iff', 0)
    for n, v in kept.items():
        m.reg(n, v)
    p.mem[0xB755] = 0xFF
    p.lib.page_enter(ctypes.c_uint8(p.mem[0xB754]))
    d = p.differences()
    assert not d, ('page entry', d[:8])
    p.copy()


pairs = {}
sys.path.insert(0, os.path.join(ROOT, 'test', 'objects'))
object_scenes = object_passes = None
scenes = []


def scenes_read():
    """The scenes of the objects' test, without its own pair of programs."""
    global object_scenes, object_passes
    states = load('strategy_states', 'test', 'strategy', 'states.py')
    common = type(sys)('common')
    common.states, common.Pair, common.Report = states, None, None
    sys.modules['common'] = common
    object_scenes = load('scenes', 'test', 'objects', 'scenes.py')
    object_passes = load('object_passes', 'test', 'objects', 'passes.py')
    scenes[:] = object_passes.SCENES


if __name__ == '__main__':
    first, games, passes = (int(a) for a in (sys.argv[1:] + ['1', '20', '300'][len(sys.argv) - 1:])[:3])
    scenes_read()
    for i, key in enumerate('sa'):
        p = pairs[i] = Pair(key)
        p.saved = bytes(p.m.ram), {n: p.m.reg(n) for n in ('sp', 'ix', 'iy')}
    bad = total = away = 0
    for seed in range(first, first + games):
        n, fault = game(seed, passes)
        total += n
        if fault and fault[0] == 'away':        # the original's drawing of an unfinished building that is very close
            away += 1
        elif fault:
            bad += 1
            if len(fault) == 2:
                print('game', seed, 'pass', n, *fault, 'scene' if seed % 3 == 2 else 'start')
            else:
                where, page, held, at, icon, d = fault
                print('game', seed, 'pass', n, where, 'page', page, repr(held), 'click %d,%d' % at, 'icon', icon,
                      ' '.join(f'{a:04X}:{x:02X}/{y:02X}' for a, x, y in d[:10]))
    print(f'{games} games, {total} passes: {bad} games differ' + (f', in {away} the original crashes' if away else ''))
    sys.exit(bad != 0)
