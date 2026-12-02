# macOS first-install checklist — Mini Universe audio test

This guide is for the M-VAVE Mini Universe / DIG-REVERB and the Muni
`audio_test` build. It deliberately separates building, passive device
identification, backup and writing. Do not skip the gates.

## Current evidence

- Host DSP/control/package tests: **passed** in GitHub Actions.
- Mini Universe audio firmware cross-build: **passed**.
- Application-area package dry-run: **passed** against the pinned loader.
- Physical audio input/output: **not yet tested**.
- First entry into ROM UBOOT from the factory Mini Universe firmware:
  **not yet established by this repository**. The footswitch/CDC commands
  described below are available only after Muni firmware is already running.
  Do not assume they work on the factory firmware.

## A. Prepare macOS

Open Terminal and check the Mac:

```sh
sw_vers
uname -m
python3 --version
git --version
```

Install Homebrew only if it is not already present. The UBOOT USB tool needs
libusb:

```sh
brew install libusb
```

The firmware build itself downloads a pinned pi32v2 LLVM toolchain and pinned
external build inputs automatically. The toolchain installer supports Apple
Silicon (`arm64`) and Intel (`x86_64`) macOS. Downloads are SHA-256 checked.

## B. Get the source and build

```sh
git clone https://github.com/bbmusichun/Muni.git
cd Muni
make test
make audio_test
```

Expected outputs:

- `build/audio_test.bin` — raw application image;
- `build/audio_test_apparea.bin` — encrypted, sector-padded application-area
  payload.

The build fetches the pinned `wl82loader.bin`, `iis.bc` and packaging inputs
into the ignored `vendor/` directory. Do not commit these downloaded files.

## C. Validate the package — no pedal required

Run the flasher without `--write`:

```sh
python3 tools/uboot_flash.py build/audio_test_apparea.bin
```

This is a dry run. It validates the image geometry and the pinned loader. It
does not open the pedal, back up flash, erase flash or write flash.

The currently verified audio payload is 647,168 bytes (158 x 4 KiB sectors),
SHA-256:

```
332c1a254c2b3dac7db2571433e202e08b8402138046f383add9810291473086
```

Its actual write interval is `[0x4000, 0xA2000)`, within the tool's permitted
application region `[0x4000, 0xA3000)`. The boot head
`[0x0000, 0x4000)` is never written.

## D. Identify ROM UBOOT without writing

Only after a verified method has placed the Mini Universe in ROM UBOOT, check
whether macOS sees USB vendor/product ID `4C4A:8057` (often named
`WL80UBOOT1.00` or `WL82 UBOOT`):

```sh
system_profiler SPUSBDataType
```

If macOS says the disk is unreadable, choose **Ignore**. Never initialise,
erase or format it.

**macOS SCSI caveat:** another AC791N/WL82 recovery project reports that the
current macOS mass-storage driver can prevent a userland `libusb_claim_interface`,
even with sudo. This exact Mini Universe/Mac combination has not been tested.
Do not assume sudo will solve it, and do not disable SIP or unload system
drivers. The Muni `tools/uboot_probe.py` is a direct libusb claimant; use it
only as a diagnostic attempt after the device is visibly in UBOOT. If it fails
to claim the interface, stop and preserve the exact error. A serial RP2040
bridge is a candidate alternative, but the available FM-1 Transporter is not
a drop-in Muni flasher because its flash range and package checks are FM-1-specific.

See [UBOOT-ENTRY-RESEARCH.md](UBOOT-ENTRY-RESEARCH.md) for the GitHub research.

**Important first-install gate:** the Muni CDC command `uboot yes` and the
5-second footswitch hold are implemented in Muni firmware. They are not a
verified way to enter UBOOT from the factory firmware. Until the factory
entry method is independently confirmed for this exact Mini Universe board,
stop here; do not experiment with undocumented button combinations or rapid
power cycles.

## E. Backup and write — separate approval required

A real write is not part of preparation. Do not run this until the user has
explicitly approved the exact flash operation in the current conversation and
the device identity/flash ID have been checked.

The guarded command, when authorised, is:

```sh
sudo python3 tools/uboot_flash.py build/audio_test_apparea.bin --write
```

The flasher checks the pinned loader, requires chip key `0x980F` and the
expected 1 MiB flash family, backs up the complete 1 MiB flash before erasing,
then writes and verifies each 4 KiB application sector. Never use
`--no-backup`; never bypass a failed check.

If any write or verify operation fails, do not power-cycle or retry blindly.
Keep the session alive and save the complete terminal output.

## F. After a successful write

Power-cycle normally only after the flasher reports that all sectors were
written and verified. Keep the pedal output disconnected from a loud amplifier
or set the monitor volume very low for the first audio test.

See [AUDIO-TEST.md](AUDIO-TEST.md) for the serial console commands and
acceptance checks. A successful build or flash is not proof that the analog
audio path works; SB0 passes only after the reference tone is heard and input
telemetry responds on the physical pedal.
