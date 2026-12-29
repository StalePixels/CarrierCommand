#!/bin/sh
# build.sh [make arguments]: the sound alone, with next_main.c as its main program, in build/parts/sound.
# The NEX is build/parts/sound/build/release/CarrierCommand.nex, and its map is in tmp/ beside it.
set -e
here=$(cd "$(dirname "$0")" && pwd); root=$(cd "$here/../.." && pwd)
to=$root/build/parts/sound; mkdir -p "$to/src"
for f in Makefile banks.mk spooge.mk zpragma.inc game.cfg gfx tools lib original; do
    rsync -a --delete --exclude .git "$root/$f" "$to/"
done
for d in boot disk sound sounds game; do
    rsync -a --exclude config.h --exclude pics.h --exclude regions.h "$root/src/$d/" "$to/src/$d/"
done
cp "$root/src/spooge.h" "$to/src/"
# the other banks are empty
for b in $(sed -n "s/^SP_[BP]A[NG][KE]_NAMES := //p" "$to/banks.mk"); do
    case $b in sounds|boot|disk) ;; *) mkdir -p "$to/src/$b"; : > "$to/src/$b/$b.lst" ;; esac
done
lib=../lib/gitinit2gameshit/src
cat > "$to/src/main.lst" <<END
main.c
disk/far.c
game/rnd.c
$lib/mem/sp_far8.c
$lib/mem/sp_far8_ptr.c
$lib/mem/sp_far16.c
$lib/mem/sp_mmu_slot_get.c
$lib/mem/sp_mmu_slot_map.c
$lib/mem/sp_peek.c
$lib/irq/sp_irq_im2_on.c
$lib/irq/sp_irq_isr.asm
@$lib/file/sp_file_map_load.lst
@$lib/file/sp_nex_fd.lst
@$lib/file/sp_nex_map_load.lst
END
cp "$here/next_main.c" "$to/src/main.c"
make -j4 -C "$to" release "$@"
