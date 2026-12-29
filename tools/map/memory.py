"""The memory of the original when its program starts at 0x84D0, with the file offset of each byte.

map.json has the place of every byte in the file as a constant."""
import json
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
BANK = 16384

with open(os.path.join(HERE, 'map.json')) as f:
    MAP = json.load(f)
START = int(MAP['start'], 16)


def image():
    """The bytes of the player's file."""
    with open(os.path.join(ROOT, 'original', MAP['file']['name']), 'rb') as f:
        return f.read()


def load(data=None):
    """({bank: bytearray}, {bank: list of file offsets, or None for a byte that is not loaded})"""
    data = data or image()
    banks = {n: bytearray(BANK) for n in range(8)}
    source = {n: [None] * BANK for n in range(8)}
    for item in MAP['items']:
        if 'bank' not in item:
            continue
        bank, at = item['bank'], int(item['address'], 16) & BANK - 1
        for piece in item['pieces']:
            place, length = piece['offset'], piece['length']
            banks[bank][at:at + length] = data[place:place + length]
            source[bank][at:at + length] = range(place, place + length)
            at += length
    return banks, source


def pieces(source, bank, at, length):
    """The pieces in the file, as [offset, length], of a run of bytes in a bank."""
    out = []
    for place in source[bank][at:at + length]:
        if place is None:
            raise ValueError(f'bank {bank} {at:04X}: not in the file')
        if out and sum(out[-1]) == place:
            out[-1][1] += 1
        else:
            out.append([place, 1])
    return out


if __name__ == '__main__':
    where = sys.argv[1]
    for number, content in load()[0].items():
        with open(os.path.join(where, f'bank{number}.bin'), 'wb') as f:
            f.write(content)
