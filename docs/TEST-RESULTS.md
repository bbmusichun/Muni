# Build and test evidence

## Latest CI run

- Workflow: [Muni CI run 46872360521](https://github.com/bbmusichun/Muni/actions/runs/46872360521)
- Commit tested: `c19a37796f64ef3c37de3f516b2d83621f276938`
- Overall result: success
- Host tests: success (oscillator, YIN pitch tracker, controls and packaging)
- Firmware build: success
- UBOOT image checks: dry-run success for both images
- Artifact: [muni-firmware-images.zip](https://github.com/bbmusichun/Muni/actions/runs/46872360521/artifacts/15599320918)

## Audio and bass-tracking image

- Raw `audio_test.bin`: 17,004 bytes
- Packaged `audio_test_apparea.bin`: 647,168 bytes (158 x 4 KiB sectors)
- Packaged SHA-256:
  `7a5b9062a4c2c96b523cc20d1a7c78f4965cf4148c3ed75a283108276fedadb1`
- Allowed write window if later authorized:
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
