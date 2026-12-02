# Building and flashing safely

Flashing is the dangerous part of this project. Build and dry-run freely. Write
flash only when you have deliberately chosen to do so.

For the exact macOS first-install sequence, see
[MACOS-INSTALL.md](MACOS-INSTALL.md).

## Hard safety rules

1. Never write outside the application area `[0x4000, 0xA3000)`.
2. Never write the boot head `[0, 0x4000)`. The normal application flasher
   has no code path for it.
3. Do not mix GPIO-arming/probing writes and flash writes in one UBOOT session.
   In testing those register writes left the loader unable to talk to flash.
   Start a clean UBOOT session before flashing.
4. `tools/uboot_flash.py` must refuse unexpected chip keys, flash IDs, loader
   hashes or image geometry. Do not patch those checks out.
5. A live UBOOT session is valuable. If a write or verify fails, preserve the
   session and record the exact output instead of power-cycling or retrying
   blindly.
6. Verify the image and its hash. A filename is not evidence.
7. Never flash unless the user explicitly authorises that exact write in the
   current conversation. A request to prepare or build firmware is not
   permission to write it to hardware.

## Prerequisites

- macOS or Linux with Python 3;
- Git and a working shell;
- on macOS, Homebrew `libusb` (`brew install libusb`) for UBOOT USB access;
- the pinned pi32v2 LLVM toolchain, installed automatically by the build;
- pinned external build inputs, fetched and SHA-256 checked automatically.

The compiler is the open-source pi32v2 LLVM toolchain. It is downloaded into
gitignored `.toolchain/`; it is not committed or redistributed. Build inputs
and the UBOOT loader are downloaded into gitignored `vendor/`.

## Build the Mini Universe audio test

```sh
git clone https://github.com/bbmusichun/Muni.git
cd Muni
make test
make audio_test
```

Outputs:

- `build/audio_test.bin` — raw application image;
- `build/audio_test_apparea.bin` — encrypted, sector-padded payload for the
  Mini Universe application area.

## Dry-run the flasher

```sh
python3 tools/uboot_flash.py build/audio_test_apparea.bin
```

Without `--write`, this validates the image and pinned loader only. It does
not open the pedal or touch flash.

## Enter ROM UBOOT

The following entry methods are implemented by Muni firmware once it is
already installed:

- open its CDC console and send `uboot yes`; or
- hold the footswitch for 5 seconds.

The device should then enumerate as USB `4c4a:8057`
(`WL80UBOOT1.00` / `WL82 UBOOT`).

**First installation from factory firmware is a separate unresolved gate.**
The above Muni commands cannot be assumed to exist on factory firmware. Do not
try undocumented button combinations or reset sequences. Confirm the
factory-firmware entry method for this exact Mini Universe hardware before
proceeding.

If macOS reports that the UBOOT disk is unreadable, choose Ignore. Never
initialise or format it.

## Read-only UBOOT probe

Once the device is independently confirmed in ROM UBOOT:

```sh
sudo python3 tools/uboot_probe.py
```

This opens/claims the USB interface and confirms that the UBOOT device can be
opened. It does not upload the flash loader or write flash.

## Write flash

Only after explicit user approval for the exact operation:

```sh
sudo python3 tools/uboot_flash.py build/audio_test_apparea.bin --write
```

The tool:

1. checks the pinned `wl82loader.bin` SHA-256;
2. uploads it to RAM and requires chip key `0x980F` plus the expected 1 MiB
   flash ID;
3. backs up the complete 1 MiB flash into `backups/` by default;
4. erases, writes and reads back every 4 KiB sector of the application payload;
5. refuses every write outside `[0x4000,0xA3000)` by construction.

Never use `--no-backup` and never bypass a safety check. The current verified
audio payload is 647,168 bytes (158 sectors), SHA-256
`332c1a254c2b3dac7db2571433e202e08b8402138046f383add9810291473086`, so its
actual write interval is `[0x4000,0xA2000)`.

## Boot and test

After a successful write and read-back verification, power-cycle normally.
Keep the audio output disconnected from a loud amplifier or set the monitor
volume very low. Follow [AUDIO-TEST.md](AUDIO-TEST.md).

A successful build or flash is not hardware proof. The audio test remains
unverified until a reference tone is heard and the input telemetry responds
on the physical Mini Universe.
