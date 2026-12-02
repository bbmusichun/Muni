# Building and flashing safely

Flashing is the dangerous part of this project. Build and dry-run freely. Write
flash only when you have deliberately chosen to do so.

## Hard safety rules

1. Never write outside the application area `[0x4000, 0xA3000)`.
2. Never write the boot head `[0, 0x4000)` with this SDK. The tools here do not
   contain a code path for it.
3. Do not mix GPIO-arming/probing writes and flash writes in one UBOOT session.
   In testing those register writes left the loader unable to talk to flash.
   Power-cycle and start a clean UBOOT session before flashing.
4. `tools/uboot_flash.py` must refuse unexpected chip keys or flash IDs. Do not
   patch those checks out.
5. A live UBOOT session is valuable. If a write or verify fails, preserve the
   session and record the exact output instead of power-cycling or retrying
   blindly.
6. Verify what an image contains before flashing it. A filename is not evidence.

## Prerequisites

- macOS or Linux with Python 3;
- `libusb` on macOS (`brew install libusb`); flashing normally needs `sudo`
  because macOS claims the mass-storage interface;
- `pip install -r requirements.txt` for the serial capture/calibration tools.

The compiler is the open-source pi32v2 LLVM toolchain. It is downloaded as a
pinned, checksummed release archive into gitignored `.toolchain/`; it is not
committed or redistributed.

## Build

```sh
git clone --recursive <this-repo-url>
cd miniuniverse-open
make control_demo
```

Outputs:

- `build/control_demo.bin` — raw XIP application;
- `build/control_demo_apparea.bin` — encrypted, sector-padded payload for
  flash `[0x4000,0xA3000)`.

`make control_demo` runs three separate steps: download the pinned open
toolchain into `.toolchain/`, download the three tiny external packaging/loader
inputs into `vendor/` with hash checks, and compile/package the app.

## Dry-run the flasher

```sh
python3 tools/uboot_flash.py build/control_demo_apparea.bin
```

Without `--write` this checks only the image and pinned loader. It does not open
the pedal or touch flash.

## Enter ROM UBOOT

Once `control_demo` is installed, either:

- open its CDC console and send `uboot yes`; or
- hold the footswitch for 5 seconds.

The pedal should enumerate as USB `4c4a:8057` (`WL80UBOOT1.00`/`WL82 UBOOT`).
Do not unplug or power-cycle while a good UBOOT session is available.

If the installed firmware cannot boot, the fallbacks are the boot-guard, the
mask-ROM keying path, or the RP2040 “transporter” hardware recovery described
in the references. Those are recovery procedures, not the normal workflow.

## Write flash

```sh
sudo python3 tools/uboot_flash.py build/control_demo_apparea.bin --write
```

The tool then:

1. checks the pinned `wl82loader.bin` SHA-256;
2. uploads it to RAM and requires chip key `0x980F` plus the 1 MiB flash ID;
3. backs up the whole 1 MiB flash into `backups/` unless `--no-backup` was
   explicitly supplied;
4. erases, writes and reads back every 4 KiB sector of the app area;
5. refuses every write outside `[0x4000,0xA3000)` by construction.

When run through `sudo`, backup files may be root-owned. Copy or `chown` them
before unplugging anything.

## Boot the result

Either power-cycle the pedal or try:

```sh
sudo python3 tools/uboot_reset.py
```

`uboot_reset.py` clears the USB-update mailbox and triggers the chip reset bit.
It preserves warm SRAM, which is useful for post-mortem debugging, but a normal
power-cycle is the simpler acceptance test.

## If something goes wrong

- No USB device: check power first. USB-C power alone boots the pedal; otherwise
  use 9 V **and** insert the input jack.
- Flasher says no `WL80UBOOT` device: the pedal is not in ROM UBOOT or another
  process/driver owns it.
- Flash ID low byte is not `0x14`: power-cycle into a clean UBOOT session; do
  not continue.
- A write/verify failure: stop, keep the session alive, and save the exact
  terminal output.
