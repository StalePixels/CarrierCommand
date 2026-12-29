"""The view of src/view on this computer: a library with test/view/twin.c in the place of the assembly.
The tests import it."""
import ctypes
import os
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
for p in (os.path.join(ROOT, 'test', 'core'), os.path.join(ROOT, 'tools', 'art'), os.path.join(ROOT, 'tools', 'map')):
    sys.path.insert(0, p)
sys.dont_write_bytecode = True
import memory                                                   # noqa: E402
import palette                                                  # noqa: E402

STATE, LENGTH = 0xB700, 0x900
SOURCES = [os.path.join(HERE, f) for f in ('host.c', 'twin.c')] + [os.path.join(ROOT, 'src', 'view', f + '.c') for f in
           ('start', 'models', 'keep', 'place', 'scene', 'cut', 'back', 'sine')]


class View:
    def __init__(self):
        os.makedirs(os.path.join(ROOT, 'build', 'test'), exist_ok=True)
        out = os.path.join(ROOT, 'build', 'test', f'view{os.getpid()}.dylib')     # tests can run side by side
        subprocess.run(['clang', '-std=c11', '-Wall', '-Wextra', '-O2', '-DHOST', '-fno-common', '-fsanitize=undefined', '-fno-sanitize=alignment,shift-base', '-fsanitize-trap=undefined', '-shared', '-fPIC',
                        '-I' + os.path.join(ROOT, 'src'), '-I' + os.path.join(ROOT, 'src', 'view'), '-o', out, *SOURCES], check=True)
        self.lib = ctypes.CDLL(out)
        os.unlink(out)
        self.array('orig_0', 16384)[:] = bytes(memory.load()[0][0])
        self.mem, self.screen = self.array('mem', 65536), self.array('screen', 32768)
        self.lib.host_start()

    def array(self, name, length, kind=ctypes.c_uint8):
        return (kind * length).in_dll(self.lib, name)

    def runway(self):
        """Where the number of its end is in the page of tables."""
        return self.lib.host_runway()

    def state(self, state, fresh=False):
        """After a pass: the 0x900 bytes of the state."""
        self.mem[STATE:STATE + LENGTH] = list(state)
        self.lib.host_keep(int(fresh))

    def make(self, part=256 - 1):
        """The picture, 192 x 96, as indexes."""
        self.lib.host_make(part)
        s = bytes(self.screen)
        return b''.join(s[y * 256 + 32:y * 256 + 224] for y in range(16, 112))


def image(pixels, scale=1):
    from PIL import Image
    im = Image.frombytes('P', (192, 96), pixels)
    im.putpalette(palette.for_png())
    return im.convert('RGB').resize((192 * scale, 96 * scale), 0)
