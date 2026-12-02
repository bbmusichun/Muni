# Muni — M-VAVE Mini Universe custom firmware

Unofficial open firmware for the M-VAVE Mini Universe / DIG-REVERB
(JieLi AC7911B8, AC791N/WL82 family, 1 MiB internal flash).

## Current build status

**Build-tested.** The repository now contains a separate
`audio_test` firmware target. GitHub Actions successfully:
- ran the portable DSP and control/packaging host tests;
- cross-compiled the Mini Universe control diagnostic;
- cross-compiled the audio test using the pinned JieLi I2S driver bitcode;
- packaged both application images;
- validated both packages with the UBOOT flasher in dry-run mode.

The audio test image is **not yet hardware-tested**. It is the first
pedal-test candidate, not a claim that sound has already been measured on the
physical Mini Universe. The exact external converter marking and analog
response still need confirmation.

## Audio test target

```sh
make audio_test
```

Build outputs:
- `build/audio_test.bin` — raw application image;
- `build/audio_test_apparea.bin` — packaged payload for the Mini Universe
  application area `[0x4000, 0xA3000)`.

The audio test uses the JieLi WL82 I2S/ALNK0 SDK driver, 44.1 kHz, 24-bit
samples in 32-bit words, IIS_PORTA, output DAT0 on PA7, input DAT1 on PA8,
and the documented active-high amplifier enable on PA9. The initial test tone
is 440 Hz at approximately 3.1% full scale.

The serial console commands are documented in
[docs/AUDIO-TEST.md](docs/AUDIO-TEST.md). The `mode synth` uses the fixed-point YIN tracker to control an internal
band-limited saw bass voice with a low-pass filter and amplitude envelope. Low-B0, low-E1 and strong-second-harmonic cases pass host tests; live
pedal input remains unverified.

## Build and tests

```sh
make test          # oscillator, pitch tracker, controls and packaging tests
make control_demo  # known-good control/USB-CDC diagnostic
make audio_test    # I2S output, input telemetry and internal synth-bass tracking
```

See [docs/TEST-RESULTS.md](docs/TEST-RESULTS.md) for the latest verified
build, package hashes and test evidence.

## Hardware facts

See [docs/HARDWARE.md](docs/HARDWARE.md). In brief:
- PA4/PA5/PA6: I2S MCLK/SCLK/LRCK;
- PA7: I2S data out;
- PA8: I2S data in;
- PA9: amplifier enable (high = on);
- PA7 and PA8 are audio pins and must never be scanned as control ADC inputs.

## Platform strategy

See [docs/PLATFORM-STRATEGY.md](docs/PLATFORM-STRATEGY.md) for target priority, TANK Mini compatibility rules and evidence levels.

## Primary deliverable: Mini Universe synth bass

The only active delivery target is a working bass-to-synth instrument on the
physical Mini Universe: bass guitar input -> pitch tracking -> internal synth
voice -> Mini Universe audio output.

See [docs/SYNTH-BASS-MVP.md](docs/SYNTH-BASS-MVP.md) for scope, milestones and
acceptance tests. The fixed sine audio test is only a diagnostic stepping stone;
it is not the finished synth-bass sound.

TANK Mini, FM-1 and IRBox work is deferred from the active implementation path
until the standalone Mini Universe synth-bass MVP passes its physical tests.

## Safety

- Never flash a pedal unless the user explicitly authorizes that exact flash
  write in the current conversation.
- Normal app development may write only flash range `[0x4000, 0xA3000)`.
- Never write the boot head `[0x0000, 0x4000)`.
- Never bypass chip-key, flash-ID, loader-hash, image-size or explicit-write guards.
- Never commit vendor firmware, flash dumps, toolchains or downloaded binary
  inputs.
- Read [AGENTS.md](AGENTS.md) before making firmware changes.

## Licensing

Original Muni code is MIT unless a file states otherwise. Imported files retain
their upstream SPDX headers and license obligations. The JieLi I2S driver
bitcode is fetched at build time with a pinned SHA-256 and is Apache-2.0.
See [NOTICE.md](NOTICE.md).
Muni is independent and is not affiliated with M-VAVE or JieLi.
