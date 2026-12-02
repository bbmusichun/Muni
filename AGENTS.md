# Muni coding-agent rules

## Hardware safety
- Never flash hardware unless the user explicitly authorizes that exact flash write in the current conversation.
- Never write outside flash [0x4000,0xA3000) for normal app development; never write [0,0x4000).
- Never bypass chip-key, flash-ID, loader-hash, image-size or --write guards.
- Never mix GPIO probing/arming writes with flash writes in one UBOOT session.
- Never read MMIO 0x11900 in UBOOT.
- PA7/PA8 are audio data pins; never scan them as controls.
- PC7 is the Mini Universe footswitch input; never drive it as an output.
- LED pins are PC2+PC5, low=on. Do not use the older PB7/PC4 map.
- PB1 is the rotary ladder and long-press reset input. Set P33 PINR_CON=0 before scanning.
- Do not commit vendor firmware, flash dumps, toolchains or downloaded vendor binaries.

## Evidence labels
Every claim must be labelled source-inspected, host-tested, build-tested or hardware-tested.
A successful compile does not prove hardware behavior.
Do not claim audio output, codec compatibility, USB host operation or MIDI routing until measured on the Mini Universe.

## Current development state
- The imported control_demo is the known hardware-tested control/USB-CDC base from miniuniverse-open.
- The portable oscillator and fixed-point YIN pitch tracker are new Muni code and pass host tests independently.
- The separate `audio_test` target uses the official JieLi WL82 I2S/ALNK0 driver bitcode and the documented Mini Universe PA4..PA9 audio pin roles. It is build-tested only; no physical audio output or input measurement has yet been confirmed. The exact converter part marking remains unverified.
- USB device and USB host ports are distinct. Direct FM-1 connection requires confirming Mini Universe host-mode support, descriptors and power.

## Build and verification
- Read README.md and docs/HARDWARE.md before changing hardware-facing code.
- make dsp-test: host oscillator tests.\n- make pitch-test: YIN pitch tracker tests, including low B0, low E1 and a strong second harmonic.\n- make pitch-test: YIN pitch tracker tests, including low E1 and a strong second harmonic.
- make test: DSP, controls and app-packaging tests.
- make control_demo: cross-build the known diagnostic app with the pinned open toolchain.
- make audio_test: cross-build the I2S audio test using the pinned JieLi SDK bitcode.
- Keep generated build/, vendor/ and .toolchain/ out of Git.
