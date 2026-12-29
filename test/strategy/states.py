"""Random changes of a state, for the tests of single routines."""
ISLANDS, WORKS, SUPPLY, THINGS = 0xBC00, 0xBA00, 0xBA80, 0xBD00
CARRIER, ENEMY = 0xBD20, 0xBD80
BASE = 0xB700


class State:
    def __init__(self, content, r):
        self.b, self.r = bytearray(content), r

    def __setitem__(self, at, v):
        self.b[at - BASE] = v & 255

    def __getitem__(self, at):
        return self.b[at - BASE]

    def put(self, at, *values):
        for i, v in enumerate(values):
            self[at + i] = v

    def word(self, at, v):
        self.put(at, v, v >> 8)

    def place(self, at, v):
        self.put(at, v, v >> 8, v >> 16)

    def where(self, at):
        v = self[at] | self[at + 1] << 8 | self[at + 2] << 16
        return v - (v >> 23 << 24)

    def seeds(self):
        for a in range(0xB8F2, 0xB8F8):
            self[a] = self.r.randrange(256)

    def goods(self):
        """Three codes of a load, filled from the first on."""
        r = self.r
        n = r.randrange(4)
        c = [r.randrange(1, 20) if i < n else 0 for i in range(3)]
        return c[0] | (c[1] >> 4) << 5 | (c[2] >> 4) << 6, (c[1] & 15) << 4 | c[2] & 15

    def islands(self):
        r = self.r
        for n in range(32):
            a = ISLANDS + 8 * n
            self[a + 2] = self[a + 2] & 0x18 | r.choice((1, 1, 2, 2, 4)) | r.randrange(4) << 5 | (r.random() < .8) << 7
            for k in range(3):
                self[a + 3 + k] = r.choice((0x8F, 0x0F, 0x40, r.randrange(16), r.randrange(16)))
            self[a + 3] |= r.choice((0, 0x10, 0x20, 0x30))
            if r.random() < .4:
                self[a + 5] |= 0x20

    def network(self):
        r = self.r
        self.islands()
        for n in range(32):
            a = WORKS + 4 * n
            g, m = self.goods()
            self.put(a, r.choice((0x80, 0x80, 0)) | r.choice((0, 0x20, 0x40, 0x60)) | r.choice((0, 0, r.randrange(31))),
                     r.randrange(256), g | (self[ISLANDS + 8 * n + 2] >> 5 & 3 == 2) << 7, m)
        for n in range(16):
            a = SUPPLY + 4 * n
            g, m = self.goods()
            if r.random() < .5:
                g, m = 0x80 | r.randrange(64), 0
            self.put(a, r.randrange(256), r.randrange(256), g, m)
        for i in range(19):
            self[0xB818 + i] = r.choice((0, 98, 99, r.randrange(100)))
            self[0xB82B + i] = r.randrange(100)
            self[0xB83E + i] = r.randrange(3)
            self[0xB851 + i] = r.randrange(30)
        i = r.randrange(19)
        self[0xB8EE] = i
        for a, base in ((0xB864, 0xB82B), (0xB866, 0xB83E), (0xB868, 0xB851), (0xB86A, 0xB818)):
            self.word(a, base + i)
        if r.random() < .6:                                 # no high priority item: the player can build
            for i in range(19):
                self[0xB83E + i] &= 1
        self[0xBB3D] = n = r.randrange(32)
        self[0xBB3B] = n << 3
        self[0xB8EA], self[0xB8E9] = r.randrange(2), r.randrange(256)
        self[0xB8EB], self[0xB8ED] = r.randrange(32), r.randrange(16)
        self[0xB98D] = r.randrange(1, 4)
        self[0xB9B4], self[0xB9B2], self[0xB9B3] = r.randrange(1, 3), r.randrange(1, 3), r.randrange(32)
        self[0xB9B0] = r.randrange(16)
        self[0xB908] = r.randrange(32)

    def near(self, thing, at, spread):
        """The thing is somewhere around another place of x and y."""
        r = self.r
        for k, a in ((1, at), (6, at + 5)):
            self.place(thing + k, self.where(a) + int(r.uniform(-spread, spread)))

    def enemy(self):
        r = self.r
        n = r.randrange(32)
        size = 65536 / 6
        s8 = lambda v: v - 256 * (v > 127)
        self.place(ENEMY + 1, int(s8(self[ISLANDS + 8 * n]) * size + r.uniform(-200000, 200000) * r.random()))
        self.place(ENEMY + 6, int(s8(self[ISLANDS + 8 * n + 1]) * size + r.uniform(-200000, 200000) * r.random()))
        self.put(ENEMY + 10, r.randrange(256), r.randrange(256), r.choice((1, r.randrange(256))))
        self[ENEMY + 21], self[ENEMY + 23] = r.randrange(100), r.randrange(90)
        self[ENEMY + 20] = r.randrange(256)
        self.put(ENEMY + 26, r.randrange(7), r.randrange(256))
        self[ENEMY + 29], self[ENEMY + 30] = r.randrange(256), r.randrange(256)
        self[0xB999], self[0xB9A7], self[0xB9A6] = n, r.randrange(32), r.randrange(5)
        for k in range(4):
            self[0xB9AE + k] = r.randrange(12)
        self[0xBBA6] = r.random() < .3
        self[0xBBBF] = r.choice((n, r.randrange(32)))
        self.put(0xBB99, r.randrange(21), r.randrange(7), r.randrange(20), r.randrange(4))

    def things(self, used=.5, types=(8, 10, 10, 11, 12, 12, 13, 15, 16, 20, 20)):
        """Things in the free records, around the carriers."""
        r = self.r
        left = {10: 3, 12: 3, 20: 3}                        # a game has no more: the list of targets has 9 places
        for n in range(5, 22):
            a = THINGS + 32 * n
            kind = r.choice(types)
            if not left.get(kind, 1):
                kind = 8
            if kind in left:
                left[kind] -= 1
            if r.random() > used:
                self[a] = 0
                continue
            self.near(a, r.choice((CARRIER, ENEMY)) + 1, r.choice((300, 4000, 30000)))
            self.word(a + 4, r.choice((60, 150, 160, 450, r.randrange(2000))))
            self[a] = 1 | (kind not in (12, 15)) << 3
            self.put(a + 9, r.randrange(-5, 6), r.randrange(256), r.randrange(256), r.randrange(-17, 18), kind)
            self[a + 21] = r.randrange(128)
            self.put(a + 24, r.randrange(256), r.randrange(256), 0, r.randrange(1, 200), r.randrange(40), 0, r.randrange(1, 100))
