#!/bin/sh
# The host tests of the pages, side by side. Ends with 0 when all are right.
here=$(cd "$(dirname "$0")" && pwd); out=$here/../../build/test/pages; mkdir -p "$out"
all=''
start() { name=$1; shift; python3 "$@" > "$out/$name.txt" 2>&1 & all="$all $!"; }
start facts "$here/facts.py" 9000
for seed in 1 2 3 4; do start "texts$seed" "$here/texts.py" 800 $seed; done
start signs "$here/signs.py" 1500
bad=0
for pid in $all; do wait "$pid" || bad=1; done
grep -hv '^ld: ' "$out"/facts.txt "$out"/texts?.txt "$out"/signs.txt
exit $bad
