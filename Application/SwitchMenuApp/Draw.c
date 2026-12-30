/** @file
  SwitchMenuApp drawing: bars, panels, graph, gauge and anti-aliased text on a
  1280 x 720 canvas. Integer arithmetic only (no FPU in the firmware).
**/

#include "Draw.h"
#include "Assets.h"

#define C_BODY        0x05080E
#define C_TEXT        0xE9F0FB
#define C_DIM         0x8C9AB1
#define C_SOFT        0xB8C6DE
#define C_HEAD        0x55B4FF
#define C_LINE        0x22314A
#define C_ACCENT      0x2F8CF0
#define C_BOX         0x0A101B
#define C_BOX_EDGE    0x7F93B3
#define C_CARD        0x0A111D
#define C_CARD_EDGE   0x33486A
#define C_SELECT      0x1F6FD1
#define C_ROW_FOCUS   0x154A93
#define C_CARD_FOCUS  0x0D2447
#define C_PRESS       0x3F95F5
#define C_GOOD        0x7CDC9A
#define C_WARN        0xFFC857
#define C_TRACK       0x1C2A40

#define TOP_H     94        // and a 2 pixel line below
#define BOT_Y     656
#define SIDE_X    920       // right column

MENU_ITEM  gMenuItems[MENU_MAX_ITEMS];
UINTN      gMenuItemCount;

STATIC UINT32     *mCanvas;
STATIC MENU_VIEW  *mView;

// ---------------------------------------------------------------- pixels

STATIC
VOID
Blend (
  INTN    X,
  INTN    Y,
  UINT32  Color,
  UINT32  Alpha      // 0..255
  )
{
  UINT32  *P, D, R, G, B;

  if ((X < 0) || (Y < 0) || (X >= LW) || (Y >= LH) || (Alpha == 0)) {
    return;
  }
  P = &mCanvas[Y * LW + X];
  if (Alpha >= 255) {
    *P = Color;
    return;
  }
  D = *P;
  R = (((Color >> 16) & 0xFF) * Alpha + ((D >> 16) & 0xFF) * (255 - Alpha) + 127) / 255;
  G = (((Color >> 8) & 0xFF) * Alpha + ((D >> 8) & 0xFF) * (255 - Alpha) + 127) / 255;
  B = ((Color & 0xFF) * Alpha + (D & 0xFF) * (255 - Alpha) + 127) / 255;
  *P = (R << 16) | (G << 8) | B;
}

STATIC
UINT32
Mix (
  UINT32  A,
  UINT32  B,
  UINT32  T,      // 0..256: 0 = A
  UINT32  Total
  )
{
  UINT32  R, G, Bl;

  R  = (((A >> 16) & 0xFF) * (Total - T) + ((B >> 16) & 0xFF) * T) / Total;
  G  = (((A >> 8) & 0xFF) * (Total - T) + ((B >> 8) & 0xFF) * T) / Total;
  Bl = ((A & 0xFF) * (Total - T) + (B & 0xFF) * T) / Total;
  return (R << 16) | (G << 8) | Bl;
}

STATIC
UINT32
ISqrt (
  UINT32  N
  )
{
  UINT32  R = 0, Bit = 1U << 30;

  while (Bit > N) {
    Bit >>= 2;
  }
  while (Bit != 0) {
    if (N >= R + Bit) {
      N -= R + Bit;
      R  = (R >> 1) + Bit;
    } else {
      R >>= 1;
    }
    Bit >>= 2;
  }
  return R;
}

STATIC
VOID
Fill (
  INTN    X,
  INTN    Y,
  INTN    W,
  INTN    H,
  UINT32  Color
  )
{
  INTN  Px, Py;

  for (Py = (Y < 0) ? 0 : Y; (Py < Y + H) && (Py < LH); Py++) {
    for (Px = (X < 0) ? 0 : X; (Px < X + W) && (Px < LW); Px++) {
      mCanvas[Py * LW + Px] = Color;
    }
  }
}

STATIC
VOID
Frame (
  INTN    X,
  INTN    Y,
  INTN    W,
  INTN    H,
  INTN    T,
  UINT32  Color
  )
{
  Fill (X, Y, W, T, Color);
  Fill (X, Y + H - T, W, T, Color);
  Fill (X, Y, T, H, Color);
  Fill (X + W - T, Y, T, H, Color);
}

// ---------------------------------------------------------------- text

STATIC
UINT32
Nibble (
  CONST UINT8  *Bits,
  UINT32       Stride,
  UINT32       X,
  UINT32       Y
  )
{
  UINT8  B = Bits[Y * Stride + X / 2];

  return ((X & 1) != 0) ? (B >> 4) : (B & 0xF);
}

STATIC
UINTN
GlyphIndex (
  CHAR16  Ch
  )
{
  if ((Ch >= 0x20) && (Ch < 0x7F)) {
    return Ch - 0x20;
  }
  return (Ch == 0xB0) ? 0x5F : (UINTN)(L'?' - 0x20);
}

STATIC
INTN
TextWidth (
  CONST MENU_FONT  *Font,
  CONST CHAR16     *Text
  )
{
  INTN  W = 0;

  for (; *Text != 0; Text++) {
    W += Font->Glyphs[GlyphIndex (*Text)].Advance;
  }
  return W;
}

// Y is the top of the line. Text wider than MaxW ends in "..". Returns the end.
STATIC
INTN
TextFit (
  CONST MENU_FONT  *Font,
  INTN             X,
  INTN             Y,
  INTN             MaxW,
  UINT32           Color,
  CONST CHAR16     *Text
  )
{
  CONST MENU_GLYPH  *G;
  UINT32            Gx, Gy, Stride, A;
  INTN              End = X + MaxW, Dots = 2 * Font->Glyphs[GlyphIndex (L'.')].Advance;
  BOOLEAN           Cut = (TextWidth (Font, Text) > MaxW);

  for (; *Text != 0; Text++) {
    G = &Font->Glyphs[GlyphIndex (*Text)];
    if (Cut && (X + G->Advance + Dots > End)) {
      return TextFit (Font, X, Y, Dots, Color, L"..");
    }
    Stride = (G->W + 1) / 2;
    for (Gy = 0; Gy < G->H; Gy++) {
      for (Gx = 0; Gx < G->W; Gx++) {
        A = Nibble (Font->Bits + G->Offset, Stride, Gx, Gy);
        if (A != 0) {
          Blend (X + G->XOff + (INTN)Gx, Y + G->YOff + (INTN)Gy, Color, A * 17);
        }
      }
    }
    X += G->Advance;
  }
  return X;
}

STATIC
INTN
Text (
  CONST MENU_FONT  *Font,
  INTN             X,
  INTN             Y,
  UINT32           Color,
  CONST CHAR16     *Str
  )
{
  return TextFit (Font, X, Y, LW, Color, Str);
}

STATIC
VOID
TextRight (
  CONST MENU_FONT  *Font,
  INTN             Right,
  INTN             Y,
  UINT32           Color,
  CONST CHAR16     *Str
  )
{
  Text (Font, Right - TextWidth (Font, Str), Y, Color, Str);
}

STATIC
VOID
TextCenter (
  CONST MENU_FONT  *Font,
  INTN             X,
  INTN             Y,
  INTN             W,
  INTN             H,
  UINT32           Color,
  CONST CHAR16     *Str
  )
{
  Text (Font, X + (W - TextWidth (Font, Str)) / 2, Y + (H - Font->LineHeight) / 2, Color, Str);
}

// "Label: value" with a dim label.
STATIC
VOID
Pair (
  INTN          X,
  INTN          Y,
  INTN          MaxW,
  CONST CHAR16  *Label,
  CONST CHAR16  *Value
  )
{
  INTN  End = Text (&mFontBody, X, Y, C_DIM, Label);

  TextFit (&mFontBody, End + 6, Y, X + MaxW - End - 6, C_TEXT, Value);
}

// ---------------------------------------------------------------- items

STATIC
VOID
Item (
  INTN   X,
  INTN   Y,
  INTN   W,
  INTN   H,
  UINTN  Action
  )
{
  MENU_ITEM  *I;

  if (gMenuItemCount < MENU_MAX_ITEMS) {
    I         = &gMenuItems[gMenuItemCount++];
    I->Rect.X = X;
    I->Rect.Y = Y;
    I->Rect.W = W;
    I->Rect.H = H;
    I->Action = Action;
  }
}

STATIC
VOID
Button (
  INTN          X,
  INTN          Y,
  INTN          W,
  INTN          H,
  UINTN         Action,
  CONST CHAR16  *Label,
  BOOLEAN       Primary
  )
{
  Item (X, Y, W, H, Action);
  Fill (X, Y, W, H, (mView->Pressed == Action) ? C_PRESS : (Primary ? C_SELECT : C_BOX));
  Frame (X, Y, W, H, 1, Primary ? C_HEAD : C_BOX_EDGE);
  TextCenter (&mFontBody, X, Y, W, H, 0xFFFFFF, Label);
}

STATIC
VOID
Segment (
  INTN          X,
  INTN          Y,
  INTN          W,
  INTN          H,
  UINTN         Action,
  CONST CHAR16  *Label,
  BOOLEAN       On
  )
{
  Item (X, Y, W, H, Action);
  Fill (X, Y, W, H, (mView->Pressed == Action) ? C_PRESS : (On ? C_SELECT : C_BOX));
  Frame (X, Y, W, H, 1, C_BOX_EDGE);
  TextCenter (&mFontBody, X, Y, W, H, On ? 0xFFFFFF : 0x9AA8BE, Label);
}

// The frame around the item the keys are on.
STATIC
VOID
DrawFocus (
  VOID
  )
{
  UINTN            K;
  CONST MENU_RECT  *R;

  for (K = 0; K < gMenuItemCount; K++) {
    if (gMenuItems[K].Action == mView->Focus) {
      R = &gMenuItems[K].Rect;
      Frame (R->X - 1, R->Y - 1, R->W + 2, R->H + 2, 3, 0xBFE2FF);
      return;
    }
  }
}

// ---------------------------------------------------------------- bars

// The colour of the bars: four stops along a slanted axis, T = 0..1000.
STATIC
UINT32
BarColor (
  INTN  T
  )
{
  if (T < 200) {
    return 0x04070D;
  }
  if (T < 550) {
    return Mix (0x04070D, 0x0A2A5C, (UINT32)(T - 200), 350);
  }
  if (T < 750) {
    return Mix (0x0A2A5C, 0x06142C, (UINT32)(T - 550), 200);
  }
  return Mix (0x06142C, 0x0D3F86, (UINT32)((T > 1000 ? 1000 : T) - 750), 250);
}

VOID
MenuRenderBackground (
  UINT32  *Buffer
  )
{
  STATIC CONST INTN  Rays[3] = { 790, 1040, 1262 };
  INTN               X, Y, K, D, H, Yb;
  UINT32             A;

  mCanvas = Buffer;
  Fill (0, 0, LW, LH, C_BODY);
  for (Y = 0; Y < LH; Y++) {
    if ((Y >= TOP_H) && (Y < BOT_Y + 2)) {
      continue;
    }
    Yb = (Y < TOP_H) ? Y : Y - BOT_Y;
    H  = (Y < TOP_H) ? TOP_H : LH - BOT_Y;
    for (X = 0; X < LW; X++) {
      Buffer[Y * LW + X] = BarColor ((X * 9 + Yb * 4) * 1000 / (LW * 9 + H * 4));
      if (Y < TOP_H) {
        // Three slanted rays (slope 5/8), brightest in the middle of the bar.
        for (K = 0; K < 3; K++) {
          D = (X - Rays[K]) * 5 + (Y - TOP_H / 2) * 8;     // about 9.4 per pixel
          D = (D < 0) ? -D : D;
          if (D < 20) {
            A = (UINT32)(20 - D) * 8;
            A = A * (UINT32)(TOP_H / 2 + 12 - ((Y > TOP_H / 2) ? Y - TOP_H / 2 : TOP_H / 2 - Y)) / (TOP_H / 2 + 12);
            Blend (X, Y, 0x52AFFF, A);
          }
        }
      }
    }
  }
  Fill (0, TOP_H, LW, 2, C_ACCENT);
  Fill (0, BOT_Y, LW, 2, C_ACCENT);
}

STATIC
VOID
Bars (
  VOID
  )
{
  CONST CHAR16  *Mode = mView->Advanced ? L"Easy Mode" : L"Advanced Mode";
  INTN          W     = TextWidth (&mFontBody, Mode) + 52;

  Text (&mFontHead, 28, 6, C_TEXT, mView->Advanced ? L"Switch UEFI Utility - Advanced Mode" : L"Switch UEFI Utility - Easy Mode");
  W = Text (&mFontBig, 28, 38, C_TEXT, mView->Version) + 16;
  Text (&mFontSmall, W, 41, C_SOFT, L"UEFI version");
  Text (&mFontSmall, W, 62, C_SOFT, mView->Chain);

  W = TextWidth (&mFontBody, Mode) + 52;
  Item (LW - W, BOT_Y + 2, W, LH - BOT_Y - 2, ActMode);
  if (mView->Pressed == ActMode) {
    Fill (LW - W, BOT_Y + 2, W, LH - BOT_Y - 2, C_SELECT);
  }
  Fill (LW - W, BOT_Y + 17, 1, 32, 0x5F7FAE);
  TextCenter (&mFontBody, LW - W, BOT_Y + 2, W, LH - BOT_Y - 2, C_TEXT, Mode);
  if (mView->Status != NULL) {
    TextFit (&mFontBody, 28, BOT_Y + 18, LW - W - 56, C_WARN, mView->Status);
  }
}

// ---------------------------------------------------------------- instruments

// Scale: 20 to 80 degrees C.
STATIC
VOID
Graph (
  INTN  X,
  INTN  Y,
  INTN  W,
  INTN  H
  )
{
  INTN  Px, Py, K, V, T, Last = -1, A, B;

  Fill (X, Y, W, H, C_CARD);
  for (K = 1; K < 4; K++) {
    Fill (X, Y + H * K / 4, W, 1, 0x1A2740);
    Fill (X + W * K / 4, Y, 1, H, 0x1A2740);
  }
  if (mView->GraphCount >= 2) {
    // The newest sample is at the right edge.
    for (Px = 0; Px < W; Px++) {
      T = (Px * (MENU_GRAPH - 1) * 64) / (W - 1) - (INTN)(MENU_GRAPH - mView->GraphCount) * 64;
      if (T < 0) {
        continue;
      }
      K = T / 64;
      T = T % 64;
      V = (INTN)mView->Graph[K] * (64 - T);
      V += (INTN)mView->Graph[(K + 1 < (INTN)mView->GraphCount) ? K + 1 : K] * T;
      V  = (V - 20 * 64) * H / (60 * 64);
      V  = Y + H - 1 - ((V < 1) ? 1 : ((V > H - 2) ? H - 2 : V));
      for (Py = V; Py < Y + H; Py++) {
        Blend (X + Px, Py, C_SELECT, 90);
      }
      A = (Last < 0) ? V : ((Last < V) ? Last : V);
      B = (Last < 0) ? V : ((Last > V) ? Last : V);
      Fill (X + Px, A, 1, B - A + 2, C_HEAD);
      Last = V;
    }
  }
  Frame (X, Y, W, H, 1, C_LINE);
}

// Angle of (X, Y) in 1/16 degree, clockwise from straight down (0..5759).
STATIC
INTN
AngleFromDown (
  INTN  X,
  INTN  Y
  )
{
  INTN  Ax = (X < 0) ? -X : X, Ay = (Y < 0) ? -Y : Y, Z, A;

  if ((Ax == 0) && (Ay == 0)) {
    return 0;
  }
  // atan (z) = z * (45 + 15.64 * (1 - z)) degrees, z = 0..1, within 0.3 degrees.
  Z = ((Ax < Ay) ? Ax : Ay) * 1024 / ((Ax < Ay) ? Ay : Ax);
  A = Z * (720 + 250 * (1024 - Z) / 1024) / 1024;
  if (Ax > Ay) {
    A = 1440 - A;
  }
  // A: from the vertical axis. Down-left, up-left, up-right, down-right.
  if (X <= 0) {
    return (Y >= 0) ? A : 2880 - A;
  }
  return (Y < 0) ? 2880 + A : 5760 - A;
}

// A ring from 60 to 300 degrees with the filled part in blue.
STATIC
VOID
Gauge (
  INTN    Cx,
  INTN    Cy,
  INTN    R,
  UINT32  Percent
  )
{
  INTN    X, Y, D, A, End;
  UINT32  Cover;

  End = 960 + 3840 * (INTN)((Percent > 100) ? 100 : Percent) / 100;
  for (Y = -R - 6; Y <= R + 6; Y++) {
    for (X = -R - 6; X <= R + 6; X++) {
      D = (INTN)ISqrt ((UINT32)((X * X + Y * Y) * 256)) - R * 16;    // 1/16 pixel from the middle line
      D = (D < 0) ? -D : D;
      if (D >= 88) {
        continue;
      }
      A = AngleFromDown (X, Y);
      if ((A < 960) || (A > 4800)) {
        continue;
      }
      Cover = (D <= 72) ? 255 : (UINT32)(88 - D) * 255 / 16;
      Blend (Cx + X, Cy + Y, ((Percent != 0) && (A <= End)) ? C_HEAD : C_TRACK, Cover);
    }
  }
}

STATIC
VOID
Number (
  UINT32  Value,
  CHAR16  Suffix,
  CHAR16  *Out        // 12 characters
  )
{
  CHAR16  Rev[10];
  UINTN   N = 0, K = 0;

  do {
    Rev[N++] = (CHAR16)(L'0' + Value % 10);
    Value   /= 10;
  } while (Value != 0);
  while (N != 0) {
    Out[K++] = Rev[--N];
  }
  if (Suffix != 0) {
    Out[K++] = Suffix;
  }
  Out[K] = 0;
}

STATIC CONST CHAR16  *mConnection[ConCount] = {
  L"USB-C:", L"Touch:", L"TV output:", L"Audio:", L"Wi-Fi:", L"Bluetooth:"
};

STATIC
VOID
Connections (
  INTN  X,
  INTN  Y,
  INTN  Column
  )
{
  UINTN  K;

  for (K = 0; K < ConCount; K++) {
    Pair (X + (INTN)(K % 2) * Column, Y + (INTN)(K / 2) * 31, Column - 8, mConnection[K],
          (mView->Connection[K] != NULL) ? mView->Connection[K] : L"-");
  }
}

// ---------------------------------------------------------------- easy mode

STATIC
VOID
EasyMode (
  VOID
  )
{
  CHAR16  Num[12];
  UINTN   K;
  INTN    Y;
  UINTN   Act;
  UINT32  Edge;

  Fill (0, 284, SIDE_X, 1, C_LINE);
  Fill (0, 454, SIDE_X, 1, C_LINE);
  Fill (SIDE_X, TOP_H + 2, 1, BOT_Y - TOP_H - 2, C_LINE);

  // The keys start at "Start Windows".
  Button (942, 522, 316, 52, ActStartWindows, L"Start Windows", TRUE);
  Button (942, 584, 176, 52, ActHekate, L"Return to hekate", FALSE);
  Button (1127, 584, 131, 52, ActPowerOff, L"Power Off", FALSE);

  Text (&mFontHead, 22, 110, C_HEAD, L"Information");
  Text (&mFontBody, 22, 148, C_TEXT, L"Nintendo Switch");
  Text (&mFontBody, 22, 179, C_TEXT, L"NVIDIA Tegra X1 (4x Cortex-A57)");
  Pair (22, 210, 430, L"Speed:", mView->Speed);
  Pair (22, 241, 430, L"Memory:", L"4096 MB (LPDDR4)");

  Text (&mFontHead, 492, 110, C_HEAD, L"Temperature");
  TextRight (&mFontHead, 724, 110, C_TEXT, mView->Temp);
  Graph (492, 148, 232, 104);

  Text (&mFontHead, 768, 110, C_HEAD, L"Battery");
  Text (&mFontBig, 768, 142, C_TEXT, mView->Battery);
  Text (&mFontBody, 768, 194, ((mView->Charge[0] == L'C') || (mView->Charge[0] == L'F')) ? C_GOOD : C_SOFT, mView->Charge);
  Text (&mFontBody, 768, 225, C_TEXT, mView->Voltage);

  Text (&mFontHead, 22, 296, C_HEAD, L"Storage");
  Pair (22, 334, 430, L"microSD:", mView->Sd);
  Pair (22, 365, 430, L"USB:", mView->Usb);
  Pair (22, 396, 430, L"eMMC:", L"Not used");

  Text (&mFontHead, 492, 296, C_HEAD, L"Fan");
  Gauge (562, 392, 48, mView->FanPercent);
  Number (mView->FanPercent, L'%', Num);
  TextCenter (&mFontHead, 512, 372, 100, 40, C_TEXT, Num);
  Text (&mFontBig, 658, 340, C_TEXT, mView->FanRpm);
  Pair (658, 392, 250, L"Mode:", L"Fixed until Windows");

  // Boot options.
  Text (&mFontHead, 942, 110, C_HEAD, L"Boot Priority");
  Text (&mFontSmall, 942, 144, C_DIM, L"Touch an item to start it now.");
  for (K = 0; (K < mView->BootCount) && (K < 4); K++) {
    Y    = 176 + (INTN)K * 84;
    Act  = ActBoot0 + K;
    Edge = (K == 0) ? C_HEAD : C_CARD_EDGE;
    Item (942, Y, 316, 74, Act);
    Fill (942, Y, 316, 74, (mView->Pressed == Act) ? C_SELECT : ((K == 0) ? C_CARD_FOCUS : C_CARD));
    Frame (942, Y, 316, 74, 1, Edge);
    Number ((UINT32)K + 1, 0, Num);
    TextCenter (&mFontBig, 942, Y, 50, 74, C_HEAD, Num);
    TextFit (&mFontBody, 996, Y + 9, 254, C_TEXT, mView->BootTitle[K]);
    TextFit (&mFontSmall, 996, Y + 40, 254, C_DIM, mView->BootSub[K]);
  }
  if (mView->BootCount == 0) {
    Text (&mFontBody, 942, 190, C_WARN, L"Nothing to start was found.");
  }

  Text (&mFontHead, 22, 466, C_HEAD, L"Display");
  Text (&mFontBody, 22, 514, C_TEXT, L"Rotation");
  Segment (150, 504, 136, 50, ActRotate0, L"Normal", mView->Rotation == 0);
  Segment (285, 504, 135, 50, ActRotate180, L"180\x00B0", mView->Rotation != 0);
  Text (&mFontBody, 22, 578, C_TEXT, L"Brightness");
  Segment (150, 568, 91, 50, ActBrightLow, L"Low", mView->Brightness == 0);
  Segment (240, 568, 91, 50, ActBrightMid, L"Mid", mView->Brightness == 1);
  Segment (330, 568, 90, 50, ActBrightHigh, L"High", mView->Brightness == 2);

  Text (&mFontHead, 492, 466, C_HEAD, L"Connections");
  Connections (492, 504, 212);
}

// ---------------------------------------------------------------- advanced mode

STATIC CONST CHAR16  *mTabs[TabCount] = {
  L"Main", L"Boot", L"Display", L"Devices", L"Battery", L"Tools", L"Monitor", L"Log", L"Exit"
};

#define ROW_Y(Index)  (166 + (INTN)(Index) * 58)

// Action ActNone: a line that only shows something. Box: a value to change.
STATIC
VOID
Row (
  UINTN         Index,
  UINTN         Action,
  CONST CHAR16  *Label,
  CONST CHAR16  *Value,
  BOOLEAN       Box
  )
{
  INTN  Y = ROW_Y (Index), W;

  if (Action != ActNone) {
    Item (16, Y, 888, 58, Action);
    if (mView->Pressed == Action) {
      Fill (16, Y, 888, 58, C_SELECT);
    } else if (mView->Focus == Action) {
      Fill (16, Y, 888, 58, C_ROW_FOCUS);
    }
  }
  TextFit (&mFontBody, 36, Y + 14, 420, C_TEXT, Label);
  if (Value == NULL) {
    return;
  }
  if (Box) {
    Fill (684, Y + 6, 200, 46, C_BOX);
    Frame (684, Y + 6, 200, 46, 1, C_BOX_EDGE);
    TextCenter (&mFontBody, 684, Y + 6, 200, 46, C_TEXT, Value);
    Text (&mFontBody, 696, Y + 14, C_HEAD, L"<");
    TextRight (&mFontBody, 872, Y + 14, C_HEAD, L">");
  } else {
    W = TextWidth (&mFontBody, Value);
    W = (W > 400) ? 400 : W;
    TextFit (&mFontBody, 884 - W, Y + 14, 400, (Action == ActNone) ? C_TEXT : C_SOFT, Value);
  }
}

STATIC
VOID
DeviceRow (
  UINTN         Index,
  CONST CHAR16  *Label
  )
{
  STATIC CONST CHAR16  *Names[4]  = { L"-", L"Ready", L"Off", L"Problem" };
  STATIC CONST UINT32  Colors[4] = { C_DIM, C_GOOD, C_SOFT, C_WARN };
  UINTN                State     = mView->DeviceState[Index] & 3;
  INTN                 Y         = ROW_Y (Index);

  Text (&mFontBody, 36, Y + 2, C_TEXT, Label);
  TextFit (&mFontSmall, 36, Y + 30, 848, C_DIM, mView->DeviceDetail[Index]);
  TextRight (&mFontBody, 884, Y + 2, Colors[State], Names[State]);
}

// ---------------------------------------------------------------- log page

#define LOG_LINES    4096
#define LOG_ROWS     20
#define LOG_ROW_H    21
#define LOG_WIDTH    1224
#define LOG_CHARS_W  300        // most characters in one line of the screen

typedef struct {
  UINT32   Start;
  UINT16   Length;
  BOOLEAN  Problem;
} LOG_LINE;

STATIC LOG_LINE  mLine[LOG_LINES];
STATIC UINTN     mLineCount;

STATIC
BOOLEAN
Contains (
  CONST CHAR16  *Str,
  UINTN         Length,
  CONST CHAR16  *Word
  )
{
  UINTN  K, N;

  for (K = 0; K < Length; K++) {
    for (N = 0; (Word[N] != 0) && (K + N < Length) && (Str[K + N] == Word[N]); N++) {
    }
    if (Word[N] == 0) {
      return TRUE;
    }
  }
  return FALSE;
}

STATIC
BOOLEAN
LooksBad (
  CONST CHAR16  *Str,
  UINTN         Length
  )
{
  STATIC CONST CHAR16  *Words[] = {
    L"FAIL", L"Fail", L"fail", L"ERROR", L"STOPPED", L"TIMEOUT", L"timeout", L"NO ANSWER", L"not found",
    L"MISSING", L"did NOT", L"Exception", L"ASSERT"
  };
  UINTN                K;

  for (K = 0; K < sizeof (Words) / sizeof (Words[0]); K++) {
    if (Contains (Str, Length, Words[K])) {
      return TRUE;
    }
  }
  return FALSE;
}

STATIC
VOID
AddLine (
  UINTN    Start,
  UINTN    Length,
  BOOLEAN  Problem
  )
{
  UINTN  K;

  if (mLineCount == LOG_LINES) {      // keep the newer half
    for (K = 0; K < LOG_LINES / 2; K++) {
      mLine[K] = mLine[K + LOG_LINES / 2];
    }
    mLineCount = LOG_LINES / 2;
  }
  mLine[mLineCount].Start   = (UINT32)Start;
  mLine[mLineCount].Length  = (UINT16)Length;
  mLine[mLineCount].Problem = Problem;
  mLineCount++;
}

VOID
MenuLogIndex (
  MENU_VIEW  *View
  )
{
  CONST CHAR16  *Log = View->Log;
  UINTN         Start, End, From, K;
  INTN          W, Step;
  BOOLEAN       Problem;

  mLineCount = 0;
  for (Start = 0; (Log != NULL) && (Start < View->LogLength); Start = End + 1) {
    for (End = Start; (End < View->LogLength) && (Log[End] != L'\n'); End++) {
    }
    K = End;
    while ((K > Start) && (Log[K - 1] <= L' ')) {
      K--;
    }
    if (K == Start) {
      continue;                       // empty lines only take room
    }
    Problem = LooksBad (&Log[Start], K - Start);
    if (View->LogProblems && !Problem) {
      continue;
    }
    for (From = Start, W = 0; Start < K; Start++) {
      Step = (Log[Start] < L' ') ? 0 : mFontSmall.Glyphs[GlyphIndex (Log[Start])].Advance;
      if ((W + Step > LOG_WIDTH) || (Start - From == LOG_CHARS_W)) {
        AddLine (From, Start - From, Problem);
        From = Start;
        W    = 0;
      }
      W += Step;
    }
    AddLine (From, K - From, Problem);
  }
  MenuLogMove (View, ActLogLast);
}

VOID
MenuLogMove (
  MENU_VIEW  *View,
  UINTN      Action
  )
{
  UINTN  Last = (mLineCount > LOG_ROWS) ? mLineCount - LOG_ROWS : 0;
  UINTN  Page = LOG_ROWS - 2;

  switch (Action) {
    case ActLogFirst: View->LogTop = 0;                                               break;
    case ActLogOlder: View->LogTop = (View->LogTop > Page) ? View->LogTop - Page : 0; break;
    case ActLogNewer: View->LogTop += Page;                                           break;
    default:          View->LogTop = Last;                                            break;
  }
  if (View->LogTop > Last) {
    View->LogTop = Last;
  }
}

STATIC
VOID
LogPage (
  VOID
  )
{
  CHAR16          Str[LOG_CHARS_W + 1], Num[12];
  UINTN           Row, K, N;
  CONST LOG_LINE  *L;
  INTN            X;

  for (Row = 0; (Row < LOG_ROWS) && (mView->LogTop + Row < mLineCount); Row++) {
    L = &mLine[mView->LogTop + Row];
    for (K = 0, N = 0; K < L->Length; K++) {
      if (mView->Log[L->Start + K] >= L' ') {
        Str[N++] = mView->Log[L->Start + K];
      }
    }
    Str[N] = 0;
    Text (&mFontSmall, 28, 162 + (INTN)Row * LOG_ROW_H, L->Problem ? C_WARN : C_SOFT, Str);
  }
  if (mLineCount == 0) {
    Text (&mFontBody, 28, 176, C_SOFT, (mView->Log == NULL) ? L"The log is not available." : L"No line looks like a problem.");
  }
  Fill (0, 590, LW, 1, C_LINE);
  Button (28, 598, 130, 50, ActLogOlder, L"Older", FALSE);
  Button (168, 598, 130, 50, ActLogNewer, L"Newer", FALSE);
  Button (308, 598, 130, 50, ActLogFirst, L"First", FALSE);
  Button (448, 598, 130, 50, ActLogLast, L"Last", FALSE);
  Button (618, 598, 250, 50, ActLogFilter, mView->LogProblems ? L"Show all lines" : L"Possible problems", mView->LogProblems);

  X = Text (&mFontBody, 900, 608, C_DIM, L"Line ");
  Number ((UINT32)((mLineCount == 0) ? 0 : mView->LogTop + 1), 0, Num);
  X = Text (&mFontBody, X, 608, C_TEXT, Num);
  X = Text (&mFontBody, X, 608, C_DIM, L" to ");
  Number ((UINT32)((mView->LogTop + LOG_ROWS < mLineCount) ? mView->LogTop + LOG_ROWS : mLineCount), 0, Num);
  X = Text (&mFontBody, X, 608, C_TEXT, Num);
  X = Text (&mFontBody, X, 608, C_DIM, L" of ");
  Number ((UINT32)mLineCount, 0, Num);
  Text (&mFontBody, X, 608, C_TEXT, Num);
}

STATIC
CONST CHAR16 *
Help (
  VOID
  )
{
  if ((mView->Focus >= ActBoot0) && (mView->Focus < ActBoot0 + MENU_MAX_BOOT)) {
    return L"Starts this system now. When the Switch is turned on, the list is tried from the top.";
  }
  switch (mView->Focus) {
    case ActStartWindows: return L"Leaves this screen and starts Windows from the microSD card.";
    case ActHekate:       return L"Restarts the Switch into the hekate menu.";
    case ActPowerOff:     return L"Turns the Switch off.";
    case ActRotate:
      return mView->Saves ? L"Turns this screen by 180 degrees. Saved on the microSD card."
                          : L"Turns this screen by 180 degrees. Kept until the Switch is restarted.";
    case ActBright:
      return mView->Saves ? L"Brightness until Windows sets its own. Saved on the microSD card."
                          : L"Brightness of the built-in screen until Windows sets its own.";
    case ActBootManager:  return L"The standard UEFI boot manager. It is shown in portrait.";
    case ActShell:        return L"A command line. It needs a USB keyboard and is shown in portrait.";
    case ActMode:         return L"Back to the overview.";
  }
  if (mView->Tab == TabDevices) {
    return L"What was found while the Switch started. The Log page has every step.";
  }
  if (mView->Tab == TabBattery) {
    if (mView->BatteryReset) {
      return L"The battery was unplugged. Starting the original system once sets its meter up again.";
    }
    return L"Health: how much a full charge holds compared with a new battery.";
  }
  return L"Choose a page.";
}

// "A, B"; Out has room for two texts.
STATIC
VOID
Join (
  CHAR16        *Out,
  CONST CHAR16  *A,
  CONST CHAR16  *B
  )
{
  while (*A != 0) {
    *Out++ = *A++;
  }
  *Out++ = L',';
  *Out++ = L' ';
  while (*B != 0) {
    *Out++ = *B++;
  }
  *Out = 0;
}

STATIC
VOID
SideLine (
  INTN          Y,
  CONST CHAR16  *Label,
  CONST CHAR16  *Value
  )
{
  Text (&mFontBody, 942, Y, C_DIM, Label);
  TextRight (&mFontBody, 1258, Y, C_TEXT, Value);
}

STATIC
VOID
AdvancedMode (
  VOID
  )
{
  UINTN         K, Act;
  INTN          X, W;
  CONST CHAR16  *Rot    = (mView->Rotation == 0) ? L"Normal" : L"180\x00B0";
  CHAR16        Line[2 * MENU_TEXT + 4];
  CONST CHAR16  *Bright = (mView->Brightness == 0) ? L"Low" : ((mView->Brightness == 1) ? L"Mid" : L"High");

  // The page first: the keys go through its lines, then the tabs.
  switch (mView->Tab) {
    case TabMain:
      Row (0, ActNone, L"System", L"Nintendo Switch", FALSE);
      Row (1, ActNone, L"Processor", L"NVIDIA Tegra X1 (4x Cortex-A57)", FALSE);
      Row (2, ActNone, L"Memory", L"4096 MB (LPDDR4)", FALSE);
      Row (3, ActNone, L"microSD", mView->Sd, FALSE);
      Row (4, ActNone, L"USB", mView->Usb, FALSE);
      Row (5, ActNone, L"UEFI version", mView->Version, FALSE);
      break;
    case TabBoot:
      for (K = 0; (K < mView->BootCount) && (K < 6); K++) {
        Row (K, ActBoot0 + K, mView->BootTitle[K], mView->BootSub[K], FALSE);
      }
      if (mView->BootCount == 0) {
        Row (0, ActNone, L"Nothing to start was found.", NULL, FALSE);
      }
      break;
    case TabDisplay:
      Row (0, ActRotate, L"Rotation", Rot, TRUE);
      Row (1, ActBright, L"Brightness", Bright, TRUE);
      break;
    case TabDevices:
      DeviceRow (0, L"USB");
      DeviceRow (1, L"TV output");
      DeviceRow (2, L"Wi-Fi");
      DeviceRow (3, L"Bluetooth");
      DeviceRow (4, L"Touch screen");
      DeviceRow (5, L"Audio");
      break;
    case TabBattery:
      Join (Line, mView->Battery, mView->Charge);
      Row (0, ActNone, L"Charge", Line, FALSE);
      Join (Line, mView->Voltage, mView->Current);
      Row (1, ActNone, L"Voltage and current", Line, FALSE);
      Row (2, ActNone, L"Battery temperature", mView->BatteryTemp, FALSE);
      Row (3, ActNone, L"Full charge", mView->BatteryFull, FALSE);
      Row (4, ActNone, L"Health", mView->BatteryHealth, FALSE);
      Row (5, ActNone, L"Charge cycles", mView->BatteryCycles, FALSE);
      break;
    case TabLog:
      LogPage ();
      break;
    case TabTools:
      Row (0, ActBootManager, L"Boot Manager", L"All systems and boot order", FALSE);
      Row (1, ActShell, L"UEFI Shell", L"Command line", FALSE);
      break;
    case TabMonitor:
      Text (&mFontHead, 36, 172, C_HEAD, L"Temperature");
      Graph (36, 212, 540, 170);
      Text (&mFontHead, 610, 172, C_HEAD, L"Fan");
      Gauge (680, 278, 48, mView->FanPercent);
      {
        CHAR16  Num[12];
        Number (mView->FanPercent, L'%', Num);
        TextCenter (&mFontHead, 630, 258, 100, 40, C_TEXT, Num);
      }
      TextFit (&mFontBody, 756, 262, 150, C_TEXT, mView->FanRpm);
      Pair (610, 346, 290, L"Board:", mView->BoardTemp);
      Text (&mFontHead, 36, 400, C_HEAD, L"Connections");
      Connections (36, 436, 270);
      break;
    case TabExit:
      Row (0, ActStartWindows, L"Start Windows", NULL, FALSE);
      Row (1, ActHekate, L"Return to hekate", NULL, FALSE);
      Row (2, ActPowerOff, L"Power Off", NULL, FALSE);
      break;
  }

  Fill (0, 96, LW, 56, C_CARD);
  Fill (0, 152, LW, 1, C_LINE);
  for (K = 0, X = 0; K < TabCount; K++) {
    Act = ActTab0 + K;
    W   = TextWidth (&mFontHead, mTabs[K]) + 54;
    Item (X, 97, W, 54, Act);
    if ((K == mView->Tab) || (mView->Pressed == Act)) {
      Fill (X, 96, W, 56, 0x12305C);
      Fill (X, 149, W, 4, C_HEAD);
    }
    TextCenter (&mFontHead, X, 94, W, 56, (K == mView->Tab) ? 0xFFFFFF : C_SOFT, mTabs[K]);
    X += W;
  }

  if (mView->Tab == TabLog) {
    return;                           // needs the whole width
  }

  Fill (SIDE_X, 153, 1, BOT_Y - 153, C_LINE);
  Fill (0, 540, SIDE_X, 1, C_LINE);
  Fill (SIDE_X, 434, LW - SIDE_X, 1, C_LINE);
  TextFit (&mFontBody, 36, 556, 860, C_SOFT, Help ());

  Text (&mFontHead, 942, 166, C_HEAD, L"Hardware Monitor");
  SideLine (204, L"CPU speed", mView->Speed);
  SideLine (235, L"Temperature", mView->Temp);
  SideLine (266, L"Fan", mView->FanRpm);
  SideLine (297, L"Battery", mView->Battery);
  SideLine (328, L"Voltage", mView->Voltage);
  SideLine (359, L"Current", mView->Current);

  Text (&mFontHead, 942, 446, C_HEAD, L"Keys");
  for (K = 0; K < 4; K++) {
    STATIC CONST CHAR16  *Keys[4][2] = {
      { L"VOL+ / VOL-", L"Move" }, { L"POWER", L"Select" }, { L"Hold POWER", L"Back" }, { L"Touch", L"Select" }
    };
    Text (&mFontBody, 942, 484 + (INTN)K * 31, 0x7CC4FF, Keys[K][0]);
    Text (&mFontBody, 1096, 484 + (INTN)K * 31, C_TEXT, Keys[K][1]);
  }
}

// ---------------------------------------------------------------- picture

VOID
MenuRender (
  UINT32        *Canvas,
  CONST UINT32  *Background,
  MENU_VIEW     *View
  )
{
  UINTN  K, Pass;
  INTN   I;

  mView = View;
  // A second pass when the focus had to be moved: the rows show it.
  for (Pass = 0; Pass < 2; Pass++) {
    if (Background != NULL) {
      mCanvas = Canvas;
      for (I = 0; I < LW * LH; I++) {
        Canvas[I] = Background[I];
      }
    } else {
      MenuRenderBackground (Canvas);
    }
    gMenuItemCount = 0;
    if (View->Advanced) {
      AdvancedMode ();
    } else {
      EasyMode ();
    }
    Bars ();
    for (K = 0; K < gMenuItemCount; K++) {
      if (gMenuItems[K].Action == View->Focus) {
        break;
      }
    }
    if (K < gMenuItemCount) {
      break;
    }
    View->Focus = gMenuItems[0].Action;
  }
  DrawFocus ();
}

UINTN
MenuHitTest (
  INTN  X,
  INTN  Y
  )
{
  UINTN            K;
  CONST MENU_RECT  *R;

  for (K = 0; K < gMenuItemCount; K++) {
    R = &gMenuItems[K].Rect;
    if ((X >= R->X) && (X < R->X + R->W) && (Y >= R->Y) && (Y < R->Y + R->H)) {
      return gMenuItems[K].Action;
    }
  }
  return ActNone;
}
