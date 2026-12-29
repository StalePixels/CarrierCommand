#!/bin/sh
# part.sh [make arguments]: builds the panel alone, in build/parts/panel, with test/panel/next_main.c as main.c.
set -e
root=$(cd "$(dirname "$0")/../.." && pwd); to=$root/build/parts/panel; mkdir -p "$to/src/rules"
for f in Makefile banks.mk spooge.mk zpragma.inc game.cfg gfx tools lib original; do
    rsync -a --delete --exclude .git "$root/$f" "$to/"
done
for d in boot disk draw game panel panel2; do rsync -a --delete --exclude pics.h --exclude regions.h "$root/src/$d" "$to/src/"; done
rsync -a "$root/src/spooge.h" "$to/src/"
rsync -a "$root"/src/rules/helpers* "$root/src/rules/common.h" "$to/src/rules/"
# the other banks and pages are empty
for b in $(sed -n 's/^SP_BANK_NAMES := //p; s/^SP_PAGE_NAMES := //p' "$root/banks.mk"); do
    case $b in panel|panel2|boot|disk) ;; *) mkdir -p "$to/src/$b"; : > "$to/src/$b/$b.lst" ;; esac
done
# main memory has what this part needs, and no other part
f=../lib/gitinit2gameshit/src
printf '%s\n' main.c game/rnd.c disk/far.c $f/mem/sp_far8.c $f/mem/sp_far8_ptr.c $f/mem/sp_far16.c $f/mem/sp_far16_ptr.c \
    $f/mem/sp_mmu_slot_get.c $f/mem/sp_mmu_slot_map.c $f/mem/sp_peek.c @$f/file/sp_file_map_load.lst @$f/file/sp_nex_fd.lst \
    @$f/file/sp_nex_map_load.lst $f/irq/sp_irq_im2_on.c $f/irq/sp_irq_isr.asm > "$to/src/main.lst"
# the original's bank 0 and bank 4 have no pictures of this part, so they come as groups of their own
python3 - "$to/gfx/pictures.json" <<'END'
import json
import sys
with open(sys.argv[1]) as f:
    t = json.load(f)
t['pictures'] = [p for p in t['pictures'] if p['id'].startswith('icons')]
t['groups'] = [g for g in t['groups'] if g['name'].startswith('icons')]
t['groups'] += [{'name': f'orig{n}', 'region': f'bank{n}', 'page': 78, 'pages': 0, 'pictures': []} for n in (0, 4)]
with open(sys.argv[1], 'w') as f:
    json.dump(t, f)
END
rsync -a "$root/test/panel/next_main.c" "$to/src/main.c"
make -C "$to" "$@"
