/** @file
  The bring-up of USB, charger, TV output, touch, Bluetooth, audio and Wi-Fi
  (Drivers/UsbPowerAuditDxe). The boot manager starts it once all devices are
  connected (it reads the XUSB firmware from the SD) and goes on when it is done.
**/

#ifndef SWITCH_BRING_UP_H_
#define SWITCH_BRING_UP_H_

typedef struct {
  // Runs the whole bring-up; returns when it is done. Only the first call does
  // anything. Call at TPL_APPLICATION.
  VOID (EFIAPI *Run)(VOID);
  // What it found, for the settings screen (Application/SwitchMenuApp).
  BOOLEAN  TvOn;
  BOOLEAN  AudioFound;
  BOOLEAN  BluetoothFound;
  BOOLEAN  WifiFound;
} SWITCH_BRING_UP_PROTOCOL;

extern EFI_GUID gSwitchBringUpProtocolGuid;

#endif
