/** @file
  What the settings screen shows about the hardware: read only, apart from the
  duty of the backlight.
**/

#ifndef SWITCH_MENU_SENSORS_H_
#define SWITCH_MENU_SENSORS_H_

#include <Uefi.h>
#include "Draw.h"

// Once, before the others.
VOID
SensorsInit (
  VOID
  );

// Reads everything and fills the texts of the view. Takes about 0.1 s with the
// fan running (the time between turns is measured).
VOID
SensorsRead (
  IN OUT MENU_VIEW  *View
  );

// 0 = low, 1 = mid, 2 = high.
VOID
SetBrightness (
  IN UINT8  Level
  );

UINT8
GetBrightness (
  VOID
  );

#endif
