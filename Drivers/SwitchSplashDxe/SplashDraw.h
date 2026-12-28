/** @file
  Start screen picture on a landscape 1280 x 720 screen. No UEFI services in
  here, so Tools/splash-assets/preview.c builds the same code on a PC
  (-DHOST_PREVIEW).
**/

#ifndef SPLASH_DRAW_H_
#define SPLASH_DRAW_H_

#ifdef HOST_PREVIEW
#include <stdint.h>
typedef uint8_t   UINT8;
typedef uint32_t  UINT32;
typedef int64_t   INTN;
typedef uint64_t  UINTN;
#define VOID    void
#define CONST   const
#define STATIC  static
#define IN
#define OUT
#else
#include <Uefi.h>
#endif

#define SPLASH_W  1280
#define SPLASH_H  720

typedef struct {
  INTN  X, Y, W, H;
} SPLASH_RECT;

typedef enum {
  SplashAreaIcon,
  SplashAreaName,
  SplashAreaBar,
  SplashAreaHint,
  SplashAreaCount
} SPLASH_AREA;

// Largest W * H of the areas (checked by the preview program).
#define SPLASH_MAX_PIXELS  (200 * 240)

// The intro is over after this many ms; icon light sweep and bar go on.
#define SPLASH_INTRO_MS  1900

extern CONST SPLASH_RECT  gSplashAreas[SplashAreaCount];

// Draw one area into Buf (W * H pixels, 0x00RRGGBB) as it looks TimeMs after
// the start. BarPos: filled part of the bar, 0..1000.
VOID
SplashRender (
  OUT UINT32       *Buf,
  IN  SPLASH_AREA  Area,
  IN  UINT32       TimeMs,
  IN  UINT32       BarPos
  );

// Does the area change between two frames at TimeMs?
UINT32
SplashAreaMoves (
  IN SPLASH_AREA  Area,
  IN UINT32       TimeMs
  );

#endif
