#!/usr/bin/env bash
# Tests SettingsFile.c on SD images like SwitchPatcher makes them. As root on Linux with
# gcc and python3; the files are put on the images by the FAT driver of the kernel.
# Usage: run.sh [work folder]
set -euo pipefail
export ASAN_OPTIONS=detect_leaks=0      # the test keeps its images until the end
H="$(cd "$(dirname "$0")" && pwd)"; W="${1:-$(mktemp -d)}"; mkdir -p "$W/m"; cd "$W"; rm -f ./*.img
gcc -g -O1 -Wall -Wno-unused-variable -fsanitize=address,undefined -fno-sanitize-recover -DHOST_TEST -o t "$H/settings-test.c" "$H/../../Drivers/SdMmcDxe/SettingsFile.c"
python3 "$H/make-file.py" SWOAUEFI.CFG
image() { python3 "$H/mkimage.py" "$@"; }
on() { mount -o loop,offset=1048576 "$1" m; }
off() { umount m; }
trap 'umount m 2>/dev/null || true' EXIT
put() { on "$1"; cp "$2" m/SWOAUEFI.CFG; off; }
head -c 100000 /dev/urandom > junk
for spc in 1 2 4 8 16 64; do
  mb=260; [ $spc = 16 ] && mb=600; [ $spc = 64 ] && mb=2200
  image g$spc.img gpt $mb $spc 32
  # a root folder of several clusters, with long names and deleted files
  on g$spc.img; for i in $(seq 90); do cp junk "m/a long file name $i.bin"; done; rm m/*7.bin; cp SWOAUEFI.CFG m/; off
  ./t ok g$spc.img after.img
  on after.img; for i in 1 45 90; do cmp junk "m/a long file name $i.bin"; done; test "$(stat -c %s m/SWOAUEFI.CFG)" = 4096; off
  rm g$spc.img after.img
done
image m.img mbr 260 1 32; put m.img SWOAUEFI.CFG; ./t ok m.img
# no usable file: missing, wrong size, FAT16, no partitions, a folder, in several pieces
image n1.img gpt 260 1 32; ./t none n1.img
image n2.img gpt 260 1 32; head -c 4095 SWOAUEFI.CFG > short; put n2.img short; ./t none n2.img
image n3.img gpt 100 4 16; put n3.img SWOAUEFI.CFG; ./t none n3.img
truncate -s 8M n4.img; ./t none n4.img
image n5.img gpt 260 1 32; on n5.img; mkdir m/SWOAUEFI.CFG; off; ./t none n5.img
image n6.img gpt 260 1 32; on n6.img; for i in $(seq 40); do head -c 512 junk > m/O$i; done; cat /dev/zero > m/BIG 2>/dev/null || true
for i in $(seq 1 2 40); do rm m/O$i; done; cp SWOAUEFI.CFG m/; cmp SWOAUEFI.CFG m/SWOAUEFI.CFG; off; ./t none n6.img
# a file of somebody else
head -c 4096 /dev/zero > zero; image d1.img gpt 260 1 32; put d1.img zero; ./t damaged d1.img
# the sequence number wraps: the copy after the largest number is the newer one
python3 "$H/make-file.py" wrap 0xFFFFFFFF 1; image w.img gpt 260 1 32; put w.img wrap; ./t newer2 w.img
image f.img gpt 260 1 32; put f.img SWOAUEFI.CFG; ./t fuzz f.img 9000
echo "ALL PASSED"
