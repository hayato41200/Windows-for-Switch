/** @file
  SwitchMenuApp: the settings screen of the Switch UEFI.

  Opened by VOL+ during the start (PlatformBootManagerLib hot key), and when
  nothing could be started. Easy Mode shows the state of the hardware, the boot
  options and the ways out; Advanced Mode has pages (Draw.c):

    Start Windows     the boot option with \EFI\Microsoft\Boot\bootmgfw.efi (else
                      the first one that is not the shell)
    Return to hekate  reboot-to-payload with \bootloader\update.bin from the SD,
                      the same steps as the Windows power button driver
                      (switchpwrbtn: SCLK, IRAM 0x40010000, PMC scratch, MAIN_RST);
                      without the file, on the hekate chain: PSCI reset (bl31 R2P)
    Boot Manager      the stock Boot Manager / setup (UiApp)
    Power Off         MAX77620 ONOFFCNFG2 &= ~SFT_RST_WK, ONOFFCNFG1 = SFT_RST,
                      then PWR_OFF (switchpwrbtn values)

  Rotation, brightness and the mode (Easy / Advanced) are saved on the SD through
  SWITCH_SETTINGS_PROTOCOL (Drivers/SdMmcDxe), one second after the last change or
  when the screen is left. Without the file they are kept until the restart.

  Input: touch (SwitchTouchDxe, EFI_ABSOLUTE_POINTER in framebuffer coordinates;
  an item acts when the finger is lifted inside it), or the keys: VOL+/VOL- (Up /
  Down) move, POWER (Enter) selects, held POWER (Esc) goes back: from Advanced to
  Easy Mode, and from there on with the start.

  The framebuffer is 720 x 1280 portrait; the screen is drawn on a 1280 x 720
  landscape canvas and turned into it.
**/

#include <Uefi.h>
#include <Library/UefiLib.h>
#include <Library/UefiApplicationEntryPoint.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Library/UefiRuntimeServicesTableLib.h>
#include <Library/MemoryAllocationLib.h>
#include <Library/BaseMemoryLib.h>
#include <Library/BaseLib.h>
#include <Library/DebugLib.h>
#include <Library/PrintLib.h>
#include <Library/IoLib.h>
#include <Library/DevicePathLib.h>
#include <Library/UefiBootManagerLib.h>
#include <Library/I2cLib.h>
#include <Library/ArmLib.h>
#include <Protocol/GraphicsOutput.h>
#include <Protocol/AbsolutePointer.h>
#include <Protocol/SimpleFileSystem.h>
#include <Protocol/BlockIo.h>
#include <Protocol/UsbIo.h>
#include <Protocol/SwitchSplash.h>
#include <Protocol/SwitchBringUp.h>
#include <Protocol/SwitchSettings.h>
#include <Guid/FileInfo.h>

#include <FwReleaseInfo.h>

#include "Draw.h"
#include "Sensors.h"

// ---------------------------------------------------------------- constants

#define COLOR_WARN      0x00FFC857
#define LOG_SIZE        0x10000       // characters, all that SwitchSplashDxe keeps

STATIC_ASSERT (MENU_DEVICES == BringUpCount, "Devices page and SwitchBringUp.h differ");

// Keep in sync with Drivers/SwitchTouchDxe (SWITCH_TOUCH_DEVICE_GUID).
STATIC EFI_GUID  mTouchDeviceGuid = { 0x3c7f2b90, 0x6d1e, 0x4a58, { 0xb2, 0x47, 0x91, 0x0c, 0xe5, 0x3a, 0x7d, 0x66 } };

// R2P (switchpwrbtn.c / switch-atf r2p_reboot_to_payload)
#define CAR_BASE               0x60006000UL
#define CAR_SCLK_BURST_POLICY  0x028
#define CAR_SCLK_RATE          0x030
#define SCLK_BURST_POLICY_POR  0x10000000U
#define PMC_BASE               0x7000E400UL
#define PMC_CNTRL              0x000
#define PMC_CNTRL_MAIN_RST     0x10U
#define PMC_SCRATCH0           0x050
#define PMC_SCRATCH0_WARMBOOT  0x01U
#define PMC_SCRATCH33          0x120
#define PMC_SCRATCH40          0x13C
#define PMC_SCRATCH45          0x234
#define PMC_SCRATCH46          0x238
#define MISC_GP_HIDREV         0x70000804UL
#define IRAM_PAYLOAD           0x40010000UL
#define IRAM_PAYLOAD_SIZE      0x30000U
#define PAYLOAD_MIN_SIZE       0x200U
#define PAYLOAD_BOOTCFG        0x94
#define PAYLOAD_BOOTCFG_SIZE   32

// MAX77620 power off
#define MAX77620_ADDR          0x3C
#define MAX77620_ONOFFCNFG1    0x41
#define MAX77620_ONOFFCNFG2    0x42
#define ONOFFCNFG1_SFT_RST     0x80
#define ONOFFCNFG1_PWR_OFF     0x02
#define ONOFFCNFG2_SFT_RST_WK  0x80

// ---------------------------------------------------------------- state

STATIC EFI_GRAPHICS_OUTPUT_PROTOCOL    *mGop;
STATIC EFI_ABSOLUTE_POINTER_PROTOCOL   *mTouch;
STATIC UINT32                          *mFb;          // framebuffer-shaped copy of the screen
STATIC UINT32                          *mCanvas;      // landscape LW x LH
STATIC UINT32                          *mBackground;  // landscape, drawn once
STATIC UINTN                           mFbW, mFbH;
STATIC BOOLEAN                         mPortrait;     // framebuffer taller than wide
STATIC UINT8                           mRotation;     // 0 or 1 (180 degrees)
STATIC MENU_VIEW                       mView;
STATIC CHAR16                          mStatus[128];
STATIC UINT16                          mBootNumber[MENU_MAX_BOOT];   // Boot#### of the listed options
STATIC UINTN                           mWindows;      // index in the list, or MENU_MAX_BOOT
STATIC BOOLEAN                         mTouching;
STATIC CHAR16                          *mLog;         // copy of the boot log
STATIC SWITCH_SETTINGS_PROTOCOL        *mSettings;    // or NULL
STATIC UINTN                           mSaveTicks;    // until the changed settings are saved, 0 = nothing changed

// ---------------------------------------------------------------- drawing

// Landscape (Lx, Ly) -> framebuffer index. Portrait framebuffer: the landscape
// top edge is the framebuffer's left column (rotation 0), as the touch mapping.
STATIC
UINTN
FbIndex (
  IN UINTN  Lx,
  IN UINTN  Ly
  )
{
  UINTN  Fx, Fy;

  if (mPortrait) {
    if (mRotation == 0) {
      Fx = Ly;
      Fy = mFbH - 1 - Lx;
    } else {
      Fx = mFbW - 1 - Ly;
      Fy = Lx;
    }
  } else {
    if (mRotation == 0) {
      Fx = Lx;
      Fy = Ly;
    } else {
      Fx = mFbW - 1 - Lx;
      Fy = mFbH - 1 - Ly;
    }
  }
  return Fy * mFbW + Fx;
}

// Framebuffer (Fx, Fy) -> landscape; the inverse of FbIndex.
STATIC
VOID
FbToLandscape (
  IN  UINTN  Fx,
  IN  UINTN  Fy,
  OUT INTN   *Lx,
  OUT INTN   *Ly
  )
{
  if (mPortrait) {
    if (mRotation == 0) {
      *Lx = (INTN)(mFbH - 1 - Fy);
      *Ly = (INTN)Fx;
    } else {
      *Lx = (INTN)Fy;
      *Ly = (INTN)(mFbW - 1 - Fx);
    }
  } else {
    if (mRotation == 0) {
      *Lx = (INTN)Fx;
      *Ly = (INTN)Fy;
    } else {
      *Lx = (INTN)(mFbW - 1 - Fx);
      *Ly = (INTN)(mFbH - 1 - Fy);
    }
  }
}

STATIC
VOID
Render (
  VOID
  )
{
  UINTN  Lx, Ly;

  mView.Connection[ConTouch] = (mTouch != NULL) ? L"Ready" : L"Not found";
  mView.Status = (mStatus[0] != L'\0') ? mStatus : NULL;
  MenuRender (mCanvas, mBackground, &mView);
  for (Ly = 0; Ly < LH; Ly++) {
    for (Lx = 0; Lx < LW; Lx++) {
      mFb[FbIndex (Lx, Ly)] = mCanvas[Ly * LW + Lx];
    }
  }
  mGop->Blt (mGop, (EFI_GRAPHICS_OUTPUT_BLT_PIXEL *)mFb, EfiBltBufferToVideo, 0, 0, 0, 0, mFbW, mFbH, 0);
}

// Something else (the UsbPowerAuditDxe screens, UiApp) drew over the menu?
STATIC
BOOLEAN
Overwritten (
  VOID
  )
{
  EFI_GRAPHICS_OUTPUT_BLT_PIXEL  Px[4];
  UINTN                          Index, Lx, Ly;
  CONST UINTN                    Probe[4][2] = { { 8, 8 }, { 1270, 100 }, { 20, 700 }, { 640, 360 } };
  UINT32                         Want, Have;

  for (Index = 0; Index < 4; Index++) {
    Lx = Probe[Index][0];
    Ly = Probe[Index][1];
    Want = mFb[FbIndex (Lx, Ly)];
    if (EFI_ERROR (mGop->Blt (mGop, &Px[Index], EfiBltVideoToBltBuffer, FbIndex (Lx, Ly) % mFbW,
                              FbIndex (Lx, Ly) / mFbW, 0, 0, 1, 1, 0))) {
      return FALSE;
    }
    Have = (*(UINT32 *)&Px[Index]) & 0x00FFFFFF;
    if (Have != (Want & 0x00FFFFFF)) {
      return TRUE;
    }
  }
  return FALSE;
}

STATIC
VOID
EFIAPI
SetStatus (
  IN UINT32        Color,     // kept for the call sites; one colour for messages
  IN CONST CHAR16  *Format,
  ...
  )
{
  VA_LIST  Args;

  VA_START (Args, Format);
  UnicodeVSPrint (mStatus, sizeof (mStatus), Format, Args);
  VA_END (Args);
}

// ---------------------------------------------------------------- settings

#define SAVE_TICKS  50                // 1 s, so that several changes are one write

// Takes over what the user has changed; SaveSettings writes it.
STATIC
VOID
SettingsChanged (
  VOID
  )
{
  if (mSettings != NULL) {
    mSettings->Current.Rotation = mRotation;
    mSettings->Current.Dim      = (UINT8)(2 - GetBrightness ());
    mSettings->Current.Advanced = mView.Advanced ? 1 : 0;
    mSaveTicks                  = SAVE_TICKS;
  }
}

STATIC
VOID
SaveSettings (
  VOID
  )
{
  if (mSaveTicks == 0) {
    return;
  }
  mSaveTicks  = 0;
  mView.Saves = !EFI_ERROR (mSettings->Save ());
  if (mView.Saves) {
    SetStatus (COLOR_WARN, L"Saved.");
  } else if (mSettings->File == EFI_NOT_FOUND) {
    SetStatus (COLOR_WARN, L"Kept until the restart. To save it, update the UEFI with the Switch Control Center.");
  } else {
    SetStatus (COLOR_WARN, L"Not saved on the microSD card: %r", mSettings->File);
  }
}

// ---------------------------------------------------------------- actions

STATIC
VOID
ClearForText (
  VOID
  )
{
  gST->ConOut->SetAttribute (gST->ConOut, EFI_LIGHTGRAY | EFI_BACKGROUND_BLACK);
  gST->ConOut->ClearScreen (gST->ConOut);
}

// The kind of a drive, from its device path.
STATIC
CONST CHAR16 *
DriveKind (
  IN EFI_DEVICE_PATH_PROTOCOL  *Path
  )
{
  for ( ; (Path != NULL) && !IsDevicePathEnd (Path); Path = NextDevicePathNode (Path)) {
    if ((DevicePathType (Path) == MESSAGING_DEVICE_PATH) &&
        ((DevicePathSubType (Path) == MSG_USB_DP) || (DevicePathSubType (Path) == MSG_USB_WWID_DP))) {
      return L"USB";
    }
    if ((DevicePathType (Path) == MEDIA_DEVICE_PATH) && (DevicePathSubType (Path) == MEDIA_PIWG_FW_VOL_DP)) {
      return L"Built in";
    }
  }
  return L"microSD";                  // the only other drive with a driver (SdMmcDxe)
}

STATIC
VOID
SizeText (
  IN  EFI_BLOCK_IO_MEDIA  *Media,
  OUT CHAR16              *Text
  )
{
  UINT64  Tenths = (Media->LastBlock + 1) * Media->BlockSize / (SIZE_1GB / 10);

  UnicodeSPrint (Text, MENU_TEXT * sizeof (CHAR16), L"%lu.%lu GB", Tenths / 10, Tenths % 10);
}

// Whole drives with a medium, for the Storage lines.
STATIC
VOID
ReadDrives (
  VOID
  )
{
  EFI_HANDLE             *Handles;
  UINTN                  Count, Index, Usb = 0;
  EFI_BLOCK_IO_PROTOCOL  *Bio;
  CONST CHAR16           *Kind;
  CHAR16                 First[MENU_TEXT];

  StrCpyS (mView.Sd, MENU_TEXT, L"Not found");
  StrCpyS (mView.Usb, MENU_TEXT, L"None");
  if (EFI_ERROR (gBS->LocateHandleBuffer (ByProtocol, &gEfiBlockIoProtocolGuid, NULL, &Count, &Handles))) {
    return;
  }
  for (Index = 0; Index < Count; Index++) {
    if (EFI_ERROR (gBS->HandleProtocol (Handles[Index], &gEfiBlockIoProtocolGuid, (VOID **)&Bio)) ||
        Bio->Media->LogicalPartition || !Bio->Media->MediaPresent) {
      continue;
    }
    Kind = DriveKind (DevicePathFromHandle (Handles[Index]));
    if (StrCmp (Kind, L"microSD") == 0) {
      SizeText (Bio->Media, mView.Sd);
    } else if (StrCmp (Kind, L"USB") == 0) {
      if (Usb++ == 0) {
        SizeText (Bio->Media, First);
      }
    }
  }
  FreePool (Handles);
  if (Usb == 1) {
    StrCpyS (mView.Usb, MENU_TEXT, First);
  } else if (Usb > 1) {
    UnicodeSPrint (mView.Usb, sizeof (mView.Usb), L"%u drives", (UINT32)Usb);
  }
}

// Is \EFI\Microsoft\Boot\bootmgfw.efi on the drive (or partition) at Path?
STATIC
BOOLEAN
HasWindows (
  IN EFI_DEVICE_PATH_PROTOCOL  *Path
  )
{
  EFI_HANDLE                       *Handles;
  UINTN                            Count, Index, Size = GetDevicePathSize (Path) - END_DEVICE_PATH_LENGTH;
  EFI_DEVICE_PATH_PROTOCOL         *Dp;
  EFI_SIMPLE_FILE_SYSTEM_PROTOCOL  *Fs;
  EFI_FILE_PROTOCOL                *Root, *File;
  BOOLEAN                          Found = FALSE;

  if ((Size == 0) ||
      EFI_ERROR (gBS->LocateHandleBuffer (ByProtocol, &gEfiSimpleFileSystemProtocolGuid, NULL, &Count, &Handles))) {
    return FALSE;
  }
  for (Index = 0; Index < Count && !Found; Index++) {
    Dp = DevicePathFromHandle (Handles[Index]);
    if ((Dp == NULL) || (GetDevicePathSize (Dp) < Size) || (CompareMem (Dp, Path, Size) != 0) ||
        EFI_ERROR (gBS->HandleProtocol (Handles[Index], &gEfiSimpleFileSystemProtocolGuid, (VOID **)&Fs)) ||
        EFI_ERROR (Fs->OpenVolume (Fs, &Root))) {
      continue;
    }
    if (!EFI_ERROR (Root->Open (Root, &File, L"\\EFI\\Microsoft\\Boot\\bootmgfw.efi", EFI_FILE_MODE_READ, 0))) {
      Found = TRUE;
      File->Close (File);
    }
    Root->Close (Root);
  }
  FreePool (Handles);
  return Found;
}

STATIC
BOOLEAN
IsShell (
  IN EFI_BOOT_MANAGER_LOAD_OPTION  *Option
  )
{
  return (Option->Description != NULL) && (StrStr (Option->Description, L"Shell") != NULL);
}

// The boot options in their order, without the hidden ones and the applications.
STATIC
VOID
ReadBootOptions (
  VOID
  )
{
  EFI_BOOT_MANAGER_LOAD_OPTION  *Options;
  UINTN                         Count, Index, K, First = MENU_MAX_BOOT;
  CONST CHAR16                  *Kind;

  // USB drives came up after the boot manager made its list.
  EfiBootManagerRefreshAllBootOption ();

  mView.BootCount = 0;
  mWindows        = MENU_MAX_BOOT;
  Options         = EfiBootManagerGetLoadOptions (&Count, LoadOptionTypeBoot);
  for (Index = 0; Index < Count && mView.BootCount < MENU_MAX_BOOT; Index++) {
    if (((Options[Index].Attributes & LOAD_OPTION_ACTIVE) == 0) ||
        ((Options[Index].Attributes & LOAD_OPTION_HIDDEN) != 0) ||
        ((Options[Index].Attributes & LOAD_OPTION_CATEGORY) != LOAD_OPTION_CATEGORY_BOOT)) {
      continue;
    }
    K              = mView.BootCount++;
    mBootNumber[K] = (UINT16)Options[Index].OptionNumber;
    Kind           = DriveKind (Options[Index].FilePath);
    UnicodeSPrint (mView.BootTitle[K], sizeof (mView.BootTitle[K]), L"%s",
                   (Options[Index].Description != NULL) ? Options[Index].Description : L"(no name)");
    if (StrCmp (Kind, L"microSD") == 0) {
      UnicodeSPrint (mView.BootSub[K], sizeof (mView.BootSub[K]), L"microSD, %s", mView.Sd);
    } else {
      StrCpyS (mView.BootSub[K], MENU_TEXT, Kind);
    }
    if (IsShell (&Options[Index])) {
      continue;
    }
    if (First == MENU_MAX_BOOT) {
      First = K;
    }
    if (HasWindows (Options[Index].FilePath) || (StrStr (mView.BootTitle[K], L"Windows Boot Manager") != NULL)) {
      StrCpyS (mView.BootTitle[K], MENU_TEXT, L"Windows");
      if (mWindows == MENU_MAX_BOOT) {
        mWindows = K;
      }
    }
  }
  if (mWindows == MENU_MAX_BOOT) {
    mWindows = First;
  }
  EfiBootManagerFreeLoadOptions (Options, Count);
}

// Index: in the list of ReadBootOptions.
STATIC
VOID
BootOption (
  IN UINTN  Index
  )
{
  EFI_BOOT_MANAGER_LOAD_OPTION  Option;
  CHAR16                        Name[9];
  SWITCH_SPLASH_PROTOCOL        *Splash = NULL;

  if (Index >= mView.BootCount) {
    SetStatus (COLOR_WARN, L"Nothing to start was found.");
    return;
  }
  UnicodeSPrint (Name, sizeof (Name), L"Boot%04x", mBootNumber[Index]);
  if (EFI_ERROR (EfiBootManagerVariableToLoadOption (Name, &Option))) {
    SetStatus (COLOR_WARN, L"%s is gone.", Name);
    return;
  }
  ClearForText ();
  // The logo again while the loader works; it goes away on its own under Windows.
  if (!IsShell (&Option) &&
      !EFI_ERROR (gBS->LocateProtocol (&gSwitchSplashProtocolGuid, NULL, (VOID **)&Splash))) {
    Splash->Show ();
  }
  EfiBootManagerBoot (&Option);
  if (Splash != NULL) {
    Splash->Release (FALSE);
  }
  if (EFI_ERROR (Option.Status)) {
    SetStatus (COLOR_WARN, L"%s: %r", mView.BootTitle[Index], Option.Status);
  }
  EfiBootManagerFreeLoadOption (&Option);
}

STATIC
VOID
OpenShell (
  VOID
  )
{
  UINTN  Index;

  for (Index = 0; Index < mView.BootCount; Index++) {
    if (StrStr (mView.BootTitle[Index], L"Shell") != NULL) {
      BootOption (Index);
      return;
    }
  }
  SetStatus (COLOR_WARN, L"The UEFI Shell was not found.");
}

STATIC
VOID
OpenBootManager (
  VOID
  )
{
  EFI_BOOT_MANAGER_LOAD_OPTION  Menu;

  if (EFI_ERROR (EfiBootManagerGetBootManagerMenu (&Menu))) {
    SetStatus (COLOR_WARN, L"The Boot Manager (UiApp) was not found.");
    return;
  }
  ClearForText ();
  EfiBootManagerBoot (&Menu);
  EfiBootManagerFreeLoadOption (&Menu);
}

// \bootloader\update.bin from any FAT volume (hekate keeps a copy of itself there).
STATIC
VOID *
LoadPayload (
  OUT UINTN  *Size
  )
{
  EFI_HANDLE                       *Handles;
  UINTN                            Count, Index, InfoSize;
  EFI_SIMPLE_FILE_SYSTEM_PROTOCOL  *Fs;
  EFI_FILE_PROTOCOL                *Root, *File;
  EFI_FILE_INFO                    *Info;
  VOID                             *Buffer = NULL;
  UINTN                            Read;

  if (EFI_ERROR (gBS->LocateHandleBuffer (ByProtocol, &gEfiSimpleFileSystemProtocolGuid, NULL, &Count, &Handles))) {
    return NULL;
  }
  for (Index = 0; Index < Count && Buffer == NULL; Index++) {
    if (EFI_ERROR (gBS->HandleProtocol (Handles[Index], &gEfiSimpleFileSystemProtocolGuid, (VOID **)&Fs))) {
      continue;
    }
    if (EFI_ERROR (Fs->OpenVolume (Fs, &Root))) {
      continue;
    }
    if (!EFI_ERROR (Root->Open (Root, &File, L"\\bootloader\\update.bin", EFI_FILE_MODE_READ, 0))) {
      InfoSize = SIZE_OF_EFI_FILE_INFO + 512;
      Info     = AllocateZeroPool (InfoSize);
      if ((Info != NULL) && !EFI_ERROR (File->GetInfo (File, &gEfiFileInfoGuid, &InfoSize, Info)) &&
          (Info->FileSize >= PAYLOAD_MIN_SIZE) && (Info->FileSize <= IRAM_PAYLOAD_SIZE)) {
        Read   = (UINTN)Info->FileSize;
        Buffer = AllocateZeroPool ((Read + 3) & ~(UINTN)3);
        if ((Buffer != NULL) && (EFI_ERROR (File->Read (File, &Read, Buffer)) || (Read != Info->FileSize))) {
          FreePool (Buffer);
          Buffer = NULL;
        } else if (Buffer != NULL) {
          *Size = Read;
        }
      }
      if (Info != NULL) {
        FreePool (Info);
      }
      File->Close (File);
    }
    Root->Close (Root);
  }
  FreePool (Handles);
  return Buffer;
}

STATIC
VOID
ReturnToHekate (
  VOID
  )
{
  UINT32  Hidrev;
  UINT8   *Payload;
  UINTN   Size = 0, Offset;

  Hidrev = MmioRead32 (MISC_GP_HIDREV);
  if ((((Hidrev >> 8) & 0xFF) != 0x21) || (((Hidrev >> 4) & 0xF) >= 2)) {
    SetStatus (COLOR_WARN, L"Not an Erista Switch (HIDREV %08x): reboot-to-payload is not possible.", Hidrev);
    return;
  }

  Payload = LoadPayload (&Size);
  if (Payload == NULL) {
#ifdef SWITCH_BOOT_CHAIN_HEKATE
    // switchroot's bl31 turns PSCI SYSTEM_RESET into reboot-to-payload (hekate).
    gRT->ResetSystem (EfiResetCold, EFI_SUCCESS, 0, NULL);
#endif
    SetStatus (COLOR_WARN, L"\\bootloader\\update.bin not found on the SD.");
    return;
  }

  gBS->RaiseTPL (TPL_HIGH_LEVEL);

  // SCLK to its POR default so the PMC APB clock source does not change on reset.
  MmioWrite32 (CAR_BASE + CAR_SCLK_BURST_POLICY, SCLK_BURST_POLICY_POR);
  MmioWrite32 (CAR_BASE + CAR_SCLK_RATE, 0);
  ArmDataSynchronizationBarrier ();
  gBS->Stall (1000);

  for (Offset = 0; Offset < IRAM_PAYLOAD_SIZE; Offset += 4) {
    MmioWrite32 (IRAM_PAYLOAD + Offset, 0);
  }
  for (Offset = 0; Offset < Size; Offset += 4) {
    MmioWrite32 (IRAM_PAYLOAD + Offset, *(UINT32 *)(Payload + Offset));
  }
  // hekate boot_cfg_t at +0x94: zero = show the hekate menu.
  for (Offset = 0; Offset < PAYLOAD_BOOTCFG_SIZE; Offset += 4) {
    MmioWrite32 (IRAM_PAYLOAD + PAYLOAD_BOOTCFG + Offset, 0);
  }
  ArmDataSynchronizationBarrier ();

  MmioOr32 (PMC_BASE + PMC_SCRATCH0, PMC_SCRATCH0_WARMBOOT);
  // BootROM SDRAM init patched to an SVC right after the second write ...
  MmioWrite32 (PMC_BASE + PMC_SCRATCH45, 0x2E38DFFF);
  MmioWrite32 (PMC_BASE + PMC_SCRATCH46, 0x6001DC28);
  // ... and the SVC handler jumps to the payload in IRAM.
  MmioWrite32 (PMC_BASE + PMC_SCRATCH33, (UINT32)IRAM_PAYLOAD);
  MmioWrite32 (PMC_BASE + PMC_SCRATCH40, 0x6000F208);
  ArmDataSynchronizationBarrier ();
  MmioOr32 (PMC_BASE + PMC_CNTRL, PMC_CNTRL_MAIN_RST);
  ArmDataSynchronizationBarrier ();

  gBS->Stall (100000);
  CpuDeadLoop ();
}

STATIC
VOID
PowerOff (
  VOID
  )
{
  UINT8    Cfg2 = 0;
  EFI_TPL  OldTpl;

  // TPL_CALLBACK: no I2C5 user (SidebandButtonDxe, UsbPowerAuditDxe) cuts in.
  OldTpl = gBS->RaiseTPL (TPL_CALLBACK);
  if (i2c_recv_buf_small (&Cfg2, 1, I2C_5, MAX77620_ADDR, MAX77620_ONOFFCNFG2) == 1) {
    i2c_send_byte (I2C_5, MAX77620_ADDR, MAX77620_ONOFFCNFG2, (UINT8)(Cfg2 & ~ONOFFCNFG2_SFT_RST_WK));
  }
  i2c_send_byte (I2C_5, MAX77620_ADDR, MAX77620_ONOFFCNFG1, ONOFFCNFG1_SFT_RST);
  gBS->Stall (300000);
  i2c_send_byte (I2C_5, MAX77620_ADDR, MAX77620_ONOFFCNFG1, ONOFFCNFG1_PWR_OFF);
  gBS->Stall (300000);
  gBS->RestoreTPL (OldTpl);
  SetStatus (COLOR_WARN, L"Power off did not happen (MAX77620 ONOFFCNFG2 was %02x).", Cfg2);
}

STATIC
VOID
SetRotation (
  IN UINT8  Rotation
  )
{
  mRotation = Rotation;
  SettingsChanged ();
}

STATIC
VOID
SetMode (
  IN BOOLEAN  Advanced
  )
{
  mView.Advanced = Advanced;
  mView.Tab      = TabMain;
  mView.Focus    = Advanced ? (UINTN)ActTab0 : (UINTN)ActStartWindows;
}

// The text log of this start, kept by Drivers/SwitchSplashDxe.
STATIC
VOID
ReadLog (
  VOID
  )
{
  SWITCH_SPLASH_PROTOCOL  *Splash;

  if (mLog == NULL) {
    mLog = AllocatePool (LOG_SIZE * sizeof (CHAR16));
  }
  if ((mLog != NULL) && !EFI_ERROR (gBS->LocateProtocol (&gSwitchSplashProtocolGuid, NULL, (VOID **)&Splash))) {
    mView.LogLength = Splash->GetLog (mLog, LOG_SIZE);
    mView.Log       = mLog;
  }
  mView.LogProblems = FALSE;
  MenuLogIndex (&mView);
}

// USB devices, hubs included: a device has one UsbIo per interface.
STATIC
UINTN
UsbDevices (
  VOID
  )
{
  EFI_HANDLE                *Handles;
  UINTN                     Count, Index, Found = 0;
  EFI_DEVICE_PATH_PROTOCOL  *Path, *Last;

  if (EFI_ERROR (gBS->LocateHandleBuffer (ByProtocol, &gEfiUsbIoProtocolGuid, NULL, &Count, &Handles))) {
    return 0;
  }
  for (Index = 0; Index < Count; Index++) {
    Last = NULL;
    for (Path = DevicePathFromHandle (Handles[Index]); (Path != NULL) && !IsDevicePathEnd (Path); Path = NextDevicePathNode (Path)) {
      Last = Path;
    }
    if ((Last != NULL) && (DevicePathType (Last) == MESSAGING_DEVICE_PATH) && (DevicePathSubType (Last) == MSG_USB_DP) &&
        (((USB_DEVICE_PATH *)Last)->InterfaceNumber == 0)) {
      Found++;
    }
  }
  FreePool (Handles);
  return Found;
}

STATIC
VOID
ReadDevices (
  VOID
  )
{
  SWITCH_BRING_UP_PROTOCOL  *BringUp;
  UINTN                     K, Usb;

  if (EFI_ERROR (gBS->LocateProtocol (&gSwitchBringUpProtocolGuid, NULL, (VOID **)&BringUp))) {
    return;
  }
  for (K = 0; K < MENU_DEVICES; K++) {
    mView.DeviceState[K] = (UINT8)BringUp->Result[K].State;
    StrCpyS (mView.DeviceDetail[K], MENU_DETAIL, BringUp->Result[K].Detail);
  }
  if (BringUp->Result[BringUpUsb].State == BringUpReady) {
    Usb = UsbDevices ();
    UnicodeSPrint (mView.DeviceDetail[BringUpUsb], sizeof (mView.DeviceDetail[BringUpUsb]), L"%s; %u USB device%s now",
                   BringUp->Result[BringUpUsb].Detail, (UINT32)Usb, (Usb == 1) ? L"" : L"s");
  }
}

STATIC
VOID
Activate (
  IN UINTN  Action
  )
{
  switch (Action) {                   // the ways out of this screen
    case ActStartWindows:
    case ActHekate:
    case ActPowerOff:
    case ActBootManager:
    case ActShell:        SaveSettings ();
  }
  mStatus[0] = L'\0';
  if ((Action >= ActBoot0) && (Action < ActBoot0 + MENU_MAX_BOOT)) {
    SaveSettings ();
  }
  if ((Action >= ActBoot0) && (Action < ActBoot0 + MENU_MAX_BOOT)) {
    BootOption (Action - ActBoot0);
  } else if ((Action >= ActTab0) && (Action < ActTab0 + TabCount)) {
    mView.Tab = Action - ActTab0;
    if (mView.Tab == TabLog) {
      ReadLog ();
    } else if (mView.Tab == TabDevices) {
      ReadDevices ();
    }
    return;
  }
  switch (Action) {
    case ActStartWindows: BootOption (mWindows);                       break;
    case ActHekate:       ReturnToHekate ();                           break;
    case ActPowerOff:     PowerOff ();                                 break;
    case ActBootManager:  OpenBootManager ();                          break;
    case ActShell:        OpenShell ();                                break;
    case ActMode:
      SetMode (!mView.Advanced);
      SettingsChanged ();
      return;
    case ActLogOlder:
    case ActLogNewer:
    case ActLogFirst:
    case ActLogLast:      MenuLogMove (&mView, Action);                return;
    case ActLogFilter:
      mView.LogProblems = !mView.LogProblems;
      MenuLogIndex (&mView);
      return;
    case ActRotate:       SetRotation (mRotation ^ 1);                 break;
    case ActRotate0:      SetRotation (0);                             break;
    case ActRotate180:    SetRotation (1);                             break;
    case ActBright:       SetBrightness ((mView.Brightness + 1) % 3);  SettingsChanged (); break;
    case ActBrightLow:    SetBrightness (0);                           SettingsChanged (); break;
    case ActBrightMid:    SetBrightness (1);                           SettingsChanged (); break;
    case ActBrightHigh:   SetBrightness (2);                           SettingsChanged (); break;
  }
  mView.Rotation   = mRotation;
  mView.Brightness = GetBrightness ();
}

// ---------------------------------------------------------------- input

STATIC
VOID
FindTouch (
  VOID
  )
{
  EFI_HANDLE  Handle;
  EFI_STATUS  Status;
  struct {
    VENDOR_DEVICE_PATH        Vendor;
    EFI_DEVICE_PATH_PROTOCOL  End;
  } Path;
  EFI_DEVICE_PATH_PROTOCOL  *Dp;

  Path.Vendor.Header.Type    = HARDWARE_DEVICE_PATH;
  Path.Vendor.Header.SubType = HW_VENDOR_DP;
  SetDevicePathNodeLength (&Path.Vendor.Header, sizeof (VENDOR_DEVICE_PATH));
  CopyGuid (&Path.Vendor.Guid, &mTouchDeviceGuid);
  SetDevicePathEndNode (&Path.End);

  Dp     = (EFI_DEVICE_PATH_PROTOCOL *)&Path;
  Status = gBS->LocateDevicePath (&gEfiAbsolutePointerProtocolGuid, &Dp, &Handle);
  if (!EFI_ERROR (Status) && IsDevicePathEnd (Dp)) {
    gBS->HandleProtocol (Handle, &gEfiAbsolutePointerProtocolGuid, (VOID **)&mTouch);
  }
}

// Returns TRUE when the picture needs redrawing. Released: the action that was
// touched, or ActNone.
STATIC
BOOLEAN
PollTouch (
  OUT UINTN  *Released
  )
{
  EFI_ABSOLUTE_POINTER_STATE  State;
  BOOLEAN                     Down;
  INTN                        Lx, Ly;
  UINTN                       Was = mView.Pressed;

  *Released = ActNone;
  if ((mTouch == NULL) || EFI_ERROR (mTouch->GetState (mTouch, &State))) {
    return FALSE;
  }
  Down = (State.ActiveButtons & EFI_ABSP_TouchActive) != 0;
  FbToLandscape ((UINTN)State.CurrentX, (UINTN)State.CurrentY, &Lx, &Ly);
  if (Down) {
    if (!mTouching) {
      mView.Pressed = MenuHitTest (Lx, Ly);
      if (mView.Pressed != ActNone) {
        mView.Focus = mView.Pressed;
      }
    } else if ((mView.Pressed != ActNone) && (MenuHitTest (Lx, Ly) != mView.Pressed)) {
      mView.Pressed = ActNone;        // slid off the item: cancel
    }
  } else if (mTouching) {
    *Released     = (MenuHitTest (Lx, Ly) == mView.Pressed) ? mView.Pressed : (UINTN)ActNone;
    mView.Pressed = ActNone;
  }
  mTouching = Down;
  return mView.Pressed != Was;
}

// The keys go through the items of the last picture.
STATIC
VOID
MoveFocus (
  IN BOOLEAN  Forward
  )
{
  UINTN  Index;

  if (gMenuItemCount == 0) {
    return;
  }
  for (Index = 0; Index < gMenuItemCount && gMenuItems[Index].Action != mView.Focus; Index++) {
  }
  Index       = Forward ? (Index + 1) % gMenuItemCount : (Index + gMenuItemCount - 1) % gMenuItemCount;
  mView.Focus = gMenuItems[Index].Action;
}

// What the bring-up of the devices found (Drivers/UsbPowerAuditDxe).
STATIC
VOID
ReadConnections (
  VOID
  )
{
  SWITCH_BRING_UP_PROTOCOL  *BringUp;

  if (EFI_ERROR (gBS->LocateProtocol (&gSwitchBringUpProtocolGuid, NULL, (VOID **)&BringUp))) {
    return;
  }
  mView.Connection[ConTv]        = BringUp->TvOn ? L"On" : L"Off";
  mView.Connection[ConAudio]     = BringUp->AudioFound ? L"Ready" : L"Not found";
  mView.Connection[ConWifi]      = BringUp->WifiFound ? L"Ready" : L"Not found";
  mView.Connection[ConBluetooth] = BringUp->BluetoothFound ? L"Ready" : L"Not found";
}

// ---------------------------------------------------------------- main

#define TICK_100NS      200000        // 20 ms
#define TICKS_SENSORS   100           // 2 s
#define TICKS_PROBE     25            // 0.5 s

EFI_STATUS
EFIAPI
SwitchMenuMain (
  IN EFI_HANDLE        ImageHandle,
  IN EFI_SYSTEM_TABLE  *SystemTable
  )
{
  EFI_STATUS     Status;
  EFI_EVENT      Timer, Events[2];
  EFI_INPUT_KEY  Key;
  UINTN          Index, Released, Ticks = 0;
  BOOLEAN        Dirty = TRUE, Leave = FALSE;

  Status = gBS->HandleProtocol (gST->ConsoleOutHandle, &gEfiGraphicsOutputProtocolGuid, (VOID **)&mGop);
  if (EFI_ERROR (Status)) {
    Status = gBS->LocateProtocol (&gEfiGraphicsOutputProtocolGuid, NULL, (VOID **)&mGop);
  }
  if (EFI_ERROR (Status)) {
    return Status;
  }
  mFbW      = mGop->Mode->Info->HorizontalResolution;
  mFbH      = mGop->Mode->Info->VerticalResolution;
  mPortrait = mFbH > mFbW;
  if ((mPortrait ? mFbH : mFbW) < LW || (mPortrait ? mFbW : mFbH) < LH) {
    return EFI_UNSUPPORTED;      // the layout needs 1280 x 720
  }
  mFb         = AllocateZeroPool (mFbW * mFbH * sizeof (UINT32));
  mCanvas     = AllocatePool (LW * LH * sizeof (UINT32));
  mBackground = AllocatePool (LW * LH * sizeof (UINT32));
  if ((mFb == NULL) || (mCanvas == NULL)) {
    return EFI_OUT_OF_RESOURCES;
  }
  if (mBackground != NULL) {
    MenuRenderBackground (mBackground);
  }

  if (EFI_ERROR (gBS->LocateProtocol (&gSwitchSettingsProtocolGuid, NULL, (VOID **)&mSettings))) {
    mSettings = NULL;
  } else {
    mRotation   = mSettings->Current.Rotation;
    mView.Saves = !EFI_ERROR (mSettings->File);
  }

#ifdef __SWOA_UEFI_VERSION__
  UnicodeSPrint (mView.Version, sizeof (mView.Version), L"%a", __SWOA_UEFI_VERSION__);
#else
  StrCpyS (mView.Version, MENU_TEXT, L"Test");
#endif
#ifdef SWITCH_BOOT_CHAIN_HEKATE
  mView.Chain = L"Started by hekate";
#else
  mView.Chain = L"Started by coreboot";
#endif
  SetMode ((mSettings != NULL) && (mSettings->Current.Advanced != 0));
  mView.Rotation   = mRotation;
  mView.Brightness = GetBrightness ();
  SensorsInit ();
  SensorsRead (&mView);
  ReadConnections ();
  ReadDrives ();
  ReadBootOptions ();

  FindTouch ();
  gST->ConIn->Reset (gST->ConIn, FALSE);
  gST->ConOut->EnableCursor (gST->ConOut, FALSE);

  gBS->CreateEvent (EVT_TIMER, 0, NULL, NULL, &Timer);
  gBS->SetTimer (Timer, TimerPeriodic, TICK_100NS);
  Events[0] = gST->ConIn->WaitForKey;
  Events[1] = Timer;

  while (!Leave) {
    if (Dirty) {
      Render ();
      Dirty = FALSE;
    }
    gBS->WaitForEvent (2, Events, &Index);

    if (Index == 0) {
      while (!Leave && !EFI_ERROR (gST->ConIn->ReadKeyStroke (gST->ConIn, &Key))) {
        if ((Key.ScanCode == SCAN_UP) || (Key.ScanCode == SCAN_LEFT)) {
          MoveFocus (FALSE);
        } else if ((Key.ScanCode == SCAN_DOWN) || (Key.ScanCode == SCAN_RIGHT) || (Key.UnicodeChar == CHAR_TAB)) {
          MoveFocus (TRUE);
        } else if ((Key.UnicodeChar == CHAR_CARRIAGE_RETURN) || (Key.UnicodeChar == L' ')) {
          Activate (mView.Focus);
          Render ();                  // the items of the new page, for the next key
        } else if (Key.ScanCode == SCAN_ESC) {
          if (mView.Advanced) {
            SetMode (FALSE);
            Render ();
          } else {
            Leave = TRUE;
          }
        }
        Dirty = TRUE;
      }
      continue;
    }

    // 20 ms tick: touch, the values, and whether someone drew over the screen.
    Ticks++;
    if ((mSaveTicks == 1) && !mTouching) {
      SaveSettings ();
      Dirty = TRUE;
    } else if (mSaveTicks > 1) {
      mSaveTicks--;
    }
    if ((mTouch == NULL) && ((Ticks % 50) == 0)) {
      FindTouch ();
      Dirty |= (mTouch != NULL);
    }
    if (PollTouch (&Released)) {
      Dirty = TRUE;
      if (Released != ActNone) {
        Render ();
        Activate (Released);
      }
    }
    if (!mTouching && ((Ticks % TICKS_SENSORS) == 0)) {
      SensorsRead (&mView);
      Dirty = TRUE;
    }
    if (!Dirty && ((Ticks % TICKS_PROBE) == 0) && Overwritten ()) {
      Dirty = TRUE;
    }
  }

  // BDS goes on with the normal boot order.
  SaveSettings ();
  ClearForText ();
  gBS->CloseEvent (Timer);
  FreePool (mFb);
  FreePool (mCanvas);
  if (mLog != NULL) {
    FreePool (mLog);
  }
  if (mBackground != NULL) {
    FreePool (mBackground);
  }
  return EFI_SUCCESS;
}
