/** @file
  The start screen (Drivers/SwitchSplashDxe): an animated logo instead of the
  text log. While it is shown, text for ConOut is kept in memory and GOP Blts
  of other drivers are dropped.
**/

#ifndef SWITCH_SPLASH_H_
#define SWITCH_SPLASH_H_

#define SWITCH_SPLASH_PROTOCOL_GUID \
  { 0x5b0c8f37, 0x91d6, 0x4e2a, { 0xa4, 0x7b, 0x2e, 0x60, 0xc9, 0x13, 0xf5, 0x8d } }

typedef struct {
  // Show the logo (again): used when the touch menu starts Windows.
  VOID    (EFIAPI *Show)(VOID);
  // Give the screen back. ShowLog: print the end of the kept log, else clear.
  // Returns TRUE if the logo was shown until now.
  BOOLEAN (EFIAPI *Release)(IN BOOLEAN ShowLog);
  // Progress bar, 0..100.
  VOID    (EFIAPI *SetProgress)(IN UINTN Percent);
  // TRUE once if VOL+ was pressed while the logo was shown. For SidebandButtonDxe,
  // whose timer does not run during the bring-up (it holds TPL_CALLBACK).
  BOOLEAN (EFIAPI *MenuRequested)(VOID);
  // Copies the newest part of the kept log, at most Size characters (no
  // terminator). Returns the number copied.
  UINTN   (EFIAPI *GetLog)(OUT CHAR16 *Buffer, IN UINTN Size);
} SWITCH_SPLASH_PROTOCOL;

extern EFI_GUID gSwitchSplashProtocolGuid;

#endif
