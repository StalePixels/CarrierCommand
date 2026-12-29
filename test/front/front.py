"""The front against the original's own code: the state 0xB700 to 0xBFFF after the same calls. Then pictures.
usage: front.py LIBRARY FOLDER"""
import ctypes
import os
import random
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.join(ROOT, 'test', 'core'))
from machine import Machine  # noqa: E402

lib = ctypes.CDLL(sys.argv[1])
OUT = sys.argv[2]
FIRST, LENGTH = 0xB700, 0x900
TITLE = 90
mem = (ctypes.c_uint8 * 65536).in_dll(lib, 'mem')
banks = (ctypes.c_uint8 * 8192 * 128).in_dll(lib, 'host_banks')
pages = (ctypes.c_uint8 * 8192 * 96).in_dll(lib, 'host_picture')
for f in ('front_page', 'over_step', 'options_step', 'title_step', 'title_open', 'front_begin', 'front_click'):
    getattr(lib, f).restype = ctypes.c_size_t
lib.options_step.restype = ctypes.c_uint8
random.seed(4)
faults = []

m = Machine()
for bank, page in {0: 48, 2: 50, 3: 52, 4: 54, 5: 56, 6: 58, 7: 60}.items():
    for half in 0, 1:
        at = bank * 16384 + half * 8192
        banks[page + half][:] = m.ram[at:at + 8192]
START = m.bytes(FIRST, LENGTH)
STACK = 0x81F0
# The interrupt of the original would come between, so its EI is taken out where these calls have one.
m.poke(0xD1CB, 0, bank=4)
m.poke(0xE532, 0, bank=0)


def value(name, kind=ctypes.c_uint8):
    return kind.in_dll(lib, name)


def both(changes):
    """The start state with some bytes changed, in both programs."""
    state = bytearray(START)
    for at, v in changes.items():
        state[at - FIRST] = v
    mem[FIRST:FIRST + LENGTH] = bytes(state)
    m.poke(FIRST, *state)


def original(bank, at):
    m.value('p7ffd', ctypes.c_uint8).value = 0x10 | bank
    m.lib.repage()
    m.poke(0xB8F1, 0x10 | bank)
    mem[0xB8F1] = 0x10 | bank
    m.reg('sp', STACK)
    m.reg('iff', 0)
    m.call(at)


def differences(skip=()):
    a, b = m.bytes(FIRST, LENGTH), bytes(mem[FIRST:FIRST + LENGTH])
    return [f'{FIRST + i:04X} {a[i]:02X} {b[i]:02X}' for i in range(LENGTH) if a[i] != b[i] and FIRST + i not in skip]


def check(what, bad):
    if bad:
        faults.append(what)
        if len(faults) < 12:
            print(f'{what}: {bad[:8]} (address, original, ours)')


# --- options and keys: long walks with random keys, and the state after each call

KEYS = [0, 1, 2, 3, 4] + list(b'ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789')
calls = 0
for walk in range(60):
    both({0xB748: random.randrange(5), 0xB937: 0})
    letters = m.bytes(0xAD6B, 10)
    lib.options_read()
    m.poke(0xE244, 10, bank=4)
    for _ in range(80):
        step = mem[0xB937]
        key = random.choice(KEYS if step == 2 or random.random() < .2 else list(b'012345NNNY'))
        if step != 2 and key in b'SA':
            continue
        place = random.randrange(65536)
        flags = random.choice((0, 1, 1, 1, 2, 3))
        for at, v in (0xB950, flags), (0xB951, key), (0xB952, place & 255), (0xB953, place >> 8):
            m.poke(at, v)
            mem[at] = v
        original(4, 0xD110)
        got = lib.options_step()
        calls += 1
        check(f'options, walk {walk}, step {step}, key {key}', differences())
        ours = bytes(lib.letters_get(i) for i in range(9))
        if ours != m.bytes(0xAD6B, 9):
            check(f'letters, walk {walk}', [ours, m.bytes(0xAD6B, 9)])
        if got:
            check(f'options start a game, walk {walk}, key {key}', [got])
    m.poke(0xAD6B, *letters)
for key, wanted in (ord('S'), 5), (ord('A'), 4):
    for step in 0, 1:
        both({0xB937: step, 0xB951: key})
        if lib.options_step() != (0 if step else wanted):
            faults.append(f'start by key {key} at step {step}')
print('options:', calls, 'calls')

# --- save and load pages: the name

calls = 0
for n in range(1500):
    length = random.randrange(9)
    name = bytes(random.choice(b'ABZ09 G' if random.random() < .7 else b'ABCXYZ') for _ in range(length))
    step = random.choice((0, 1, 1, 4))
    changes = {0xB755: n & 1, 0xB954: step, 0xB93C: random.randrange(256), 0xB950: random.randrange(4),
               0xB990: random.random() < .1, 0xBB3A: length, 0xB9E1: 0xD7 + length, 0xB9E2: 0xB9, 0xB951: 65}
    changes.update({0xB9D7 + i: c for i, c in enumerate(name)})
    changes.update({0xB73B + i: random.randrange(256) for i in range(8)})
    both(changes)
    original(0, 0xE4F0)
    lib.front_page()
    # Where the original waits for the disk, ours goes on to the work.
    if step == 1 and m.peek(0xB954) == 2:
        check(f'name {name}', [] if mem[0xB954] == 3 else ['step'])
        mem[0xB954] = 2
    check(f'page {n & 1}, step {step}, name {name}', differences())
    calls += 1

# --- the results of the work, by the messages of the original

for page, result, said in ((0, 0, 0xDD70), (1, 0, 0xDD66), (0, 1, 0xDDC4), (1, 1, 0xDDC4), (0, 2, 0xDD9A), (0, 3, 0xDD79), (1, 3, 0xDD79)):
    both({0xB755: page, 0xB954: 3, **{0xB73B + i: c for i, c in enumerate(b'GAME1\0\0\0')}})
    value('card_result').value = result
    lib.front_page()
    name = bytes((ctypes.c_char * 9).in_dll(lib, 'card_name')).split(b'\0')[0]
    if (mem[0xB911] | mem[0xB912] << 8, mem[0xB954], name) != (said, 4, b'GAME1'):
        faults.append(f'work of page {page}, result {result}')
value('card_result').value = 0
print('names:', calls, 'pages')

# --- surrender, and the end of a game

for n in range(200):
    both({0xB755: 2, 0xB951: random.choice(b'SSAZ\0'), 0xB93E: n & 1, 0xB936: random.randrange(2), 0xB990: random.random() < .1})
    original(3, 0xD8A5)
    lib.front_page()
    check(f'surrender {n}', differences())

both({0xB7C6: 30, 0xB990: 1, 0xB755: 5})
for n in range(30):
    original(0, 0x881C)
    ended = lib.over_step()
    check(f'over, pass {n}', differences() + (['title'] if ended else []))
m.reg('pc', 0x881C)
m.reg('sp', STACK)
m.run(0x8890)
ended = lib.over_step()
check('over, the end', differences() + ([] if ended == 1 else ['no title']))

# --- the title: what it leaves in the state. The rest of its bytes are from the view and the sound.

m = Machine()
if not m.run(0xC008):
    faults.append('the original does not start')
m.poke(0xC0FB, 0xC9, bank=7)            # past the question about the manual
m.reg('pc', 0xC0FB)
m.reg('f', 0)
m.frames(150)
m.run(0x8944)
for at, v in {0xB950: 3, 0xB951: 83, 0xB90B: 9, 0xB990: 1, 0xB936: 1}.items():
    m.poke(at, v)
mem[FIRST:FIRST + LENGTH] = m.bytes(FIRST, LENGTH)
m.reg('pc', 0x888E)
if not m.run(0x8944):
    faults.append('the original has no title')
lib.title_open()
# Its ticks, the paged bank and the silence of its sound engine.
TICKING = {0xB93B, 0xB93C, 0xB7C6, 0xB8F1, 0xB9F8}
check('title', differences(TICKING))

# --- the keys of the lists

games = (ctypes.c_char * 9 * 72).in_dll(lib, 'games_body')
NAMES = sorted([b'GAME1', b'GAME2', b'ALPHA', b'OMEGA', b'ISLANDS7', b'X', b'TANGO', b'CARRIER', b'MANTA', b'WALRUS', b'DOCK']
               + [b'SLOT%02d' % i for i in range(19)])
for i, name in enumerate(NAMES):
    games[i].value = name
value('games_count').value = len(NAMES)


def typed():
    return bytes(mem[0xB9D7:0xB9D7 + mem[0xBB3A]])


def press(key):
    mem[0xB950], mem[0xB951] = 1, ord(key)
    lib.front_page()


def click(x, y):
    mem[0xB731], mem[0xB732] = x, y
    lib.front_click()


both({0xB755: 1, 0xB954: 0, 0xBB3A: 0, 0xB9E1: 0xD7})
want = 0
press('6')
for key, step in ('6', 1), ('6', 1), ('8', 8), ('7', -1), ('5', -8), ('5', 0), ('8', 8), ('8', 8), ('8', 8), ('6', 1):
    press(key)
    want += step
    if typed() != NAMES[want]:
        faults.append(f'cursor {key}: {typed()}, not {NAMES[want]}')
press('8')
if typed() != NAMES[want]:
    faults.append('the cursor leaves the list')
click(205, 107)
click(101, 41 + 16)
if typed() != NAMES[10] or mem[0xB954]:
    faults.append(f'click: {typed()}')
click(101, 41 + 16)
if mem[0xB954] != 1:
    faults.append('the second click is not ENTER')
both({0xB755: 3, 0xB764: 0, 0xB950: 1, 0xB951: ord('Z')})
calls = value('card_calls')
before = calls.value
lib.front_page()
press('Z')
if calls.value != before:
    faults.append('Z deletes with no choice')
mem[0xB950], mem[0xB951] = 1, ord('Z')
click(45, 41)
lib.front_page()
if calls.value != before:
    faults.append('a Z from before the choice deletes')
press('Z')
if calls.value != before + 1 or bytes((ctypes.c_char * 9).in_dll(lib, 'card_name')).split(b'\0')[0] != NAMES[0]:
    faults.append('Z does not delete')

# --- pictures

from PIL import Image  # noqa: E402

scene = Image.open(os.path.join(ROOT, 'art', 'title', 'scene.png'))
colours = scene.getpalette()
FACE = (0xFF, 0xDF, 0xBF, 0x9F, 0x7B, 0x57, 0x9B, 0xD6, 0xF5, 0xF0, 0xCC)
for i, c in enumerate(FACE):
    colours[3 * (120 + i):3 * (121 + i)] = [(c >> 5) * 255 // 7, (c >> 2 & 7) * 255 // 7, (c & 3) * 255 // 3]


def save(name, page):
    im = Image.frombytes('P', (256, 192), b''.join(bytes(pages[page + i]) for i in range(6)))
    im.putpalette(colours)
    im = im.convert('RGB')
    im.resize((768, 576), 0).save(os.path.join(OUT, name + '.png'))


def scene_load():
    raw = scene.tobytes()
    for i in range(6):
        pages[TITLE + i][:] = raw[8192 * i:8192 * i + 8192]


both({})
lib.options_read()
scene_load()
lib.host_picture_set(32)
lib.title_open()
value('title_ticks').value = 1
lib.title_step()
save('title', 32)
mem[0xB951] = ord('O')
lib.title_step()
lib.title_step()
save('options', 32)
mem[0xB951] = ord('0')
lib.title_step()
lib.title_step()
save('keys', 32)
mem[0xB951] = ord('N')
lib.title_step()
lib.title_step()
save('define', 32)
for name, changes in (('save', {0xB755: 0}), ('load', {0xB755: 1}), ('surrender', {0xB755: 2}), ('delete', {0xB755: 3})):
    both({0xB954: 0, 0xB764: 0, 0xB93C: 16, **changes})
    lib.front_page()
    if name == 'delete':
        click(101, 41)
        lib.front_page()
    save(name, 32)

print('front:', f'{len(faults)} faults: {faults[:6]}' if faults else 'the same as the original')
sys.exit(bool(faults))
