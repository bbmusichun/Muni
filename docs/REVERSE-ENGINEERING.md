# Reverse-engineering summary

This is the stable, useful part of the research in plain words. It contains no
vendor code. This document states the conclusions directly; measurement evidence and
remaining uncertainty are in `docs/CONTROL-EVIDENCE.md`.

## Device identity

| state | USB identity |
| --- | --- |
| stock/normal app | `DIG-REVERB` USB MIDI/audio device |
| vendor OTA loader | USB `4d4a:4155`, MIDI name usually `ota-*` |
| mask-ROM UBOOT | USB `4c4a:8057`, `WL80UBOOT1.00`/`WL82 UBOOT1.00` |

Chip key: `0x980F`. Embedded flash size: 1 MiB (flash ID low byte `0x14`).

## Flash map

| range | meaning | this SDK writes? |
| --- | --- | --- |
| `0x00000–0x03fff` | flash header, SPL/boot head, configuration | **never** |
| `0x04000–0xa2fff` | application area (`PRCT` / app directory) | yes, deliberately |
| `0xa3000–0xbdfff` | VM/settings region | no |
| `0xbe000–0xbefff` | BTIF region | no |
| `0xbf000–0xfefff` | USR/data region | no |
| `0xff000–0xfffff` | key/mac trailer area | no |

The direct flash workflow writes only the application area. That is why a bad
application normally cannot destroy the ROM boot path, but it can still leave
the product apparently dead until UBOOT is re-entered.

## Application-area format

Offsets below are relative to the start of the app area at flash `0x4000`.

- `0x000` — 32-byte `app_area_head` directory record;
- further 32-byte records describe `app.bin`, `cfg_tool.bin` and region entries;
- `0x120` — the XIP application image. Its first byte is executed/mapped as
  address `0x02000120`;
- application slot length: `0x9d740` bytes;
- after the padded app: `cfg_tool.bin`;
- after the main directory area: a nested `cfg` directory containing
  `eq_cfg_hw.bin`;
- the whole directory/app/config region is transformed with the JieLi SFC/ENC
  stream cipher using chip key `0x980F`;
- 32-byte records use CRC-16/CCITT (polynomial `0x1021`, initial zero).

`tools/mkapparea.py` implements exactly this subset and is byte-tested against
the hardware-proven packager output. It does not build vendor `.fwsc` update
packages; direct UBOOT flashing is the supported path here.

## Mask-ROM UBOOT protocol

UBOOT is a USB mass-storage bulk-only transport device with 16-byte vendor
CDBs. Commands used by this SDK:

| command | name | stage |
| ---: | --- | --- |
| `FB06` | WRITE_MEMORY | ROM |
| `FD07` | READ_MEMORY | ROM |
| `FB08` | JUMP | ROM |
| `FC09` | READ_KEY | loader |
| `FC0A` | GET_ONLINE_DEVICE | loader |
| `FD05` | READ_FLASH | loader |
| `FB01` | ERASE_SECTOR | loader |
| `FB04` | WRITE_FLASH | loader |

The RAM loader is uploaded to `0x1c02000` and started with `JUMP`. Correct chip
key proof is `0x980F`; correct embedded-flash size proof is flash ID low byte
`0x14`. Flash sectors are 4 KiB and flash writes use 512-byte chunks.

## Vendor OTA format (research note)

The stock update path uses `.fwsc`/UFW packages pulled by the device over USB
MIDI SysEx. The logical package contains a ciphered SYD header, 80-byte file
records, `flash.bin` and an OTA loader. The vendor update engine compares file
records, erases planned regions, writes descending 512-byte chunks, verifies
CRCs, then reboots.

This SDK intentionally does not implement or recommend the vendor OTA path as
the first workflow: direct UBOOT flashing is simpler, independently verifiable,
and does not require serving a vendor-format update session.

## Boot/recovery lessons

- The boot head and mask ROM are separate from the app area; do not touch the
  boot head for ordinary app development.
- `control_demo` includes two recovery affordances: console `uboot yes` and a
  5-second footswitch hold.
- It also implements a boot guard: repeated boots that never reach 6 seconds
  drop back to UBOOT.
- SRAM can survive warm resets. The research builds used `.noinit` breadcrumbs
  and post-mortem memory reads for boot debugging.
- Reading MMIO `0x11900` in a UBOOT session killed the session.
- ADC measurement in ROM UBOOT is useless for this board (channels read 1023);
  control measurements must be done in-app.
