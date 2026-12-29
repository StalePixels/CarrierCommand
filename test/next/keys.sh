#!/bin/sh
# keys.sh NAME SECONDS 'SCENARIO LINES' : one run with keys and snapshots, as run.sh. Lines are those of pinesy-harness.
here=$(cd "$(dirname "$0")" && pwd)
CC_EXTRA="$3" "$here/run.sh" "$1" "$2" "$here/nothing.lua"
