#!/bin/sh
# run.sh NAME SECONDS PROBE: one run on the Next in pinesy-harness, with a Lua probe. Prints the folder of the run.
# CC_HARNESS is the folder of pinesy-harness. CC_BUILD is debug or release. CC_HZ=60: 60 pictures a second.
# PINESY_HARNESS_IMAGES is where the harness makes its SD card images. CC_DISK=no: the original is not on the card.
# CC_NET=yes: with the network, at real speed. CC_NEX: another NEX. CC_EXTRA: more lines for the scenario.
: "${CC_HARNESS:?the folder of pinesy-harness}" "${PINESY_HARNESS_IMAGES:?a folder for SD card images}"
here=$(cd "$(dirname "$0")" && pwd); root=$(cd "$here/../.." && pwd); build=${CC_BUILD:-release}
name=$1; seconds=$2; probe=$3
out=$root/build/test/next; mkdir -p "$out"; scn="$out/$name.scn"
[ -f "$out/disk.dsk" ] || cp "$root/original/Carrier Command.dsk" "$out/disk.dsk"
nex=${CC_NEX:-$root/build/$build/CarrierCommand.nex}
cat > "$scn" <<END
put $nex /cc/cc.nex
$([ "$CC_DISK" = no ] || echo put "$out/disk.dsk" /cc/disk.dsk)
autostart $([ "$CC_HZ" = 60 ] && echo 'OUT 9275,5: OUT 9531,5' || echo 'PRINT "50"')
autostart .cd "/cc"
$([ "$CC_DISK" = no ] || echo 'autostart MOVE "disk.dsk" TO "Carrier Command.dsk"')
autostart .nexload cc.nex
$([ "$CC_NET" = yes ] || printf 'no-network\nmame -nothrottle')
seconds $seconds
timeout ${CC_TIMEOUT:-100}
$CC_EXTRA
END
CC_MAP="${CC_MAP:-$root/build/$build/tmp/CarrierCommand.map}" CC_TESTS=$here PINESY_HARNESS_PROBE=$probe PINESY_HARNESS_RUNS=$out \
    python3 "$CC_HARNESS/run.py" "$scn" > "$out/$name.out" 2>&1
code=$?
image=$(readlink "$out/$name/latest/sd.img") && [ -f "$image" ] && rm "$image"
echo "$out/$name/latest"; exit $code
