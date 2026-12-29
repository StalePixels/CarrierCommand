#!/bin/sh
# run.sh: all tests of the strategy on the computer, side by side. Ends with 0 when all are right.
here=$(cd "$(dirname "$0")" && pwd); out=$here/../../build/test/strategy; mkdir -p "$out"; rm -f "$out"/*.txt
all=''
start() { name=$1; shift; python3 -B "$@" > "$out/$name.txt" 2>&1 & all="$all $!"; }
start arithmetic "$here/arithmetic.py"
start single1 "$here/single.py" 1
start single2 "$here/single.py" 2
start strategic "$here/passes.py" strategic 60000 1
start action "$here/passes.py" action 60000 2
bad=0
for pid in $all; do wait "$pid" || bad=1; done
cat "$out"/*.txt
exit $bad
