"""The light of an index of the game's palette (tools/art/palette.py), 8 bits a channel."""
import importlib.util
import os

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
spec = importlib.util.spec_from_file_location('palette', os.path.join(ROOT, 'tools', 'art', 'palette.py'))
palette = importlib.util.module_from_spec(spec)
spec.loader.exec_module(palette)
TABLE = palette.colours()


def light(index):
    return tuple(c * 255 // 7 for c in TABLE.get(index, (7, 0, 7)))
