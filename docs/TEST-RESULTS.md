# Build and test evidence

## Latest verified CI run

- Workflow run: [Muni CI run 46875196185](https://github.com/bbmusichun/Muni/actions/runs/46875196185)
- Commit tested: `c997e063f35c7478bff33ec67fda9105bca73caa`
- Overall result: success
- `host-tests`: success
- `firmware-build`: success
- Mini Universe audio test build: success
- Control and audio application-area flasher dry-runs: success
- Artifact: `muni-firmware-images`, ID `15597984792`
- Artifact ZIP size: 408,635 bytes
- Artifact SHA-256: `d0fbe5281c24409f6f6e186c9634a8d3779bb2c8546a6de31e803cf1cdedbb30`
- Artifact expires: 2027-03-02

## Audio and bass-tracking image

- Raw `audio_test.bin`: 17,688 bytes
- Raw image SHA-256:
  `7ad2165523507487fa6cbfb16d41fed00c7e3fd496177ff5edf5af954fd86b46`
- Packaged `audio_test_apparea.bin`: 647,168 bytes (158 x 4 KiB sectors)
- Packaged SHA-256:
  `332c1a254c2b3dac7db2571433e202e08b8402138046f383add9810291473086`
- Actual payload write interval: `[0x4000, 0xA2000)`
- Flasher's permitted application window: `[0x4000, 0xA3000)`
- Dry-run output: image geometry and pinned loader checks passed.

## Control diagnostic image

The same CI run built and packaged the known-good control diagnostic and
passed its flasher dry-run. The audio test is the selected first physical test
candidate; the control image is retained as a diagnostic fallback.

## Evidence level

- **Host-tested:** oscillator, synth-bass voice, YIN pitch tracker (including
  low B0, low E1, A1, E2, A2, E4, G4 and a strong second harmonic), control
  decoder and app packaging tests.
- **Build-tested:** control diagnostic and audio test compiled with the pinned
  pi32v2 LLVM toolchain.
- **Package-tested:** both application-area images passed the flasher dry-run
  against the pinned loader.
- **Hardware-tested:** **not yet** for the new audio firmware. No claim is made
  that the sine tone, bass input capture or live pitch tracking has been
  heard/measured on the physical Mini Universe.

The CI dry-run did not connect to a pedal and did not write flash.
