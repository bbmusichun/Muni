#!/usr/bin/env python3.10
# SPDX-License-Identifier: MIT
"""Direct memory probe for a WL82 in ROM UBOOT (WL80UBOOT1.00) on macOS via libusb.
Speaks READ_MEMORY/WRITE_MEMORY over the Bulk-Only transport - no Transporter needed.
"""
import ctypes, ctypes.util, os, struct, sys, time

VID, PID = 0x4C4A, 0x8057
WRITE_MEMORY, READ_MEMORY, JUMP = 0xFB06, 0xFD07, 0xFB08

def crc16(data, crc=0):
    for byte in data:
        crc ^= byte << 8
        for _ in range(8):
            crc = ((crc << 1) ^ 0x1021) & 0xFFFF if crc & 0x8000 else (crc << 1) & 0xFFFF
    return crc

MAGIC = bytes([0xC3,0xCF,0xC0,0xE8,0xCE,0xD2,0xB0,0xAE,0xC4,0xE3,0xA3,0xAC,0xD3,0xF1,0xC1,0xD6])
def cipher(buf):
    out = bytearray(buf)
    crc = crc16(b"\xff\xff", 0xFFFF)
    for i in range(len(out)):
        crc = crc16(bytes([MAGIC[i % 16]]), crc)
        out[i] ^= crc & 0xFF
    return bytes(out)

class RescueError(Exception): pass
class ScsiError(Exception): pass
class DeviceGone(Exception): pass

def cbw(tag, cdb, data_len, data_in):
    return struct.pack("<4sIIBBB16s", b"USBC", tag, data_len, 0x80 if data_in else 0, 0, len(cdb), cdb.ljust(16, b"\0"))

def parse_csw(raw, tag):
    sig, rtag, residue, status = struct.unpack("<4sIIB", raw)
    if sig != b"USBS" or rtag != tag:
        raise ScsiError("bad status wrapper")
    return residue, status

def mass_storage_endpoints(config):
    iface = None; eps = {}; i = 0
    while i + 2 <= len(config) and config[i]:
        kind = config[i + 1]
        if kind == 4:
            iface = config[i + 2] if config[i + 5:i + 8] == bytes([8, 6, 0x50]) else None
        elif kind == 5 and iface is not None and config[i + 3] & 3 == 2:
            eps["in" if config[i + 2] & 0x80 else "out"] = config[i + 2]
        i += config[i]
    if iface is None or len(eps) != 2:
        raise RescueError("no Mass Storage Bulk-Only interface")
    return iface, eps["in"], eps["out"]

class DevDesc(ctypes.Structure):
    _fields_ = [("bLength", ctypes.c_uint8), ("bDescriptorType", ctypes.c_uint8), ("bcdUSB", ctypes.c_uint16),
                ("bDeviceClass", ctypes.c_uint8), ("bDeviceSubClass", ctypes.c_uint8), ("bDeviceProtocol", ctypes.c_uint8),
                ("bMaxPacketSize0", ctypes.c_uint8), ("idVendor", ctypes.c_uint16), ("idProduct", ctypes.c_uint16),
                ("bcdDevice", ctypes.c_uint16), ("iManufacturer", ctypes.c_uint8), ("iProduct", ctypes.c_uint8),
                ("iSerialNumber", ctypes.c_uint8), ("bNumConfigurations", ctypes.c_uint8)]

E_ACCESS, E_NO_DEVICE, E_BUSY, E_TIMEOUT, E_PIPE = -3, -4, -6, -7, -9

class Libusb:
    def __init__(self):
        self.lib = self._load()
        v, p, i, u8, u16 = ctypes.c_void_p, ctypes.POINTER, ctypes.c_int, ctypes.c_uint8, ctypes.c_uint16
        sig = {"libusb_init": ([p(v)], i), "libusb_exit": ([v], None), "libusb_get_device_list": ([v, p(p(v))], ctypes.c_ssize_t),
               "libusb_free_device_list": ([p(v), i], None), "libusb_get_device_descriptor": ([v, p(DevDesc)], i),
               "libusb_open": ([v, p(v)], i), "libusb_close": ([v], None), "libusb_detach_kernel_driver": ([v, i], i),
               "libusb_claim_interface": ([v, i], i), "libusb_release_interface": ([v, i], i),
               "libusb_clear_halt": ([v, u8], i), "libusb_error_name": ([i], ctypes.c_char_p),
               "libusb_control_transfer": ([v, u8, u8, u16, u16, v, u16, ctypes.c_uint], i),
               "libusb_bulk_transfer": ([v, u8, v, i, p(i), ctypes.c_uint], i),
               "libusb_get_configuration": ([v, p(i)], i)}
        for name, (args, res) in sig.items():
            f = getattr(self.lib, name)
            f.argtypes, f.restype = args, res
        self.ctx = ctypes.c_void_p()
        self.check(self.lib.libusb_init(ctypes.byref(self.ctx)), "libusb_init")

    @staticmethod
    def _load():
        for path in [os.environ.get("LIBUSB_PATH"), "/opt/homebrew/lib/libusb-1.0.dylib", "/usr/local/lib/libusb-1.0.dylib"]:
            if path and os.path.exists(path):
                return ctypes.CDLL(path)
        if ctypes.util.find_library("usb-1.0"):
            return ctypes.CDLL(ctypes.util.find_library("usb-1.0"))
        raise RescueError("libusb not found (brew install libusb)")

    def name(self, code): return self.lib.libusb_error_name(code).decode()
    def check(self, code, what):
        if code < 0: raise RescueError(f"{what}: {self.name(code)}")
        return code

    def open_pedal(self):
        devs = ctypes.POINTER(ctypes.c_void_p)()
        n = self.lib.libusb_get_device_list(self.ctx, ctypes.byref(devs))
        try:
            for i in range(max(n, 0)):
                desc = DevDesc()
                if self.lib.libusb_get_device_descriptor(devs[i], ctypes.byref(desc)) == 0 and (desc.idVendor, desc.idProduct) == (VID, PID):
                    return self._claim(devs[i])
        finally:
            self.lib.libusb_free_device_list(devs, 1)
        return None

    def _claim(self, dev):
        handle = ctypes.c_void_p()
        code = self.lib.libusb_open(dev, ctypes.byref(handle))
        if code < 0:
            raise RescueError(f"libusb_open: {self.name(code)}")
        buf = ctypes.create_string_buffer(512)
        got = self.lib.libusb_control_transfer(handle, 0x80, 6, 2 << 8, 0, buf, 512, 1000)
        if got < 9:
            self.lib.libusb_close(handle)
            raise RescueError("no config descriptor")
        iface, ep_in, ep_out = mass_storage_endpoints(buf.raw[:got])
        self.lib.libusb_detach_kernel_driver(handle, iface)
        code = self.lib.libusb_claim_interface(handle, iface)
        if code < 0:
            self.lib.libusb_close(handle)
            raise RescueError("claim failed - macOS mass-storage driver holds it (needs sudo?)")
        return Msc(self, handle, ep_in, ep_out)

    def set_config(self, handle, n):
        self.ctrl(handle, 0x00, 9, n, 0, 0)

    def ctrl(self, handle, bmreq, breq, wval, widx, n):
        buf = ctypes.create_string_buffer(max(n, 1))
        r = self.lib.libusb_control_transfer(handle, bmreq, breq, wval, widx, buf, n, 2000)
        if r < 0: raise RescueError(f"control transfer: {self.name(r)}")
        return bytes(buf[:r])

class Msc:
    def __init__(self, bus, handle, ep_in, ep_out):
        self.bus, self.handle, self.ep_in, self.ep_out = bus, handle, ep_in, ep_out
        self.tag = 0

    def _bulk(self, ep, data, n, timeout):
        buf = ctypes.create_string_buffer(data, n) if data is not None else ctypes.create_string_buffer(n)
        done = ctypes.c_int()
        code = self.bus.lib.libusb_bulk_transfer(self.handle, ep, buf, n, ctypes.byref(done), timeout)
        if code == E_NO_DEVICE:
            raise DeviceGone("the pedal left the bus")
        if code == E_PIPE:
            self.bus.lib.libusb_clear_halt(self.handle, ep)
        if code < 0:
            raise ScsiError(f"USB transfer: {self.bus.name(code)}")
        return buf.raw[:done.value]

    def execute(self, cdb, out, in_len, timeout=2000):
        self.tag += 1
        data_len = len(out) if out is not None else in_len
        self._bulk(self.ep_out, cbw(self.tag, cdb, data_len, out is None and in_len > 0), 31, timeout)
        data = b""
        stalled = False
        try:
            if out is not None:
                self._bulk(self.ep_out, out, len(out), timeout)
            elif in_len:
                data = self._bulk(self.ep_in, None, in_len, timeout)
        except DeviceGone:
            raise
        except ScsiError:
            stalled = True
        try:
            _, status = parse_csw(self._bulk(self.ep_in, None, 13, timeout), self.tag)
        except ScsiError:
            raise ScsiError("no status after the command")
        if status or stalled:
            raise ScsiError("command failed")
        return data

class UbootDev:
    def __init__(self, msc): self.msc = msc
    def _cdb(self, op, args): return (op.to_bytes(2, "big") + args).ljust(16, b"\xff")
    def mem_read(self, addr, n):
        cdb = self._cdb(READ_MEMORY, struct.pack(">IH", addr, n))
        return self.msc.execute(cdb, None, n)
    def mem_write(self, addr, data):
        crc = crc16(data)
        cdb = self._cdb(WRITE_MEMORY, struct.pack(">IHB", addr, len(data), 0) + crc.to_bytes(2, "little"))
        self.msc.execute(cdb, bytes(data), 0)
    def jump(self, addr, arg=1):
        cdb = self._cdb(JUMP, struct.pack(">IH", addr, arg))
        try: self.msc.execute(cdb, None, 16)
        except ScsiError: pass

def open_uboot(wait=0):
    bus = Libusb()
    dl = time.time() + wait
    while True:
        try:
            msc = bus.open_pedal()
        except RescueError as e:
            raise
        if msc: return UbootDev(msc)
        if time.time() > dl: raise RescueError("no WL80UBOOT device on the bus")
        time.sleep(0.5)

if __name__ == "__main__":
    dev = open_uboot(wait=3)
    print("UBOOT device open")
    if len(sys.argv) >= 3 and sys.argv[1] == "memr":
        addr = int(sys.argv[2], 0); n = int(sys.argv[3], 0) if len(sys.argv) > 3 else 4
        d = dev.mem_read(addr, n)
        print(f"{addr:#x}: {d.hex()}  {struct.unpack('<I', d[:4])[0]:#010x}" if n >= 4 else f"{addr:#x}: {d.hex()}")
    else:
        print("usage: uboot_probe.py memr ADDR [LEN]")
