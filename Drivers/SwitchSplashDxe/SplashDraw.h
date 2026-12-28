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
typedef int16_t   INT16;
typedef uint16_t  UINT16;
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

// Called for every part of the canvas that has changed.
typedef VOID (*SPLASH_FLUSH) (
  IN CONST SPLASH_RECT  *Rect
  );

// Black canvas (SPLASH_W x SPLASH_H pixels, 0x00RRGGBB); the animation starts again.
VOID
SplashStart (
  OUT UINT32  *Canvas
  );

// Bring the canvas to the picture TimeMs after the start.
// BarPos: filled part of the bar, 0..1000.
VOID
SplashFrame (
  IN OUT UINT32  *Canvas,
  IN UINT32      TimeMs,
  IN UINT32      BarPos,
  IN SPLASH_FLUSH  Flush
  );

#endif
