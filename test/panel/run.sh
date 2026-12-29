#!/bin/sh
# The host tests of the panel, side by side. Ends with 0 when all are right.
here=$(cd "$(dirname "$0")" && pwd); out=$here/../../build/test/panel; mkdir -p "$out"
all=''
start() { name=$1; shift; python3 "$@" > "$out/$name.txt" 2>&1 & all="$all $!"; }
start tick1 "$here/tick.py" 1 500
start tick2 "$here/tick.py" 2 500
for seed in 1 3; do start "clicks$seed" "$here/clicks.py" $seed 60000 s; done
for seed in 2 4; do start "clicks$seed" "$here/clicks.py" $seed 60000 a; done
start rules "$here/rules.py" 1 3000
start look1 "$here/look.py" 1 60
start look2 "$here/look.py" 2 60
bad=0
for pid in $all; do wait "$pid" || bad=1; done
for f in "$out"/*.txt; do tail -n 1 "$f"; done
exit $bad
