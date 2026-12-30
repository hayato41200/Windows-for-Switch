/** @file
  The saved settings of the UEFI (Drivers/SdMmcDxe, SettingsFile.c): the file
  \SWOAUEFI.CFG on a FAT32 partition of the SD. Windows makes the file; the UEFI
  only changes the content of its sectors.
**/

#ifndef SWITCH_SETTINGS_H_
#define SWITCH_SETTINGS_H_

#define SWITCH_SETTINGS_PROTOCOL_GUID \
  { 0x47d2a96b, 0x1e83, 0x4c5f, { 0xb0, 0x6a, 0xd9, 0x34, 0x72, 0x1f, 0x8e, 0xc5 } }

// 0 is the default everywhere, so new settings can be added at the end.
typedef struct {
  UINT8  Rotation;            // settings screen: 0, or 1 = 180 degrees
  UINT8  Dim;                 // built-in screen: 0 high, 1 middle, 2 low
  UINT8  Advanced;            // settings screen opens in 0 Easy, 1 Advanced Mode
  UINT8  Reserved[29];
} SWITCH_SETTINGS;

typedef struct {
  SWITCH_SETTINGS  Current;   // also without a file: kept until the restart
  EFI_STATUS       File;      // EFI_SUCCESS, EFI_NOT_FOUND, or why it cannot be used
  // Writes Current and reads it back. Call at TPL_APPLICATION.
  EFI_STATUS       (EFIAPI *Save)(VOID);
} SWITCH_SETTINGS_PROTOCOL;

extern EFI_GUID gSwitchSettingsProtocolGuid;

#endif
