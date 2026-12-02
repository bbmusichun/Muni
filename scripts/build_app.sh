#!/bin/sh
# SPDX-License-Identifier: MIT
# Build an app: scripts/build_app.sh apps/control_demo control_demo
# Outputs:
#   build/<name>.bin          raw XIP application image
#   build/<name>_apparea.bin  flash payload for [0x4000,0xA3000)
set -eu
SRCDIR="$1"
NAME="$2"
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
if [ -n "${PI32V2_TOOLCHAIN:-}" ]; then
    TC="$PI32V2_TOOLCHAIN"
elif [ -n "${PI32V2_DEST:-}" ]; then
    TC="$PI32V2_DEST/current"
else
    TC="$ROOT/.toolchain/current"
fi
BSP="${BSP:-$ROOT/bsp}"
O="$ROOT/build/$NAME"
[ -x "$TC/bin/pi32v2-clang" ] || { echo "no open pi32v2 toolchain at $TC" >&2; exit 1; }
rm -rf "$O"
mkdir -p "$O"
CC="$TC/bin/pi32v2-clang"
CPU="-mcpu=ac791n"
$CC $CPU -c "$BSP/chip/crt0.S"    -o "$O/crt0.o"
$CC $CPU -c "$BSP/chip/fm1_vec.S" -o "$O/vec.o"
$CC $CPU -c "$BSP/chip/fm1_isr.S" -o "$O/isr.o"
CPU1OBJ=""
if grep -q "^#define DSP_CPU1 1" "$ROOT/$SRCDIR/$NAME.c" 2>/dev/null; then
    $CC $CPU -c "$BSP/chip/fm1_cpu1.S" -o "$O/cpu1.o"
    CPU1OBJ="$O/cpu1.o"
fi
INC="-I$BSP/chip -I$BSP/boards/fm1 -I$ROOT/board/miniuniverse"
$CC $CPU -Os -ffreestanding -ffunction-sections -fno-builtin -Wall -Wno-unused-function $INC ${EXTRA_DEFS:-} \
    -c "$ROOT/$SRCDIR/$NAME.c" -o "$O/app.o"
$CC $CPU -nostartfiles -nolibc -T "$ROOT/$SRCDIR/app.ld" \
    "$O/crt0.o" "$O/vec.o" "$O/isr.o" $CPU1OBJ "$O/app.o" ${EXTRA_OBJS:-} -o "$O/app.elf"
"$TC/bin/pi32v2-objdump" -t "$O/app.elf" 2>/dev/null | sort > "$O/symbols.txt" || true
"$TC/bin/pi32v2-objcopy" -O binary -j .text     "$O/app.elf" "$O/text.bin"
"$TC/bin/pi32v2-objcopy" -O binary -j .data     "$O/app.elf" "$O/data.bin"
"$TC/bin/pi32v2-objcopy" -O binary -j .ram_text "$O/app.elf" "$O/rt.bin" 2>/dev/null || : > "$O/rt.bin"
python3 - "$TC" "$O" "$ROOT/build/$NAME.bin" <<'PY'
import re, subprocess, sys
tc, out, dest = sys.argv[1:]
syms = subprocess.run([f"{tc}/bin/pi32v2-objdump", "-t", f"{out}/app.elf"],
                      capture_output=True, text=True, check=True).stdout
def sym(n):
    m = re.search(rf"^([0-9a-f]+) .*\s{n}$", syms, re.M)
    return int(m.group(1), 16) if m else None
load = sym("_data_load")
rt_load = sym("_rt_load")
start = sym("_start")
be = sym("_bss_end")
assert start == 0x02000120, hex(start or 0)
img = bytearray(open(f"{out}/text.bin", "rb").read())
for at, part in sorted([(rt_load, open(f"{out}/rt.bin", "rb").read()),
                        (load, open(f"{out}/data.bin", "rb").read())]):
    if part:
        assert at - 0x02000120 >= len(img), "sections overlap"
        img += b"\xff" * (at - 0x02000120 - len(img)) + part
img += b"\xff" * (-len(img) % 4)
open(dest, "wb").write(img)
print(f"{dest.rsplit('/', 1)[-1]}: {len(img)} bytes" +
      (f", RAM {be - 0x01C08000} of 98304" if be else ""))
PY
python3 "$ROOT/tools/mkapparea.py" "$ROOT/build/$NAME.bin" "$ROOT/build/${NAME}_apparea.bin" \
    --product "${PRODUCT:-MU-CONTROL-01}"
