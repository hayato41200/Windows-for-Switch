/** @file
  SwitchMenuApp drawing: the settings screen on a landscape 1280 x 720 canvas,
  Easy Mode and Advanced Mode.

  No UEFI services in here, so Tools/menu-assets/preview.c can build the same
  code on a PC (-DHOST_PREVIEW) and write the picture to a file.
**/

#ifndef SWITCH_MENU_DRAW_H_
#define SWITCH_MENU_DRAW_H_

#ifdef HOST_PREVIEW
#include <stdint.h>
typedef uint8_t         UINT8;
typedef int8_t          INT8;
typedef uint16_t        UINT16;
typedef int16_t         INT16;
typedef uint32_t        UINT32;
typedef int32_t         INT32;
typedef uint64_t        UINT64;
typedef int64_t         INTN;
typedef uint64_t        UINTN;
typedef unsigned short  CHAR16;          // build with -fshort-wchar
typedef unsigned char   BOOLEAN;
#define VOID   void
#define CONST  const
#define STATIC static
#define TRUE   1
#define FALSE  0
#define NULL   ((void *)0)
#else
#include <Uefi.h>
#endif

#define LW  1280
#define LH  720

#define MENU_MAX_BOOT   8       // boot options listed (Easy Mode shows the first 4)
#define MENU_MAX_ITEMS  32
#define MENU_GRAPH      60      // temperature samples
#define MENU_TEXT       48
#define MENU_DETAIL     112
#define MENU_DEVICES    6

typedef enum {
  ActNone,
  ActStartWindows,
  ActHekate,
  ActPowerOff,
  ActMode,                      // Easy <-> Advanced
  ActRotate,                    // next value
  ActRotate0,
  ActRotate180,
  ActBright,                    // next value
  ActBrightLow,
  ActBrightMid,
  ActBrightHigh,
  ActBootManager,
  ActShell,
  ActLogOlder,
  ActLogNewer,
  ActLogFirst,
  ActLogLast,
  ActLogFilter,                 // all lines <-> possible problems
  ActTab0   = 0x40,             // + MENU_TAB
  ActBoot0  = 0x60              // + index in the boot list
} MENU_ACTION;

typedef enum {
  TabMain, TabBoot, TabDisplay, TabDevices, TabBattery, TabTools, TabMonitor, TabLog, TabExit, TabCount
} MENU_TAB;

typedef enum { DevUnknown, DevReady, DevOff, DevFailed } MENU_DEVICE_STATE;     // as SWITCH_BRING_UP_STATE

typedef enum { ConUsbC, ConTouch, ConTv, ConAudio, ConWifi, ConBluetooth, ConCount } MENU_CONNECTION;

typedef struct {
  INTN  X, Y, W, H;
} MENU_RECT;

// Something that can be touched or selected with the keys.
typedef struct {
  MENU_RECT  Rect;
  UINTN      Action;
} MENU_ITEM;

typedef struct {
  BOOLEAN       Advanced;
  UINTN         Tab;                         // MENU_TAB
  UINTN         Focus;                       // MENU_ACTION
  UINTN         Pressed;                     // action under a finger, or ActNone
  UINT8         Rotation;                    // 0, or 1 = 180 degrees
  UINT8         Brightness;                  // 0..2
  UINTN         BootCount;
  CHAR16        BootTitle[MENU_MAX_BOOT][MENU_TEXT];
  CHAR16        BootSub[MENU_MAX_BOOT][MENU_TEXT];
  CHAR16        Version[MENU_TEXT];
  CHAR16        Speed[MENU_TEXT];
  CHAR16        Sd[MENU_TEXT];
  CHAR16        Usb[MENU_TEXT];
  CHAR16        Temp[MENU_TEXT];
  CHAR16        BoardTemp[MENU_TEXT];
  CHAR16        Battery[MENU_TEXT];
  CHAR16        Charge[MENU_TEXT];
  CHAR16        Voltage[MENU_TEXT];
  CHAR16        Current[MENU_TEXT];
  CHAR16        FanRpm[MENU_TEXT];
  UINT32        FanPercent;
  UINT8         Graph[MENU_GRAPH];           // degrees C, oldest first
  UINTN         GraphCount;
  CONST CHAR16  *Connection[ConCount];
  UINT8         DeviceState[MENU_DEVICES];   // MENU_DEVICE_STATE, order of SWITCH_BRING_UP_DEVICE
  CHAR16        DeviceDetail[MENU_DEVICES][MENU_DETAIL];
  CHAR16        BatteryTemp[MENU_TEXT];
  CHAR16        BatteryFull[MENU_TEXT];
  CHAR16        BatteryHealth[MENU_TEXT];
  CHAR16        BatteryCycles[MENU_TEXT];
  BOOLEAN       BatteryReset;                // the gauge is not set up: no capacities
  CONST CHAR16  *Log;                        // LogLength characters, or NULL
  UINTN         LogLength;
  BOOLEAN       LogProblems;                 // only the lines that look like a problem
  UINTN         LogTop;                      // first line on the screen
  BOOLEAN       Saves;                       // changed settings are kept on the SD
  CONST CHAR16  *Chain;
  CONST CHAR16  *Status;                     // message in the bottom bar, or NULL
} MENU_VIEW;

// Filled by MenuRender, in the order the keys go through them.
extern MENU_ITEM  gMenuItems[MENU_MAX_ITEMS];
extern UINTN      gMenuItemCount;

// The empty screen with its top and bottom bars into an LW x LH buffer, once.
VOID
MenuRenderBackground (
  UINT32  *Buffer
  );

// Canvas: LW x LH pixels, 0x00RRGGBB (the GOP BGRX byte order). Background:
// from MenuRenderBackground, or NULL to draw it each time. A Focus that is not
// on the screen goes to the first item.
VOID
MenuRender (
  UINT32        *Canvas,
  CONST UINT32  *Background,
  MENU_VIEW     *View
  );

// Splits View->Log into lines (all, or with LogProblems the suspicious ones) and
// goes to the last one. Call when the log or LogProblems has changed.
VOID
MenuLogIndex (
  MENU_VIEW  *View
  );

// ActLogOlder, ActLogNewer, ActLogFirst or ActLogLast.
VOID
MenuLogMove (
  MENU_VIEW  *View,
  UINTN      Action
  );

// The action at a point of the last picture, or ActNone.
UINTN
MenuHitTest (
  INTN  X,
  INTN  Y
  );

#endif
