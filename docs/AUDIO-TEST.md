# Mini Universe audio test firmware

## Purpose

This is the first build intended to make the Mini Universe produce a known
reference tone while also reporting whether the input capture callback is
running. It is not yet a bass-to-synth build.

## Signal path

- JieLi SDK I2S/ALNK0 driver, pinned as `vendor/iis.bc` at build time.
- IIS_PORTA: MCLK PA4, BCLK PA5, LRCK PA6, output DAT0 PA7, input DAT1 PA8.
- 44.1 kHz, 24-bit samples in 32-bit words, stereo slots.
- PA9 is the board's active-high amplifier enable. It is held low while the
  I2S driver starts and for 200 ms after audio callbacks begin.
- The tone is a 440 Hz sine at about 3.1% full scale on first boot. The initial
  gain ceiling exposed by the serial command is 25%.

The pin roles and PA9 polarity are the Mini Universe board evidence in
`docs/HARDWARE.md`. The 24-bit stream configuration and SDK driver API are
derived from the JieLi SDK and OpenPocket's documented WL82/IIS_PORTA path.
The exact Mini Universe external converter part number and its analog response
remain unverified. A successful cross-build is not proof of sound.

## Build

```sh
make audio_test
```

The build produces `build/audio_test.bin` and
`build/audio_test_apparea.bin`. The latter is the payload for the Mini
Universe application area and is checked by the CI dry-run flasher.

## Serial console

The audio build enumerates as `MU-AUDIO-TEST` and keeps the existing USB CDC
console. Available commands:

- `audio` — I2S init status, output callback count, input callback count and
  input peak and amplifier-enable state.
- `tone 440` — set the sine frequency in Hz (20..2000).
- `gain 5` — set output gain in percent (0..25).
- `mute on` / `mute off` — mute/unmute the generated tone.
- `status` — existing boot, USB and control diagnostics.

Expected first test: after boot, a low-level 440 Hz tone should be present at
the pedal's output. `audio` should show increasing output and input block
counts. Input peak should respond when a signal is applied to the input.

## Physical test sequence

1. Keep the pedal output disconnected from a loud amplifier or set the amp
   volume very low.
2. Connect USB power and open the `MU-AUDIO-TEST` CDC serial port.
3. Confirm `audio_ready=1` and that output block count increases.
4. Connect the pedal output to a monitor at low volume and listen for the tone.
5. Apply a low-level signal to the pedal input and check whether input peak
   changes.
6. Only after confirming the path, raise gain gradually and capture the result.

No firmware write is performed by CI. The flash script is invoked without
`--write`, which is a dry run. The first physical install must be explicitly
authorized by the user in the current conversation.
