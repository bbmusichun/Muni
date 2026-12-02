# Muni — M-VAVE Mini Universe custom firmware

Unofficial open firmware for the M-VAVE Mini Universe / DIG-REVERB
(JieLi AC7911B8, AC791N/WL82 family, 1 MiB internal flash).

## Project status

This repository is the development home for the Mini Universe firmware.
It starts from the hardware research and the proven control/USB-CDC base in
[miniuniverse-open](https://github.com/sereneware-releases/miniuniverse-open).

**Current scope is deliberately conservative:**
- preserve the known Mini Universe pin map and boot/recovery safeguards;
- keep the control/USB diagnostic application as the known-good baseline;
- develop portable DSP code and host tests independently of hardware;
- integrate audio only after the external codec, I2S format, DMA ownership,
  output enable and analog level have been verified on this exact board;
- add bass pitch tracking and note-to-synth only after the audio path is stable.

No claim of hardware validation is made for new Muni code until it has been
built, installed and tested on a physical Mini Universe. Building is not
hardware validation.

## Hardware facts

See [docs/HARDWARE.md](docs/HARDWARE.md). In brief:
- PA4/PA5/PA6: I2S MCLK/SCLK/LRCK;
- PA7: I2S data out to external codec;
- PA8: I2S data in from external codec;
- PA9: amplifier enable (high = on);
- PA7 and PA8 are audio pins and must never be scanned as control ADC inputs.

## Milestones

| Milestone | Goal | Acceptance |
|---|---|---|
| M0 | Port the known control/USB-CDC baseline | host tests + reproducible cross-build |
| M1 | Audio-path diagnostic | confirmed codec format, I2S/DMA, clean output and input |
| M2 | Portable oscillator | sample-exact host tests; then output on pedal |
| M3 | Bass pitch tracker | low-E tracking, octave-error and latency tests |
| M4 | Pitch-to-synth | detected note drives a stable oscillator |
| M5 | Synth and effects | resource-budgeted DSP blocks |

## Safety

- Never flash a pedal unless the user explicitly authorizes that exact write in
  the current conversation.
- Normal app development may write only flash range `[0x4000, 0xA3000)`.
- Never write the boot head `[0x0000, 0x4000)`.
- Never bypass chip-key, flash-ID, loader-hash, image-size or explicit-write guards.
- Never commit vendor firmware, flash dumps, toolchains or downloaded binary
  inputs.
- Read [AGENTS.md](AGENTS.md) before making firmware changes.

## Licensing

Original Muni code is MIT unless a file states otherwise. Imported files retain
their upstream SPDX headers and license obligations. See [NOTICE.md](NOTICE.md).
Muni is independent and is not affiliated with M-VAVE or JieLi.
