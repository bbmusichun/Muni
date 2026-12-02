# Mini Universe audio and bass-tracking test firmware

## Purpose

This build checks the Mini Universe audio path and provides an monophonic bass-to-synth test. The internal voice is a band-limited saw,
one-pole low-pass filter and attack/decay/sustain/release envelope; it is an
MVP voice, not a finished multi-voice instrument.

## Signal path

- JieLi SDK I2S/ALNK0 driver, pinned as `vendor/iis.bc` at build time.
- IIS_PORTA: MCLK PA4, BCLK PA5, LRCK PA6, output DAT0 PA7, input DAT1 PA8.
- 44.1 kHz, 24-bit samples in 32-bit words, stereo slots.
- PA9 is the board's active-high amplifier enable. It remains low until the
  output callback has run at least three times and the 200 ms settling interval
  has elapsed.
- The reference tone is 440 Hz at about 3.1% full scale on first boot.
- Output gain is limited to 25% in this test build.

The pin roles and PA9 polarity are the Mini Universe board evidence in
`docs/HARDWARE.md`. The 24-bit stream configuration and SDK driver API are
derived from the JieLi SDK and the documented WL82/IIS_PORTA path. The exact
Mini Universe external converter part number and its analog response remain
unverified. A successful cross-build is not proof of sound.

## Bass pitch tracking

The input callback takes the left input channel, converts 24-bit samples to
16-bit, and averages groups of four samples to decimate 44.1 kHz to 11.025 kHz.
A 512-sample ring window feeds the fixed-point YIN difference / CMND estimator.
The supported nominal range is approximately 30–459 Hz. It uses parabolic
interpolation and a confidence threshold, and the analysis runs in the main
loop every 16 input blocks rather than in the audio interrupt.

The host tests pass for low B0 (30.868 Hz), low E1 (41.203 Hz), A1, E2, A2, E4, G4 and a low-E
signal with a strong second harmonic. The host test tolerance is 1.5%.
This does not prove that the Mini Universe's analog input or the tracker works
on a physical bass signal.

## Build

```sh
make test          # oscillator, pitch tracker, controls and packaging tests
make audio_test    # cross-build the pedal audio/bass-tracking test firmware
```

The build produces `build/audio_test.bin` and
`build/audio_test_apparea.bin`. The latter is the payload for the Mini
Universe application area and is checked by the CI dry-run flasher.

## Serial console

The audio build enumerates as `MU-AUDIO-TEST` and keeps the existing USB CDC
console. Available commands:

- `audio` — I2S init status, output/input callback counts, input peak,
  amplifier-enable state, tracking mode, pitch, and confidence.
- `tone 440` — return to a fixed sine frequency in Hz (20..2000).
- `mode tone` — fixed 440 Hz reference tone.
- `mode synth` — track a monophonic bass note and play the internal synth-bass voice.
- `mode track` — compatibility alias for `mode synth`.
- `gain 5` — set output gain in percent (0..25).
- `mute on` / `mute off` — mute/unmute the generated tone.
- `status` — existing boot, USB and control diagnostics.

## Expected test

1. After boot, run `audio`. Expect `audio_ready=1`, `amp_on=1`, and
   increasing output and input block counters.
2. Connect the pedal output to a monitor at very low volume. The 440 Hz
   reference tone should be audible.
3. Apply a low-level bass signal to the input. `in_peak` should respond.
4. Send `mode track` and pluck the open low E string. Expect
   `pitch_valid=1`, `pitch_mHz` near `41200`, and a high confidence value.
   The synthesized bass voice should follow the detected pitch; it should fade out after the string is muted.
5. Send `mode tone` to return to the fixed reference tone.

## Troubleshooting

- `audio_ready=0`: the SDK I2S open or sample-rate setup did not complete.
- `out_blocks=0`: the ALNK0 output callback/interrupt is not running; PA9
  deliberately remains disabled.
- `out_blocks` rises and `amp_on=1`, but no tone is heard: investigate the
  Mini Universe converter, analog output path, and external monitor level.
- `in_blocks=0`: the DAT1/PA8 input callback is not running.
- `in_blocks` rises but `in_peak=0`: inspect input connection and signal level.
- Input peak changes but pitch is invalid: capture the `audio` output and
  check input gain, noise, and the actual instrument signal.

## Physical test sequence

1. Keep the pedal output disconnected from a loud amplifier or set the amp
   volume very low.
2. Connect USB power and open the `MU-AUDIO-TEST` CDC serial port.
3. Confirm the status values above before raising gain.
4. Apply a low-level bass signal, then test `mode synth`.
5. Record the `audio` command output and whether the synthesized bass follows the notes.

No firmware write is performed by CI. The flash script is invoked without
`--write`, which is a dry run. The first physical install must be explicitly
authorized by the user in the current conversation.
