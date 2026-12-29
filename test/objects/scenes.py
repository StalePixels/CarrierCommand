"""Scenes for the lockstep of whole passes: from a state of a game, things put where something happens."""
from common import states

CARRIER, ENEMY, ISLAND, CENTRE, BUILDING = 0xBD20, 0xBD80, 0xBD00, 0xBD40, 0xBD60
THINGS = 0xBD00
LISTS = {10: (0xBB7A, 0xBB70, 0xB888, 0xB80C), 12: (0xBB77, 0xBB69, 0xB873, 0xB800)}
UNITS = 65536 / 6


def s8(v):
    return v - 256 if v & 128 else v


class Scene(states.State):
    island_at = None                            # where the island is, for the place of a landing

    def record(self, n):
        return THINGS + 32 * n

    def new(self, n, kind, at, side=0, state=0, **more):
        """Thing n of a type at (x, y, height)."""
        r, a = self.r, self.record(n)
        for i in range(32):
            self[a + i] = 0
        self[a] = 1 | (kind not in (9, 12, 14, 15, 17, 18, 19)) << 3
        self.place(a + 1, at[0]); self.place(a + 6, at[1]); self.word(a + 4, at[2])
        self.put(a + 9, r.randrange(-6, 7), r.randrange(256), r.randrange(256), r.randrange(-16, 17), kind)
        self[a + 21] = self[a + 23] = r.randrange(100)
        self.put(a + 24, r.choice((255, r.randrange(1, 256))), side, state, r.randrange(1, 60), r.randrange(1, 40), 0, r.randrange(1, 120))
        for k, v in more.items():
            self[a + int(k[1:])] = v
        return a

    def xy(self, a):
        return self.where(a + 1), self.where(a + 6)

    def around(self, a, spread, height=None):
        r = self.r
        x, y = self.xy(a)
        return (x + int(r.uniform(-spread, spread)), y + int(r.uniform(-spread, spread)),
                r.choice((60, 60, 100, 130, 150, 210, r.randrange(400), r.randrange(2000))) if height is None else height)

    def clear(self):
        for n in range(5, 24):
            self[self.record(n)] = 0
        for a in (0xBB77, 0xBB7A):
            self.put(a, 4, 4, 4)
        self[0xB972] = self[0xB973] = self[0xB97D] = self[0xB9B6] = self[0xBB9C] = 0
        self[0xBB4C] = 1
        self.word(0xB8F9, CARRIER)
        self.word(0xB9BF, ENEMY)                    # in the sight
        self[0xB9C1] = 1

    def carrier(self, island=None, distance=8000, spread=1.0):
        """The player's carrier, near an island or somewhere."""
        r = self.r
        n = r.randrange(32) if island is None else island
        for k, i in ((1, 0), (6, 1)):
            self.place(CARRIER + k, int(s8(self[0xBC00 + 8 * n + i]) * UNITS + r.uniform(-1, 1) * distance))
        self.put(CARRIER + 10, r.randrange(256), r.randrange(256), r.choice((0, r.randrange(-13, 14))))
        self[CARRIER + 21] = r.choice((0, 5, 12, r.randrange(-16, 47)))
        self[CARRIER + 23] = r.randrange(-16, 47)
        self[CARRIER + 25] = r.choice((0, 4, 8, 0x60, 0xE0))
        self[CARRIER + 26] = r.random() < .1
        self[CARRIER + 27] = r.choice((0, 1, 5, 39, 41))
        for i in range(8):
            self[0xBB00 + i] = r.choice((100, 100, r.randrange(1, 101)))
        self.put(0xB86C, r.choice((1, 2, 2)))
        self.near(0xB86C, CARRIER + 1, r.choice((250, 4000, 60000)))
        self.place(0xB870, self.where(CARRIER + 6) + int(r.uniform(-1, 1) * r.choice((250, 4000, 60000))))
        self[0xBB36] = r.choice((0, 0, 4, 9, 10, 20, 100))
        self[0xBB39] = r.randrange(256) if self[0xBB36] else r.randrange(6)
        self[0xB98F] = r.randrange(2)
        self[0xB8FB] = r.randrange(-27, 28)
        self[0xB8FF] = r.randrange(4)
        self[0xB8F0] = r.choice((0, 30, 31, r.randrange(33)))
        self[0xBB30] = r.choice((1, 2, 10))
        return n

    def view(self, view, sub=0):
        self[0xB753], self[0xB754], self[0xB755] = view, sub, 5 * view + sub

    def vehicle(self, n, kind, number, at, state, side=0):
        a = self.new(n, kind, at, number | side, state)
        r = self.r
        status, records, orders, places = LISTS[kind]
        self[status + number - 1] = 0 if state in (0, 1, 5) else 2
        self.word(records + 2 * (number - 1), a)
        o = orders + 7 * (number - 1)
        self[o] = r.randrange(3)
        self.place(o + 1, self.where(a + 1) + int(r.uniform(-1, 1) * r.choice((40, 90, 2000, 20000))))
        self.place(o + 4, self.where(a + 6) + int(r.uniform(-1, 1) * r.choice((40, 90, 2000, 20000))))
        for i in range(3):
            self[places + 4 * (number - 1) + i] = r.choice((255, r.randrange(4 if kind == 10 else 8)))
        self[0xB9D3 + number] = r.choice((0, 1, 40))
        self[a + 27] = r.randrange(1, 32)
        if state == 6 and kind == 12:
            self[a + 22] = r.randrange(2)
        return a

    def live(self, a):
        """The player drives this thing, and the camera is there."""
        kind = self[a + 13]
        self.word(0xB8F9, a)
        self[0xBB4C] = 1
        self.view({1: self.r.choice((1, 2)), 10: 4, 12: 3}[kind], self.r.choice((0, 0, 0, 3)) if kind != 1 else 0)
        if kind != 1:
            self[{10: 0xBB76, 12: 0xBB6F}[kind]] = self[a + 25] & 3
        for i in range(14):
            self[0xB723 + i] = self[a + i]
        self.word(0xB9BB, self.r.randrange(192)); self.word(0xB9BD, self.r.randrange(96))
        self[0xB9B9] = self.r.choice((0, 5, 12, 255))
        self[0xB9BA] = self[0xB755]
        used = [n for n in range(1, 24) if self[self.record(n)] & 1]
        t = self.record(self.r.choice(used))
        self.word(0xB9BF, t); self[0xB9C1] = self[t + 13]
        self.word(0xB9CA, self.record(self.r.choice(used)))

    def aim(self, a, target, kind=True):
        self.word(a + 22, target)
        self[a + 31] = self[target + 13] if kind else 1

    def base_here(self, n):
        """The island n has something of each kind to hit."""
        r, a = self.r, 0xBC00 + 8 * n
        self[a + 2] = self[a + 2] & 0x18 | r.choice((1, 2, 2, 4)) | r.randrange(4) << 5 | (r.random() < .85) << 7
        for k in range(3):
            self[a + 3 + k] = r.choice((0x80, 0x80, 0x8F, 0x40, 1, 3, r.randrange(16)))
        self[a + 3] |= r.choice((0, 0x20, 0x20, 0x30))
        self[a + 5] |= r.choice((0, 0x20))
        self[0xBA00 + 4 * n] = r.randrange(256)
        self[ISLAND + 26] = 1                       # the next pass puts it in the records
        self[CENTRE + 30], self[BUILDING + 30] = r.choice((200, r.randrange(1, 30))), r.choice((200, r.randrange(1, 30)))
        if r.random() < .3:
            for m in range(32):                     # one more island wins
                self[0xBC02 + 8 * m] = self[0xBC02 + 8 * m] & 0x78 | 0x81
            self[a + 2] = self[a + 2] & 0x78 | r.choice((4, 2, 0x82))
