# Mini Universe Synth Bass — primary delivery scope

## Objective

Deliver a working, self-contained monophonic bass synthesizer on the physical
M-VAVE Mini Universe. The Mini Universe is the only active firmware target for
this milestone.

For this project, "synth bass" means:

1. The bass guitar is connected to the Mini Universe audio input.
2. The firmware detects the played note and its pitch.
3. An internal synthesizer generates a bass sound at the detected pitch.
4. The sound is heard from the Mini Universe audio output.

The FM-1 is not required for this first working result. USB-MIDI, TANK Mini
porting, IRBox integration, cabinet simulation, Bluetooth, presets, editor
work and unrelated effects are explicitly out of scope until the internal
synth-bass MVP is working on the Mini Universe.

## Delivery sequence

### SB0 — Safe audio-path proof

- Build the minimal audio test with a fixed, low-level reference sine.
- Verify I2S output callback, amplifier enable and audible output on the real
  Mini Universe.
- Verify input callback and input peak telemetry independently.
- Record firmware SHA-256, audio chain, serial output and test result.

Acceptance: a stable, clean reference tone is audible at low volume and input
telemetry responds to a bass signal. Build success alone does not pass SB0.

### SB1 — Live bass pitch tracking

- Validate open low E (41.203 Hz), A string, D string and G string.
- Test soft and hard plucks, short notes, sustained notes, muting, slides and
  strong second harmonics.
- Measure note-on latency, pitch stability, octave errors and note-off time.
- Tune input gain, decimation, analysis hop and confidence/hysteresis.
- Do not run expensive pitch analysis inside the audio interrupt.

Acceptance: correct note and octave on the physical pedal across the tested
strings and playing dynamics, with documented latency and no unstable jumps.

### SB2 — First internal synth-bass voice

- Keep the pitch tracker and audio engine separate behind a small voice API.
- Replace the diagnostic sine with a useful monophonic bass patch.
- Start with a band-limited saw or pulse oscillator and a sub component only
  if CPU headroom allows.
- Add a low-pass filter and simple attack/decay/sustain/release envelope.
- Smooth pitch changes and handle note-on/note-off without clicks.
- Keep output level conservative and provide a hard mute.

Acceptance: playing the bass into the Mini Universe produces a stable,
recognisable synthesized bass tone at the played pitch; note transitions and
release are musically usable, without clicks, dropouts or runaway output.

### SB3 — Standalone usable MVP

- Store one safe default bass patch.
- Provide basic front-panel control for output level and synth parameters only
  after the audio path is stable.
- Confirm cold boot, repeated play, silence/mute and recovery behavior.
- Run a sustained thermal/CPU/RAM stability test on the pedal.

Acceptance: the Mini Universe can be powered up and used as a bass-to-synth
device without a computer or external sound generator.

## Technical constraints

- Target: Mini Universe AC7911B8 / AC791N-WL82 board only.
- Existing audio path: IIS_PORTA, 44.1 kHz, PA4/PA5/PA6 clocks, PA7 output,
  PA8 input, PA9 active-high amplifier enable. Keep all hardware facts tied
  to Mini Universe evidence.
- Existing tracker: fixed-point YIN at 11.025 kHz, 512-sample window. Its
  host tests are useful but do not establish live hardware latency or accuracy.
- Existing audio test is a build-tested candidate only. No physical audio
  result has yet been confirmed.
- The current pitch-analysis scheduling and callback behavior must be measured
  before tuning thresholds or declaring it real-time ready.
- Audio callbacks must remain bounded and must not allocate memory or perform
  YIN analysis.
- Do not import TANK Mini firmware, bootloader, peripheral setup or board
  definitions. Only portable DSP code may be considered later, after licence
  and target compatibility review.

## Explicitly deferred

Until SB3 is accepted, do not spend implementation time on:
- TANK Mini firmware port or feature parity;
- FM-1 USB-MIDI output or external synth mode;
- IRBox integration or convolution;
- Bluetooth, USB audio routing or editor UI;
- multi-voice polyphony, sequencer, presets browser or broad effects suite.

These can be tracked separately but must not block the Mini Universe synth-bass
milestone.

## Evidence and release discipline

For every milestone, record:
- exact Git commit and firmware artifact SHA-256;
- build and host-test result;
- whether the test is source-inspected, host-tested, build-tested or
  physical-hardware-tested;
- pedal wiring, output chain, input instrument and gain settings;
- observed pitch, latency, audio quality and failure cases.

A firmware image is not "working" until the relevant acceptance test has
passed on the physical Mini Universe. Never flash the pedal without the user's
explicit authorization for that exact write in the current conversation.
