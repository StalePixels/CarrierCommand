"""Runs test/view/main.c in the emulator with a script. The tests import it. It needs CC_HARNESS and
PINESY_HARNESS_IMAGES (test/next/run.sh), and the NEX of test/view/build.sh. VIEW_TYPE is release or debug."""
import os
import re
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
TYPE = os.environ.get('VIEW_TYPE', 'release')
BUILD = os.path.join(ROOT, 'build', 'parts', 'view-release' if TYPE == 'release' else 'view', 'build', TYPE)
LINE = 1 / 50 / 312             # the time of a line of the display at 50 Hz
PICTURE_A, PICTURE_B, STATE = 18, 32, 0xB700


PAGES = {}                      # of a symbol in a bank: the 8K page


def symbols():
    out = {}
    for line in open(os.path.join(BUILD, 'tmp', 'CarrierCommand.map')):
        m = re.match(r'(\w+)\s*= \$([0-9A-F]+) ;.*', line)
        if m:
            out[m[1]] = int(m[2], 16) & 0xFFFF
            b = re.search(r', BANK_(\d+)(_[LH])?,', line)
            PAGES[m[1]] = 2 * int(b[1]) + (b[2] == '_H') if b else 0
    return out


class Script:
    def __init__(self):
        self.map, self.lines, self.saves, self.works = symbols(), [], [], 0

    def find(self, name):
        """The address of a function or variable, also of one that is static."""
        return self.map[self.full(name)]

    def full(self, name):
        return next(k for k in [f'{f}_c__{name}' for f in ('scene', 'cut', 'back', 'place', 'keep', 'start')] + ['_' + name, name]
                    + [f'{f}_asm_{name}' for f in ('fill', 'points', 'place', 'back')] if k in self.map)

    def poke(self, where, data):
        a = where if isinstance(where, int) else self.map['_' + where]
        self.lines.append('P %04X %s' % (a, bytes(data).hex()))

    def work(self, n):
        self.lines.append('G %d' % n)
        self.works += 1

    def keep(self, state, fresh=False):
        self.poke(STATE, state)
        if fresh:
            self.poke('view_fresh', [1])
        self.work(2)

    def make(self, part, page=PICTURE_B):
        self.poke('view_page', [page])
        self.poke('value', [part])
        self.work(1)

    def dump(self, page, offset, length):
        self.lines.append('D %d %d %d' % (page, offset, length))
        self.saves.append(length)

    def picture(self, page=PICTURE_B):
        """Rows 0 to 127, and later rows 128 to 191."""
        self.dump(page, 0, 0x8000)

    def fill(self, page, pages, value):
        self.lines.append('F %d %d %d' % (page, pages, value))

    def run(self, name, seconds=60, probes=()):
        """(what was saved, [seconds of each work]). self.entered: for each work, [(function, seconds), ...]."""
        folder = os.path.join(ROOT, 'build', 'test', 'viewrun')
        os.makedirs(folder, exist_ok=True)
        base = os.path.join(folder, name)
        with open(base + '.script', 'w') as f:
            f.write('\n'.join(self.lines) + '\n')
        for old in (base + '.out', base + '.out.time'):
            if os.path.exists(old):
                os.remove(old)
        address = {p: self.find(p) for p in probes}
        banked = ','.join('%X' % PAGES[self.full(p)] for p in probes)
        e = dict(os.environ, CC_NEX=os.path.join(BUILD, 'CarrierCommand.nex'), CC_MAP=os.path.join(BUILD, 'tmp', 'CarrierCommand.map'),
                 VIEW_SCRIPT=base + '.script', VIEW_OUT=base + '.out', VIEW_ASK='%X' % self.map['_ask'], VIEW_DONE='%X' % self.map['_done'],
                 VIEW_PROBES=','.join('%X' % a for a in address.values()), CC_TIMEOUT='170', VIEW_BANKED=banked)
        r = subprocess.run(['timeout', '-k', '5', '180', os.path.join(ROOT, 'test', 'next', 'run.sh'), 'view_' + name, str(seconds),
                            os.path.join(HERE, 'next.lua')], env=e, capture_output=True, text=True)
        names = {'%X %X' % (a, PAGES[self.full(p)]): p for p, a in address.items()}
        times, self.entered, now = [], [], []
        try:
            lines = open(base + '.out.time').read().split('\n')
        except OSError:
            lines = []
        for l in lines:
            if l[:1] == '@':
                a, page, t = l[1:].split()
                a += ' ' + page
                now.append((names[a], float(t)))
            elif l and l != 'end':
                times.append(float(l))
                self.entered.append(now)
                now = []
        if 'end' not in lines:
            sys.exit('%s: the run did not end (%d of %d)\n%s' % (name, len(times), self.works, (r.stdout + r.stderr)[-1500:]))
        data, out, at = open(base + '.out', 'rb').read(), [], 0
        for n in self.saves:
            out.append(data[at:at + n])
            at += n
        for old in ('.script', '.out', '.out.time'):
            os.remove(base + old)
        return out, times


def window(rows):
    return b''.join(rows[y * 256 + 32:y * 256 + 224] for y in range(16, 112))
