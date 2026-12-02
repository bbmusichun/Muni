# Build and test evidence

## CI run

- Workflow: [Muni CI run 46870816732](https://github.com/bbmusichun/Muni/actions/runs/46870816732)
- Commit tested: `394064e93a146402640656161a510ba8c6e3d0ae`
- Overall result: success
- Host tests: success
- Firmware build: success
- UBOOT image checks: dry-run success for both images
- Artifact: [muni-firmware-images.zip](https://github.com/bbmusichun/Muni/actions/runs/46870816732/artifacts/15595929638)

## Audio test image

- Raw `audio_test.bin`: 15,900 bytes
- Packaged `audio_test_apparea.bin`: 647,168 bytes (158 x 4 KiB sectors)
- Packaged SHA-256:
  `2092daa69b2abcd0b525bd7aa7dace94d68b93bfa8b0c233ad4a9100496e9e22`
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

- Host-tested: oscillator, control decoder and app packaging tests.
- Build-tested: both target firmware images compiled with pi32v2 LLVM.
- Package-tested: both application-area images passed the flasher's dry-run
  checks against the pinned loader.
- Hardware-tested: **not yet** for the new audio firmware. No claim is made
  that the sine tone or input capture has been heard/measured on the physical
  Mini Universe.

The CI dry-run did not connect to a pedal and did not write flash.
