"""The original in a Z80 core. Machine() has the memory at the start of its program."""
import ctypes
import os
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, os.path.join(ROOT, 'tools', 'map'))
import memory

ROWS = ('^zxcv', 'asdfg', 'qwert', '12345', '09876', 'poiuy', '\nlkjh', ' $mnb')     # ^ CAPS, $ SYMBOL
NAMES = ('pc', 'sp', 'a', 'bc', 'de', 'hl', 'ix', 'iy', 'f', 'iff', 'i')
FRAME = 70908


def library():
    out = os.path.join(ROOT, 'build', 'test', 'machine.dylib')
    sources = [os.path.join(HERE, 'machine.c'), os.path.join(HERE, '..', 'z80', 'z80.c')]
    if not os.path.exists(out) or any(os.path.getmtime(s) > os.path.getmtime(out) for s in sources):
        os.makedirs(os.path.dirname(out), exist_ok=True)
        part = f'{out}.{os.getpid()}'           # more than one test can do this at the same moment
        subprocess.run(['cc', '-O2', '-shared', '-fPIC', '-o', part, *sources], check=True)
        os.replace(part, out)
    # each machine has its own state, so it loads its own copy
    import shutil
    import tempfile
    copy = tempfile.mktemp(suffix='.dylib', dir=os.path.dirname(out))
    shutil.copy(out, copy)
    lib = ctypes.CDLL(copy)
    os.unlink(copy)
    return lib


class Machine:
    def __init__(self):
        self.lib = library()
        self.lib.cycles.restype = ctypes.c_ulong
        self.lib.get.restype = ctypes.c_uint16
        self.lib.run.argtypes = [ctypes.c_long, ctypes.c_ulong]
        self.ram = (ctypes.c_uint8 * 131072).in_dll(self.lib, 'ram')
        self.rows = (ctypes.c_uint8 * 8).in_dll(self.lib, 'rows')
        self.ay = (ctypes.c_uint8 * 16).in_dll(self.lib, 'ay')
        for n, content in memory.load()[0].items():
            self.ram[n * 16384:(n + 1) * 16384] = bytes(content)
        self.lib.reset(memory.START, 0x8200, 0x10)

    def array(self, name, kind=ctypes.c_uint8, count=131072):
        return (kind * count).in_dll(self.lib, name)

    def value(self, name, kind=ctypes.c_uint32):
        return kind.in_dll(self.lib, name)

    def reg(self, name, value=None):
        n = NAMES.index(name)
        if value is None:
            return self.lib.get(n)
        self.lib.set(n, ctypes.c_uint16(value))

    def paging(self):
        return self.value('p7ffd', ctypes.c_uint8).value

    def place(self, address, bank=None):
        if address < 0xC000:
            bank = {1: 5, 2: 2}[address >> 14]
        elif bank is None:
            bank = self.paging() & 7
        return bank * 16384 + (address & 16383)

    def peek(self, address, bank=None):
        return self.ram[self.place(address, bank)]

    def word(self, address, bank=None):
        return self.peek(address, bank) | self.peek(address + 1, bank) << 8

    def bytes(self, address, length, bank=None):
        p = self.place(address, bank)
        return bytes(self.ram[p:p + length])

    def poke(self, address, *values, bank=None):
        p = self.place(address, bank)
        self.ram[p:p + len(values)] = bytes(values)

    def keys(self, text=''):
        for i in range(8):
            self.rows[i] = 0xFF
        for c in text:
            for i, row in enumerate(ROWS):
                if c in row:
                    self.rows[i] &= ~(1 << row.index(c))

    def frames(self, count):
        self.lib.run(-1, count * FRAME)

    def run(self, address, tstates=FRAME * 500):
        return bool(self.lib.run(address, tstates))

    def call(self, address, tstates=FRAME * 500, **registers):
        """Calls a routine with some registers, and stops when it returns."""
        for name, value in registers.items():
            self.reg(name, value)
        sp = self.reg('sp') - 2
        self.poke(sp, 0x34, 0x12)
        self.reg('sp', sp)
        self.reg('pc', address)
        if not self.run(0x1234, tstates):
            raise RuntimeError(f'{address:04X} does not return, pc {self.reg("pc"):04X}')

    def tap(self, text, hold=8, wait=12):
        self.keys(text)
        self.frames(hold)
        self.keys()
        self.frames(wait)

    def screen(self, bank=None):
        """The picture on the display, as a PIL image."""
        from PIL import Image
        if bank is None:
            bank = 7 if self.paging() & 8 else 5
        b = bytes(self.ram[bank * 16384:bank * 16384 + 6912])
        im = Image.new('RGB', (256, 192))
        px = im.load()
        for y in range(192):
            o = (y & 7) << 8 | (y & 56) << 2 | (y & 192) << 5
            for x in range(32):
                v, a = b[o + x], b[6144 + (y >> 3) * 32 + x]
                on = 255 if a & 64 else 205
                ink = tuple(on if a >> k & 1 else 0 for k in (1, 2, 0))
                paper = tuple(on if a >> k & 1 else 0 for k in (4, 5, 3))
                for i in range(8):
                    px[x * 8 + i, y] = ink if v << i & 128 else paper
        return im


def sheet(images, path, across=4, scale=2):
    from PIL import Image
    rows = (len(images) + across - 1) // across
    out = Image.new('RGB', (across * 260, rows * 196), (90, 90, 90))
    for n, im in enumerate(images):
        out.paste(im, (n % across * 260, n // across * 196))
    out.resize((out.width * scale, out.height * scale), 0).save(path)
