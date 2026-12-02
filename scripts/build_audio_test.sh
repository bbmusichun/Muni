#!/bin/sh
# Build the Mini Universe audio test firmware using the official JieLi I2S bitcode.
set -eu
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
if [ -n "${PI32V2_TOOLCHAIN:-}" ]; then
    TC="$PI32V2_TOOLCHAIN"
elif [ -n "${PI32V2_DEST:-}" ]; then
    TC="$PI32V2_DEST/current"
else
    TC="$ROOT/.toolchain/current"
fi
[ -f "$ROOT/vendor/iis.bc" ] || { echo "missing vendor/iis.bc; run python3 scripts/fetch_vendor.py" >&2; exit 1; }
mkdir -p "$ROOT/build"
"$TC/bin/pi32v2-clang" -target pi32v2 -mcpu=ac791n -Os -c -x ir "$ROOT/vendor/iis.bc" -o "$ROOT/build/iis.o"
"$TC/bin/pi32v2-clang" -mcpu=ac791n -Os -ffreestanding -ffunction-sections -fno-builtin -I"$ROOT/dsp" -c "$ROOT/dsp/oscillator.c" -o "$ROOT/build/oscillator.o"
"$TC/bin/pi32v2-clang" -mcpu=ac791n -Os -ffreestanding -ffunction-sections -fno-builtin -I"$ROOT/dsp" -c "$ROOT/dsp/pitch_yin.c" -o "$ROOT/build/pitch_yin.o"
"$TC/bin/pi32v2-clang" -mcpu=ac791n -Os -ffreestanding -ffunction-sections -fno-builtin -I"$ROOT/dsp" -c "$ROOT/dsp/synth_bass.c" -o "$ROOT/build/synth_bass.o"
EXTRA_OBJS="$ROOT/build/iis.o $ROOT/build/oscillator.o $ROOT/build/pitch_yin.o $ROOT/build/synth_bass.o" PRODUCT=MU-AUDIO-TEST sh "$ROOT/scripts/build_app.sh" apps/audio_test audio_test
