"""The compiled strategy on the Next against the same source on the computer: an action game and some passes, with
the same random bytes, then 0xB700 to 0xBFFF compared. Prints the time of a pass.
usage: next.py NEX_FOLDER [PASSES]. Needs CC_HARNESS and PINESY_HARNESS_IMAGES (test/next/run.sh)."""
import ctypes
import os
import struct
import subprocess
import sys

from common import HERE, ROOT, Pair, STATE

folder, passes = os.path.abspath(sys.argv[1]), int(sys.argv[2]) if len(sys.argv) > 2 else 3000
out = os.path.join(ROOT, 'build', 'test', 'strategy')
os.makedirs(out, exist_ok=True)
p = Pair(None)
banks = bytes(((ctypes.c_uint8 * 8192) * 128).in_dll(p.lib, 'host_banks'))[48 * 8192:62 * 8192]
names = {n: os.path.join(out, f'next-{os.path.basename(folder)}-{n}') for n in ('banks', 'state')}
with open(names['banks'], 'wb') as f:
    f.write(banks)
if os.path.exists(names['state']):
    os.remove(names['state'])
environment = dict(os.environ, BANKS=names['banks'], OUT=names['state'], PASSES=str(passes),
                   CC_NEX=os.path.join(folder, 'Strategy.nex'), CC_MAP=os.path.join(folder, 'Strategy.map'))
run = subprocess.run([os.path.join(ROOT, 'test', 'next', 'run.sh'), 'strategy-' + os.path.basename(folder), '100', os.path.join(HERE, 'probe.lua')],
                     env=environment, capture_output=True, text=True)
if not os.path.exists(names['state']):
    sys.exit('no result: ' + run.stdout + run.stderr)
data = open(names['state'], 'rb').read()
p.lib.host_passes(ctypes.c_uint16(passes))
want, got = p.ours(), data[8:]
bad = [(f'{STATE + i:04X}', want[i], got[i]) for i in range(len(want)) if want[i] != got[i]]
print(f'{passes} passes on the Next: {"equal" if not bad else str(len(bad)) + " bytes DIFFERENT"}, '
      f'{struct.unpack("<d", data[:8])[0] / passes * 1000:.2f} ms a pass')
print(*bad[:20], sep='\n')
sys.exit(bool(bad))
