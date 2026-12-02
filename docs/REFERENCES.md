# External references

The public SDK deliberately links these instead of vendoring large upstream
trees.

## Required/used by this SDK

- felucca-bsp — chip/runtime layer, MPL-2.0:
  <https://github.com/hugelton/felucca-bsp>
  This repository pins commit `5942e68b89ab9ccd23f2c541d712ca38fe635f11` as a
  git submodule.
- JieLi fw-AC79_AIoT_SDK — official chip SDK and documentation, Apache-2.0:
  <https://gitee.com/Jieli-Tech/fw-AC79_AIoT_SDK>
  `scripts/fetch_vendor.py` uses tag/commit `5fa84a9b2f723a5e9337ad79dc2ad741fc98fe2d`
  (`AC79NN_SDK_V1.2.14_2026-10-13`) only for `cfg_tool.bin` and `eq_cfg_hw.bin`.
- kagaimiq/jl-uboot-tool — UBOOT research and `wl82loader.bin`, upstream MIT:
  <https://github.com/kagaimiq/jl-uboot-tool>
  pinned at commit `adb3f18889e88ac512ce0a3c4d8cc3d3cb30696a`.

## Open pi32v2 toolchain

- pi32v2-llvm — open LLVM/clang/lld toolchain for the pi32v2 CPU, Apache-2.0
  with LLVM exceptions: <https://github.com/jvitkauskas/pi32v2-llvm>
  `scripts/install_toolchain.sh` pins release `pi32v2-23.1.6-2` and per-platform
  SHA-256 values.
- pi32v2-isa — instruction reference, assembler/linker research and toolchain
  documentation: <https://github.com/jvitkauskas/pi32v2-isa>

## Related open firmware/research

- OpenPocket — GPL-3.0 guitar firmware for Donner Pocket X / M-VAVE BlackBox:
  <https://github.com/isod89/openpocket>
  Its documentation is the best source for the shared pedal-family audio chain,
  power-rail requirements, package format and recovery tooling.
- fm1-base — FM-1 firmware base/platform, MPL-2.0:
  <https://github.com/charlesvestal/fm1-base>
- fm1-radio — WiFi proof-of-concept on the same chip family:
  <https://github.com/charlesvestal/fm1-radio>
- FM-1-transporter — RP2040 hardware recovery path and UBOOT-key research:
  <https://github.com/kurogedelic/FM-1-transporter>
- MvaveFM1Unbricker — recovery walkthroughs and transporter automation:
  <https://github.com/Quixotic7/MvaveFM1Unbricker>

## Vendor documentation

JieLi's datasheet and reference schematics are inside the official
fw-AC79_AIoT_SDK tree under `doc/datasheet/`. They are not copied here because
their redistribution terms are separate from this repository's license. The
important AC7911B8 facts are already distilled in `docs/HARDWARE.md`.
