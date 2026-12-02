# Build and test evidence

## Latest CI run

- Workflow: [Muni CI run 46871191362](https://github.com/bbmusichun/Muni/actions/runs/46871191362)
- Commit tested: `1d71893888b0665571897e17956e97c500ed72d7`
- Overall result: success
- Host tests: success
- Firmware build: success
- UBOOT image checks: dry-run success for both images
- Artifact: [muni-firmware-images.zip](https://github.com/bbmusichun/Muni/actions/runs/46871191362/artifacts/15597684379)

## Audio test image

- Raw `audio_test.bin`: 15,952 bytes
- Packaged `audio_test_apparea.bin`: 647,168 bytes (158 x 4 KiB sectors)
- Packaged SHA-256:
  `d2d887cf4ea96265d861c35c61151143459ef7015db710ce8493a91043e01320`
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
