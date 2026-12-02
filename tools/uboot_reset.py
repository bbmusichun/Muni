#!/usr/bin/env python3.10
# SPDX-License-Identifier: MIT
"""Soft-reset the chip out of a ROM UBOOT session so the SPL boots flash —
no power-cycle. Clears the "usb_update_mode" mailbox at 0x1C7FD80 first,
then sets the reset bit of PWR_CON (0x10000): exactly what fm1_reboot()
does on-chip. SRAM stays warm, so .noinit post-mortem breadcrumbs survive.

usage: sudo python3.10 tools/uboot_reset.py"""
import struct
from uboot_probe import open_uboot

MAILBOX = 0x1C7FD80
PWR_CON = 0x10000
RESET_BIT = 0x10

dev = open_uboot(wait=10)
dev.mem_write(MAILBOX, bytes(16))           # no usb_update_mode: boot flash, not UBOOT
cur = struct.unpack('<I', dev.mem_read(PWR_CON, 4))[0]
print(f'PWR_CON was {cur:#x}')
dev.mem_write(PWR_CON, struct.pack('<I', cur | RESET_BIT))
print('reset triggered: SPL boots flash now')
