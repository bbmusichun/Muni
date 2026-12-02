# First-entry research: Mini Universe → ROM UBOOT

Date: 2026-12-02. Scope: the first transition from factory Mini Universe
firmware to JieLi mask-ROM USB download mode. This is a research note, not
permission to probe or flash the hardware.

## Target facts from this repository

- Target: M-VAVE Mini Universe / DIG-REVERB, JieLi AC7911B8, AC791N/WL82
  family, 1 MiB in-package flash.
- Normal USB identity: `DIG-REVERB`.
- Vendor OTA loader identity: `4D4A:4155`.
- Mask-ROM UBOOT identity: `4C4A:8057`, expected inquiry family WL82.
- The pedal has no battery. It is powered from USB-C, or from the 9 V adapter
  with the input jack inserted.
- PB1 is the rotary wiper. The configured long-press reset is PB1 low for
  about 8 seconds; this is a reset input, **not evidence of a UBOOT strap**.
- The footswitch long-hold and `uboot yes` commands are implemented by Muni
  firmware; they are not established as factory-firmware entry methods.

See [HARDWARE.md](HARDWARE.md) and [REVERSE-ENGINEERING.md](REVERSE-ENGINEERING.md).

## Findings from GitHub

### 1. JieLi USB_KEY is the strongest hardware-entry candidate

`kagaimiq/jielie` documents the mask-ROM USB_KEY sequence:

- 16-bit value `0x16EF`, MSB first;
- D+ is the clock, D− is data, sampled on the rising clock edge;
- approximately 50 kHz is a documented working rate;
- repeat until the chip acknowledges by pulling both lines low for
  approximately 1–2 ms;
- after ACK, the ROM measures 1 ms USB SOF timing on D+ before enumeration.

Primary sources:

- https://github.com/kagaimiq/jielie/blob/main/isp/usb/usb-key.md
- https://github.com/kagaimiq/jl-uboot-tool/blob/main/docs/how-to-enter-uboot.md

This is a chip-family mechanism, not yet a hardware-verified procedure on this
specific Mini Universe revision. Do not connect GPIO directly to USB data
lines based only on the protocol description.

### 2. FM-1 Transporter demonstrates a useful RP2040 bridge architecture

https://github.com/kurogedelic/FM-1-transporter

This project has been tested on M-VAVE FM-1 hardware. A XIAO RP2040 drives the
JieLi USB_KEY sequence, then acts as the USB host for ROM UBOOT. The Mac talks
to the RP2040 over a serial CDC link; the Mac does not need to claim the
JieLi mass-storage interface directly.

Its README specifies D+, D− and GND, with no VBUS, because the FM-1 has a
battery. The Mini Universe has no battery, so its independent power
arrangement differs: 9 V plus an inserted input jack is one documented
power source. A Mini Universe adapter must preserve correct USB-C data,
VBUS/CC and power isolation; the FM-1 wiring must not be copied blindly.

The existing Transporter firmware/client is FM-1-specific:

- its UI expects the FM-1 flash identity and package;
- its write guard ends at `0x93000`;
- the Muni application payload extends to `0xA2000`.

Therefore it is a useful code and architecture reference, but **not a
drop-in flasher for Muni**. A Muni-specific bridge/client would need an
independent device identity check and the exact Muni application range.

### 3. FM-1 / SMK key combinations are not transferable

https://github.com/jvitkauskas/m-bootloader

The REC / SEQ REC / PLAY / OCT key combinations documented there are for
FM-1 and SMK-37 hardware and for that project's installed bootloader. The
Mini Universe has different controls and board wiring. Do not try those
combinations on the Mini Universe.

### 4. Do not short external-flash pins

The Mini Universe target is documented as AC7911B8 with in-package flash.
Do not apply recovery advice for external-flash AC79 development boards,
including MISO-to-ground or SPI flash pin shorts.

Related analysis:
https://github.com/acidsound/smk37pro-acidsound-mod/blob/main/docs/internal-recovery-entry.md

That SMK-37 note also distinguishes PB1's configured long-press reset from
a boot-mode selector. It is a useful warning, but its board-level findings
are not proof of Mini Universe routing.

### 5. macOS direct SCSI access is a separate risk

The SMK recovery research documents a current-macOS limitation where the
kernel mass-storage stack holds the UBOOT interface and a userland libusb
claim may fail even with sudo. It describes a serial bridge as an alternative.

Reference:
https://github.com/acidsound/smk37pro-acidsound-mod/blob/main/docs/forced-recovery-plan.md

This is not a measured result on this exact Mini Universe/Mac combination.
Consequently `sudo` must not be presented as a guaranteed fix for
`tools/uboot_probe.py`. First use macOS only for passive USB identity
observation. If direct interface claim fails, stop; do not disable SIP or
unload system drivers as an improvised workaround.

## Current decision

1. Build and validate Muni on the Mac without connecting the pedal.
2. With the pedal powered normally, record its USB identity only.
3. Do not send undocumented SysEx, short pins, or attempt button combinations.
4. To enter ROM UBOOT from factory firmware, investigate a properly isolated
   USB_KEY bridge adapted to this board, or obtain a Linux/Windows SCSI host
   plus a validated entry adapter.
5. Before any write, obtain a complete 1 MiB backup and validate two matching
   reads. Keep the existing Muni flasher's chip-key, flash-ID, loader-hash,
   range and read-back guards.

No GitHub project found in this search proves a one-button factory UBOOT entry
for the Mini Universe. The USB_KEY route is the best-supported next research
path, but must be proven on the exact hardware before any flash operation.
