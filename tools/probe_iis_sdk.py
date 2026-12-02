#!/usr/bin/env python3
"""Fetch the pinned JieLi I2S driver bitcode mirror and report its digest."""
from hashlib import sha256
from pathlib import Path
from urllib.request import urlopen
URL = "https://raw.githubusercontent.com/isod89/openpocket/995c84b5df53aace5d83478e66e85b37d0fa4372/firmware/sdk/iis.bc"
EXPECTED_SIZE = 31980
data = urlopen(URL, timeout=30).read()
if len(data) != EXPECTED_SIZE:
    raise SystemExit(f"unexpected size: {len(data)}")
digest = sha256(data).hexdigest()
out = Path("vendor")
out.mkdir(exist_ok=True)
(out / "iis.bc").write_bytes(data)
print(f"iis.bc: {len(data)} bytes sha256 {digest}")
