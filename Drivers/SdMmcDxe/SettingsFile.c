/** @file
  \SWOAUEFI.CFG: the saved settings, in the root folder of a FAT32 partition.

  The SD stays read-only for everybody else (a writable SD made Windows Boot
  Manager fail, R415), and no FAT, folder or partition table is ever changed:
  Windows makes the file with its final size (SwitchCenter), and the UEFI only
  replaces one of its sectors. Before every write the file is looked up again, and
  the sector must already carry the mark and the number of that place in the file.

  The file has 8 sectors of 512 bytes:
    0   16  mark "SWOA-UEFI-CFG-1\0"
    16   4  number of this sector in the file, 0..7
    20   4  sequence, 0 = never written
    24   4  size of the settings
    32  32  settings (SWITCH_SETTINGS)
    508  4  CRC-32 of bytes 0..507
  Sectors 0 and 4 hold the settings in turn: when the power goes away during a
  write, the other copy is still there. All numbers are little-endian.
**/

#include "SettingsFile.h"

#define SECTOR        512
#define FILE_SECTORS  8
#define COPY_STEP     4                   // the copies: sectors 0 and 4
#define MAX_CLUSTERS  4096                // of the root folder: stops on a broken chain

STATIC CONST UINT8  mMark[16] = { 'S','W','O','A','-','U','E','F','I','-','C','F','G','-','1',0 };
STATIC CONST UINT8  mName[11] = { 'S','W','O','A','U','E','F','I','C','F','G' };

typedef struct {
  UINT64  Fat;                            // first sector of the first FAT
  UINT64  Data;                           // sector of cluster 2
  UINT32  Clusters;                       // numbers 2 .. Clusters + 1
  UINT32  PerCluster;
  UINT32  Root;
} VOLUME;

STATIC UINT16 Get16 (CONST UINT8 *P) { return (UINT16)(P[0] | (P[1] << 8)); }
STATIC UINT32 Get32 (CONST UINT8 *P) { return Get16 (P) | ((UINT32)Get16 (P + 2) << 16); }
STATIC UINT64 Get64 (CONST UINT8 *P) { return Get32 (P) | ((UINT64)Get32 (P + 4) << 32); }

STATIC
VOID
Put32 (
  UINT8   *P,
  UINT32  Value
  )
{
  P[0] = (UINT8)Value;
  P[1] = (UINT8)(Value >> 8);
  P[2] = (UINT8)(Value >> 16);
  P[3] = (UINT8)(Value >> 24);
}

STATIC
UINT32
Crc32 (
  CONST UINT8  *P,
  UINT32       Size
  )
{
  UINT32  Crc = 0xFFFFFFFF, Bit;

  while (Size-- > 0) {
    Crc ^= *P++;
    for (Bit = 0; Bit < 8; Bit++) {
      Crc = (Crc >> 1) ^ (((Crc & 1) != 0) ? 0xEDB88320 : 0);
    }
  }
  return ~Crc;
}

STATIC
BOOLEAN
ReadSector (
  CONST SF_DISK  *Disk,
  UINT64         Lba,
  UINT8          *Buffer
  )
{
  return (Lba < Disk->Sectors) && Disk->Read (Disk->Context, Lba, Buffer);
}

// The next cluster of a chain; 0 = end, 1 = not usable.
STATIC
UINT32
NextCluster (
  CONST SF_DISK  *Disk,
  CONST VOLUME   *Volume,
  UINT32         Cluster
  )
{
  UINT8   Buffer[SECTOR];
  UINT32  Next;

  if (!ReadSector (Disk, Volume->Fat + Cluster / 128, Buffer)) {
    return 1;
  }
  Next = Get32 (Buffer + (Cluster % 128) * 4) & 0x0FFFFFFF;
  if (Next >= 0x0FFFFFF8) {
    return 0;
  }
  return ((Next < 2) || (Next > Volume->Clusters + 1)) ? 1 : Next;
}

STATIC
UINT64
ClusterSector (
  CONST VOLUME  *Volume,
  UINT32        Cluster
  )
{
  return Volume->Data + (UINT64)(Cluster - 2) * Volume->PerCluster;
}

// A FAT32 volume in the sectors First..Last?
STATIC
BOOLEAN
OpenVolume (
  CONST SF_DISK  *Disk,
  UINT64         First,
  UINT64         Last,
  VOLUME         *Volume
  )
{
  UINT8   B[SECTOR];
  UINT32  Reserved, Fats, FatSize, Total, Before;

  if ((Last < First) || (Last >= Disk->Sectors) || !ReadSector (Disk, First, B) ||
      (B[510] != 0x55) || (B[511] != 0xAA) || (CompareMem (B + 82, "FAT32   ", 8) != 0) || (Get16 (B + 11) != SECTOR)) {
    return FALSE;
  }
  Volume->PerCluster = B[13];
  Reserved           = Get16 (B + 14);
  Fats               = B[16];
  Total              = Get32 (B + 32);
  FatSize            = Get32 (B + 36);
  Volume->Root       = Get32 (B + 44);
  if ((Volume->PerCluster == 0) || ((Volume->PerCluster & (Volume->PerCluster - 1)) != 0) || (Reserved == 0) ||
      (Fats == 0) || (Fats > 2) || (FatSize == 0) || (FatSize > 0x200000) || (Get16 (B + 22) != 0) ||
      (Total == 0) || (Total > Last - First + 1)) {
    return FALSE;
  }
  Before = Reserved + Fats * FatSize;
  if (Before >= Total) {
    return FALSE;
  }
  Volume->Clusters = (Total - Before) / Volume->PerCluster;
  // The FAT must have room for every cluster number.
  if ((Volume->Clusters == 0) || (((UINT64)Volume->Clusters + 2) > (UINT64)FatSize * 128) ||
      (Volume->Root < 2) || (Volume->Root > Volume->Clusters + 1)) {
    return FALSE;
  }
  Volume->Fat  = First + Reserved;
  Volume->Data = First + Before;
  return TRUE;
}

// The first sector of the file, if it is there, has the right size and is in one piece.
STATIC
BOOLEAN
FindFile (
  CONST SF_DISK  *Disk,
  CONST VOLUME   *Volume,
  UINT64         *Lba
  )
{
  UINT8        B[SECTOR];
  CONST UINT8  *E;
  UINT32       Cluster = Volume->Root, Next, Count, Sector, K, First;

  for (Count = 0; (Count < MAX_CLUSTERS) && (Cluster >= 2); Count++) {
    for (Sector = 0; Sector < Volume->PerCluster; Sector++) {
      if (!ReadSector (Disk, ClusterSector (Volume, Cluster) + Sector, B)) {
        return FALSE;
      }
      for (K = 0; K < SECTOR; K += 32) {
        E = B + K;
        if (E[0] == 0) {
          return FALSE;                   // end of the folder
        }
        // 0xE5 deleted; 0x08 volume label and long names, 0x10 folder
        if ((E[0] == 0xE5) || ((E[11] & 0x18) != 0) || (CompareMem (E, mName, 11) != 0)) {
          continue;
        }
        First = ((UINT32)Get16 (E + 20) << 16) | Get16 (E + 26);
        if ((Get32 (E + 28) != FILE_SECTORS * SECTOR) || (First < 2) || (First > Volume->Clusters + 1)) {
          return FALSE;
        }
        *Lba    = ClusterSector (Volume, First);
        Cluster = First;
        for (Count = Volume->PerCluster; Count < FILE_SECTORS; Count += Volume->PerCluster) {
          Next = NextCluster (Disk, Volume, Cluster);
          if (Next != Cluster + 1) {
            return FALSE;
          }
          Cluster = Next;
        }
        return NextCluster (Disk, Volume, Cluster) == 0;
      }
    }
    Cluster = NextCluster (Disk, Volume, Cluster);
  }
  return FALSE;
}

STATIC
BOOLEAN
FindInPartition (
  CONST SF_DISK  *Disk,
  UINT64         First,
  UINT64         Last,
  UINT64         *Lba
  )
{
  VOLUME  Volume;

  return (First != 0) && OpenVolume (Disk, First, Last, &Volume) && FindFile (Disk, &Volume, Lba);
}

// Looks in all partitions, MBR and GPT.
STATIC
SF_RESULT
Locate (
  CONST SF_DISK  *Disk,
  UINT64         *Lba
  )
{
  UINT8        Mbr[SECTOR], B[SECTOR];
  CONST UINT8  *E;
  UINT32       K, Count, Size;
  UINT64       Table;
  BOOLEAN      Gpt = FALSE;

  if (!ReadSector (Disk, 0, Mbr)) {
    return SfIoError;
  }
  if ((Mbr[510] != 0x55) || (Mbr[511] != 0xAA)) {
    return SfNoFile;
  }
  for (K = 0; K < 4; K++) {
    E = Mbr + 446 + K * 16;
    if (E[4] == 0xEE) {
      Gpt = TRUE;
    } else if ((E[4] != 0) && (Get32 (E + 12) != 0) &&
               FindInPartition (Disk, Get32 (E + 8), (UINT64)Get32 (E + 8) + Get32 (E + 12) - 1, Lba)) {
      return SfOk;
    }
  }
  if (!Gpt) {
    return SfNoFile;
  }
  if (!ReadSector (Disk, 1, B)) {
    return SfIoError;
  }
  Table = Get64 (B + 72);
  Count = Get32 (B + 80);
  Size  = Get32 (B + 84);
  if ((CompareMem (B, "EFI PART", 8) != 0) || (Size != 128) || (Count > 256)) {
    return SfNoFile;
  }
  for (K = 0; K < Count; K++) {
    if (((K % 4) == 0) && !ReadSector (Disk, Table + K / 4, B)) {
      return SfIoError;
    }
    E = B + (K % 4) * 128;
    if ((Get64 (E) | Get64 (E + 8)) == 0) {
      continue;
    }
    if (FindInPartition (Disk, Get64 (E + 32), Get64 (E + 40), Lba)) {
      return SfOk;
    }
  }
  return SfNoFile;
}

// The mark and the place in the file: what every sector has from the start on.
STATIC
BOOLEAN
IsOurs (
  CONST UINT8  *B,
  UINT32       Number
  )
{
  return (CompareMem (B, mMark, sizeof (mMark)) == 0) && (Get32 (B + 16) == Number);
}

STATIC
BOOLEAN
IsValid (
  CONST UINT8  *B
  )
{
  return (Get32 (B + 508) == Crc32 (B, 508)) && (Get32 (B + 24) == SF_DATA_SIZE);
}

// Reads both copies. Newest: 0 or 1, or 2 if neither is valid. Older: the one to
// write next, or 2 if it is not certain that the sector belongs to the file.
STATIC
SF_RESULT
ReadCopies (
  CONST SF_DISK  *Disk,
  UINT64         Lba,
  UINT8          B[2][SECTOR],
  UINT32         *Newest,
  UINT32         *Older
  )
{
  UINT32   K;
  BOOLEAN  Valid[2];

  for (K = 0; K < 2; K++) {
    if (!ReadSector (Disk, Lba + K * COPY_STEP, B[K])) {
      return SfIoError;
    }
    Valid[K] = IsOurs (B[K], K * COPY_STEP) && IsValid (B[K]);
  }
  if (Valid[0] && Valid[1]) {
    // The difference, so that it also works after the number has wrapped.
    *Newest = ((UINT32)(Get32 (B[1] + 20) - Get32 (B[0] + 20)) - 1 < 0x7FFFFFFF) ? 1 : 0;
  } else {
    *Newest = Valid[0] ? 0 : (Valid[1] ? 1 : 2);
  }
  *Older = (*Newest == 0) ? 1 : 0;
  if (!IsOurs (B[*Older], *Older * COPY_STEP)) {
    *Older = 2;
  }
  return SfOk;
}

SF_RESULT
SettingsFileLoad (
  CONST SF_DISK  *Disk,
  UINT8          *Data
  )
{
  UINT8      B[2][SECTOR];
  UINT32     Newest, Older;
  UINT64     Lba;
  SF_RESULT  Result;

  ZeroMem (Data, SF_DATA_SIZE);
  Result = Locate (Disk, &Lba);
  if (Result == SfOk) {
    Result = ReadCopies (Disk, Lba, B, &Newest, &Older);
  }
  if (Result != SfOk) {
    return Result;
  }
  if (Newest == 2) {
    return SfDamaged;
  }
  CopyMem (Data, B[Newest] + 32, SF_DATA_SIZE);
  return SfOk;
}

SF_RESULT
SettingsFileSave (
  CONST SF_DISK  *Disk,
  CONST UINT8    *Data
  )
{
  UINT8      B[2][SECTOR], New[SECTOR];
  UINT32     Newest, Older, Sequence;
  UINT64     Lba;
  SF_RESULT  Result;

  Result = Locate (Disk, &Lba);
  if (Result == SfOk) {
    Result = ReadCopies (Disk, Lba, B, &Newest, &Older);
  }
  if (Result != SfOk) {
    return Result;
  }
  if (Older == 2) {
    return SfDamaged;
  }
  Sequence = (Newest == 2) ? 0 : Get32 (B[Newest] + 20);
  if ((Newest != 2) && (Sequence != 0) && (CompareMem (B[Newest] + 32, Data, SF_DATA_SIZE) == 0)) {
    return SfOk;                          // nothing new: spare the SD
  }
  ZeroMem (New, sizeof (New));
  CopyMem (New, mMark, sizeof (mMark));
  Put32 (New + 16, Older * COPY_STEP);
  Put32 (New + 20, (Sequence + 1 == 0) ? 1 : Sequence + 1);
  Put32 (New + 24, SF_DATA_SIZE);
  CopyMem (New + 32, Data, SF_DATA_SIZE);
  Put32 (New + 508, Crc32 (New, 508));
  if (!Disk->Write (Disk->Context, Lba + Older * COPY_STEP, New) ||
      !ReadSector (Disk, Lba + Older * COPY_STEP, B[0]) || (CompareMem (B[0], New, SECTOR) != 0)) {
    return SfIoError;
  }
  return SfOk;
}
