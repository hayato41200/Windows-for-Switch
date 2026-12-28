/* PC preview of the start screen: builds Drivers/SwitchSplashDxe/SplashDraw.c
 * as is and writes raw 1280x720 RGB frames (30 per second) to a file.
 *   gcc -O2 -DHOST_PREVIEW -I Drivers/SwitchSplashDxe Tools/splash-assets/preview.c \
 *       Drivers/SwitchSplashDxe/SplashDraw.c -o preview
 *   ./preview frames.rgb <frame count>
 * Only the areas SplashAreaMoves() names are drawn again, as in the firmware.
 */
#include <stdio.h>
#include <stdlib.h>
#include "SplashDraw.h"

int main(int argc, char **argv)
{
    static UINT32 screen[SPLASH_W * SPLASH_H], buf[SPLASH_MAX_PIXELS];
    static UINT8 rgb[SPLASH_W * SPLASH_H * 3];
    int count = argc > 2 ? atoi(argv[2]) : 200, n, i;
    FILE *f = fopen(argv[1], "wb");

    if (f == NULL) return 1;
    for (n = 0; n < count; n++) {
        UINT32 t = (UINT32)(n * 100 / 3);
        for (int a = 0; a < SplashAreaCount; a++) {
            const SPLASH_RECT *r = &gSplashAreas[a];
            if (r->W * r->H > SPLASH_MAX_PIXELS || r->X + r->W > SPLASH_W || r->Y + r->H > SPLASH_H) return 2;
            if (!SplashAreaMoves(a, t)) continue;
            SplashRender(buf, a, t, (UINT32)(n * 1000 / count));
            for (INTN y = 0; y < r->H; y++)
                for (INTN x = 0; x < r->W; x++)
                    screen[(r->Y + y) * SPLASH_W + r->X + x] = buf[y * r->W + x];
        }
        for (i = 0; i < SPLASH_W * SPLASH_H; i++) {
            rgb[i * 3] = screen[i] >> 16; rgb[i * 3 + 1] = screen[i] >> 8; rgb[i * 3 + 2] = screen[i];
        }
        fwrite(rgb, 1, sizeof rgb, f);
    }
    fclose(f);
    return 0;
}
