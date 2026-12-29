#!/bin/sh
# part.sh [make arguments]: builds the pages alone, in build/parts/pages, with test/pages/next_main.c as main.c.
set -e
root=$(cd "$(dirname "$0")/../.." && pwd); to=$root/build/parts/pages; mkdir -p "$to/src"
for f in Makefile banks.mk spooge.mk zpragma.inc game.cfg gfx tools lib original; do
    rsync -a --delete --exclude .git "$root/$f" "$to/"
done
for d in boot disk draw game pages pages2; do rsync -a --delete "$root/src/$d" "$to/src/"; done
rsync -a "$root/src/spooge.h" "$root/src/config.h" "$root/src/main.lst" "$to/src/"
# the other banks are empty
for b in $(sed -n 's/^SP_BANK_NAMES := //p' "$root/banks.mk"); do
    case $b in pages|pages2) ;; *) mkdir -p "$to/src/$b"; : > "$to/src/$b/$b.lst" ;; esac
done
rsync -a "$root/test/pages/next_main.c" "$to/src/main.c"
# The banks are linked at 0xC000 without the page in the address, as banks.mk does for a page.
sed -i.old '/^include banks.mk/a\
SP_PRAGMAS += -pragma-define:CRT_ORG_BANK_34=0xC000 -pragma-define:CRT_ORG_BANK_35=0xC000
' "$to/Makefile"
make -j4 -C "$to" "$@"
