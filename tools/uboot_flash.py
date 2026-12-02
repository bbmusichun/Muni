#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Flash a Mini Universe application-area image through the chip's ROM UBOOT.

Default invocation is a dry run. A flash write requires --write and, unless
--no-backup is explicitly given, first reads the whole 1 MiB flash into a local
backup file. Only [0x4000,0xA3000) is ever erased or written; the boot head
[0,0x4000) is outside every write path in this tool.

macOS normally needs sudo because the kernel mass-storage driver holds the
device: sudo python3 tools/uboot_flash.py build/control_demo_apparea.bin --write
"""
import argparse
import hashlib
import struct
import sys
import time
from datetime import datetime
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from uboot_probe import open_uboot, ScsiError

LOADER_AT, LOADER_SIZE = 0x1C02000, 24064
SECTOR, IO = 0x1000, 512
WRITE_FROM, WRITE_TO = 0x4000, 0xA3000
FLASH_SIZE = 1 << 20
EXPECTED_CHIP_KEY = 0x980F
EXPECTED_LOADER_SHA256 = "d41da6126760c9d66660bcc0cac8d27d221806c5e369a8036921efe68dca5376"

WRITE_MEMORY, JUMP = 0xFB06, 0xFB08
READ_KEY, ONLINE_DEVICE, READ_FLASH = 0xFC09, 0xFC0A, 0xFD05
ERASE_SECTOR, WRITE_FLASH = 0xFB01, 0xFB04

MAGIC = bytes.fromhex("c3cfc0e8ced2b0aec4e3a3acd3f1c1d6")


def crc16(data, crc=0):
    for byte in data:
        crc ^= byte << 8
        for _ in range(8):
            crc = ((crc << 1) ^ 0x1021) & 0xFFFF if crc & 0x8000 else (crc << 1) & 0xFFFF
    return crc


def cipher(data):
    crc = crc16(b"\xff\xff", 0xFFFF)
    out = bytearray(data)
    for i in range(len(out)):
        crc = crc16(MAGIC[i % 16:i % 16 + 1], crc)
        out[i] ^= crc & 0xFF
    return bytes(out)


def cdb(op, args):
    return (op.to_bytes(2, "big") + args).ljust(16, b"\xff")


class Flasher:
    def __init__(self, dev):
        self.dev = dev

    def cmd(self, op, args, out=None, in_len=0, timeout=2000):
        return self.dev.msc.execute(cdb(op, args), out, in_len, timeout)

    def cmd_answer(self, op, args, timeout=2000):
        data = self.cmd(op, args, None, 16, timeout)
        if len(data) != 16 or int.from_bytes(data[:2], "big") != op:
            raise ScsiError(f"cmd {op:04x}: bad answer {data.hex()}")
        return data[2:]

    def mem_write(self, addr, data):
        crc = crc16(data)
        self.cmd(WRITE_MEMORY, struct.pack(">IHB", addr, len(data), 0) + crc.to_bytes(2, "little"), out=bytes(data))

    def jump(self):
        try:
            self.cmd_answer(JUMP, struct.pack(">IH", LOADER_AT, 1))
        except ScsiError:
            pass  # the answer can be lost; READ_KEY is the proof that the loader runs

    def chip_key(self):
        answer = self.cmd_answer(READ_KEY, struct.pack(">I", 0xAC6900))
        key = cipher(bytes([answer[5], answer[4]]))
        return key[0] | key[1] << 8

    def keepalive(self):
        return int.from_bytes(self.cmd_answer(ONLINE_DEVICE, b"")[2:6], "little")

    def flash_read(self, addr, n):
        data = self.cmd(READ_FLASH, struct.pack(">IH", addr, n), in_len=n)
        if len(data) != n:
            raise ScsiError(f"flash read at {addr:#x}: {len(data)} of {n} bytes")
        return data

    def erase_sector(self, addr):
        self.cmd_answer(ERASE_SECTOR, struct.pack(">I", addr), timeout=5000)

    def flash_write(self, addr, data):
        crc = crc16(data)
        self.cmd(WRITE_FLASH, struct.pack(">IHB", addr, len(data), 0) + crc.to_bytes(2, "little"), out=bytes(data))

    def write_sector(self, addr, data):
        for _ in range(3):
            self.erase_sector(addr)
            for off in range(0, SECTOR, IO):
                self.flash_write(addr + off, data[off:off + IO])
            got = b"".join(self.flash_read(addr + off, IO) for off in range(0, SECTOR, IO))
            if got == data:
                return
        raise RuntimeError(f"sector {addr:#x} reads back differently after 3 attempts")


def checked_image(path):
    img = path.read_bytes()
    if not img or len(img) % SECTOR:
        raise SystemExit(f"{path}: image must be non-empty and a whole number of 4 KiB sectors")
    if WRITE_FROM + len(img) > WRITE_TO:
        raise SystemExit(f"{path}: {len(img)} bytes does not fit the app area")
    return img


def checked_loader(path):
    try:
        loader = path.read_bytes()
    except OSError:
        raise SystemExit(f"{path}: missing; run `python3 scripts/fetch_vendor.py` first")
    digest = hashlib.sha256(loader).hexdigest()
    if len(loader) != LOADER_SIZE or digest != EXPECTED_LOADER_SHA256:
        raise SystemExit(f"{path}: wrong loader (size {len(loader)}, sha256 {digest}); refusing to continue")
    return loader


def start_loader(f, loader):
    print("device open, uploading pinned wl82loader.bin to RAM...")
    for off in range(0, len(loader), IO):
        f.mem_write(LOADER_AT + off, loader[off:off + IO])
    key = None
    for _ in range(3):
        f.jump()
        try:
            key = f.chip_key()
            break
        except ScsiError:
            pass
    if key is None:
        raise SystemExit("ERROR: the loader did not start")
    flash_id = f.keepalive()
    print(f"loader running: chip key {key:#06x}, flash id {flash_id:#08x}")
    if key != EXPECTED_CHIP_KEY:
        raise SystemExit(f"REFUSED: chip key is {key:#06x}, not {EXPECTED_CHIP_KEY:#06x}")
    if flash_id & 0xFF != 0x14:
        raise SystemExit(
            f"REFUSED: flash id {flash_id:#08x} is not the 1 MiB part. "
            "The loader cannot see flash reliably; power-cycle and retry in a clean UBOOT session."
        )


def backup_flash(f, path):
    path.parent.mkdir(parents=True, exist_ok=True)
    print(f"backing up the whole 1 MiB flash to {path} before any write...")
    tmp = path.with_suffix(path.suffix + ".partial")
    t0 = time.time()
    with tmp.open("wb") as out:
        for addr in range(0, FLASH_SIZE, IO):
            out.write(f.flash_read(addr, IO))
            if addr and addr % 0x10000 == 0:
                print(f"  backup {addr // 0x10000 * 64} KiB ({time.time() - t0:.0f}s)", flush=True)
    tmp.replace(path)
    print(f"backup complete: {path} sha256 {hashlib.sha256(path.read_bytes()).hexdigest()}")


def write_image(f, img):
    nsec = len(img) // SECTOR
    print(f"writing {nsec} sectors to [0x{WRITE_FROM:x}, 0x{WRITE_FROM + len(img):x})...")
    t0 = time.time()
    for i in range(nsec):
        addr = WRITE_FROM + i * SECTOR
        f.write_sector(addr, img[i * SECTOR:(i + 1) * SECTOR])
        if (i + 1) % 16 == 0 or i + 1 == nsec:
            print(f"  {i + 1}/{nsec} sectors verified ({time.time() - t0:.0f}s)", flush=True)
    print(f"DONE: {nsec} sectors written and verified in {time.time() - t0:.0f}s")
    print("power-cycle the pedal, or use tools/uboot_reset.py, to boot the new firmware")


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("image", type=Path)
    parser.add_argument("--write", action="store_true", help="really erase/write flash; without this the tool only checks inputs")
    parser.add_argument("--loader", type=Path, default=Path(__file__).resolve().parent.parent / "vendor" / "wl82loader.bin")
    parser.add_argument("--backup", type=Path, help="backup path (default backups/miniuniverse-flash-TIMESTAMP.bin)")
    parser.add_argument("--no-backup", action="store_true", help="skip the pre-write backup (not recommended)")
    args = parser.parse_args(argv)

    img = checked_image(args.image)
    digest = hashlib.sha256(img).hexdigest()
    print(f"payload {len(img)} bytes, {len(img) // SECTOR} sectors, sha256 {digest}")
    print(f"write window if --write is used: [0x{WRITE_FROM:x}, 0x{WRITE_FROM + len(img):x})")
    loader = checked_loader(args.loader)
    if not args.write:
        print("dry run only: image and loader checks passed; add --write to flash")
        return 0

    dev = open_uboot(wait=5)
    f = Flasher(dev)
    start_loader(f, loader)
    if not args.no_backup:
        backup = args.backup
        if backup is None:
            stamp = datetime.now().strftime("%Y%m%d-%H%M%S")
            backup = Path(__file__).resolve().parent.parent / "backups" / f"miniuniverse-flash-{stamp}.bin"
        backup_flash(f, backup)
    else:
        print("WARNING: --no-backup given; no recovery image is being saved")
    write_image(f, img)
    return 0


if __name__ == "__main__":
    sys.exit(main())
