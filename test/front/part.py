"""Builds the front alone, with next_main.c as the main program, in build/parts/front.
It adds what the front needs to gfx/pictures.json and banks.mk of that copy, when the real ones do not have it yet:
the groups that load the original's banks 2, 4 and 5, the set of the title, and the banks of its scene."""
import json
import os
import re
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
TO = os.path.join(ROOT, 'build', 'parts', 'front')

PAGES = {2: 50, 4: 54, 5: 56}


def tables(path):
    t = json.load(open(path))
    have = {k: {r.get('name', r.get('id')) for r in t[k]} for k in t}
    for bank, page in PAGES.items():
        name = f'bank{bank}'
        if name not in have['groups']:
            t['groups'].append({'name': name, 'region': name, 'page': page + 2, 'pages': 0, 'pictures': []})
    if 'title' not in have['sets']:
        t['sets'].append({'name': 'title', 'first': 0, 'count': 256})
    json.dump(t, open(path, 'w'), indent=1)


def put(path, text):
    path = os.path.join(TO, 'src', path)
    os.makedirs(os.path.dirname(path), exist_ok=True)
    if not os.path.exists(path) or open(path).read() != text:
        open(path, 'w').write(text)


def run(*command):
    subprocess.run(command, cwd=TO, check=True)


os.makedirs(os.path.join(TO, 'src'), exist_ok=True)
for name in 'Makefile banks.mk spooge.mk zpragma.inc game.cfg gfx tools lib original art'.split():
    subprocess.run(['rsync', '-a', '--delete', '--exclude', '.git', os.path.join(ROOT, name), TO + '/'], check=True)
# Files keep their times, and a file that this script writes changes only with its content: make then compiles
# only what is new.
run('rsync', '-a', '--delete', '--exclude', 'main.c', '--exclude', '*.lst', '--exclude', 'pics.h', '--exclude', 'regions.h',
    '--exclude', 'config.h', '--exclude', 'scene*', os.path.join(ROOT, 'src') + '/', 'src/')
keep = {'front', 'boot', 'disk'}
for name in re.findall(r'^SP_(?:BANK|PAGE)_NAMES := (.*)$', open(os.path.join(TO, 'banks.mk')).read(), re.M):
    for part in set(name.split()) - keep:
        put(f'{part}/{part}.lst', '')
for name in 'boot/boot.lst boot/net.lst disk/disk.lst draw/draw_main.lst front/shared_main.lst'.split():
    put(name, open(os.path.join(ROOT, 'src', name)).read())
# The keyboard is in the bank of the panel. Here it is with the front.
put('front/front.lst', open(os.path.join(ROOT, 'src', 'front', 'front.lst')).read() + '../panel/input.c\n')
library = '../lib/gitinit2gameshit/src/'
put('main.lst', '\n'.join(['main.c', 'disk/far.c', *(library + 'mem/' + n + '.c' for n in (
        'sp_far8', 'sp_far8_ptr', 'sp_far16', 'sp_far16_ptr', 'sp_mmu_slot_get', 'sp_mmu_slot_map', 'sp_peek')),
        *('@' + library + 'file/' + n + '.lst' for n in ('sp_file_map_load', 'sp_nex_fd', 'sp_nex_map_load')),
        library + 'irq/sp_irq_im2_on.c', library + 'irq/sp_irq_isr.asm', '@draw/draw_main.lst', 'game/rnd.c',
        'panel/shared.c']) + '\n')
put('main.c', open(os.path.join(HERE, 'next_main.c')).read())
tables(os.path.join(TO, 'gfx', 'pictures.json'))
run('python3', 'tools/art/title.py')
if 'title3.bin' not in open(os.path.join(TO, 'banks.mk')).read():
    # The scene is data of our own, in the 16K banks of pages 90 to 95.
    for n in 1, 2, 3:
        sp = 'python3', 'lib/gitinit2gameshit/tools/sp.py'
        run('rm', '-rf', f'src/scene{n}')
        run(*sp, 'bank', 'add', f'scene{n}', str(44 + n))
        run(*sp, 'asset', 'add', f'data/title{n}.bin', f'scene{n}', '--no-size')
run('python3', 'tools/masks.py', 'palette', 'title', 'art/title/scene.png')
run('make', '-j4', *sys.argv[1:])
