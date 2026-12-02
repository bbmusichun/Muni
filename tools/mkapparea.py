#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Build a Mini Universe application-area flash payload.

The output is the encrypted content of flash range [0x4000, 0xA3000), padded to
whole 4 KiB sectors. It deliberately does not contain the boot head [0,0x4000).
The format implemented here is the reverse-engineered JieLi application directory
documented in docs/REVERSE-ENGINEERING.md; this implementation is original to
this project.
"""
import argparse
import hashlib
import struct
import sys
from pathlib import Path

CHIP_KEY = 0x980F
XIP_APP_ENTRY = 0x02000120
APP_AREA_END = 0xA3000
APP_SLOT = 0x9D740
SECTOR = 0x1000
PRODUCT_MARK = b"OP-PRODUCT:"

# Region records present in the pedal-family application area. The 16-byte name
# fields include the bytes used by the vendor packer and are part of the format.
REGIONS = (
    (0xA3000, 0x1B000, 0x12, 0x81, 0, bytes.fromhex("564d00ffffffffffffffffff00800000")),
    (0x00000, APP_AREA_END, 0x92, 0x82, 0, bytes.fromhex("5052435400ffffffffffffff434f4445")),
    (0xBE000, 0x01000, 0x92, 0x81, 0, bytes.fromhex("4254494600ffffffffffffff4155544f")),
    (0xBF000, 0x40000, 0x92, 0x81, 1, b"USR"),
)


def crc16(data, crc=0):
    """CRC-16/CCITT with polynomial 0x1021 and initial value zero."""
    for byte in data:
        crc ^= byte << 8
        for _ in range(8):
            if crc & 0x8000:
                crc = ((crc << 1) ^ 0x1021) & 0xFFFF
            else:
                crc = (crc << 1) & 0xFFFF
    return crc


def enc(buf, offset, size, key=0xFFFF):
    """Apply the JieLi ENC byte stream in place."""
    for i in range(size):
        buf[offset + i] ^= key & 0xFF
        key = ((key << 1) ^ (0x1021 if key & 0x8000 else 0)) & 0xFFFF


def sfc(buf, base, key=CHIP_KEY):
    """Apply the flash-content cipher: ENC per 32-byte block, offset-mixed key."""
    for offset in range(0, len(buf), 32):
        enc(buf, offset, min(len(buf) - offset, 32), key ^ ((offset - base) >> 2))


def record_name(name):
    if isinstance(name, bytes) and len(name) == 16:
        return name
    raw = name if isinstance(name, bytes) else name.encode("ascii")
    return raw + b"\0" + b"\xff" * (15 - len(raw))


def entry(data_crc, offset, size, flags, reserved, index, name):
    """One 32-byte JieLi file/directory record."""
    nm = record_name(name)
    body = struct.pack("<HIIBBH16s", data_crc, offset & 0xFFFFFFFF,
                       size & 0xFFFFFFFF, flags, reserved, index, nm)
    return struct.pack("<H", crc16(body)) + body


def with_product(app, product):
    """Patch the single OP_PRODUCT identity field in a compiled app."""
    first = app.find(PRODUCT_MARK)
    if first < 0 or app.find(PRODUCT_MARK, first + 1) >= 0:
        raise ValueError('app must contain exactly one "OP-PRODUCT:" field')
    try:
        encoded = product.encode("ascii")
    except UnicodeEncodeError as exc:
        raise ValueError("product must be ASCII") from exc
    field = PRODUCT_MARK + encoded
    if len(field) > 31:
        raise ValueError("product is too long for the 32-byte OP_PRODUCT field")
    out = bytearray(app)
    out[first:first + 32] = field + b"\0" * (32 - len(field))
    return bytes(out)


def app_area(app, cfg_tool, eq_cfg):
    """Return the encrypted application-area content before sector padding."""
    if len(app) > APP_SLOT:
        raise ValueError(f"app is {len(app)} bytes; the XIP slot holds {APP_SLOT}")
    app = app + b"\xff" * (APP_SLOT - len(app))

    directory_end = 0x120 + APP_SLOT + len(cfg_tool)
    area = bytearray(b"\xff" * directory_end)
    area[0x120:0x120 + APP_SLOT] = app
    area[0x120 + APP_SLOT:directory_end] = cfg_tool

    records = [
        entry(crc16(app), 0x120, APP_SLOT, 0x82, 0xFF, 0, "app.bin"),
        entry(crc16(cfg_tool), 0x120 + APP_SLOT, len(cfg_tool), 0x82, 0xFF, 0, "cfg_tool.bin"),
    ]
    records.extend(entry(0xFFFF, addr, size, flags, reserved, index, name)
                   for addr, size, flags, reserved, index, name in REGIONS)
    area[32:32 + 32 * len(records)] = b"".join(records)
    area[0:32] = entry(crc16(area[32:directory_end]), XIP_APP_ENTRY, directory_end,
                       0x83, 0xFF, 0, "app_area_head")

    eq_record = entry(crc16(eq_cfg), 0x40, len(eq_cfg), 0x82, 0xFF, 1, "eq_cfg_hw.bin")
    cfg_body = eq_record + eq_cfg
    cfg_dir = entry(crc16(cfg_body), 0x20, 0x20 + len(cfg_body), 0x83, 0xFF, 1, "cfg")

    region = bytearray(area + cfg_dir + cfg_body)
    sfc(region, 0, CHIP_KEY)
    if 0x4000 + len(region) > APP_AREA_END:
        raise ValueError(f"application area ends at 0x{0x4000 + len(region):x}, past 0x{APP_AREA_END:x}")
    return bytes(region)


def load_vendor(root):
    vendor = root / "vendor"
    try:
        cfg_tool = (vendor / "cfg_tool.bin").read_bytes()
        eq_cfg = (vendor / "eq_cfg_hw.bin").read_bytes()
    except OSError as exc:
        raise SystemExit(f"{exc.filename}: missing; run `python3 scripts/fetch_vendor.py` first")
    return cfg_tool, eq_cfg


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("app", type=Path, help="compiled raw XIP app image")
    parser.add_argument("out", type=Path, help="output app-area payload")
    parser.add_argument("--product", default="MU-CONTROL-01", help="ASCII product identity, at most 20 characters")
    args = parser.parse_args(argv)

    root = Path(__file__).resolve().parent.parent
    try:
        app = with_product(args.app.read_bytes(), args.product)
        cfg_tool, eq_cfg = load_vendor(root)
        region = app_area(app, cfg_tool, eq_cfg)
    except ValueError as exc:
        raise SystemExit(f"mkapparea: {exc}")

    payload = region + b"\xff" * ((-len(region)) % SECTOR)
    args.out.parent.mkdir(parents=True, exist_ok=True)
    args.out.write_bytes(payload)
    digest = hashlib.sha256(payload).hexdigest()
    print(f"{args.out}: {len(payload)} bytes ({len(payload) // SECTOR} sectors), sha256 {digest}")


if __name__ == "__main__":
    main()
