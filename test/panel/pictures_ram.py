"""What load_group leaves in RAM: the finished pictures of the icons and the index of all pictures."""
import ctypes
import os
import struct
import sys

from common import ROOT

sys.path.insert(0, os.path.join(ROOT, 'tools'))
import pack  # noqa: E402
import pictures  # noqa: E402

INDEX = 42                                              # SPO_PAGE_PICS


def pictures_load(ours, file):
    """`file`: {bank: bytes} of the original."""
    pages = (ctypes.c_uint8 * 8192 * 128).in_dll(ours.lib, 'host_banks')
    index = b''
    for p, page, offset in pack.Layout(pictures.Tables(os.path.join(ROOT, 'gfx', 'pictures.json'))).pictures:
        if p.id.startswith('icons'):
            with open(os.path.join(ROOT, 'gfx', 'masks', p.id + '.msk'), 'rb') as f:
                mask = f.read()
            data = file[int(p.region.name[4:])]
            out = bytearray()
            for y in range(p.height):
                for x in range(p.width):
                    at = p.source + p.row(y) + (x >> 3) * (2 if p.masked else 1) + p.masked
                    out.append(mask[y * p.width + x] ^ (255 if data[at] << (x & 7) & 128 else 0))
            pages[page][offset:offset + len(out)] = out
        index += struct.pack(pack.RECORD, page, offset, p.width, p.height, 0, p.source)
    pages[INDEX][:len(index)] = index
