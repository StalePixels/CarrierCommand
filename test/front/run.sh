#!/bin/sh
# run.sh: the front on the computer against the original in its Z80 core, and pictures in build/test/front.
set -e
here=$(cd "$(dirname "$0")" && pwd); root=$(cd "$here/../.." && pwd); out=$root/build/test/front
mkdir -p "$out"; s=$root/src
clang -std=c99 -DHOST -Wall -Wextra -Werror -O1 -g -fno-common -shared -fPIC -I"$s" -o "$out/front.so" "$here/host.c" "$s/draw/draw.c" \
    "$s/front/title.c" "$s/front/options.c" "$s/front/games.c" "$s/front/over.c" "$s/front/record.c" \
    "$s/front/shared.c" "$s/panel/shared.c" "$s/game/rnd.c"
exec python3 -B "$here/front.py" "$out/front.so" "$out"
