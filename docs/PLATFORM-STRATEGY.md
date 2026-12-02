# Platform strategy and compatibility

## Development priority

The M-VAVE Mini Universe is the primary target. All firmware engineering,
hardware validation and release decisions are driven by this device first.

1. Mini Universe — primary firmware target.
2. TANK Mini — secondary comparison and possible shared-code target.
3. FM-1 — external MIDI sound generator and later integration target.
4. IRBox — IR conversion, convolution and cabinet/EQ reference.

Do not divert the Mini Universe release path to porting another device.

## Mini Universe first — synth bass is the sole active goal

The first deliverable is a working standalone bass-to-synth instrument on the
Mini Universe: bass guitar input -> reliable monophonic pitch tracking ->
internal bass synthesizer -> Mini Universe audio output.

The delivery gates are defined in [SYNTH-BASS-MVP.md](SYNTH-BASS-MVP.md):
SB0 audio-path proof, SB1 live pitch tracking, SB2 internal synth-bass voice,
and SB3 standalone usable MVP.

Until SB3 passes physical-device acceptance:
- do not port TANK Mini firmware;
- do not add FM-1 USB-MIDI integration;
- do not add IRBox or convolution integration;
- do not divert work into broad effects, Bluetooth, editors or preset browsers.

The other devices remain research references only. A host test or target build
is not a hardware test. A milestone is complete only after the relevant test
is observed on the physical Mini Universe and recorded with firmware hash,
test setup and result.

## TANK Mini as the second platform

TANK Mini is a secondary platform for comparative research and later reuse.
Its existence does not change the Mini Universe priority.

Potentially reusable, subject to source and licence review:

- portable C DSP algorithms (oscillators, filters, pitch tracking, EQ,
  modulation, delay, reverb, convolution);
- fixed-point math and CPU/RAM optimisation techniques;
- test vectors, audio measurement scripts and host-side tools;
- MIDI message handling and editor concepts where protocols are compatible.

Must be treated as board-specific until proven otherwise:

- SoC and memory map;
- bootloader, update and recovery path;
- pin mux, GPIO and ADC assignments;
- audio codec, I2S/ALNK configuration, DMA and IRQs;
- USB descriptors, host/device roles and audio/MIDI interfaces;
- display, switches, LEDs and footswitch logic.

HyperRig is an independently developed TANK Mini firmware/editor/installer
based on UltraRig. Its README reports one TANK Mini with stock firmware 011:
backup, install, restore byte-for-byte and audio operation were tried on that
unit. This is useful prior art, not proof that its firmware can run on Mini
Universe. Its PolyForm Noncommercial licence also means its code cannot simply
be copied into Muni or redistributed commercially. Treat it as a reference
unless a specific component's licence and portability are cleared.

The tankmini-linux project is a host-side USB-MIDI editor and protocol study,
not a replacement firmware. Its protocol and backup methods may be useful for
TANK Mini interoperability research, but they are not Mini Universe firmware
interfaces.

## Evidence labels

Every compatibility claim must be labelled:

- source-inspected;
- host-tested;
- build-tested for the target;
- tested on the physical device.

Never promote one evidence level to another. In particular, a shared JieLi
family name does not prove a shared SoC variant, pinout, peripheral wiring,
bootloader or flash layout.

## Flash safety

No firmware is installed on either Mini Universe or TANK Mini without the
user's explicit authorization for that exact write in the current conversation.
The Mini Universe boot head remains protected; normal app writes are restricted
to the documented application area. Preserve a verified stock backup and a
tested recovery route before any experimental firmware replacement.
