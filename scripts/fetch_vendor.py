#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Download the small external binary inputs needed to package and flash firmware.

Nothing downloaded here is committed. Every file is fetched from its upstream
project at a pinned revision and installed only if size and SHA-256 match.
"""
from hashlib import sha256
from pathlib import Path
from urllib.request import urlopen
import sys

ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / "vendor"

FILES = [
    {
        "name": "cfg_tool.bin",
        "url": "https://gitee.com/Jieli-Tech/fw-AC79_AIoT_SDK/raw/5fa84a9b2f723a5e9337ad79dc2ad741fc98fe2d/cpu/wl82/tools/cfg_tool.bin",
        "size": 383,
        "sha256": "276579954f076886a6a7694f65dc71c034a63a2c204b76749065c0ac7b010d1b",
        "source": "JieLi fw-AC79_AIoT_SDK AC79NN_SDK_V1.2.14 (Apache-2.0)",
    },
    {
        "name": "eq_cfg_hw.bin",
        "url": "https://gitee.com/Jieli-Tech/fw-AC79_AIoT_SDK/raw/5fa84a9b2f723a5e9337ad79dc2ad741fc98fe2d/cpu/wl82/tools/cfg/eq_cfg_hw.bin",
        "size": 1278,
        "sha256": "179ac9f4501d2cf8c3bdbc06fcda1e46228b7ace7e339342c767bb6568de57d8",
        "source": "JieLi fw-AC79_AIoT_SDK AC79NN_SDK_V1.2.14 (Apache-2.0)",
    },
    {
        "name": "wl82loader.bin",
        "url": "https://raw.githubusercontent.com/kagaimiq/jl-uboot-tool/adb3f18889e88ac512ce0a3c4d8cc3d3cb30696a/data/loaderblobs/usb/wl82loader.bin",
        "size": 24064,
        "sha256": "d41da6126760c9d66660bcc0cac8d27d221806c5e369a8036921efe68dca5376",
        "source": "kagaimiq/jl-uboot-tool (upstream repository license: MIT)",
    },
    {
        "name": "iis.bc",
        "url": "https://raw.githubusercontent.com/isod89/openpocket/995c84b5df53aace5d83478e66e85b37d0fa4372/firmware/sdk/iis.bc",
        "size": 31980,
        "sha256": "c277873db320ce11c57ecde3301e39d330b9738d4c9423fa354fd7df53b40595",
        "source": "JieLi AC79 SDK V1.2.0 iis.c.o via pinned OpenPocket mirror (Apache-2.0)",
    },
]

def main():
    OUT.mkdir(exist_ok=True)
    failed = False
    for spec in FILES:
        dest = OUT / spec["name"]
        print(f"fetch {spec['name']}  ({spec['source']})")
        if dest.exists():
            data = dest.read_bytes()
            digest = sha256(data).hexdigest()
            if len(data) == spec["size"] and digest == spec["sha256"]:
                print(f"  OK cached: {len(data)} bytes, sha256 {digest[:16]}… -> {dest.relative_to(ROOT)}")
                continue
            print("  cached file does not match the pin; replacing from upstream")
        try:
            data = urlopen(spec["url"], timeout=30).read()
        except Exception as exc:
            print(f"  ERROR: download failed: {exc}")
            failed = True
            continue
        digest = sha256(data).hexdigest()
        if len(data) != spec["size"] or digest != spec["sha256"]:
            print("  ERROR: pinned content mismatch; refusing to install")
            print(f"    expected {spec['size']} bytes, sha256 {spec['sha256']}")
            print(f"    got      {len(data)} bytes, sha256 {digest}")
            failed = True
            continue
        tmp = dest.with_suffix(dest.suffix + ".new")
        tmp.write_bytes(data)
        tmp.replace(dest)
        print(f"  OK: {len(data)} bytes, sha256 {digest[:16]}… -> {dest.relative_to(ROOT)}")
    if failed:
        sys.exit(1)

if __name__ == "__main__":
    main()
