/** @file
  SwitchSplashDxe: an animated logo at boot instead of the text log.

  - Everything written to ConOut is kept in memory (the last 64 K characters).
    While the logo is shown it goes nowhere else, and GOP Blts of other drivers
    (GraphicsConsoleDxe) are dropped, so nothing draws over the logo.
  - A TPL_NOTIFY timer draws the animation straight into the framebuffer; it
    goes on while UsbPowerAuditDxe works for seconds at TPL_CALLBACK.
  - The log comes up instead of the logo when
      * VOL- is held (from the start or at any time while the logo is shown),
      * an exception is reported, or the SD loader reports "FAIL:",
      * nothing has been printed and no progress made for a while (a hang),
      * the Shell is started or nothing could be booted (PlatformBm.c).
  - The logo goes away without the log when an application of the firmware
    volume starts (touch menu, UiApp), and when Windows takes the screen.
**/

#include <PiDxe.h>
#include <Uefi.h>
#include <Library/BaseLib.h>
#include <Library/BaseMemoryLib.h>
#include <Library/DebugLib.h>
#include <Library/DevicePathLib.h>
#include <Library/MemoryAllocationLib.h>
#include <Library/PcdLib.h>
#include <Library/TimerLib.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Library/UefiLib.h>
#include <Protocol/GraphicsOutput.h>
#include <Protocol/LoadedImage.h>
#include <Protocol/SimpleTextOut.h>
#include <Protocol/SwitchSplash.h>

#include <Foundation/Types.h>
#include <Device/T210.h>
#include <Library/GpioLib.h>

#include <Guid/EventGroup.h>

#include "SplashDraw.h"

#define FRAME_100NS        333333      // 30 frames per second
#define LOG_CHARS          0x10000     // power of 2
#define VOL_DOWN_FRAMES    5           // about 170 ms
#define VOL_UP_FRAMES      2
#define QUIET_LIMIT_MS     45000       // no text and no progress: show the log
#define LOADER_LIMIT_MS    60000       // the same once a boot option runs

STATIC EFI_GRAPHICS_OUTPUT_PROTOCOL          *mGop;
STATIC EFI_GRAPHICS_OUTPUT_PROTOCOL_BLT      mBlt;
STATIC EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL       *mOut;
STATIC EFI_TEXT_STRING                       mOutputString;
STATIC EFI_TEXT_CLEAR_SCREEN                 mClearScreen;
STATIC EFI_TEXT_SET_MODE                     mSetMode;
STATIC EFI_TEXT_RESET                        mReset;

STATIC UINT32             *mFb;
STATIC UINTN              mFbW, mFbH, mStride;
STATIC EFI_EVENT          mTimer;
STATIC EFI_EVENT          mImageEvent;
STATIC VOID               *mImageRegistration;

STATIC volatile BOOLEAN   mActive;         // the logo owns the screen
STATIC volatile BOOLEAN   mBooting;        // ReadyToBoot was signalled
STATIC BOOLEAN            mKeepLog;        // the log was asked for: no logo again
STATIC UINT64             mStart;          // counter at the first frame
STATIC volatile UINT64    mLastActivity;
STATIC UINT32             mBarTarget, mBar;   // 0..1000
STATIC UINT32             mVolDown, mVolUp;
STATIC volatile BOOLEAN   mMenu;           // VOL+ was pressed

STATIC CHAR16             *mLog;
STATIC volatile UINTN     mLogEnd;         // characters ever written

STATIC UINT32             *mCanvas;        // landscape picture

// Did someone else draw? Points that are lit in the finished picture, then four
// inside the squares of the Windows logo, which covers none of the first five.
STATIC CONST UINT32       mProbes[][2] = {
  { 527, 260 }, { 571, 260 }, { 640, 212 }, { 709, 260 }, { 752, 247 },
  { 625, 260 }, { 655, 260 }, { 625, 290 }, { 655, 290 }
};
STATIC UINT32             mProbeValue[ARRAY_SIZE (mProbes)];

// ---------------------------------------------------------------- helpers

STATIC
UINT32
MsSince (
  IN UINT64  Then
  )
{
  UINT64  Frequency = GetPerformanceCounterProperties (NULL, NULL);

  return (UINT32)DivU64x64Remainder (MultU64x32 (GetPerformanceCounter () - Then, 1000), Frequency, NULL);
}

// Landscape (X, Y) -> framebuffer, as SwitchMenuApp with rotation 0.
STATIC
UINT32 *
Pixel (
  IN UINTN  X,
  IN UINTN  Y
  )
{
  return &mFb[(mFbH - 1 - X) * mStride + Y];
}

STATIC
VOID
ReadProbes (
  OUT UINT32  *Value
  )
{
  UINTN  Index;

  for (Index = 0; Index < ARRAY_SIZE (mProbes); Index++) {
    Value[Index] = *Pixel (mProbes[Index][0], mProbes[Index][1]) & 0xFFFFFF;
  }
}

STATIC
VOID
Flush (
  IN CONST SPLASH_RECT  *Rect
  )
{
  CONST UINT32  *From;
  INTN          X, Y;

  for (Y = Rect->Y; Y < Rect->Y + Rect->H; Y++) {
    From = &mCanvas[Y * SPLASH_W + Rect->X];
    for (X = Rect->X; X < Rect->X + Rect->W; X++) {
      *Pixel (X, Y) = *From++;
    }
  }
}

STATIC
VOID
DrawFrame (
  VOID
  )
{
  if (mBar < mBarTarget) {
    mBar += (mBarTarget - mBar + 15) / 16;
  }
  SplashFrame (mCanvas, MsSince (mStart), mBar, Flush);
  ReadProbes (mProbeValue);
}

STATIC
VOID
BlackScreen (
  VOID
  )
{
  UINTN  Y;

  for (Y = 0; Y < mFbH; Y++) {
    SetMem32 (&mFb[Y * mStride], mFbW * sizeof (UINT32), 0);
  }
}

// Take the logo off the screen but leave what someone else has drawn: only the
// pixels that still show our picture turn black.
STATIC
VOID
EraseLogo (
  VOID
  )
{
  CONST UINT32  *From = mCanvas;
  UINT32        *To;
  UINTN         X, Y;

  for (Y = 0; Y < SPLASH_H; Y++) {
    for (X = 0; X < SPLASH_W; X++, From++) {
      if ((*From & 0xFFFFFF) != 0) {
        To = Pixel (X, Y);
        if (((*To ^ *From) & 0xFFFFFF) == 0) {
          *To = 0;
        }
      }
    }
  }
}

// ---------------------------------------------------------------- the log

STATIC
VOID
Keep (
  IN CONST CHAR16  *String
  )
{
  while (*String != L'\0') {
    mLog[mLogEnd & (LOG_CHARS - 1)] = *String++;
    mLogEnd++;
  }
  mLastActivity = GetPerformanceCounter ();
}

// Print as much of the end of the log as fits on the screen.
STATIC
VOID
PrintLog (
  VOID
  )
{
  STATIC CHAR16  Chunk[129];
  UINTN          Columns = 80, Rows = 25;
  UINTN          End = mLogEnd, First, From, Start, Lines, Length, Index;

  mOut->QueryMode (mOut, (UINTN)mOut->Mode->Mode, &Columns, &Rows);
  First = (End > LOG_CHARS) ? End - LOG_CHARS : 0;
  From  = End;
  Start = End;       // start of the line looked at last
  Lines = 0;
  while (Start > First) {
    // One line back: [Index, Start).
    Index = Start - 1;
    while ((Index > First) && (mLog[(Index - 1) & (LOG_CHARS - 1)] != L'\n')) {
      Index--;
    }
    Length = Start - Index;
    Lines += 1 + Length / MAX (Columns, 1);
    if (Lines + 2 > Rows) {
      break;
    }
    Start = Index;
    From  = Index;
  }
  while (From < End) {
    for (Index = 0; (Index < ARRAY_SIZE (Chunk) - 1) && (From < End); Index++) {
      Chunk[Index] = mLog[From++ & (LOG_CHARS - 1)];
    }
    Chunk[Index] = L'\0';
    mOutputString (mOut, Chunk);
  }
}

STATIC
VOID
EndSplash (
  VOID
  )
{
  mActive = FALSE;
  gBS->SetTimer (mTimer, TimerCancel, 0);
}

// Windows takes the screen. It does not always clear it before it draws its own
// logo (seen after a start from the settings screen).
STATIC
VOID
HandOver (
  VOID
  )
{
  EndSplash ();
  EraseLogo ();
}

STATIC
BOOLEAN
EFIAPI
SplashRelease (
  IN BOOLEAN  ShowLog
  )
{
  if (!mActive) {
    return FALSE;
  }
  EndSplash ();
  BlackScreen ();
  mClearScreen (mOut);
  if (ShowLog) {
    mKeepLog = TRUE;
    PrintLog ();
  }
  return TRUE;
}

STATIC
VOID
EFIAPI
SplashShow (
  VOID
  )
{
  if (mKeepLog || mActive) {
    return;
  }
  mBar          = 0;
  mBarTarget    = 0;
  mVolDown      = 0;
  mVolUp        = 0;
  mMenu         = FALSE;
  mBooting      = FALSE;
  mStart        = GetPerformanceCounter ();
  mLastActivity = mStart;
  mActive       = TRUE;
  SplashStart (mCanvas);
  BlackScreen ();
  ReadProbes (mProbeValue);
  gBS->SetTimer (mTimer, TimerPeriodic, FRAME_100NS);
}

STATIC
VOID
EFIAPI
SplashSetProgress (
  IN UINTN  Percent
  )
{
  mBarTarget    = (UINT32)MIN (Percent, 100) * 10;
  mLastActivity = GetPerformanceCounter ();
}

STATIC
BOOLEAN
EFIAPI
SplashMenuRequested (
  VOID
  )
{
  BOOLEAN  Asked = mMenu;

  mMenu = FALSE;
  return Asked;
}

STATIC
UINTN
EFIAPI
SplashGetLog (
  OUT CHAR16  *Buffer,
  IN  UINTN   Size
  )
{
  UINTN    Count, From, Index;
  EFI_TPL  OldTpl = gBS->RaiseTPL (TPL_NOTIFY);      // nobody prints in between

  Count = (mLogEnd > LOG_CHARS) ? LOG_CHARS : mLogEnd;
  Count = (Count > Size) ? Size : Count;
  From  = mLogEnd - Count;
  for (Index = 0; Index < Count; Index++) {
    Buffer[Index] = mLog[(From + Index) & (LOG_CHARS - 1)];
  }
  gBS->RestoreTPL (OldTpl);
  return Count;
}

STATIC SWITCH_SPLASH_PROTOCOL  mSplash = {
  SplashShow, SplashRelease, SplashSetProgress, SplashMenuRequested, SplashGetLog
};

// ---------------------------------------------------------------- hooks

STATIC
EFI_STATUS
EFIAPI
HookOutputString (
  IN EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL  *This,
  IN CHAR16                           *String
  )
{
  if (String == NULL) {
    return EFI_INVALID_PARAMETER;
  }
  Keep (String);
  if (!mActive) {
    return mOutputString (This, String);
  }
  // DefaultExceptionHandlerLib, and the SD loader (sd-acpi-chainloader).
  if ((StrStr (String, L" Exception at ") != NULL) ||
      (mBooting && (StrStr (String, L"FAIL:") != NULL))) {
    SplashRelease (TRUE);
  }
  return EFI_SUCCESS;
}

// Before ReadyToBoot these come from the firmware's own log; afterwards from
// the Windows Boot Manager, which then owns the screen.
STATIC
EFI_STATUS
EFIAPI
HookClearScreen (
  IN EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL  *This
  )
{
  if (mActive) {
    if (!mBooting) {
      Keep (L"\r\n");
      return EFI_SUCCESS;
    }
    HandOver ();
  }
  return mClearScreen (This);
}

STATIC
EFI_STATUS
EFIAPI
HookSetMode (
  IN EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL  *This,
  IN UINTN                            ModeNumber
  )
{
  if (mActive && mBooting) {
    HandOver ();
  }
  return mSetMode (This, ModeNumber);
}

STATIC
EFI_STATUS
EFIAPI
HookReset (
  IN EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL  *This,
  IN BOOLEAN                          ExtendedVerification
  )
{
  if (mActive && mBooting) {
    HandOver ();
  }
  return mReset (This, ExtendedVerification);
}

STATIC
EFI_STATUS
EFIAPI
HookBlt (
  IN  EFI_GRAPHICS_OUTPUT_PROTOCOL       *This,
  IN  EFI_GRAPHICS_OUTPUT_BLT_PIXEL      *BltBuffer   OPTIONAL,
  IN  EFI_GRAPHICS_OUTPUT_BLT_OPERATION  BltOperation,
  IN  UINTN                              SourceX,
  IN  UINTN                              SourceY,
  IN  UINTN                              DestinationX,
  IN  UINTN                              DestinationY,
  IN  UINTN                              Width,
  IN  UINTN                              Height,
  IN  UINTN                              Delta        OPTIONAL
  )
{
  if (mActive && (BltOperation != EfiBltVideoToBltBuffer)) {
    // The text console only draws lines of text and the cursor here. Anything
    // taller comes from the loader: it takes the screen.
    if (!mBooting || (Height <= 2 * EFI_GLYPH_HEIGHT)) {
      return EFI_SUCCESS;
    }
    HandOver ();
  }
  return mBlt (This, BltBuffer, BltOperation, SourceX, SourceY, DestinationX, DestinationY, Width, Height, Delta);
}

// ---------------------------------------------------------------- events

STATIC
VOID
EFIAPI
OnTimer (
  IN EFI_EVENT  Event,
  IN VOID       *Context
  )
{
  UINT32  Now[ARRAY_SIZE (mProbes)];

  if (!mActive) {
    return;
  }

  if (mBooting) {
    ReadProbes (Now);
    if (CompareMem (Now, mProbeValue, sizeof (Now)) != 0) {
      HandOver ();           // Windows draws
      return;
    }
  }

  mVolUp = (gpio_read (GPIO_BY_NAME (BUTTON_VOL_UP)) == 0) ? mVolUp + 1 : 0;
  if (!mBooting && (mVolUp >= VOL_UP_FRAMES)) {
    mMenu = TRUE;
  }
  mVolDown = (gpio_read (GPIO_BY_NAME (BUTTON_VOL_DOWN)) == 0) ? mVolDown + 1 : 0;
  if ((mVolDown >= VOL_DOWN_FRAMES) ||
      (MsSince (mLastActivity) > (mBooting ? LOADER_LIMIT_MS : QUIET_LIMIT_MS))) {
    SplashRelease (TRUE);
    return;
  }

  DrawFrame ();
}

STATIC
VOID
EFIAPI
OnReadyToBoot (
  IN EFI_EVENT  Event,
  IN VOID       *Context
  )
{
  if (mActive) {
    ReadProbes (mProbeValue);
    SplashSetProgress (100);
    mBooting = TRUE;
  }
}

STATIC
VOID
EFIAPI
OnExitBootServices (
  IN EFI_EVENT  Event,
  IN VOID       *Context
  )
{
  if (mActive) {
    HandOver ();
  }
}

// An application of the firmware volume (touch menu, UiApp, Shell) starts.
STATIC
VOID
EFIAPI
OnImage (
  IN EFI_EVENT  Event,
  IN VOID       *Context
  )
{
  EFI_HANDLE                 Handle;
  UINTN                      Size;
  EFI_LOADED_IMAGE_PROTOCOL  *Image;
  EFI_GUID                   *File;

  for (;;) {
    Size = sizeof (Handle);
    if (EFI_ERROR (gBS->LocateHandle (ByRegisterNotify, NULL, mImageRegistration, &Size, &Handle))) {
      return;
    }
    if (EFI_ERROR (gBS->HandleProtocol (Handle, &gEfiLoadedImageProtocolGuid, (VOID **)&Image)) ||
        (Image->ImageCodeType != EfiLoaderCode) || (Image->FilePath == NULL)) {
      continue;
    }
    File = EfiGetNameGuidFromFwVolDevicePathNode (
             (MEDIA_FW_VOL_FILEPATH_DEVICE_PATH *)Image->FilePath
             );
    if (File != NULL) {
      SplashRelease (CompareGuid (File, &gUefiShellFileGuid));
    }
  }
}

EFI_STATUS
EFIAPI
SwitchSplashInitialize (
  IN EFI_HANDLE        ImageHandle,
  IN EFI_SYSTEM_TABLE  *SystemTable
  )
{
  EFI_STATUS                    Status;
  EFI_HANDLE                    *Handles;
  EFI_HANDLE                    Handle;
  EFI_EVENT                     ExitEvent = NULL, ReadyEvent = NULL;
  EFI_GRAPHICS_OUTPUT_PROTOCOL  *Gop;
  UINTN                         Count, Index;

  // The panel itself, not the ConSplitter's virtual GOP.
  Status = gBS->LocateHandleBuffer (ByProtocol, &gEfiGraphicsOutputProtocolGuid, NULL, &Count, &Handles);
  if (EFI_ERROR (Status)) {
    return Status;
  }
  for (Index = 0; Index < Count; Index++) {
    if (!EFI_ERROR (gBS->HandleProtocol (Handles[Index], &gEfiGraphicsOutputProtocolGuid, (VOID **)&Gop)) &&
        (Gop->Mode != NULL) && (Gop->Mode->FrameBufferBase == FixedPcdGet32 (PcdMipiFrameBufferAddress))) {
      mGop = Gop;
    }
  }
  FreePool (Handles);

  mOut = gST->ConOut;
  if ((mGop == NULL) || (mOut == NULL)) {
    return EFI_UNSUPPORTED;
  }
  mFb     = (UINT32 *)(UINTN)mGop->Mode->FrameBufferBase;
  mFbW    = mGop->Mode->Info->HorizontalResolution;
  mFbH    = mGop->Mode->Info->VerticalResolution;
  mStride = mGop->Mode->Info->PixelsPerScanLine;
  if ((mFbW != SPLASH_H) || (mFbH != SPLASH_W)) {
    return EFI_UNSUPPORTED;
  }
  mLog    = AllocateZeroPool (LOG_CHARS * sizeof (CHAR16));
  mCanvas = AllocateZeroPool (SPLASH_W * SPLASH_H * sizeof (UINT32));
  if ((mLog == NULL) || (mCanvas == NULL)) {
    Status = EFI_OUT_OF_RESOURCES;
    goto Fail;
  }

  Status = gBS->CreateEvent (EVT_TIMER | EVT_NOTIFY_SIGNAL, TPL_NOTIFY, OnTimer, NULL, &mTimer);
  if (EFI_ERROR (Status)) {
    goto Fail;
  }
  Status = gBS->CreateEvent (EVT_SIGNAL_EXIT_BOOT_SERVICES, TPL_NOTIFY, OnExitBootServices, NULL, &ExitEvent);
  if (EFI_ERROR (Status)) {
    goto Fail;
  }
  Status = gBS->CreateEventEx (EVT_NOTIFY_SIGNAL, TPL_CALLBACK, OnReadyToBoot, NULL, &gEfiEventReadyToBootGuid, &ReadyEvent);
  if (EFI_ERROR (Status)) {
    goto Fail;
  }
  Handle = NULL;
  Status = gBS->InstallProtocolInterface (&Handle, &gSwitchSplashProtocolGuid, EFI_NATIVE_INTERFACE, &mSplash);
  if (EFI_ERROR (Status)) {
    goto Fail;
  }
  mImageEvent = EfiCreateProtocolNotifyEvent (&gEfiLoadedImageProtocolGuid, TPL_CALLBACK, OnImage, NULL, &mImageRegistration);

  mBlt          = mGop->Blt;
  mOutputString = mOut->OutputString;
  mClearScreen  = mOut->ClearScreen;
  mSetMode      = mOut->SetMode;
  mReset        = mOut->Reset;
  SplashShow ();
  mGop->Blt          = HookBlt;
  mOut->OutputString = HookOutputString;
  mOut->ClearScreen  = HookClearScreen;
  mOut->SetMode      = HookSetMode;
  mOut->Reset        = HookReset;
  return EFI_SUCCESS;

Fail:
  // The driver is unloaded: no event may point into it.
  if (mTimer != NULL) {
    gBS->CloseEvent (mTimer);
  }
  if (ExitEvent != NULL) {
    gBS->CloseEvent (ExitEvent);
  }
  if (ReadyEvent != NULL) {
    gBS->CloseEvent (ReadyEvent);
  }
  if (mLog != NULL) {
    FreePool (mLog);
  }
  if (mCanvas != NULL) {
    FreePool (mCanvas);
  }
  return Status;
}
