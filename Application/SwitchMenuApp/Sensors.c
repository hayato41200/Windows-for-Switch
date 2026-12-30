/** @file
  Hardware values for the settings screen.

  I2C1: MAX17050 fuel gauge (0x36), TMP451 temperature sensor (0x4C), BQ24193
  charger (0x6B). Registers and scales as in Drivers/UsbPowerAuditDxe, which is
  done with the bus when this application runs; the transfers are the ones of
  Library/I2cLib with a time limit.
**/

#include <Library/IoLib.h>
#include <Library/I2cLib.h>
#include <Library/PrintLib.h>
#include <Library/TimerLib.h>
#include <Library/ArmGenericTimerCounterLib.h>
#include <Library/BaseLib.h>
#include <Library/UefiBootServicesTableLib.h>

#include "Sensors.h"

#define I2C1_BASE            0x7000C000UL
#define I2C_CNFG             0x00
#define I2C_CMD_ADDR0        0x04
#define I2C_CMD_DATA1        0x0C
#define I2C_STATUS           0x1C
#define I2C_STATUS_BUSY      0x100U
#define I2C_STATUS_ERRORS    0x00FU
#define I2C_CONFIG_LOAD      0x8C
#define I2C_CNFG_NORMAL      0x2800U      // new master, debounce; one slave
#define I2C_CNFG_READ        0x0040U
#define I2C_CNFG_SEND        0x0200U

#define MAX17050_ADDR        0x36
#define MAX17050_STATUS      0x00
#define MAX17050_STATUS_POR  BIT1         // the gauge lost power and was not set up again
#define MAX17050_REPSOC      0x06
#define MAX17050_VCELL       0x09
#define MAX17050_TEMP        0x08         // signed, 1/256 degree C
#define MAX17050_CURRENT     0x0A
#define MAX17050_FULLCAP     0x10
#define MAX17050_CYCLES      0x17         // 1 % of a full cycle
#define MAX17050_DESIGNCAP   0x18
#define MAX17050_DESIGN_RESET  2000       // chip default, not a battery of the Switch
#define MAX17050_AVGVCELL    0x19
#define MAX17050_CGAIN       0x2E         // gain of the current reading, 0x4000 = 1.0
#define MAX17050_CGAIN_ONE   0x4000
#define MAX17050_VFSOC       0xFF         // charge from the voltage only
#define BATTERY_LOW_MV       3300         // average cell voltage: nearly empty
#define BATTERY_LOW_PERCENT  3
#define TMP451_ADDR          0x4C
#define TMP451_BOARD         0x00
#define TMP451_SOC           0x01
#define BQ24193_ADDR         0x6B
#define BQ24193_STATUS       0x08

#define CAR_BASE             0x60006000UL
#define CAR_CLK_OUT_ENB_L    0x010
#define CLK_L_PWM            BIT17
#define CAR_PLLX_BASE        0x0E0
#define OSC_KHZ              38400U

#define PWM_BASE             0x7000A000UL
#define PWM_CSR_0            0x00         // backlight, duty 0..255
#define PWM_CSR_1            0x10         // fan, inverted duty 0..236
#define PWM_CSR_EN           BIT31
#define FAN_DUTY_MAX         236U
#define GPIO_PS_IN           0x6000D438UL // fan tachometer on PS7, two pulses per turn
#define FAN_TACH             BIT7

STATIC CONST UINT8  mDuty[3] = { 40, 120, 255 };
STATIC BOOLEAN      mI2cReady;

// ---------------------------------------------------------------- I2C1

STATIC
BOOLEAN
Transfer (
  IN UINT32  Cnfg
  )
{
  UINTN  Wait;

  MmioWrite32 (I2C1_BASE + I2C_CNFG, Cnfg);
  MmioWrite32 (I2C1_BASE + I2C_CONFIG_LOAD, 0x25);
  for (Wait = 0; (MmioRead32 (I2C1_BASE + I2C_CONFIG_LOAD) & 1) != 0; Wait++) {
    if (Wait == 100) {
      return FALSE;
    }
    gBS->Stall (1);
  }
  MmioWrite32 (I2C1_BASE + I2C_CNFG, Cnfg | I2C_CNFG_SEND);
  for (Wait = 0; (MmioRead32 (I2C1_BASE + I2C_STATUS) & I2C_STATUS_BUSY) != 0; Wait++) {
    if (Wait == 1000) {
      return FALSE;                  // 10 ms: three bytes take 0.3 ms at 100 kHz
    }
    gBS->Stall (10);
  }
  return (MmioRead32 (I2C1_BASE + I2C_STATUS) & I2C_STATUS_ERRORS) == 0;
}

// Reads one or two bytes; two are little endian.
STATIC
BOOLEAN
ReadReg (
  IN  UINT8   Device,
  IN  UINT8   Register,
  IN  UINT32  Size,
  OUT UINT32  *Value
  )
{
  if (!mI2cReady) {
    return FALSE;
  }
  MmioWrite32 (I2C1_BASE + I2C_CMD_ADDR0, (UINT32)Device << 1);
  MmioWrite32 (I2C1_BASE + I2C_CMD_DATA1, Register);
  if (!Transfer (I2C_CNFG_NORMAL)) {
    return FALSE;
  }
  MmioWrite32 (I2C1_BASE + I2C_CMD_ADDR0, ((UINT32)Device << 1) | 1);
  if (!Transfer (I2C_CNFG_NORMAL | I2C_CNFG_READ | (2 * Size - 2))) {
    return FALSE;
  }
  *Value = MmioRead32 (I2C1_BASE + I2C_CMD_DATA1) & ((Size == 1) ? 0xFF : 0xFFFF);
  return TRUE;
}

// ---------------------------------------------------------------- clocks, PWM

STATIC
BOOLEAN
PwmOn (
  VOID
  )
{
  // Without its clock the PWM block must not be touched.
  return (MmioRead32 (CAR_BASE + CAR_CLK_OUT_ENB_L) & CLK_L_PWM) != 0;
}

STATIC
UINT32
CpuMhz (
  VOID
  )
{
  STATIC CONST UINT8  Div[] = { 1, 2, 3, 4, 5, 6, 8, 9, 10, 12, 15, 16, 18, 20, 24, 30, 32 };
  UINT32              Base  = MmioRead32 (CAR_BASE + CAR_PLLX_BASE);
  UINT32              M     = Base & 0xFF, N = (Base >> 8) & 0xFF, P = (Base >> 20) & 0x1F;

  if ((M == 0) || (P >= ARRAY_SIZE (Div))) {
    return 0;
  }
  return (OSC_KHZ * N / (M * Div[P]) + 500) / 1000;
}

STATIC
UINT32
FanPercent (
  VOID
  )
{
  UINT32  Csr, Off;

  if (!PwmOn ()) {
    return 0;
  }
  Csr = MmioRead32 (PWM_BASE + PWM_CSR_1);
  Off = (Csr >> 16) & 0x1FF;
  if (((Csr & PWM_CSR_EN) == 0) || (Off >= FAN_DUTY_MAX)) {
    return 0;
  }
  return (FAN_DUTY_MAX - Off) * 100 / FAN_DUTY_MAX;
}

// The time from the first to the last pulse within 100 ms; 0 when it stands.
STATIC
UINT32
FanRpm (
  VOID
  )
{
  UINT64   Freq = ArmGenericTimerGetTimerFreq ();
  UINT64   Start, Now, First = 0, Last = 0;
  UINT32   Pulses = 0;
  BOOLEAN  Was, Is;

  if (Freq == 0) {
    return 0;
  }
  Start = GetPerformanceCounter ();
  Was   = TRUE;                       // the first change to high counts only after a low
  do {
    Now = GetPerformanceCounter ();
    Is  = (MmioRead32 (GPIO_PS_IN) & FAN_TACH) != 0;
    if (Is && !Was) {
      if (Pulses++ == 0) {
        First = Now;
      }
      Last = Now;
    }
    Was = Is;
    MicroSecondDelay (20);
  } while (Now - Start < Freq / 10);
  if (Pulses < 2) {
    return 0;
  }
  return (UINT32)((UINT64)(Pulses - 1) * 30 * Freq / (Last - First));
}

UINT8
GetBrightness (
  VOID
  )
{
  UINT32  Csr, Duty;

  if (!PwmOn ()) {
    return 2;
  }
  Csr  = MmioRead32 (PWM_BASE + PWM_CSR_0);
  Duty = (Csr >> 16) & 0x1FF;
  if ((Csr & PWM_CSR_EN) == 0) {
    return 2;
  }
  return (Duty < 80) ? 0 : ((Duty < 190) ? 1 : 2);
}

VOID
SetBrightness (
  IN UINT8  Level
  )
{
  if (PwmOn () && (Level < 3)) {
    MmioWrite32 (PWM_BASE + PWM_CSR_0, PWM_CSR_EN | ((UINT32)mDuty[Level] << 16));
  }
}

// ---------------------------------------------------------------- battery

// Current and capacities are measured on a 5 mOhm resistor (0.3125 mA and 1 mAh
// per count at gain 1.0) and contain the gain of the gauge.
STATIC
INT32
Ungain (
  IN INT32  Value
  )
{
  UINT32  Gain;

  if (!ReadReg (MAX17050_ADDR, MAX17050_CGAIN, 2, &Gain) || (Gain < 0x1000) || (Gain > 0x7FFF)) {
    Gain = MAX17050_CGAIN_ONE;
  }
  return Value * MAX17050_CGAIN_ONE / (INT32)Gain;
}

// Unplugging the battery resets the gauge, and only the original system sets it up
// for the battery again. Until then it learns wrong capacities, and its charge
// (RepSOC) jumps. The same test as in the Windows driver (switchbattery 1.0.0.13).
STATIC
BOOLEAN
GaugeIsReset (
  VOID
  )
{
  UINT32  V;

  if (ReadReg (MAX17050_ADDR, MAX17050_STATUS, 2, &V) && ((V & MAX17050_STATUS_POR) != 0)) {
    return TRUE;
  }
  return ReadReg (MAX17050_ADDR, MAX17050_DESIGNCAP, 2, &V) && (V == MAX17050_DESIGN_RESET);
}

// Percent, or FALSE when the gauge does not answer.
STATIC
BOOLEAN
ReadCharge (
  IN  BOOLEAN  Reset,
  OUT UINT32   *Percent
  )
{
  UINT32  V, Avg;

  if (!ReadReg (MAX17050_ADDR, Reset ? MAX17050_VFSOC : MAX17050_REPSOC, 2, &V)) {
    return FALSE;
  }
  V >>= 8;
  if (V > 100) {
    V = 100;
  }
  if (Reset && (V > BATTERY_LOW_PERCENT) && ReadReg (MAX17050_ADDR, MAX17050_AVGVCELL, 2, &Avg)) {
    Avg = (Avg >> 3) * 625 / 1000;
    if ((Avg > 2000) && (Avg < BATTERY_LOW_MV)) {
      V = BATTERY_LOW_PERCENT;
    }
  }
  *Percent = V;
  return TRUE;
}

STATIC
VOID
ReadBatteryDetails (
  IN OUT MENU_VIEW  *View
  )
{
  UINT32  V, Full, Design;
  INT32   T;

  if (ReadReg (MAX17050_ADDR, MAX17050_TEMP, 2, &V)) {
    T = (INT32)(INT16)V / 256;
    UnicodeSPrint (View->BatteryTemp, sizeof (View->BatteryTemp), L"%d %cC", T, 0xB0);
  } else {
    StrCpyS (View->BatteryTemp, MENU_TEXT, L"-");
  }

  StrCpyS (View->BatteryFull, MENU_TEXT, L"-");
  StrCpyS (View->BatteryHealth, MENU_TEXT, L"-");
  StrCpyS (View->BatteryCycles, MENU_TEXT, L"-");
  if (View->BatteryReset) {
    StrCpyS (View->BatteryFull, MENU_TEXT, L"Not known");
    return;
  }
  if (ReadReg (MAX17050_ADDR, MAX17050_FULLCAP, 2, &Full) && (Full != 0)) {
    if (ReadReg (MAX17050_ADDR, MAX17050_DESIGNCAP, 2, &Design) && (Design != 0)) {
      UnicodeSPrint (View->BatteryFull, sizeof (View->BatteryFull), L"%d mAh (new: %d mAh)",
                     Ungain ((INT32)Full), Ungain ((INT32)Design));
      UnicodeSPrint (View->BatteryHealth, sizeof (View->BatteryHealth), L"%u %%", (Full * 100 + Design / 2) / Design);
    } else {
      UnicodeSPrint (View->BatteryFull, sizeof (View->BatteryFull), L"%d mAh", Ungain ((INT32)Full));
    }
  }

  if (ReadReg (MAX17050_ADDR, MAX17050_CYCLES, 2, &V)) {
    UnicodeSPrint (View->BatteryCycles, sizeof (View->BatteryCycles), L"%u.%u", V / 100, V / 10 % 10);
  }
}

// ---------------------------------------------------------------- texts

VOID
SensorsInit (
  VOID
  )
{
  i2c_init (I2C_1);
  mI2cReady = (MmioRead32 (I2C1_BASE + I2C_CNFG) != 0xFFFFFFFF);
}

VOID
SensorsRead (
  IN OUT MENU_VIEW  *View
  )
{
  STATIC CONST CHAR16  *Vbus[4] = { L"None", L"USB host", L"Charger", L"USB device" };
  UINT32               V, Rpm;
  INT32                Ma;
  UINTN                K;

  V = CpuMhz ();
  UnicodeSPrint (View->Speed, sizeof (View->Speed), (V != 0) ? L"%u MHz" : L"-", V);

  if (ReadReg (TMP451_ADDR, TMP451_SOC, 1, &V) && (V < 128)) {
    UnicodeSPrint (View->Temp, sizeof (View->Temp), L"%u %cC", V, 0xB0);
    if (View->GraphCount == MENU_GRAPH) {
      for (K = 1; K < MENU_GRAPH; K++) {
        View->Graph[K - 1] = View->Graph[K];
      }
      View->GraphCount--;
    }
    View->Graph[View->GraphCount++] = (UINT8)V;
  } else {
    StrCpyS (View->Temp, MENU_TEXT, L"-");
  }
  if (ReadReg (TMP451_ADDR, TMP451_BOARD, 1, &V) && (V < 128)) {
    UnicodeSPrint (View->BoardTemp, sizeof (View->BoardTemp), L"%u %cC", V, 0xB0);
  } else {
    StrCpyS (View->BoardTemp, MENU_TEXT, L"-");
  }

  View->BatteryReset = GaugeIsReset ();
  if (ReadCharge (View->BatteryReset, &V)) {
    UnicodeSPrint (View->Battery, sizeof (View->Battery), L"%u %%", V);
  } else {
    StrCpyS (View->Battery, MENU_TEXT, L"-");
  }
  if (ReadReg (MAX17050_ADDR, MAX17050_VCELL, 2, &V)) {
    V = (V >> 3) * 625 / 10000;       // 10 mV
    UnicodeSPrint (View->Voltage, sizeof (View->Voltage), L"%u.%02u V", V / 100, V % 100);
  } else {
    StrCpyS (View->Voltage, MENU_TEXT, L"-");
  }
  if (ReadReg (MAX17050_ADDR, MAX17050_CURRENT, 2, &V)) {
    Ma = Ungain ((INT32)(INT16)V * 5 / 16);
    UnicodeSPrint (View->Current, sizeof (View->Current), L"%s%d mA", (Ma > 0) ? L"+" : L"", Ma);
  } else {
    StrCpyS (View->Current, MENU_TEXT, L"-");
  }

  if (ReadReg (BQ24193_ADDR, BQ24193_STATUS, 1, &V)) {
    View->Connection[ConUsbC] = Vbus[(V >> 6) & 3];
    switch ((V >> 4) & 3) {
      case 0:  StrCpyS (View->Charge, MENU_TEXT, L"Not charging"); break;
      case 3:  StrCpyS (View->Charge, MENU_TEXT, L"Full");         break;
      default: StrCpyS (View->Charge, MENU_TEXT, L"Charging");     break;
    }
  } else {
    View->Connection[ConUsbC] = NULL;
    StrCpyS (View->Charge, MENU_TEXT, L"-");
  }

  ReadBatteryDetails (View);

  View->FanPercent = FanPercent ();
  Rpm              = (View->FanPercent != 0) ? FanRpm () : 0;
  UnicodeSPrint (View->FanRpm, sizeof (View->FanRpm), ((Rpm == 0) && (View->FanPercent != 0)) ? L"- RPM" : L"%u RPM", Rpm);
}
