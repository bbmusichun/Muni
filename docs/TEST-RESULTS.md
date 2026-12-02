# Build and test evidence

## Latest verified CI run

- Workflow: [Muni CI run 46873011065](https://github.com/bbmusichun/Muni/actions/runs/46873011065)
- Commit tested: `e250bbfca73a39a6199cf17701d59f56cf69cebb`
- Overall result: success
- Host tests: success (oscillator, YIN pitch tracker, controls and packaging)
- Firmware build: success
- UBOOT image checks: dry-run success for both images
- Artifact: [muni-firmware-images.zip](https://github.com/bbmusichun/Muni/actions/runs/46873011065/artifacts/15600160290)

## Audio and bass-tracking image

- Raw `audio_test.bin`: 17,004 bytes
- Packaged `audio_test_apparea.bin`: 647,168 bytes (158 x 4 KiB sectors)
- Packaged SHA-256:
  `1763b545d54bb43e9bc8ae09b393c8982eab1ff50955b50a7966387607a54e18`
- Allowed write window for this payload:
  `[0x4000, 0xA2000)`
- Dry-run output: image and pinned loader checks passed.

## Control diagnostic image

- Raw `control_demo.bin`: 9,536 bytes
- Packaged `control_demo_apparea.bin`: 647,168 bytes (158 x 4 KiB sectors)
- Packaged SHA-256:
  `dd607aafc7faad28567be6e84a22dfde6685421e015d57c60f42f24fac3f5bec`
- Dry-run output: image and pinned loader checks passed.

## Evidence level

- Host-tested: oscillator, YIN pitch tracker (low B0, low E1, A1, E2, A2,
  E4, G4 and a strong second harmonic), control decoder and app packaging tests.
- Build-tested: both target firmware images compiled with pi32v2 LLVM.
- Package-tested: both application-area images passed the flasher's dry-run
  checks against the pinned loader.
- Hardware-tested: **not yet** for the new audio firmware. No claim is made
  that the sine tone, bass input capture or live pitch tracking has been
  heard/measured on the physical Mini Universe.

The CI dry-run did not connect to a pedal and did not write flash.
