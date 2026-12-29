#!/bin/sh
# build.sh [release]: the test program of the view, test/view/main.c with src/view and the start-up, in build/parts/view
# or build/parts/view-release. Each has its own copy of the source, so one can build while the other changes.
# The NEX is build/<type>/CarrierCommand.nex there, its map is in tmp/ beside it.
set -e
root=$(cd "$(dirname "$0")/../.." && pwd); to=$root/build/parts/view; [ "$1" = release ] && to=$to-release; lib=lib/gitinit2gameshit
mkdir -p "$to/src/view" "$to/src/fill" "$to/src/seen" "$to/gfx"
rsync -a --delete --exclude .git "$root/$lib/" "$to/$lib/"
for f in Makefile spooge.mk zpragma.inc game.cfg tools original; do rsync -a --delete "$root/$f" "$to/"; done
rsync -a --delete "$root/gfx/palettes" "$to/gfx/"
for d in boot disk game; do rsync -a --exclude config.h --exclude pics.h --exclude regions.h "$root/src/$d" "$to/src/"; done
rsync -a "$root/src/spooge.h" "$to/src/"
rsync -a --delete "$root/src/view/" "$to/src/view/"
rsync -a "$root/test/view/main.c" "$to/src/main.c"
# the original's banks and the colours, and no pictures
python3 - "$root/gfx/pictures.json" "$to/gfx/pictures.json" <<'P'
import json, sys
t = json.load(open(sys.argv[1]))
first = [r for r in t['regions'] if r['name'] in ('bank0', 'bank5')]
out = {'regions': first, 'sets': [s for s in t['sets'] if s['name'] == 'game'], 'pictures': [], 'data': [],
       'groups': [{'name': n, 'region': r, 'page': 48, 'pages': 0, 'pictures': []} for n, r in (('memory', 'bank0'), ('memory5', 'bank5'))]}
text = json.dumps(out)
if not __import__('os').path.exists(sys.argv[2]) or open(sys.argv[2]).read() != text:
    open(sys.argv[2], 'w').write(text)
P
mkdir -p "$to/src/keep"
echo '@../view/keep.lst' > "$to/src/keep/keep.lst"
echo '@../view/fill.lst' > "$to/src/fill/fill.lst"
echo '@../view/seen.lst' > "$to/src/seen/seen.lst"
{ printf 'main.c\ndisk/far.c\n@view/main.lst\n'; grep '^@\{0,1\}\.\./lib' "$root/src/main.lst" | grep -v '/draw/\|/irq/\|/input/'; } | awk '!s[$0]++' > "$to/src/main.lst"
if [ ! -f "$to/banks.mk" ] || ! grep -q SP_PAGE_seen "$to/banks.mk"; then
    cp "$root/test/view/banks.mk" "$to/banks.mk" 2>/dev/null || true
fi
make -j3 -C "$to" BUILD_TYPE="${1:-debug}"
