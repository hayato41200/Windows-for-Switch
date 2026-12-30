#!/usr/bin/env python3
"""A new SWOAUEFI.CFG, as SwitchCenter makes it (SettingsFile.c has the format)."""
import struct, sys, zlib

def sector(number, sequence=0, data=bytes(32)):
    b = b"SWOA-UEFI-CFG-1\0" + struct.pack("<III", number, sequence, 32) + bytes(4) + data
    b = b.ljust(508, b"\0")
    return b + struct.pack("<I", zlib.crc32(b))

if __name__ == "__main__":
    a, b = (int(x, 0) for x in sys.argv[2:4]) if len(sys.argv) > 3 else (0, 0)
    f = b"".join(sector(n, a if n == 0 else b if n == 4 else 0, bytes([1 if n == 0 else 2]) + bytes(31) if a else bytes(32)) for n in range(8))
    open(sys.argv[1], "wb").write(f)
