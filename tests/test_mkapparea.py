#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Host tests for tools/mkapparea.py. No hardware involved."""
import hashlib
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "tools"))
import mkapparea


def dummy_app():
    app = bytearray((i * 37 + 11) & 0xFF for i in range(8192))
    marker = b"OP-PRODUCT:TEST-PLACEHOLDER"
    app[1000:1032] = marker + b"\0" * (32 - len(marker))
    return bytes(app)


class MkAppAreaTests(unittest.TestCase):
    def test_crc16_ccitt_zero_init_known_vector(self):
        # CRC-16/CCITT polynomial 0x1021 with the format's zero initial value.
        self.assertEqual(mkapparea.crc16(b"123456789"), 0x31C3)

    def test_payload_is_byte_exact_against_hardware_proven_format(self):
        cfg = ROOT / "vendor" / "cfg_tool.bin"
        eq = ROOT / "vendor" / "eq_cfg_hw.bin"
        if not cfg.exists() or not eq.exists():
            self.fail("vendor files missing; run `python3 scripts/fetch_vendor.py`")
        app = mkapparea.with_product(dummy_app(), "MU-CONTROL-01")
        region = mkapparea.app_area(app, cfg.read_bytes(), eq.read_bytes())
        payload = region + b"\xff" * ((-len(region)) % mkapparea.SECTOR)
        self.assertEqual(len(payload), 647168)
        self.assertEqual(hashlib.sha256(payload).hexdigest(),
                         "847119b99d6607f1035d4c464f691ee1e3230be5d9ece1ea8a75136aa71e172e")

    def test_product_field_must_be_unique(self):
        with self.assertRaises(ValueError):
            mkapparea.with_product(dummy_app() + b"OP-PRODUCT:second", "X")

    def test_too_large_app_is_refused(self):
        with self.assertRaises(ValueError):
            mkapparea.app_area(b"x" * (mkapparea.APP_SLOT + 1), b"cfg", b"eq")

    def test_output_is_sector_padded_when_written(self):
        cfg = ROOT / "vendor" / "cfg_tool.bin"
        eq = ROOT / "vendor" / "eq_cfg_hw.bin"
        if not cfg.exists() or not eq.exists():
            self.fail("vendor files missing; run `python3 scripts/fetch_vendor.py`")
        with tempfile.TemporaryDirectory() as td:
            app_path = Path(td) / "app.bin"
            out_path = Path(td) / "out.bin"
            app_path.write_bytes(dummy_app())
            argv = [str(app_path), str(out_path), "--product", "MU-CONTROL-01"]
            mkapparea.main(argv)
            data = out_path.read_bytes()
            self.assertEqual(len(data) % mkapparea.SECTOR, 0)


if __name__ == "__main__":
    unittest.main()
