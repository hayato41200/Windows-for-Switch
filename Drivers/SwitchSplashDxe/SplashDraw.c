/** @file
  Start screen picture and animation. Integer arithmetic only.
**/

#include "SplashDraw.h"

typedef struct {
  INTN         W, H;
  CONST UINT8  *Bits;     // 4-bit alpha, low nibble first, rows padded to a byte
} SPLASH_MASK;

#include "SplashAssets.h"

#define BAR_W        280
#define BAR_H        4
#define SWEEP_MS     4000     // a light runs over the icon every 4 s
#define SWEEP_LEN    900
#define BAR_LOOP_MS  1600
#define ICON_DROP    24       // the icon area leaves room for the rise

CONST SPLASH_RECT  gSplashAreas[SplashAreaCount] = {
  { 540, 160, 200, 240 },
  { 420, 420, 440,  60 },
  { 500, 530, BAR_W, BAR_H },
  { 460, 650, 360,  30 },
};

STATIC
UINT32
MaskAt (
  CONST SPLASH_MASK  *M,
  INTN               X,
  INTN               Y
  )
{
  UINT8  B;

  if ((X < 0) || (Y < 0) || (X >= M->W) || (Y >= M->H)) {
    return 0;
  }
  B = M->Bits[Y * ((M->W + 1) / 2) + X / 2];
  return ((X & 1) != 0 ? (B >> 4) : (B & 15)) * 17;
}

STATIC
UINT32
Mix (
  UINT32  A,
  UINT32  B,
  UINT32  T      // 0..255: 0 = A
  )
{
  UINT32  Rb, G;

  T  += T >> 7;  // 0..256
  Rb  = (((A & 0xFF00FF) * (256 - T) + (B & 0xFF00FF) * T) >> 8) & 0xFF00FF;
  G   = (((A & 0x00FF00) * (256 - T) + (B & 0x00FF00) * T) >> 8) & 0x00FF00;
  return Rb | G;
}

// 0..256 between Start and Start + Len, ease-out (cubic).
STATIC
UINT32
Ease (
  UINT32  Time,
  UINT32  Start,
  UINT32  Len
  )
{
  UINT32  R;

  if (Time <= Start) {
    return 0;
  }
  if (Time >= Start + Len) {
    return 256;
  }
  R = 256 - (Time - Start) * 256 / Len;
  return 256 - ((R * R * R) >> 16);
}

STATIC
UINT32
Scale (
  UINT32  Alpha,
  UINT32  E
  )
{
  return (Alpha * E) >> 8;
}

// The gradient of icon.svg: #5ab0ff -> #1f6fd0 (55 %) -> #1b2a63, top left to
// bottom right. D: 0..398.
STATIC
UINT32
TileColor (
  INTN  D
  )
{
  if (D < 219) {
    return Mix (0x5AB0FF, 0x1F6FD0, (UINT32)(D * 255 / 219));
  }
  return Mix (0x1F6FD0, 0x1B2A63, (UINT32)((D - 219) * 255 / 180));
}

STATIC
VOID
RenderIcon (
  UINT32  *Buf,
  UINT32  Time
  )
{
  CONST SPLASH_RECT  *R = &gSplashAreas[SplashAreaIcon];
  UINT32             ETile = Ease (Time, 0, 500);
  UINT32             EBody = Ease (Time, 300, 600);
  UINT32             EWin1 = Ease (Time, 700, 400);
  UINT32             EWin2 = Ease (Time, 900, 400);
  INTN               Rise  = (INTN)(ICON_DROP * (256 - ETile)) / 256;
  INTN               Drop1 = (INTN)(18 * (256 - EWin1)) / 256;
  INTN               Drop2 = (INTN)(18 * (256 - EWin2)) / 256;
  INTN               Open  = (INTN)(100 * EBody) / 256;
  INTN               Sweep = -1000, X, Y, Iy, D, Edge;
  UINT32             A, T, C, S;

  if (Time >= SPLASH_INTRO_MS - 400) {
    S = (Time - (SPLASH_INTRO_MS - 400)) % SWEEP_MS;
    if (S < SWEEP_LEN) {
      Sweep = (INTN)(S * 520 / SWEEP_LEN) - 60;
    }
  }

  for (Y = 0; Y < R->H; Y++) {
    Iy = Y - Rise;
    for (X = 0; X < R->W; X++) {
      A = MaskAt (&mTile, X, Iy);
      if (A == 0) {
        *Buf++ = 0;
        continue;
      }
      C = TileColor (X + Iy);
      D = X + Iy - Sweep;
      if (D < 0) {
        D = -D;
      }
      if (D < 48) {
        C = Mix (C, 0xFFFFFF, (UINT32)((48 - D) * 70 / 48));
      }
      // The console opens from the middle, with a soft edge.
      Edge = Open - ((X < 100) ? (99 - X) : (X - 100));
      if (Edge > 0) {
        T = MaskAt (&mBody, X, Iy);
        if (Edge < 8) {
          T = T * (UINT32)Edge / 8;
        }
        C = Mix (C, 0xFFFFFF, T);
      }
      C = Mix (C, 0xFFFFFF, Scale (MaskAt (&mWin1, X, Iy - Drop1), EWin1));
      C = Mix (C, 0xFFFFFF, Scale (MaskAt (&mWin2, X, Iy - Drop2), EWin2));
      *Buf++ = Mix (0, C, Scale (A, ETile));
    }
  }
}

STATIC
VOID
RenderText (
  UINT32             *Buf,
  CONST SPLASH_RECT  *R,
  CONST SPLASH_MASK  *M,
  UINT32             Color,
  UINT32             E,
  INTN               Slide
  )
{
  INTN  X, Y;
  INTN  Ox = (R->W - M->W) / 2;
  INTN  Oy = (R->H - Slide - M->H) / 2 + Slide * (INTN)(256 - E) / 256;

  for (Y = 0; Y < R->H; Y++) {
    for (X = 0; X < R->W; X++) {
      *Buf++ = Mix (0, Color, Scale (MaskAt (M, X - Ox, Y - Oy), E));
    }
  }
}

STATIC
VOID
RenderBar (
  UINT32  *Buf,
  UINT32  Time,
  UINT32  BarPos
  )
{
  UINT32  E     = Ease (Time, 1400, 500);
  INTN    Fill  = (INTN)BAR_W * BarPos / 1000;
  INTN    Light = (INTN)(Time % BAR_LOOP_MS) * (BAR_W + 160) / BAR_LOOP_MS - 80;
  INTN    X, Y, D;
  UINT32  C, A;

  for (Y = 0; Y < BAR_H; Y++) {
    for (X = 0; X < BAR_W; X++) {
      C = (X < Fill) ? 0x3F95F5 : 0x1C2A40;
      D = X - Light;
      if (D < 0) {
        D = -D;
      }
      if (D < 80) {
        C = Mix (C, (X < Fill) ? 0xCFE6FF : 0x3A5B8C, (UINT32)((80 - D) * 230 / 80));
      }
      // Rounded ends.
      A = 255;
      if (((X == 0) || (X == BAR_W - 1)) && ((Y == 0) || (Y == BAR_H - 1))) {
        A = 60;
      }
      *Buf++ = Mix (0, C, Scale (A, E));
    }
  }
}

VOID
SplashRender (
  OUT UINT32       *Buf,
  IN  SPLASH_AREA  Area,
  IN  UINT32       TimeMs,
  IN  UINT32       BarPos
  )
{
  switch (Area) {
  case SplashAreaIcon:
    RenderIcon (Buf, TimeMs);
    break;
  case SplashAreaName:
    RenderText (Buf, &gSplashAreas[Area], &mName, 0xF2F6FF, Ease (TimeMs, 1000, 500), 12);
    break;
  case SplashAreaBar:
    RenderBar (Buf, TimeMs, BarPos);
    break;
  default:
    RenderText (Buf, &gSplashAreas[SplashAreaHint], &mHint, 0x76849C, Ease (TimeMs, 1400, 500), 0);
    break;
  }
}

UINT32
SplashAreaMoves (
  IN SPLASH_AREA  Area,
  IN UINT32       TimeMs
  )
{
  if ((Area == SplashAreaBar) || (TimeMs < SPLASH_INTRO_MS + 100)) {
    return 1;
  }
  // + 100: one frame after the light has left the icon.
  return (Area == SplashAreaIcon) &&
         ((TimeMs - (SPLASH_INTRO_MS - 400)) % SWEEP_MS < SWEEP_LEN + 100);
}
