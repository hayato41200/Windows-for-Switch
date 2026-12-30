/* PC preview of the settings screen: builds Application/SwitchMenuApp/Draw.c as
 * is and writes the picture as a PPM.
 *   gcc -O2 -fshort-wchar -DHOST_PREVIEW -I Application/SwitchMenuApp \
 *       Tools/menu-assets/preview.c Application/SwitchMenuApp/Draw.c -o preview
 *   ./preview out.ppm easy|<tab 0..8> [steps the focus is moved on] [action pressed]
 * It checks that no two items overlap and that all are on the screen (code 2).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "Draw.h"

static void put(CHAR16 *to, const char *from)
{
    int i;
    for (i = 0; from[i] && i < MENU_TEXT - 1; i++) to[i] = (unsigned char)from[i];
    to[i] = 0;
}

int main(int argc, char **argv)
{
    static UINT32 canvas[LW * LH];
    static MENU_VIEW v;
    static const CHAR16 *con[ConCount] = { L"Charger", L"Ready", L"Off", L"Ready", L"Ready", L"Ready" };
    FILE *f;
    int i, k, step = argc > 3 ? atoi(argv[3]) : 0;

    v.Advanced = argc > 2 && strcmp(argv[2], "easy") != 0;
    if (v.Advanced) v.Tab = (UINTN)atoi(argv[2]);
    v.Brightness = 2;
    v.BootCount = 3;
    put(v.BootTitle[0], "Windows"); put(v.BootSub[0], "microSD, 238.3 GB");
    put(v.BootTitle[1], "UEFI Shell"); put(v.BootSub[1], "Built in");
    put(v.BootTitle[2], "UEFI SanDisk Extreme Pro 4C530001230815"); put(v.BootSub[2], "USB");
    put(v.Version, "R456H"); put(v.Speed, "1020 MHz");
    put(v.Sd, "238.3 GB"); put(v.Usb, "SanDisk, 57.8 GB");
    put(v.Temp, "41 \xb0""C"); put(v.BoardTemp, "38 \xb0""C");
    put(v.Battery, "82 %"); put(v.Charge, "Charging"); put(v.Voltage, "4.12 V"); put(v.Current, "+1240 mA");
    put(v.FanRpm, "2310 RPM"); v.FanPercent = 32;
    for (i = 0; i < 40; i++) v.Graph[i] = (UINT8)(31 + i / 4 + (i % 7 == 0));
    v.GraphCount = 40;
    for (i = 0; i < ConCount; i++) v.Connection[i] = con[i];
    v.Chain = L"hekate";
    {
        static const char *det[MENU_DEVICES] = { "Charger or powered hub at the start; 3 USB devices now", "Adapter 2109:0103 found, but no TV on it",
            "Broadcom BCM4356 (PCI Express)", "No answer to HCI reset", "Controller 3670 (I2C)", "Realtek codec (I2C)" };
        static const UINT8 st[MENU_DEVICES] = { DevReady, DevOff, DevReady, DevFailed, DevReady, DevReady };
        static CHAR16 log[65536];
        char line[400]; int n = 0, c;
        for (i = 0; i < MENU_DEVICES; i++) { v.DeviceState[i] = st[i]; for (k = 0; det[i][k]; k++) v.DeviceDetail[i][k] = (CHAR16)det[i][k]; }
        put(v.BatteryTemp, "31 \xb0""C"); put(v.BatteryFull, "3235 mAh (new: 4310 mAh)"); put(v.BatteryHealth, "75 %"); put(v.BatteryCycles, "412.3");
        if (getenv("RESET")) { v.BatteryReset = TRUE; put(v.BatteryFull, "Not known"); put(v.BatteryHealth, "-"); put(v.BatteryCycles, "-"); }
        for (i = 0; i < 300; i++) {
            c = i % 9;
            snprintf(line, sizeof line, c == 0 ? "\r\n---- step %d ----\r\n" : c == 4 ? "R390 Bluetooth: UART-D clock started, BT powered, HCI_Reset NO ANSWER (wake PH5=%d)\r\n" :
                     c == 6 ? "R424 DP_CFG_AND_START_HPD: alerts=0004 S1=%04x lastcmd=0 (0=complete 2=aborted 4=invalid 6=rejected 7=terminated) and a line that is so long that it has to go on in the next line of the screen, because it is wider than that\r\n" :
                     "R363 battery: %d%% 4051mV current=1240 mA (raw 0f80, + = charging) BM92T S1=8083\r\n", i);
            for (k = 0; line[k]; k++) log[n++] = (CHAR16)line[k];
        }
        v.Log = log; v.LogLength = (UINTN)n; v.LogProblems = getenv("PROBLEMS") != NULL;
        if (getenv("NOLOG")) v.LogLength = 0;
        MenuLogIndex(&v);
    }
    if (argc > 5) v.Status = L"\\bootloader\\update.bin not found on the SD.";
    MenuRender(canvas, NULL, &v);
    v.Focus = gMenuItems[step % gMenuItemCount].Action;
    if (argc > 4) v.Pressed = (UINTN)strtoul(argv[4], NULL, 0);
    MenuRender(canvas, NULL, &v);

    for (i = 0; i < (int)gMenuItemCount; i++) {
        MENU_RECT a = gMenuItems[i].Rect;
        if (a.X < 0 || a.Y < 0 || a.X + a.W > LW || a.Y + a.H > LH) { fprintf(stderr, "item %d off the screen\n", i); return 2; }
        for (k = 0; k < i; k++) {
            MENU_RECT b = gMenuItems[k].Rect;
            if (gMenuItems[i].Action == gMenuItems[k].Action ||
                (a.X + 1 < b.X + b.W && b.X + 1 < a.X + a.W && a.Y + 1 < b.Y + b.H && b.Y + 1 < a.Y + a.H)) {
                fprintf(stderr, "items %d and %d clash\n", k, i); return 2;
            }
        }
        if (MenuHitTest(a.X + a.W / 2, a.Y + a.H / 2) != gMenuItems[i].Action) { fprintf(stderr, "hit test %d\n", i); return 2; }
    }
    f = fopen(argv[1], "wb");
    if (f == NULL) return 1;
    fprintf(f, "P6\n%d %d\n255\n", LW, LH);
    for (i = 0; i < LW * LH; i++) {
        unsigned char px[3] = { (unsigned char)(canvas[i] >> 16), (unsigned char)(canvas[i] >> 8), (unsigned char)canvas[i] };
        fwrite(px, 1, 3, f);
    }
    fclose(f);
    return 0;
}
