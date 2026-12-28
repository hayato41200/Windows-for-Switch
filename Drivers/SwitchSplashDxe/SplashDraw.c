/** @file
  Start screen animation: particles fly in and build the logo once; then the
  logo stays and only the bar goes on. Integer arithmetic only.
**/

#include "SplashDraw.h"

typedef struct {
  INTN         W, H;
  CONST UINT8  *Bits;     // 4-bit alpha, low nibble first, rows padded to a byte
} SPLASH_MASK;

typedef struct {
  INT16   X, Y;           // place in the logo
  UINT16  Level;          // brightness, 0..255
  INT16   Dx, Dy;         // offset at the start
  UINT16  Delay;          // ms
} SPLASH_PARTICLE;

#include "SplashAssets.h"

#define FADE_MS     400      // blocks -> smooth logo, from LOGO_MS on
#define NAME_MS     1700
#define BAR_MS      2100
#define TEXT_MS     600
#define PULSE_MS    1100

#define BAR_CELLS   20
#define BAR_PITCH   14
#define BAR_SIZE    8

#define ONE         4096     // 1.0 of Ease()

#define C_WHITE     0xFFFFFF
#define C_BLUE      0x3F95F5
#define C_SKY       0x52AFFF
#define C_TRACK     0x1C2A40
#define C_NAME      0xF2F6FF
#define C_HINT      0x76849C

STATIC CONST SPLASH_RECT  mLogoRect = { 490, 206, 300, 108 };
STATIC CONST SPLASH_RECT  mNameRect = { 420, 396, 440,  60 };
STATIC CONST SPLASH_RECT  mHintRect = { 460, 650, 360,  30 };
STATIC CONST SPLASH_RECT  mBarRect  = { 503, 528, BAR_CELLS * BAR_PITCH - (BAR_PITCH - BAR_SIZE), BAR_SIZE };

typedef struct {
  INT16   X, Y;
  UINT32  Color;          // 0: not on the screen
} PLACED;

STATIC PLACED  mPlaced[PARTICLES];
STATIC UINT32  mLastTime;
STATIC UINT32  mParticlesOff;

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

STATIC
UINT32
Brighter (
  UINT32  A,
  UINT32  B
  )
{
  UINT32  R = ((A & 0xFF0000) > (B & 0xFF0000)) ? (A & 0xFF0000) : (B & 0xFF0000);
  UINT32  G = ((A & 0x00FF00) > (B & 0x00FF00)) ? (A & 0x00FF00) : (B & 0x00FF00);
  UINT32  L = ((A & 0x0000FF) > (B & 0x0000FF)) ? (A & 0x0000FF) : (B & 0x0000FF);

  return R | G | L;
}

// 0..ONE between Start and Start + Len, ease-out (cubic).
STATIC
UINT32
Ease (
  UINT32  Time,
  UINT32  Start,
  UINT32  Len
  )
{
  UINTN  R;

  if (Time <= Start) {
    return 0;
  }
  if (Time >= Start + Len) {
    return ONE;
  }
  R = ONE - (Time - Start) * ONE / Len;
  return ONE - (UINT32)((R * R * R) >> 24);
}

STATIC
VOID
Fill (
  UINT32  *Canvas,
  INTN    X,
  INTN    Y,
  INTN    W,
  INTN    H,
  UINT32  Color
  )
{
  INTN  I, J;

  for (J = Y; J < Y + H; J++) {
    for (I = X; I < X + W; I++) {
      Canvas[J * SPLASH_W + I] = Color;
    }
  }
}

STATIC
VOID
FlushCell (
  PLACED        *P,
  SPLASH_FLUSH  Flush
  )
{
  SPLASH_RECT  R;

  R.X = P->X;
  R.Y = P->Y;
  R.W = CELL - 1;
  R.H = CELL - 1;
  Flush (&R);
}

STATIC
VOID
MoveParticles (
  UINT32        *Canvas,
  UINT32        Time,
  SPLASH_FLUSH  Flush
  )
{
  STATIC PLACED          Next[PARTICLES];
  CONST SPLASH_PARTICLE  *P;
  UINTN                  I;
  UINT32                 E, A;
  INTN                   X, Y;

  for (I = 0; I < PARTICLES; I++) {
    P = &mParticles[I];
    E = Ease (Time, P->Delay, FLY_MS);
    X = mLogoRect.X + P->X + (INTN)P->Dx * (INTN)(ONE - E) / ONE;
    Y = mLogoRect.Y + P->Y + (INTN)P->Dy * (INTN)(ONE - E) / ONE;
    Next[I].X     = (INT16)X;
    Next[I].Y     = (INT16)Y;
    Next[I].Color = 0;
    if ((E != 0) && (Time < LOGO_MS) && (X >= 0) && (Y >= 0) && (X < SPLASH_W - CELL) && (Y < SPLASH_H - CELL)) {
      A = E * 3 / 2;
      A = ((A > ONE) ? ONE : A) * P->Level / ONE;
      Next[I].Color = Mix (0, Mix (C_BLUE, C_WHITE, E * 255 / ONE), A);
    }
  }

  // Canvas: take away what moved, then draw all again (they overlap).
  for (I = 0; I < PARTICLES; I++) {
    if ((mPlaced[I].Color != 0) &&
        ((mPlaced[I].X != Next[I].X) || (mPlaced[I].Y != Next[I].Y) || (Next[I].Color == 0))) {
      Fill (Canvas, mPlaced[I].X, mPlaced[I].Y, CELL - 1, CELL - 1, 0);
    }
  }
  for (I = 0; I < PARTICLES; I++) {
    if (Next[I].Color != 0) {
      Fill (Canvas, Next[I].X, Next[I].Y, CELL - 1, CELL - 1, Next[I].Color);
    }
  }
  // Screen: only the places that changed.
  for (I = 0; I < PARTICLES; I++) {
    if ((mPlaced[I].X == Next[I].X) && (mPlaced[I].Y == Next[I].Y) && (mPlaced[I].Color == Next[I].Color)) {
      continue;
    }
    if (mPlaced[I].Color != 0) {
      FlushCell (&mPlaced[I], Flush);
    }
    if (Next[I].Color != 0) {
      FlushCell (&Next[I], Flush);
    }
    mPlaced[I] = Next[I];
  }
}

// The blocks fade into the smooth logo.
STATIC
VOID
DrawLogo (
  UINT32        *Canvas,
  UINT32        Time,
  SPLASH_FLUSH  Flush
  )
{
  UINT32                 T = Ease (Time, LOGO_MS, FADE_MS) * 255 / ONE;
  CONST SPLASH_PARTICLE  *P;
  UINT32                 C, *Q;
  INTN                   X, Y;
  UINTN                  I;

  Fill (Canvas, mLogoRect.X, mLogoRect.Y, mLogoRect.W, mLogoRect.H, 0);
  if (T < 255) {
    for (I = 0; I < PARTICLES; I++) {
      P = &mParticles[I];
      Fill (Canvas, mLogoRect.X + P->X, mLogoRect.Y + P->Y, CELL - 1, CELL - 1,
            Mix (0, C_WHITE, P->Level * (255 - T) / 255));
    }
  }
  for (Y = 0; Y < mLogoRect.H; Y++) {
    Q = &Canvas[(mLogoRect.Y + Y) * SPLASH_W + mLogoRect.X];
    for (X = 0; X < mLogoRect.W; X++, Q++) {
      C  = Mix (0, C_WHITE, MaskAt (&mBody, X, Y));
      C  = Mix (C, C_BLUE, MaskAt (&mWin1, X, Y) * 7 / 10);
      C  = Mix (C, C_SKY, MaskAt (&mWin2, X, Y));
      *Q = Brighter (*Q, Mix (0, C, T));
    }
  }
  Flush (&mLogoRect);
}

STATIC
VOID
DrawText (
  UINT32             *Canvas,
  CONST SPLASH_RECT  *R,
  CONST SPLASH_MASK  *M,
  UINT32             Color,
  UINT32             E,
  INTN               Slide,
  SPLASH_FLUSH       Flush
  )
{
  INTN    X, Y;
  INTN    Ox = (R->W - M->W) / 2;
  INTN    Oy = (R->H - Slide - M->H) / 2 + Slide * (INTN)(ONE - E) / ONE;
  UINT32  *Q;

  for (Y = 0; Y < R->H; Y++) {
    Q = &Canvas[(R->Y + Y) * SPLASH_W + R->X];
    for (X = 0; X < R->W; X++) {
      *Q++ = Mix (0, Color, MaskAt (M, X - Ox, Y - Oy) * E / ONE);
    }
  }
  Flush (R);
}

STATIC
VOID
DrawBar (
  UINT32        *Canvas,
  UINT32        Time,
  UINT32        BarPos,
  SPLASH_FLUSH  Flush
  )
{
  UINT32  A    = Ease (Time, BAR_MS, TEXT_MS) * 255 / ONE;
  UINT32  Head = BarPos * BAR_CELLS / 1000;
  UINT32  Wave = Time % PULSE_MS * 510 / PULSE_MS;     // 0..510
  UINT32  I, C;

  if (Head > BAR_CELLS - 1) {
    Head = BAR_CELLS - 1;
  }
  if (Wave > 255) {
    Wave = 510 - Wave;
  }
  for (I = 0; I < BAR_CELLS; I++) {
    C = (I < Head) ? C_BLUE : C_TRACK;
    if (I == Head) {
      C = Mix (C_TRACK, C_BLUE, Wave);                 // the block being filled
    }
    Fill (Canvas, mBarRect.X + I * BAR_PITCH, mBarRect.Y, BAR_SIZE, BAR_SIZE, Mix (0, C, A));
  }
  Flush (&mBarRect);
}

VOID
SplashStart (
  OUT UINT32  *Canvas
  )
{
  UINTN  I;

  Fill (Canvas, 0, 0, SPLASH_W, SPLASH_H, 0);
  for (I = 0; I < PARTICLES; I++) {
    mPlaced[I].Color = 0;
  }
  mParticlesOff = 0;
  mLastTime     = 0;
}

VOID
SplashFrame (
  IN OUT UINT32    *Canvas,
  IN UINT32        TimeMs,
  IN UINT32        BarPos,
  IN SPLASH_FLUSH  Flush
  )
{
  if (mParticlesOff == 0) {
    // Also takes the blocks away when a late frame skips the end of the flight.
    MoveParticles (Canvas, TimeMs, Flush);
    mParticlesOff = (TimeMs >= LOGO_MS);
  }
  // Each part is drawn until one frame after its last change.
  if ((TimeMs >= LOGO_MS) && (mLastTime < LOGO_MS + FADE_MS)) {
    DrawLogo (Canvas, TimeMs, Flush);
  }
  if ((TimeMs >= NAME_MS) && (mLastTime < NAME_MS + TEXT_MS)) {
    DrawText (Canvas, &mNameRect, &mName, C_NAME, Ease (TimeMs, NAME_MS, TEXT_MS), 12, Flush);
  }
  if (TimeMs >= BAR_MS) {
    if (mLastTime < BAR_MS + TEXT_MS) {
      DrawText (Canvas, &mHintRect, &mHint, C_HINT, Ease (TimeMs, BAR_MS, TEXT_MS), 0, Flush);
    }
    DrawBar (Canvas, TimeMs, BarPos, Flush);
  }
  mLastTime = TimeMs;
}
