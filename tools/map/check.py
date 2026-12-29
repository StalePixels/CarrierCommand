#!/usr/bin/env python3
"""Decodes every item of map.json from the player's file, with the constants of map.json only.

    tools/map/check.py [--no-tune]

It writes to build/map/out/: pictures as PNG, texts.txt, tables.txt, models.json
and tune.wav. It stops when an item is outside the file, when two items have the
same byte, when a pointer leads to no item, and when a stream does not end where
the next item starts. Then it lists the bytes of the file that are in no item.
Needs Pillow.
"""
import json
import math
import os
import struct
import sys
import wave
import zlib

from PIL import Image, ImageDraw

sys.dont_write_bytecode = True
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import memory  # noqa: E402

OUT = os.path.join(memory.ROOT, 'build', 'map', 'out')
FILE = memory.image()
BANKS, SOURCE = memory.load(FILE)
ITEMS = memory.MAP['items']
BY_ID = {item['id']: item for item in ITEMS}
TEXTS, TABLES, SHEETS, MODELS = [], [], {}, {}


def stop(item, why):
    raise SystemExit(f'{item["id"]}: {why}')


def number(text):
    return int(text, 16)


def signed(b):
    return b - 256 if b > 127 else b


def word(b, at):
    return b[at] | b[at + 1] << 8


def bank_of(address, bank):
    """0x4000 to 0x7FFF is bank 5 and 0x8000 to 0xBFFF is bank 2, whatever is paged in."""
    return {1: 5, 2: 2}.get(address >> 14, bank)


def peek(address, bank):
    return BANKS[bank_of(address, bank)][address & 16383]


def peek_word(address, bank):
    return peek(address, bank) | peek(address + 1, bank) << 8


def size(item):
    return sum(p['length'] for p in item['pieces'])


def content(item):
    return b''.join(FILE[p['offset']:p['offset'] + p['length']] for p in item['pieces'])


# Where a pointer can lead: the start of an item, of one of its texts, or of a list in it.
STARTS = {}
for item in ITEMS:
    if 'bank' in item:
        inner = [entry[1] for entry in item.get('entries', []) if item['decoder'] != 'block']
        for a in [item['address'], item.get('volumes')] + item.get('also', []) + inner:
            if a:
                STARTS[item['bank'], number(a)] = item


def target(item, address, bank):
    """The item that starts at an address."""
    found = STARTS.get((bank_of(address, bank), address))
    if not found:
        stop(item, f'the pointer 0x{address:04X} leads to no item')
    return found


def ends(item, at, length):
    if at != length:
        stop(item, f'ends at byte {at} and not at {length}')


# ---- the file

def places():
    owner = [None] * len(FILE)
    for item in ITEMS:
        for p in item['pieces']:
            if p['length'] < 1 or p['offset'] < 0 or p['offset'] + p['length'] > len(FILE):
                stop(item, 'is outside the file')
            for at in range(p['offset'], p['offset'] + p['length']):
                if owner[at]:
                    stop(item, f'has byte {at} together with {owner[at]}')
                owner[at] = item['id']
    return owner


def disk_info(item, b):
    for track in range(item['tracks']):
        if b[0x34 + track] * 256 != 4864:
            stop(item, f'track {track} has another size')


def track_headers(item, b):
    for track, p in enumerate(item['pieces']):
        head = FILE[p['offset']:p['offset'] + 256]
        ids = sorted(head[26 + 8 * n] for n in range(item['sectors']))
        if head[16] != track or head[21] != item['sectors'] or ids != list(range(1, 10)):
            stop(item, f'track {track} is not as the map says')


def directory(item, b):
    for n in range(item['count']):
        e = b[32 * n:32 * n + 32]
        name = bytes(c & 127 for c in e[1:12]).decode()
        TEXTS.append((item, name.split()[0], f'{e[15] * 128} bytes, block {e[16]}'))


def plus3dos(item, b):
    if b[:8] != b'PLUS3DOS' or sum(b[:127]) & 255 != b[127]:
        stop(item, 'has a wrong check byte')


def basic(item, b):
    at = 0
    while at < len(b):
        at += 4 + word(b, at + 2)
    ends(item, at, len(b))


def runs(item, b):
    """What the second loader reads must be where the items are."""
    for n in range(item['count']):
        address, first, count = word(b, 4 * n), b[4 * n + 2], b[4 * n + 3]
        bank = bank_of(address, 7 - n)
        if count and bank != 7 - n:
            stop(item, f'run {n} goes to another bank')
        for s in range(count):
            track, sector = divmod(first + s, 9)
            head = 256 + 4864 * track
            ids = [FILE[head + 26 + 8 * k] for k in range(9)]
            place = head + 256 + 512 * ids.index(sector + 1)
            at = (address & 16383) + 512 * s
            if SOURCE[bank][at:at + 512] != list(range(place, place + 512)):
                stop(item, f'sector {first + s} is not at bank {bank} 0x{at:04X}')
        TABLES.append((item, n, [bank, f'0x{address:04X}', first, count]))


def raw(item, b):
    pass


def fill(item, b):
    value = item.get('value')
    if len(set(b)) != 1 and value is not None or value is not None and b[0] != value:
        stop(item, 'has other bytes')


# ---- tables

def numbers(item, b):
    form, n, columns = item['form'], item['count'], item['columns']
    code = {'u8': 'B', 's8': 'b', 'u16': 'H', 's16': 'h'}[form]
    ends(item, struct.calcsize(code) * n * columns, len(b))
    values = struct.unpack('<%d%s' % (n * columns, code), b)
    for i in range(n):
        TABLES.append((item, i, values[i * columns:(i + 1) * columns]))


def split_words(item, b):
    n = item['count']
    ends(item, 2 * n, len(b))
    for i in range(n):
        v = b[i] | b[n + i] << 8
        TABLES.append((item, i, [v - 65536 if v > 32767 else v]))


def pointers(item, b):
    ends(item, 2 * item['count'], len(b))
    inside = item.get('inside')
    for i in range(item['count']):
        a = word(b, 2 * i)
        if a in (0, 0xFFFF) and item['id'].startswith('tune/') and i == 0:
            continue
        if inside:
            into = BY_ID[inside]
            if not 0 <= a - number(into['address']) < size(into):
                stop(item, f'the pointer 0x{a:04X} is not in {inside}')
            name = inside
        else:
            name = None
            if item['id'] == 'stores/on_board' or item['to_bank'] != bank_of(a, item['to_bank']) and a < 0xC000:
                found = STARTS.get((bank_of(a, 5), a)) or owner_at(a, item['to_bank'])
            else:
                found = STARTS.get((bank_of(a, item['to_bank']), a)) or code_at(a, item['to_bank'])
            if not found:
                stop(item, f'the pointer 0x{a:04X} leads to no item')
            name = found['id']
        TABLES.append((item, i, [f'0x{a:04X}', name]))


OWNER = {}
for item in ITEMS:
    if 'bank' in item:
        for at in range(size(item)):
            OWNER[item['bank'], number(item['address']) + at] = item


def owner_at(address, bank):
    return OWNER.get((bank_of(address, bank), address))


def code_at(address, bank):
    """Code can be entered in the middle of an item."""
    found = owner_at(address, bank)
    return found if found and found['kind'] == 'code' else None


def pictures(item, b):
    at = 1
    if b[0] != item['count']:
        stop(item, 'has another count')
    for i in range(b[0]):
        x, y, columns, rows, address = *b[at:at + 4], word(b, at + 4)
        name = None
        if not rows & 128:
            found = target(item, address, item['bank']) if address != 0x7900 else None
            name = found['id'] if found else 'blank'
            if found and (found['columns'], found['rows']) != (columns, rows):
                stop(item, f'{name} has another size')
        TABLES.append((item, i, [x, 128 + y, columns, rows & 127, name]))
        at += 6
    if item.get('clicks'):
        if item['count'] and word(b, at) != number(item['clicks']):
            stop(item, 'has another click list')
        if item['count']:
            target(item, word(b, at), item['bank'])
        at += 2
    ends(item, at, len(b))


def clicks(item, b):
    at = 1
    for i in range(b[0]):
        cells = b[at + 2:at + 2 + b[at + 1]]
        TABLES.append((item, b[at], ['%d,%d' % (c & 31, 16 + (c >> 5)) for c in cells]))
        at += 2 + b[at + 1]
    ends(item, at, len(b))


def lines(item, b, down):
    im = Image.new('RGB', (256, 192), 'white')
    draw = ImageDraw.Draw(im)
    at = 1
    for _ in range(b[0]):
        x, y, ink = b[at], b[at + 1], 'black'
        at += 2
        if y == 255:
            y, ink = b[at], 'red'
            at += 1
        n = (b[at] or 256) - 1
        at += 1
        draw.line((x, y, x, y + n) if down else (x, y, x + n, y), fill=ink)
    ends(item, at, len(b))
    picture('panel', item['id'], im)


def lines_across(item, b):
    lines(item, b, False)


def lines_down(item, b):
    lines(item, b, True)


def cell_groups(item, b):
    at = 0
    first = number(item['address'])
    starts = {first, *(number(a) for a in item['also'])}
    for i in range(item['count']):
        if first + at not in starts:
            stop(item, f'group {i} starts at another place')
        cells = [word(b, at + 1 + 2 * k) - 0x6900 for k in range(b[at])]
        if any(not 0 <= c < 288 for c in cells):
            stop(item, f'group {i} has a cell outside the window')
        TABLES.append((item, i, ['%d,%d' % (c % 24, c // 24) for c in cells]))
        at += 1 + 2 * b[at]
    ends(item, at, len(b))


def place(b, at):
    v = b[at] | b[at + 1] << 8 | b[at + 2] << 16
    return v - (1 << 24) if v >> 23 else v


def objects(item, b):
    for i in range(len(b) // item.get('stride', len(b))):
        r = b[32 * i:32 * i + 32]
        if r[0] & 1:
            TABLES.append((item, i, ['type', r[13], 'x', place(r, 1), 'height', word(r, 4), 'y', place(r, 6), 'heading', word(r, 10)]))


def islands(item, b):
    nibble = lambda v: v - 16 if v > 7 else v
    for i in range(item['count']):
        r = b[8 * i:8 * i + 8]
        links = [nibble(v) for k in (6, 7) for v in (r[k] & 15, r[k] >> 4)]
        TABLES.append((item, i, ['x', signed(r[0]), 'y', signed(r[1]), 'flags', '%02X' % r[2], 'parts', r[3:6].hex(' '), 'links', *links]))
        if any(v and not 0 <= i + v < 32 for v in links):
            stop(item, f'island {i} has a link to no island')


# ---- texts

def string(address, bank, depth=0):
    """(text, address after its end mark)"""
    if depth > 4:
        raise SystemExit(f'the text 0x{address:04X} calls itself')
    text = ''
    while True:
        c = peek(address, bank)
        address += 1
        if not c:
            return text, address
        if c >= 0xE0:
            text += name(c - 0xE0)
        elif c >= 0x80:
            entry = BY_ID['text/words']['entries'][c - 0x7F]
            text += string(number(entry[1]), 4, depth + 1)[0]
        else:
            text += chr(c) if c >= 32 else f'<{c}>'


def name(n):
    at, text = number(BY_ID['text/island_names']['entries'][n][1]), ''
    while True:
        c = peek(at, 5)
        text += chr(c & 127)
        at += 1
        if c & 128:
            return text


def span(item):
    first = number(item['address'])
    return first, first + size(item)


def strings(item, b):
    at, end = span(item)
    for entry in item['entries']:
        if number(entry[1]) != at:
            stop(item, f'{entry[0]} is at 0x{at:04X}')
        text, at = string(at, item['bank'])
        TEXTS.append((item, entry[0], text))
    ends(item, at, end)


def block(item, b):
    at, end = span(item)
    if b[0] != item['count']:
        stop(item, 'has another count')
    at += 1
    for i, entry in enumerate(item['entries']):
        if [number(a) for a in entry[:2]] != [at, at + 2]:
            stop(item, f'line {i} is at 0x{at:04X}')
        if item['places'] == 'display':
            where = peek(at, item['bank']), peek(at + 1, item['bank'])
        else:
            row, column = divmod(peek_word(at, item['bank']) - 0x6000, 24)
            where = 8 * column + 1, row
        text, at = string(at + 2, item['bank'])
        TEXTS.append((item, f'{i} at {where}', text))
    ends(item, at, end)


def load_texts(item, b):
    at, end = span(item)
    for entry in item['entries']:
        if number(entry[1]) != at:
            stop(item, f'{entry[0]} is at 0x{at:04X}')
        text, at = string(at, item['bank'])
        count = peek(at, item['bank'])
        at += 1
        TEXTS.append((item, entry[0], text))
        for i in range(count):
            text, at = string(at, item['bank'])
            TEXTS.append((item, f'{entry[0]} line {i}', text))
    ends(item, at, end)


def letters(item, b):
    TEXTS.append((item, '', b.replace(b'\0', b'').decode('ascii')))


def names(item, b):
    at, end = span(item)
    for i, entry in enumerate(item['entries']):
        if number(entry[1]) != at:
            stop(item, f'{entry[0]} is at 0x{at:04X}')
        text = name(i)
        TEXTS.append((item, entry[0], text))
        at += len(text)
    ends(item, at, end)


def name_index(item, b):
    entries = BY_ID[item['to']]['entries']
    for i in range(item['count']):
        if number(item['page']) + b[i] != number(entries[i][1]):
            stop(item, f'name {i} is at another place')


# ---- pictures

def picture(sheet, title, image):
    SHEETS.setdefault(sheet, []).append((title, image))


def bits(rows, width):
    im = Image.new('1', (width, len(rows)), 1)
    for y, row in enumerate(rows):
        for x in range(width):
            if row >> (width - 1 - x) & 1:
                im.putpixel((x, y), 0)
    return im


def cells(item, b):
    w, h = item['columns'], item['rows']
    ends(item, 8 * w * h, len(b))
    rows = [int.from_bytes(bytes(b[8 * (w * (y >> 3) + x) + (y & 7)] for x in range(w)), 'big') for y in range(8 * h)]
    picture('icons', item['id'], bits(rows, 8 * w))


def rows(item, b):
    skip, w, h = item.get('skip', 0), item['width_bytes'], item['height']
    ends(item, skip + w * h, len(b))
    if skip and b[2] != h:
        stop(item, 'has another height')
    picture('icons', item['id'], bits([int.from_bytes(b[skip + w * y:skip + w * y + w], 'big') for y in range(h)], 8 * w))


def glyphs(item, b):
    h, step, w = item['height'], item['stride'], item['width']
    ends(item, step * item['count'], len(b))
    for i in range(item['count']):
        picture('fonts', f'{item["id"]} {i}', bits([v >> (8 - w) for v in b[step * i:step * i + h]], w))


def nibble_glyphs(item, b):
    h = item['height']
    ends(item, h * item['count'] // 2, len(b))
    for i in range(item['count']):
        picture('fonts', f'{item["id"]} {i}', bits([v & 15 if i & 1 else v >> 4 for v in b[h * (i >> 1):h * (i >> 1) + h]], 4))


def masked_rows(item, b):
    ends(item, 2 * item['height'], len(b))
    picture('icons', item['id'] + ' mask', bits(b[::2], 8))
    picture('icons', item['id'], bits(b[1::2], 8))


def screen(item, b):
    ends(item, 6912, len(b))
    im = Image.new('RGB', (256, 192))
    for y in range(192):
        line = (y & 192) << 5 | (y & 7) << 8 | (y & 56) << 2
        for x in range(256):
            a = b[6144 + (y >> 3) * 32 + (x >> 3)]
            c = a if b[line + (x >> 3)] << (x & 7) & 128 else a >> 3
            on = 255 if a & 64 else 205
            im.putpixel((x, y), tuple(on if c >> k & 1 else 0 for k in (1, 2, 0)))
    im.save(os.path.join(OUT, 'loading.png'))


def strokes(item, b):
    """count, then dx, dy for a line or dx, 0x80, dy for a move. A list can start inside a longer one."""
    first = number(item['address'])
    for start in [first] + [number(a) for a in item.get('also', [])]:
        at, x, y, segments = start - first + 1, 0, 0, []
        for _ in range(b[at - 1]):
            dx, up = signed(b[at]), b[at + 1] == 0x80
            at += up
            dy = signed(b[at + 1])
            at += 2
            if not up:
                segments.append((x, y, x + dx, y + dy))
            x, y = x + dx, y + dy
        ends(item, at, len(b))
        left = min(min(s[0], s[2]) for s in segments)
        top = min(min(s[1], s[3]) for s in segments)
        im = Image.new('1', (max(max(s[0], s[2]) for s in segments) - left + 1, max(max(s[1], s[3]) for s in segments) - top + 1), 1)
        for x0, y0, x1, y1 in segments:
            ImageDraw.Draw(im).line((x0 - left, y0 - top, x1 - left, y1 - top), fill=0)
        picture('drawings', f'{item["id"]} {start:04X}', im)


# ---- models: x to the right, y down, z forward

def program(item, address, p):
    """Runs a point program on the points p. Returns the address after it."""
    count, at, now = peek(address, item['bank']), address + 1, None
    for _ in range(count):
        op = peek(at, item['bank'])
        at, n = at + 1, op & 63
        if op < 0x40 or op >= 0x80:
            if n not in p:
                stop(item, f'uses point {n} before it is there')
            if op < 0x40:
                now = p[n]
            elif op < 0xC0:
                now = tuple((a + b) / 2 for a, b in zip(now, p[n]))
            else:
                now = tuple(a + b for a, b in zip(now, p[n]))
        else:
            p[n] = now
    return at


SIDE = 3968 * math.sqrt(.5)     # the plate of an island: its half diagonal is 3968
PLATE = {38: (SIDE, 0, SIDE), 39: (SIDE, 0, -SIDE), 40: (-SIDE, 0, -SIDE), 41: (-SIDE, 0, SIDE)}


def base(up, plan):
    p = {k: tuple(c / 2 ** plan for c in v) for k, v in PLATE.items()}
    p[37] = (0, -960 / 2 ** up, 0)
    return p


def hull():
    a = math.pi / 8             # half diagonal 832, 22.5 degrees from the keel, 48 up and down
    r, f = 832 * math.sin(a), 832 * math.cos(a)
    corners = ((r, f), (r, -f), (-r, -f), (-r, f))
    return {34 + i: (*(x,), 48 if i < 4 else -48, z) for i, (x, z) in enumerate(corners * 2)}


POINTS = {}


def points(item, b):
    first, end = span(item)
    kind = item['id']
    p = {'island/runway_points': lambda: {**PLATE, 37: (0, 0, 0)}, 'mountain/points': lambda: base(0, 0),
         'centre/points': lambda: base(3, 4), 'carrier/tower_base_points': hull, 'carrier/hull_points': hull,
         'carrier/tower_points': lambda: {34 + i: POINTS['carrier/tower_base_points'][29 + i] for i in range(5)}}[kind]()
    ends(item, program(item, first, p), end)
    low, high = item['makes']
    if any(n not in p for n in range(low, high + 1)):
        stop(item, 'does not make all its points')
    POINTS[kind] = p


def corners(item, values, step, shift):
    first = item['first_point']
    out = []
    for v in values:
        n, rest = divmod(v - 6 * first, step)
        if rest or not 0 <= n < item['points']:
            stop(item, f'{shift}: the corner {v} is no point')
        out.append(n)
    return tuple(out)


def faces(item, b, far):
    at, out, step = 0, [], 8 if far else 5
    if item['count_byte']:
        if b[0] != item['count']:
            stop(item, 'has another count')
        at = 1
    for i in range(item['count']):
        f = b[at:at + step]
        if far:
            out.append((f[3], corners(item, f[4:8], 4, i), corners(item, f[:3], 4, i)))
        else:
            out.append((f[4], corners(item, f[:4], 6, i), None))
        at += step
    ends(item, at, len(b))
    return out


def faces_near(item, b):
    MODELS[item['id']] = faces(item, b, False)


def faces_far(item, b):
    MODELS[item['id']] = faces(item, b, True)


def solid(title, p, first, count, group, frame=None):
    """Joins the two lists of faces, which must have the same faces."""
    near, far = MODELS[group + '_near'], MODELS[group + '_far']
    own = group.startswith('carrier/')
    for i, (a, c) in enumerate(zip(near, far)):
        if not own and a[0] != c[0] or not any(c[1] == a[1][k:] + a[1][:k] for k in range(4)):
            raise SystemExit(f'{group}: near and far differ at face {i}')
    listed = [[p[first + n] for n in range(count)], far, frame]
    MODELS[title] = {'points': listed[0], 'faces': far, 'frame': frame}
    return listed


def frame(item, b):
    ends(item, 2 * item['count'], len(b))
    pairs = [(b[2 * i], b[2 * i + 1]) for i in range(item['count'])]
    if any(max(q) >= item['points'] for q in pairs):
        stop(item, 'has a line to no point')
    MODELS[item['id']] = pairs


def building(item, b):
    first, end = span(item)
    p = base(item['up_shift'], item['plan_shift'])
    at = program(item, number(item['points_program']), p)
    if peek(at, item['bank']) != item['points']:
        stop(item, 'has another count of points')
    for i, key in enumerate(('progress', 'faces_near', 'faces_far')):
        a = peek_word(at + 1 + 2 * i, item['bank'])
        if a != number(item.get(key, '0')):
            stop(item, f'{key} is at another place')
        if a:
            target(item, a, item['bank'])
    at += 7
    if at != number(item['frame']):
        stop(item, 'has its frame at another place')
    ends(item, at + 2 * item['frame_count'], end)
    pairs = [(peek(at + 2 * i, item['bank']), peek(at + 2 * i + 1, item['bank'])) for i in range(item['frame_count'])]
    if any(max(q) >= item['points'] for q in pairs):
        stop(item, 'has a line to no point')
    MODELS[item['id']] = {'points': [p[14 + n] for n in range(item['points'])], 'frame': pairs}


def wire(item, b):
    r, angle, h = b[2], b[3], b[4]
    if (r, angle, h) != (item['radius'], item['angle'], item['half_length']):
        stop(item, 'has other sizes')
    a = angle * math.pi / 128
    c, s = r * math.cos(a), r * math.sin(a)
    routine = {'heading only': 0xF86A, 'full': 0xF212}[item['box']]
    if word(b, 0) != routine:
        stop(item, 'has another box')
    if item['box'] == 'heading only':
        p = {i: (x, h if i < 4 else -h, z) for i, (x, z) in enumerate(((c, s), (c, -s), (-c, -s), (-c, s)) * 2)}
    else:
        p = {i: (x, y, h if i < 4 else -h) for i, (x, y) in enumerate(((c, s), (-c, s), (-c, -s), (c, -s)) * 2)}
    first = number(item['address'])
    at = program(item, first + 5, p) - first
    count, edges, hidden = b[at:at + 3]
    at += 3
    if (count, edges) != (item['points'], item['edges']):
        stop(item, 'has other counts')
    lines = [(b[at + 2 * i] & 127, b[at + 2 * i + 1], i >= hidden and b[at + 2 * i] > 127) for i in range(edges)]
    at += 2 * edges
    if b[at] != item['faces']:
        stop(item, 'has another count of faces')
    at += 1
    shown = []
    for _ in range(item['faces']):
        n = b[at + 3]
        shown.append((tuple(v // 4 for v in b[at:at + 3]), [v // 2 for v in b[at + 4:at + 4 + n]]))
        at += 4 + n
    ends(item, at, len(b))
    if any(max(e[:2]) >= count for e in lines) or any(max(t) >= count or max(e) >= edges for t, e in shown):
        stop(item, 'has a line or a face to no point')
    MODELS[item['id']] = {'points': [p[i] for i in range(count)], 'edges': lines, 'edge_faces': shown}


def turned(p, yaw, tilt, away):
    x, y, z = p
    x, z = x * math.cos(yaw) - z * math.sin(yaw), z * math.cos(yaw) + x * math.sin(yaw)
    y, z = y * math.cos(tilt) - z * math.sin(tilt), z * math.cos(tilt) + y * math.sin(tilt)
    return x, y, z + away


def view(model, yaw=.6, tilt=.35, side=128, wires=False):
    middle = [(min(p[i] for p in model['points']) + max(p[i] for p in model['points'])) / 2 for i in range(3)]
    p = [tuple(a - m for a, m in zip(q, middle)) for q in model['points']]
    far = 5 * max(math.dist(q, (0, 0, 0)) for q in p)
    q = [(side * (.5 + 2.3 * x / z), side * (.5 + 2.3 * y / z)) for x, y, z in (turned(v, yaw, tilt, far) for v in p)]
    im = Image.new('1', (side, side), 1)
    draw = ImageDraw.Draw(im)

    def shows(a, b, c):
        return (q[b][0] - q[a][0]) * (q[c][1] - q[b][1]) - (q[c][0] - q[b][0]) * (q[b][1] - q[a][1]) >= 0

    if 'edges' in model:
        on = {i for i, e in enumerate(model['edges']) if e[2]}
        for test, edges in model['edge_faces']:
            on |= set(edges) if shows(*test) else set()
        for i in on:
            draw.line([q[n] for n in model['edges'][i][:2]], fill=0)
    elif wires or 'faces' not in model:
        for pair in model['frame']:
            draw.line([q[n] for n in pair], fill=0)
    else:
        patterns = content(BY_ID['view/patterns'])
        for number_, corner, test in model['faces']:
            if not shows(*test):
                continue
            mask = Image.new('1', im.size)
            ImageDraw.Draw(mask).polygon([q[n] for n in corner], fill=1)
            row = [patterns[2 * number_ + 1], patterns[2 * number_ + 1] ^ patterns[2 * number_]]
            for y in range(side):
                for x in range(side):
                    if mask.getpixel((x, y)):
                        im.putpixel((x, y), not row[y & 1] >> (7 - (x & 7)) & 1)
    return im


def solids():
    """The solid models, from the lists that belong together."""
    p = POINTS['island/runway_points']
    solid_ = {'mountain': ('mountain/points', 10, 8, 'mountain/faces'), 'centre': ('centre/points', 14, 13, 'centre/faces')}
    for title, (source, first, count, group) in solid_.items():
        solid(title, POINTS[source], first, count, group, MODELS.pop('centre/frame') if title == 'centre' else None)
    for title in ('factory', 'defence'):
        m = MODELS.pop(title + '/model')
        solid(title, dict(enumerate(m['points'])), 0, len(m['points']), title + '/faces', m['frame'])
    MODELS['resource'] = MODELS.pop('resource/model')
    for side in ('own', 'enemy'):
        patterns = content(BY_ID['carrier/patterns_' + side])
        for part, first, count, source, skip in (('hull', 10, 12, 'carrier/hull_points', 0), ('tower', 34, 8, 'carrier/tower_points', 8)):
            title = f'carrier {part} {side}'
            solid(title, POINTS[source], first, count, f'carrier/{part}_faces')
            MODELS[title]['faces'] = [(patterns[skip + i], *f[1:]) for i, f in enumerate(MODELS[title]['faces'])]
    plate = [PLATE[n] for n in range(38, 42)] + [p[n] for n in range(10, 17)]
    quads = ((5, (0, 1, 2, 3)), (4, (4, 5, 6, 7)), (4, (7, 8, 9, 10)))
    MODELS['island'] = {'points': plate, 'faces': [(n, c, c[:3]) for n, c in quads], 'frame': None}
    for key in [k for k in MODELS if '/faces_' in k or k.endswith(('_near', '_far'))]:
        del MODELS[key]
    for title, m in MODELS.items():
        for yaw in (.6, 2.5):
            picture('models', title, view(m, yaw))
        if m.get('frame') and 'faces' in m:
            picture('models', title + ' frame', view(m, wires=True))


# ---- the tune: three voices, in bank 4

def tune_byte(a):
    return peek(a, 4)


def tune_word(a):
    return peek_word(a, 4)


def order(item, b):
    at, patterns = 1, 0
    table = BY_ID['tune/patterns']
    while b[at] != 255:
        if b[at] == 0xC9:
            if not 0 < b[at + 1] < BY_ID['tune/instruments']['count']:
                stop(item, 'has no such instrument')
            at += 2
        if not 0 < b[at] < table['count']:
            stop(item, 'has no such pattern')
        at, patterns = at + 1, patterns + 1
    ends(item, at + 1, len(b))


def register_list(at):
    at += 2
    while tune_byte(at) != 255:
        at += 2
    return at + 1


def pattern_drums(item, b):
    first, end = span(item)
    at = first + 1
    while tune_byte(at + 1) != 255:
        target(item, tune_word(at), 4)
        at += 3
    if item.get('end') == 'next item':
        target(item, at, 4)
        at -= 2
    ends(item, at + 2, end)


def pattern_voice(item, b):
    size_of = {0xFE: 5, 0xFB: 4, 0xF9: 0, 0xF8: 0, 0xF7: 0, 0xF6: 2}
    at = 0
    while b[at] != 255:
        if b[at] == 0:
            if b[at + 1] not in size_of:
                stop(item, f'has no command {b[at + 1]:02X}')
            if b[at + 1] == 0xF6:
                target(item, word(b, at + 2), 4)
            at += 2 + size_of[b[at + 1]]
        else:
            at += 3 if b[at] == 254 else 4
    ends(item, at + 1 + item['spare'], len(b))


def registers(item, b):
    first, end = span(item)
    ends(item, register_list(first) + item.get('spare', 0), end)


def instrument(item, b):
    first, end = span(item)
    at = register_list(first)
    if at != number(item['volumes']):
        stop(item, 'has its volumes at another place')
    while tune_byte(at) != 255:
        at += 1
    ends(item, at + 1, end)


def volumes(item, b):
    ends(item, b.index(255) + 1, len(b))


class Tune:
    """One call of tick() for each tick of the player. ay has the registers."""
    ORDERS = ('tune/order_a', 'tune/order_b', 'tune/order_c')
    KEEP = (0x36, 0x2D, 0x1B)

    def __init__(self):
        self.start = [number(BY_ID[i]['address']) for i in self.ORDERS]
        self.patterns = number(BY_ID['tune/patterns']['address'])
        self.instruments = number(BY_ID['tune/instruments']['address'])
        self.ay, self.mixer = [0] * 14, 0x30
        self.at, self.pattern = list(self.start), [0, 0, 0]
        self.busy, self.left = [False] * 3, [0] * 3
        self.v = [None]
        for state in ('tune/state_b', 'tune/state_c'):      # vibrato and octave run go on from the file
            s = content(BY_ID[state])[19:]
            self.v.append({'list': 0, 'volume': 0, 'period': 0, 'slide': 0, 'step': 0, 'end': 0, 'vibrato': s[0],
                           'depth': word(s, 1), 'speed': s[3], 'speed_start': s[4], 'delay': s[5], 'delay_start': s[6], 'run': s[7]})

    def write(self, at, channel):
        self.mixer = self.mixer & self.KEEP[channel] | tune_byte(at + 1)
        self.ay[7] = self.mixer
        at += 2
        while tune_byte(at) != 255:
            self.ay[tune_byte(at)] = tune_byte(at + 1)
            at += 2
        return at + 1

    def drums(self):
        while True:
            if not self.busy[0]:
                self.at[0] += 1
                if tune_byte(self.at[0]) == 255:
                    self.at[0] = self.start[0]
                    continue
                self.pattern[0] = tune_word(self.patterns + 2 * tune_byte(self.at[0]))
                self.busy[0] = True
            if self.left[0]:
                self.left[0] -= 1
                return
            at = self.pattern[0] + 1
            if tune_byte(at + 1) == 255:
                self.busy[0] = False
                continue
            self.write(tune_word(at), 0)
            self.pattern[0], self.left[0] = at + 2, tune_byte(at + 2)
            return

    def voice(self, c):
        v = self.v[c]
        while True:
            if not self.busy[c]:
                self.at[c] += 1
                if tune_byte(self.at[c]) == 255:
                    self.at[c] = self.start[c] + 1
                if tune_byte(self.at[c]) == 0xC9:
                    v['list'] = v['volume'] = self.write(tune_word(self.instruments + 2 * tune_byte(self.at[c] + 1)), c)
                    self.at[c] += 2
                self.pattern[c] = tune_word(self.patterns + 2 * tune_byte(self.at[c]))
            if self.left[c]:
                self.left[c] -= 1
                self.effects(c, v)
            elif not self.note(c, v):
                continue
            if tune_byte(v['volume']) != 255:
                self.ay[8 + c] = tune_byte(v['volume'])
                v['volume'] += 1
            return

    def note(self, c, v):
        at = self.pattern[c]
        v['slide'] = 0
        if v['vibrato']:
            v['vibrato'], v['delay'] = 4, v['delay_start']
        if tune_byte(at) == 255:
            self.busy[c] = False
            return False
        if tune_byte(at) != 254:
            while tune_byte(at) == 0:
                command, at = tune_byte(at + 1), at + 2
                if command == 0xFE:
                    v['slide'], v['step'], v['end'] = tune_byte(at), tune_word(at + 1), tune_word(at + 3)
                    at += 5
                elif command == 0xFB:
                    v['vibrato'], v['depth'] = 4, tune_word(at)
                    v['speed'] = v['speed_start'] = tune_byte(at + 2)
                    v['delay'] = v['delay_start'] = tune_byte(at + 3)
                    at += 4
                elif command == 0xF6:
                    v['list'] = tune_word(at)
                    at += 2
                else:
                    v.update({0xF9: {'run': 4}, 0xF8: {'vibrato': 0}, 0xF7: {'run': 0}}[command])
            v['period'] = tune_word(at)
            self.ay[2 * c:2 * c + 2] = tune_byte(at), tune_byte(at + 1)
            at += 1
        self.left[c], self.pattern[c] = tune_byte(at + 1), at + 3
        v['volume'], self.busy[c] = v['list'], True
        return True

    def effects(self, c, v):
        changed = bool(v['slide'])
        if v['slide']:
            down = v['slide'] == 1
            if (v['period'] >= v['end']) if down else (v['period'] < v['end']):
                v['period'] = v['period'] + (-v['step'] if down else v['step']) & 65535
            else:
                v['slide'] = 0
        if v['run'] and not v['slide']:
            v['period'] = v['period'] >> 1 if v['run'] < 3 else v['period'] * 2 & 65535
            v['run'], changed = v['run'] % 4 + 1, True
        elif v['vibrato']:
            if v['delay']:
                v['delay'] -= 1
            else:
                v['speed'] -= 1
                if not v['speed']:
                    v['speed'] = v['speed_start']
                    v['period'] = v['period'] + (-v['depth'] if v['vibrato'] < 3 else v['depth']) & 65535
                    v['vibrato'], changed = v['vibrato'] % 4 + 1, True
        if changed:
            self.ay[2 * c:2 * c + 2] = v['period'] & 255, v['period'] >> 8

    def tick(self):
        self.drums()
        self.voice(1)
        self.voice(2)


def play(path, rate=22050, ticks=4607, seconds=34.8):
    """The tune as a WAV: three squares, one noise, volumes of the sound chip."""
    level = [0] + [int(10000 * 2 ** ((v - 15) / 2)) for v in range(1, 16)]
    tune, out = Tune(), bytearray()
    phase, noise, shift, n = [0.0] * 3, 0.0, 1, 0
    step = 1773400 / 16 / rate
    for tick in range(ticks):
        tune.tick()
        ay = tune.ay
        period = [max(1, ay[2 * c] | (ay[2 * c + 1] & 15) << 8) for c in range(3)]
        hiss = max(1, ay[6] & 31)
        off = [(ay[7] >> c & 1, ay[7] >> c + 3 & 1, level[ay[8 + c] & 15]) for c in range(3)]
        until = int((tick + 1) * seconds / ticks * rate)
        while n < until:
            noise += step / hiss
            while noise >= 1:
                noise -= 1
                shift = shift >> 1 | ((shift ^ shift >> 3) & 1) << 16
            total = 0
            for c in range(3):
                phase[c] = (phase[c] + step / period[c]) % 1
                tone, rush, volume = off[c]
                if (tone or phase[c] < .5) and (rush or shift & 1):
                    total += volume
            out += struct.pack('<h', total)
            n += 1
    with wave.open(path, 'wb') as f:
        f.setnchannels(1)
        f.setsampwidth(2)
        f.setframerate(rate)
        f.writeframes(bytes(out))


DECODERS = {f.__name__: f for f in (
    disk_info, track_headers, directory, plus3dos, basic, runs, raw, fill, numbers, split_words, pointers, pictures, clicks,
    lines_across, lines_down, cell_groups, objects, islands, strings, block, load_texts, letters, names, name_index, cells, rows,
    glyphs, nibble_glyphs, masked_rows, screen, strokes, points, faces_near, faces_far, frame, building, wire, order,
    pattern_drums, pattern_voice, registers, instrument, volumes)}
DECODERS['object'] = objects


def sheet(title, entries):
    """Pictures of like height in rows, each with its name."""
    scale, width = {'fonts': 4, 'panel': 1, 'drawings': 2, 'models': 1}.get(title, 2), 1280
    x = y = high = 0
    placed = []
    for text, im in entries:
        im = im.convert('RGB').resize((im.width * scale, im.height * scale), Image.NEAREST)
        w = max(im.width, 6 * len(text)) + 8
        if x and x + w > width:
            x, y, high = 0, y + high, 0
        placed.append((x, y, text, im))
        x, high = x + w, max(high, im.height + 20)
    out = Image.new('RGB', (width, y + high), (150, 170, 190))
    draw = ImageDraw.Draw(out)
    for x, y, text, im in placed:
        draw.text((x + 2, y), text, fill='black')
        out.paste(im, (x + 2, y + 13))
    out.save(os.path.join(OUT, title + '.png'))


def main():
    os.makedirs(OUT, exist_ok=True)
    known = memory.MAP['file']
    if (len(FILE), zlib.crc32(FILE)) != (known['size'], number(known['crc32'])):
        raise SystemExit('the file is another one')
    if len(BY_ID) != len(ITEMS):
        raise SystemExit('two items have the same id')
    owner = places()
    for item in ITEMS:
        if item['kind'] == 'code':
            continue
        DECODERS[item['decoder']](item, content(item))
    solids()
    for title, entries in SHEETS.items():
        sheet(title, entries)
    for title, lines_ in (('texts', TEXTS), ('tables', TABLES)):
        with open(os.path.join(OUT, title + '.txt'), 'w') as f:
            for item, key, value in lines_:
                value = value if isinstance(value, str) else ' '.join(map(str, value))
                f.write(f'{item["id"]} {key}: {value}\n')
    with open(os.path.join(OUT, 'models.json'), 'w') as f:
        json.dump(MODELS, f)
    if '--no-tune' not in sys.argv:
        play(os.path.join(OUT, 'tune.wav'))
    free = [at for at, who in enumerate(owner) if who is None]
    ranges = []
    for at in free:
        if ranges and ranges[-1][1] == at:
            ranges[-1][1] += 1
        else:
            ranges.append([at, at + 1])
    for a, b in ranges:
        print(f'in no item: {a} to {b - 1}')
    if ranges:
        raise SystemExit(1)
    print('every byte of the file is in one item, and every item decodes')


if __name__ == '__main__':
    main()
