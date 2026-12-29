"""The pages of this program on the host, and those of the original in the core."""
import ctypes
import os
import random
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, os.path.join(ROOT, 'test', 'core'))
sys.dont_write_bytecode = True
from machine import Machine, FRAME  # noqa: E402

WORK = os.path.join(ROOT, 'build', 'test', 'pages')
SOURCES = ['src/draw/draw.c'] + ['src/pages/%s.c' % n for n in
                                 ('pages', 'facts', 'shape', 'map', 'damage', 'fitting', 'over', 'tables')]
STATE, END = 0xB700, 0xC000
PICTURE = 32                    # its first page
SMALL, TINY, TALL, DOUBLE = range(4)
WORLD = (5, 10, 15, 18, 20, 23)


class Ours:
    def __init__(self, banks):
        os.makedirs(WORK, exist_ok=True)
        lib = os.path.join(WORK, 'pages%d.dylib' % os.getpid())
        subprocess.run(['clang', '-std=c99', '-O1', '-Wall', '-Wextra', '-Werror', '-DHOST', '-shared', '-fPIC',
                        '-fsanitize=bounds,signed-integer-overflow,shift-exponent', '-fsanitize-trap=all',
                        '-I' + os.path.join(ROOT, 'src'), os.path.join(HERE, 'host.c'),
                        *[os.path.join(ROOT, s) for s in SOURCES], '-o', lib], check=True)
        self.lib = ctypes.CDLL(lib)
        os.unlink(lib)
        self.mem = (ctypes.c_uint8 * 65536).in_dll(self.lib, 'mem')
        self.pictures = (ctypes.c_uint8 * (96 * 8192)).in_dll(self.lib, 'host_picture')
        pages = (ctypes.c_uint8 * (128 * 8192)).in_dll(self.lib, 'host_banks')
        for bank, first in ((0, 48), (2, 50), (3, 52), (4, 54), (5, 56), (6, 58), (7, 60)):
            pages[first * 8192:first * 8192 + 16384] = banks[bank]
        self.texts = []
        kind = ctypes.CFUNCTYPE(None, ctypes.c_uint8, ctypes.c_char_p, ctypes.c_int16, ctypes.c_int16)
        self.seen = kind(lambda f, s, x, y: self.texts.append((f, s.decode('latin1'), x - 32, y - 16)))
        kind.in_dll(self.lib, 'host_text').value = None
        ctypes.c_void_p.in_dll(self.lib, 'host_text').value = ctypes.cast(self.seen, ctypes.c_void_p).value
        self.lib.draw_start()

    def state(self, data):
        self.mem[STATE:END] = data

    def picture(self):
        """The window, as indexes, row by row."""
        p = PICTURE * 8192
        return [bytes(self.pictures[p + (y + 16) * 256 + 32:p + (y + 16) * 256 + 224]) for y in range(96)]


def page_code(mode):
    """The original's routines for a page: bank, address."""
    if mode in WORLD:
        return [(4, 0xD3F0), (4, 0xD215), (3, 0xD7B6)]
    return [{0: (0, 0xE4F0), 1: (0, 0xE4F0), 2: (3, 0xD8A5), 3: (3, 0xD8C6), 6: (6, 0xC000), 16: (6, 0xC000),
             21: (6, 0xC000), 7: (3, 0xC000), 8: (6, 0xE52C), 9: (3, 0xC30B), 11: (6, 0xE7C7), 17: (6, 0xDD98),
             22: (6, 0xDD98), 19: (3, 0xC84B), 24: (3, 0xC84B)}[mode]]


class Original(Machine):
    def __init__(self):
        super().__init__()
        # the start of the program, as far as the game: a strategic game
        assert self.run(0xC008)
        self.reg('pc', 0xC0FB)
        self.poke(0xC0FB, 0xC9, bank=7)
        self.poke(0xB755, 5)
        self.frames(150)
        self.tap('s', 10, 60)
        self.poke(0x8585, 0xFB, 0xED, 0x4D)     # the interrupt does nothing
        self.frames(1)
        self.reg('iff', 0)
        self.start = bytes(self.ram)

    def bank(self, n):
        self.value('p7ffd', ctypes.c_uint8).value = 0x10 | n
        self.lib.repage()
        self.poke(0xB8F1, n)

    def state(self, data=None):
        if data is None:
            return self.bytes(STATE, END - STATE)
        self.poke(STATE, *data)

    def decoded(self, a, bank, words={}):
        """The letters of a text that a routine in `bank` prints from address a."""
        s = ''
        if not words:
            at = 0xDA6C
            for n in range(84):
                words[n] = at
                while self.peek(at, 4):
                    at += 1
                at += 1
        while True:
            c = self.peek(a, bank)
            a += 1
            if not c:
                return s
            if c >= 0xE0:
                p = 0x7A00 | self.peek(0x7A00 + c - 0xE0)
                while True:
                    v = self.peek(p)
                    s += chr(v & 127)
                    p += 1
                    if v & 128:
                        break
            elif c >= 0x80:
                s += self.decoded(words[c - 0x80], 4)
            else:
                s += chr(c)

    def page(self, mode, over=False):
        """Runs a page and gives back the texts that it prints: font, letters, x, y."""
        texts = []
        self.poke(0x6000, *bytes(0x900))
        for bank, address in ([(2, 0x881C)] if over else page_code(mode)):
            self.bank(bank)
            self.reg('sp', 0x81F0)
            self.poke(0x81EE, 0x34, 0x12)
            self.reg('sp', 0x81EE)
            self.reg('pc', address)
            for _ in range(3000000):
                self.lib.run(-1, 1)
                pc = self.reg('pc')
                if pc == 0x1234:
                    break
                if pc not in (0xD950, 0xD559, 0xD634, 0xD673) or self.paging() & 7 != 4:
                    continue
                hl, de, a = self.reg('hl'), self.reg('de'), self.reg('a')
                if pc == 0xD950:
                    at = hl - 0x6000
                    texts.append((SMALL, self.decoded(self.reg('ix'), 4), at % 24 * 8 + (a & 7), at // 24))
                    continue
                x, y = de & 255, de >> 8
                x, y = x - 256 if x > 127 else x, y - 256 if y > 127 else y
                s = self.decoded(hl, 4)
                texts.append({0xD559: (TINY, s, x * 8 + (4 if a & 1 else 0), y * 8 + 2), 0xD634: (TALL, s, x * 8, y * 8),
                              0xD673: (DOUBLE, s, x * 8, y * 8)}[pc])
            else:
                raise RuntimeError('%04X does not end, pc %04X' % (address, self.reg('pc')))
        return texts


ADVANCE = (6, 4, 8, 16)


def letters(texts):
    """What is there to read: a later text goes over an earlier one in the same place."""
    out = {}
    for font, s, x, y in texts:
        for i, c in enumerate(s):
            at = (font, x + i * ADVANCE[font], y)
            if c == ' ':
                out.pop(at, None)
            else:
                out[at] = c
    return {k: v for k, v in out.items() if -ADVANCE[k[0]] < k[1] < 192 and -14 < k[2] < 96}


def random_state(r, start, mode):
    """A state of a game with random values where the pages look."""
    s = bytearray(start)

    def put(a, *v):
        s[a - STATE:a - STATE + len(v)] = bytes(x & 255 for x in v)

    def place(a, x=None, y=None, gap=0):
        x = r.randrange(-800000, 800000) if x is None else x
        y = r.randrange(-360000, 360000) if y is None else y
        put(a, *(x & 0xFFFFFF).to_bytes(3, 'little'))
        put(a + 3 + gap, *(y & 0xFFFFFF).to_bytes(3, 'little'))
        return x, y

    put(0xB753, mode // 5, mode % 5, mode)
    put(0xB757, r.random() < .95)
    for n in range(32):
        owner, kind = r.choice((1, 2, 4)), r.randrange(4)
        put(0xBC02 + 8 * n, owner | r.randrange(4) << 3 | kind << 5 | r.choice((0, 128, 128)), r.randrange(256),
            r.randrange(256), r.randrange(256))
    zoom = r.randrange(8)
    n = r.randrange(32)
    ix, iy = (int.from_bytes(start[0xBC00 + 8 * n + k - STATE:0xBC01 + 8 * n + k - STATE], 'little', signed=True)
              for k in (0, 1))
    if r.random() < .6:                 # near an island
        cx, cy = ix * 128 + r.randrange(-200, 200) * r.choice((0, 1)), iy * 128 + r.randrange(-90, 90) * r.choice((0, 1))
    else:
        cx, cy = r.randrange(-12288, 12289), r.randrange(-6144, 6145)
    for g in range(4):
        put(0xBB54 + 5 * g, zoom, *(cx & 0xFFFF).to_bytes(2, 'little'), *(cy & 0xFFFF).to_bytes(2, 'little'))
    put(0xBB5D, r.random() < .3)

    def near(a, gap=0):
        if r.random() < .3:
            return place(a, gap=gap)
        reach = 12000000 >> zoom
        return place(a, int(cx * 85.33) + r.randrange(-reach, reach) // 128, int(cy * 85.33) + r.randrange(-reach, reach) // 256, gap)

    for g, base in enumerate((0xBB77, 0xBB7A)):
        for i in range(3):
            state = r.randrange(5)
            put(base + i, state)
            at = 0xBDA0 + 32 * (i + 3 * g)
            put((0xBB69, 0xBB70)[g] + 2 * i, at & 255, at >> 8)
            put(at, 1, *[r.randrange(256) for _ in range(31)])
            near(at + 1, 2)
            put(at + 13, (12, 10)[g])
            put(at + 26, r.randrange(7))
            put(at + 30, r.randrange(101))
            put((0xB993, 0xB996)[g] + i, r.randrange(101))
            put((0xB800, 0xB80C)[g] + 4 * i, *[r.choice((255, r.randrange((8, 4)[g]))) for _ in range(3)], r.randrange(200))
            put((0xB8D2, 0xB8D5)[g] + i, r.randrange(34))
            for order in ((0xB873, 0xB888)[g] + 7 * i, (0xB873, 0xB888)[g] + 7 * i + 49):
                put(order, r.randrange(3))
                near(order + 1)
    near(0xBD21, 2)
    near(0xBD81, 2)
    put(0xBD20 + 11, r.randrange(256))
    put(0xBD80 + 11, r.randrange(256))
    put(0xB89D, r.randrange(2))
    near(0xB89E)
    put(0xBB95, r.randrange(1, 4), r.randrange(1, 4))
    put(0xBB5B, r.randrange(4), r.randrange(8))
    vehicle = s[(0xBB95 if mode // 5 == 3 else 0xBB96) - STATE] - 1
    put(0xB90E, (0x00 if mode // 5 == 3 else 0x0C) + 4 * vehicle, 0xB8)
    if r.random() < .7:
        put((0xBB77 if mode // 5 == 3 else 0xBB7A) + vehicle, 4)
    for i in range(12):
        put(0xBB7D + 2 * i, r.randrange(100))
    put(0xB8DC, r.randrange(5))
    for a, top in ((0xB818, 100), (0xB82B, 100), (0xB83E, 3)):
        put(a, *[r.randrange(top) for _ in range(19)])
    put(0xBB30, *[r.randrange(100) for _ in range(7)])
    put(0xB970, r.randrange(19))
    put(0xBB00, *[r.randrange(101) for _ in range(8)], *[r.randrange(3) for _ in range(8)])
    put(0xB938, r.randrange(256), r.choice((255, *range(8))), r.randrange(2))
    many = r.choice((0, .2, .7))
    put(0xBB10, *[(r.randrange(1, 121) if r.random() < .8 else 60) | r.choice((0, 0, 128)) if r.random() < many
                  else r.choice((0, 128)) for _ in range(32)])
    put(0xB967, *[r.randrange(-45, 46) for _ in range(4)])
    put(0xB972, r.randrange(3), r.randrange(3))
    put(0xB975, *[r.randrange(-45, 46) for _ in range(4)])
    live = r.choice((0xBD20, 0xBDA0, 0xBE00))
    put(0xB8F9, live & 255, live >> 8)
    for k in (9, 12):
        put(live + k, r.randrange(256))
    if r.random() < .5:
        put(live + 26, r.randrange(2))
    put(0xB8FB, r.randrange(-27, 28))
    put(0xB8FF, r.randrange(4))
    put(0xB901, r.randrange(256))
    put(0xB9B9, r.choice((0, 255, r.randrange(256))), r.choice((mode, r.randrange(25))))
    put(0xB93C, r.randrange(256))
    put(0xB93E, 0)
    put(0xB951, 0)
    put(0xB950, 0)
    put(0xB764, r.choice((0, 1, 2)))
    put(0xB954, r.choice((0, 2, 4)))
    name = bytes(r.choice(b'ABCXYZ0189') for _ in range(r.randrange(9)))
    put(0xB9D7, *name)
    put(0xB9E1, 0xD7 + len(name), 0xB9)
    put(0xB990, 0)
    score = str(r.randrange(10 ** r.randrange(1, 9))).encode()
    put(0xB91B, *score, 0)
    return bytes(s)
