#!/usr/bin/env python3
"""mkimage.py out.img gpt|mbr size_mb sectors_per_cluster 32|16 - an SD image with one empty FAT partition at sector 2048."""
import struct, sys, uuid, zlib
out, table, mb, spc, bits = sys.argv[1], sys.argv[2], int(sys.argv[3]), int(sys.argv[4]), sys.argv[5]
S, start, total = 512, 2048, mb * 2048
disk = start + total + 81920
res, fats = (32, 2) if bits == "32" else (4, 2)
root = 0 if bits == "32" else 32                          # sectors of the FAT16 root folder
fatsz = 1
while True:
    clusters = (total - res - root - fats * fatsz) // spc
    need = -(-(clusters + 2) * (4 if bits == "32" else 2) // S)
    if need <= fatsz: break
    fatsz = need
b = bytearray(512)
b[0:11] = b"\xEB\x58\x90MSDOS5.0"
struct.pack_into("<HBHBHHBHHHII", b, 11, S, spc, res, fats, root * 16, 0, 0xF8, 0 if bits == "32" else fatsz, 63, 255, start, total)
if bits == "32":
    struct.pack_into("<IHHIHH", b, 36, fatsz, 0, 0, 2, 1, 6)
    b[64:67] = b"\x80\0\x29"; b[71:90] = b"NO NAME    FAT32   "
else:
    b[36:39] = b"\x80\0\x29"; b[43:62] = b"NO NAME    FAT16   "
b[510:512] = b"\x55\xAA"
with open(out, "wb") as f:
    f.truncate(disk * S)
    def at(lba, data): f.seek(lba * S); f.write(data)
    at(start, b)
    if bits == "32":
        info = bytearray(512); struct.pack_into("<I", info, 0, 0x41615252); struct.pack_into("<III", info, 484, 0x61417272, clusters - 1, 3); info[510:512] = b"\x55\xAA"
        at(start + 1, info); at(start + 6, b); at(start + 7, info)
    for n in range(fats):
        at(start + res + n * fatsz, struct.pack("<III", 0x0FFFFFF8, 0x0FFFFFFF, 0x0FFFFFFF) if bits == "32" else struct.pack("<HH", 0xFFF8, 0xFFFF))
    m = bytearray(512); m[510:512] = b"\x55\xAA"
    if table == "mbr":
        struct.pack_into("<B3xB3xII", m, 446, 0, 0x0C, start, total); at(0, m)
    else:
        struct.pack_into("<B3xB3xII", m, 446, 0, 0xEE, 1, disk - 1); at(0, m)
        def e(t, a, z): return uuid.UUID(t).bytes_le + uuid.uuid4().bytes_le + struct.pack("<QQQ", a, z, 0) + bytes(72)
        ent = (e("E3C9E316-0B5C-4DB8-817D-F92DF00215AE", start + total, start + total + 32767) + bytes(256)      # MSR first, unused entries between
               + e("C12A7328-F81F-11D2-BA4B-00A0C93EC93B", start, start + total - 1)).ljust(128 * 128, b"\0")
        def h(me, other, tab):
            x = struct.pack("<8sIIIIQQQQ16sQIII", b"EFI PART", 0x10000, 92, 0, 0, me, other, 34, disk - 34, uuid.uuid4().bytes_le, tab, 128, 128, zlib.crc32(ent))
            return x[:16] + struct.pack("<I", zlib.crc32(x)) + x[20:]
        at(2, ent); at(1, h(1, disk - 1, 2)); at(disk - 33, ent); at(disk - 1, h(disk - 1, 1, disk - 33))
print("  %s: %d clusters of %d" % (out, clusters, spc))
