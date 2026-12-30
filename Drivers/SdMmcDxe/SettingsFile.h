/** @file
  Finding, reading and writing \SWOAUEFI.CFG by sectors. No UEFI services in
  here: Tools/settings-test builds the same code on a PC (-DHOST_TEST).
**/

#ifndef SETTINGS_FILE_H_
#define SETTINGS_FILE_H_

#ifdef HOST_TEST
#include <stdint.h>
#include <string.h>
typedef uint8_t        UINT8;
typedef uint16_t       UINT16;
typedef uint32_t       UINT32;
typedef uint64_t       UINT64;
typedef unsigned char  BOOLEAN;
#define VOID    void
#define CONST   const
#define STATIC  static
#define TRUE    1
#define FALSE   0
#define CompareMem(a, b, n)  memcmp (a, b, n)
#define CopyMem(a, b, n)     memcpy (a, b, n)
#define ZeroMem(a, n)        memset (a, 0, n)
#else
#include <Uefi.h>
#include <Library/BaseMemoryLib.h>
#endif

#define SF_DATA_SIZE  32          // sizeof (SWITCH_SETTINGS)

typedef enum { SfOk, SfNoFile, SfDamaged, SfIoError } SF_RESULT;

typedef struct {
  // One sector of 512 bytes; FALSE on an error.
  BOOLEAN  (*Read)(VOID *Context, UINT64 Lba, UINT8 *Buffer);
  BOOLEAN  (*Write)(VOID *Context, UINT64 Lba, CONST UINT8 *Buffer);
  VOID     *Context;
  UINT64   Sectors;               // of the whole SD
} SF_DISK;

// The newest valid settings. SfOk with zeros for a new file.
SF_RESULT
SettingsFileLoad (
  CONST SF_DISK  *Disk,
  UINT8          *Data
  );

// Looks for the file again, writes the older one of the two copies and reads it back.
SF_RESULT
SettingsFileSave (
  CONST SF_DISK  *Disk,
  CONST UINT8    *Data
  );

#endif
