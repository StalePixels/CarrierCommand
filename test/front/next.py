"""The front on the Next, in pinesy-harness, with the NEX of part.py. Each run starts a machine of its own.
usage: next.py files|full|title|pages ...    all of them, side by side, with no name
CC_HARNESS is the folder of pinesy-harness, PINESY_HARNESS_IMAGES a folder for SD card images."""
import os
import random
import struct
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
HARNESS = os.environ['CC_HARNESS']
IMAGES = os.path.join(os.environ['PINESY_HARNESS_IMAGES'], 'front')
PART = os.path.join(ROOT, 'build', 'parts', 'front', 'build', 'debug')
sys.path.insert(0, HARNESS)
import mkimage  # noqa: E402

random.seed(9)


def checked(data):
    a, b = 0x5A, 0
    for c in data:
        a = a + c & 255
        b = b + a & 255
    return data + bytes((a, b))


def saved(state):
    return checked(b'CCS1' + state[0x100:])


def state():
    return bytes(random.randrange(256) for _ in range(0x900))


def fill_card(image):
    """Marks every free cluster of the FAT16 or FAT32 partition as bad, so the card is full."""
    with open(image, 'r+b') as f:
        f.seek(446)
        table = f.read(64)
        start = next(struct.unpack('<I', table[i + 8:i + 12])[0] for i in range(0, 64, 16)
                     if table[i + 4] in (4, 6, 11, 12, 14)) * 512
        f.seek(start)
        boot = f.read(512)
        per_cluster, reserved, fats = boot[13], struct.unpack('<H', boot[14:16])[0], boot[16]
        roots, small, fat16 = struct.unpack('<H', boot[17:19])[0], *struct.unpack('<H', boot[19:21]), \
            struct.unpack('<H', boot[22:24])[0]
        sectors = small or struct.unpack('<I', boot[32:36])[0]
        size = fat16 or struct.unpack('<I', boot[36:40])[0]
        clusters = (sectors - reserved - fats * size - (roots * 32 + 511) // 512) // per_cluster
        width, bad = (2, 0xFFF7) if fat16 else (4, 0x0FFFFFF7)
        f.seek(start + reserved * 512)
        fat = bytearray(f.read(size * 512))
        free = 0
        for n in range(2, clusters + 2):
            if not any(fat[n * width:n * width + width]):
                fat[n * width:n * width + width] = bad.to_bytes(width, 'little')
                free += 1
        for n in range(fats):
            f.seek(start + (reserved + n * size) * 512)
            f.write(fat)
        if not fat16:
            f.seek(start + struct.unpack('<H', boot[48:50])[0] * 512 + 488)
            f.write(struct.pack('<I', 0))
    if not free:
        raise SystemExit('no free cluster was found')


class Run:
    def __init__(self, name, files=(), full=False, seconds=60):
        self.name, self.full, self.seconds = name, full, seconds
        self.out = os.path.join(ROOT, 'build', 'test', 'front', 'next-' + name)
        os.makedirs(self.out, exist_ok=True)
        os.makedirs(IMAGES, exist_ok=True)
        self.image = os.path.join(IMAGES, name + '.img')
        self.files = dict(files)
        self.steps, self.faults = [], []

    def do(self, line):
        self.steps.append(line)

    def fill(self, name, data):
        path = os.path.join(self.out, name)
        open(path, 'wb').write(data)
        self.do('fill ' + path)

    def go(self):
        puts = [(os.path.join(PART, 'CarrierCommand.nex'), '/cc/cc.nex'),
                (os.path.join(ROOT, 'original', 'Carrier Command.dsk'), '/cc/Carrier Command.dsk')]
        for name, data in self.files.items():
            path = os.path.join(self.out, name)
            open(path, 'wb').write(data)
            puts.append((path, '/cc/' + name))
        mkimage.make_image(self.image, ['.cd "/cc"', '.nexload cc.nex'], puts)
        if self.full:
            fill_card(self.image)
        steps, result = os.path.join(self.out, 'steps'), os.path.join(self.out, 'result')
        open(steps, 'w').write('\n'.join(self.steps) + '\n')
        if os.path.exists(result):
            os.remove(result)
        scenario = os.path.join(self.out, 'run.scn')
        open(scenario, 'w').write(f'autostart .cd "/cc"\nno-network\nmame -nothrottle\nseconds {self.seconds}\nsnap 9 12\ntimeout 100\n')
        env = dict(os.environ, STEPS=steps, OUT=result, CC_MAP=os.path.join(PART, 'tmp', 'CarrierCommand.map'),
                   PINESY_HARNESS_PROBE=os.path.join(HERE, 'probe.lua'), PINESY_HARNESS_RUNS=os.path.join(self.out, 'runs'))
        r = subprocess.run([sys.executable, os.path.join(HARNESS, 'run.py'), scenario, '--image', self.image],
                           env=env, capture_output=True, text=True)
        self.lines = open(result).read().splitlines() if os.path.exists(result) else []
        if not self.lines or self.lines[-1] != 'end':
            self.faults.append(f'the run did not end: {self.lines[-2:]} {r.stdout[-600:]} {r.stderr[-600:]}')
        self.right(f'the stack {self.all("stack")}', int((self.all('stack') or [[0]])[0][0]) >= 16)
        return self

    def on_card(self, name):
        path = os.path.join(self.out, 'got')
        if os.path.exists(path):
            os.remove(path)
        subprocess.run([mkimage.HDFMONKEY, 'get', self.image, '/cc/' + name, path], capture_output=True)
        return open(path, 'rb').read() if os.path.exists(path) else None

    def all(self, word):
        return [line.split()[1:] for line in self.lines if line.startswith(word + ' ')]

    def right(self, what, good):
        if not good:
            self.faults.append(what)

    def end(self):
        os.remove(self.image)
        print(f'{self.name}:', '; '.join(self.faults) if self.faults else 'all right')
        for line in self.lines:
            if not line.startswith('state') and '-v' in sys.argv:
                print('   ', line)
        return bool(self.faults)


MISSING, FULL, ERROR = 1, 2, 3


def files():
    old, new, other = state(), state(), state()
    good = saved(old)
    wrong = bytearray(good)
    wrong[900] ^= 4
    r = Run('files', {'OLD.CCS': good, 'WRONG.CCS': bytes(wrong), 'SHORT.CCS': good[:1500], 'EMPTY.CCS': b'',
                      'LONG.CCS': good + b'x', 'SIGN.CCS': checked(b'CCS2' + good[4:-2]), '9LIVES.CCS': good, 'README.TXT': b'no'})
    r.do('quiet 1')

    def job(n, name=None):
        if name:
            r.do('name ' + name)
        r.do(f'job {n}')

    r.fill('new.bin', new)
    job(2, 'OLD'), r.do('state load')
    r.fill('new.bin', new)
    want = [0]
    for name, code in ('WRONG', ERROR), ('SHORT', ERROR), ('EMPTY', ERROR), ('LONG', ERROR), ('SIGN', ERROR), ('NOFILE', MISSING):
        job(2, name)
        want.append(code)
    r.do('state kept')
    job(1, 'FIRST'), job(1, 'OLD')
    r.fill('other.bin', other)
    job(1, 'ABCDEFG8'), job(1, 'GONE'), job(3, 'GONE'), job(3, 'GONE'), job(4), r.do('games')
    job(2, 'OLD'), r.do('state again')
    want += [0, 0, 0, 0, 0, MISSING, None, 0]
    r.go()
    got = [int(v[0]) for v in r.all('result')]
    r.right(f'results {got}, not {want}', len(got) == len(want) and all(w is None or g == w for g, w in zip(got, want)))
    states = {n: bytes.fromhex(h) for n, h in r.all('state')}
    r.right('load is not the file', states.get('load', b'')[0x100:] == old[0x100:])
    r.right('a load changes the bytes before 0xB800', states.get('load', b'')[:0x100] == new[:0x100])
    r.right('a wrong file changes the game', states.get('kept') == new)
    r.right('the older game was not replaced', states.get('again', b'')[0x100:] == new[0x100:])
    r.right('the list', r.all('games') == [['ABCDEFG8', 'EMPTY', 'FIRST', 'LONG', 'OLD', 'SHORT', 'SIGN', 'WRONG']])
    for name, data in {'FIRST.CCS': saved(new), 'OLD.CCS': saved(new), 'ABCDEFG8.CCS': saved(other), 'GONE.CCS': None,
                       'CARRIER.TMP': None, 'CARRIER.OLD': None, 'WRONG.CCS': bytes(wrong)}.items():
        r.right(f'{name} on the card', r.on_card(name) == data)
    return r.end()


def full():
    old, new = state(), state()
    r = Run('full', {'GAME.CCS': saved(old)}, full=True)
    r.do('quiet 1')
    r.fill('new.bin', new)
    r.do('name GAME'), r.do('job 1'), r.do('name FRESH'), r.do('job 1'), r.do('state kept')
    r.do('name GAME'), r.do('job 2'), r.do('state load')
    r.go()
    got = [int(v[0]) for v in r.all('result')]
    r.right(f'results {got}', got == [FULL, FULL, 0])
    states = {n: bytes.fromhex(h) for n, h in r.all('state')}
    r.right('the game changed', states.get('kept') == new)
    r.right('the older game', states.get('load', b'')[0x100:] == old[0x100:] and r.on_card('GAME.CCS') == saved(old))
    r.right('a rest on the card', r.on_card('CARRIER.TMP') is None and r.on_card('FRESH.CCS') is None)
    return r.end()


def title():
    """The title at its rate, the options with real keys, and their file."""
    r = Run('title', seconds=110)
    r.do('job 5'), r.do('start 6'), r.do('wait 60')
    r.do('zero late'), r.do('zero pictures'), r.do('zero frames'), r.do('wait 200')
    r.do('var pictures'), r.do('var frames'), r.do('snap title')
    r.do('key o'), r.do('wait 10'), r.do('snap options'), r.do('key 3'), r.do('wait 10'), r.do('byte B748')
    r.do('key 0'), r.do('wait 10'), r.do('snap keys'), r.do('key n'), r.do('wait 10')
    for key in 'JLKIMBGHT':     # small letters: a capital comes with CAPS SHIFT
        r.do('key ' + key.lower()), r.do('wait 6')
    r.do('snap keys2'), r.do('wait 5'), r.do('byte B937'), r.do('key y'), r.do('wait 10'), r.do('byte B937')
    r.do('state typed'), r.do('key a'), r.do('wait 30'), r.do('var result'), r.do('var job')
    # Other values, then the file again.
    r.do('poke B748 00'), r.do('poke B710 ' + '00' * 18), r.do('job 5'), r.do('state read')
    # The tune comes by itself after four turns, and a key ends it.
    r.do('start 6'), r.do('wait 1400'), r.do('var title_tune'), r.do('snap loading'), r.do('key m'), r.do('wait 30')
    r.do('var title_tune'), r.do('snap after'), r.do('leave')
    r.go()
    v = {}
    for name, n in r.all('var'):
        v.setdefault(name, []).append(int(n))
    b = [int(x[1], 16) for x in r.all('byte')]
    r.right(f'pictures {v.get("pictures")} in {v.get("frames")} frames', v.get('pictures', [0])[0] >= v.get('frames', [999])[0] - 2)
    r.right(f'device and steps {b}', b == [2, 1, 0])
    states = {n: bytes.fromhex(h) for n, h in r.all('state')}
    rows = {'J': (0xBF, 8), 'L': (0xBF, 2), 'K': (0xBF, 4), 'I': (0xDF, 4), 'M': (0x7F, 4), 'B': (0x7F, 16), 'G': (0xFD, 16),
            'H': (0xBF, 16), 'T': (0xFB, 16)}
    want = bytes(x for k in 'JLKIMBGHT' for x in rows[k])
    r.right('the keys in the state', states.get('typed', b'')[16:34] == want)
    r.right('the options from the file', states.get('read', b'')[16:34] == want and states['read'][0x48] == 2)
    r.right(f'the action game does not start: {v.get("result")}', v.get('result', [0])[0] & 255 == 4)
    r.right(f'the tune {v.get("title_tune")}', [x & 255 for x in v.get('title_tune', [])] == [1, 0])
    config = r.on_card('CARRIER.CFG')
    r.right('CARRIER.CFG', config == checked(b'CCO1\2' + want + b'JLKIMBGHT'))
    return r.end()


def pages():
    """Save, load and delete with real keys, and the click."""
    r = Run('pages', {n + '.CCS': saved(state()) for n in ('ALPHA', 'BRAVO')}, seconds=110)
    enter = '{ENTER}'
    r.do('job 5'), r.do('poke B755 00'), r.do('poke B954 00'), r.do('poke B990 00'), r.do('start 7'), r.do('wait 10')
    r.do('key {DELETE}'), r.do('wait 8'), r.do('key 2'), r.do('wait 8'), r.do('snap save'), r.do('key ' + enter), r.do('wait 60')
    r.do('byte B954'), r.do('state saved'), r.do('snap saved')
    # The load page: a click on BRAVO, and one more.
    r.do('poke B755 01'), r.do('poke B954 00'), r.do('wait 60'), r.do('snap load')
    r.do('leave'), r.do('games'), r.do('start 7'), r.do('wait 10')
    # The delete page: down, down, then Z.
    r.do('poke B764 00'), r.do('poke B755 03'), r.do('wait 10')
    r.do('key 6'), r.do('wait 8'), r.do('key 6'), r.do('wait 8'), r.do('snap delete'), r.do('key z'), r.do('wait 60')
    r.do('snap deleted'), r.do('leave'), r.do('games')
    r.go()
    states = {n: bytes.fromhex(h) for n, h in r.all('state')}
    s = states.get('saved', bytes(0x900))
    r.right('the step after a save', [x[1] for x in r.all('byte')] == ['04'])
    r.right('the message', s[0x211] | s[0x212] << 8 == 0xDD70)
    r.right(f'the lists {r.all("games")}', r.all('games') == [['ALPHA', 'BRAVO', 'GAME2'], ['ALPHA', 'GAME2']])
    got = r.on_card('GAME2.CCS')
    r.right('GAME2.CCS', got is not None and len(got) == 2054 and got == checked(got[:-2]) and got[4 + 0x154] == 3)
    r.right('BRAVO.CCS is still there', r.on_card('BRAVO.CCS') is None)
    return r.end()


if __name__ == '__main__':
    names = [a for a in sys.argv[1:] if a != '-v']
    if len(names) == 1:
        sys.exit(globals()[names[0]]())
    runs = [subprocess.Popen([sys.executable, '-B', __file__, n, *(['-v'] if '-v' in sys.argv else [])])
            for n in names or ('files', 'full', 'title', 'pages')]
    sys.exit(max(p.wait() for p in runs))
