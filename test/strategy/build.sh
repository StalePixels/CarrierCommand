#!/bin/sh
# build.sh [deep]: the rules alone with next_main.c, in build/parts/strategy: main memory, and the three banks of rules.
# Each file is compiled on its own, side by side, when it or a header changed. deep: the search of the release build.
set -e
here=$(cd "$(dirname "$0")" && pwd); root=$(cd "$here/../.." && pwd); s=$root/src
lib=$root/lib/gitinit2gameshit/src
to=$root/build/parts/strategy/${1:-fast}; mkdir -p "$to"
sed '/^#ifndef HOST/,$d' "$s/game/rnd.c" > "$to/rnd.new"               # rnd_more is that of next_main.c
cmp -s "$to/rnd.new" "$to/rnd.c" || cp "$to/rnd.new" "$to/rnd.c"
export root to lib; export DEEP="$([ "$1" = deep ] && echo --max-allocs-per-node200000)"
cat > "$to/one.sh" <<'END'
#!/bin/sh
# one.sh BANK FILE
o=$to/$(basename "$2" | tr . _).o
[ -f "$o" ] && [ -z "$(find "$2" "$root"/src/rules/*.h "$root"/src/game/*.h "$root"/src/panel/panel.h -newer "$o")" ] && exit 0
[ "$1" = 0 ] || seg="--codesegBANK_$1 --constsegBANK_$1 --datasegBANK_$1 --bsssegBANK_$1"
mkdir -p "$o.d"; cd "$o.d"
docker run --rm --user "$(id -u):$(id -g)" -e HOME=/tmp -v "$root:$root" -w "$o.d" z88dk/z88dk:latest zcc +zxn -vn -startup=1 -clib=sdcc_iy \
    -SO3 --opt-code-size $DEEP "-I$root/src" "-I$lib" "-pragma-include:$root/zpragma.inc" $seg -c "$2" "-o$o" 2>&1
END
chmod +x "$to/one.sh"
{
    for f in "$here/next_main.c" "$to/rnd.c" "$s/rules/common.c" "$s/rules/helpers.c" "$s/rules/objects_main.c" "$s/rules/strategy_main.c" \
        "$s/panel/shared.c" "$s/draw/draw.c" "$s/draw/fast.asm" "$lib/mem/sp_far16.c" "$lib/mem/sp_far16_ptr.c" "$lib/mem/sp_far16_u8.c"; do echo 0 "$f"; done
    for f in objects_fight objects_move objects_pass objects_shots common_31; do echo 31 "$s/rules/$f.c"; done
    for f in objects_craft objects_enemy common_33; do echo 33 "$s/rules/$f.c"; done
    for f in common_32 start strategy_carrier strategy_enemy strategy_islands strategy_manta strategy_supply; do echo 32 "$s/rules/$f.c"; done
} | xargs -P 6 -n 2 "$to/one.sh"
cd "$to"
docker run --rm --user "$(id -u):$(id -g)" -e HOME=/tmp -v "$root:$root" -w "$to" z88dk/z88dk:latest zcc +zxn -vn -startup=1 -clib=sdcc_iy \
    "-pragma-include:$root/zpragma.inc" -m $(ls | grep '\.o$') -oStrategy -create-app -subtype=nex -Cz"--clean --main-fence 0xB600"
grep -E '^__(BANK_3[123]|CODE_END|BSS_END)[a-z_]*(size|tail) ' Strategy.map | sort | head
