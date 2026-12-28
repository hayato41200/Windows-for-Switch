/* PC preview of the start screen: builds Drivers/SwitchSplashDxe/SplashDraw.c
 * as is and writes raw 1280x720 RGB frames (30 per second) to a file.
 *   gcc -O2 -DHOST_PREVIEW -I Drivers/SwitchSplashDxe Tools/splash-assets/preview.c \
 *       Drivers/SwitchSplashDxe/SplashDraw.c -o preview
 *   ./preview frames.rgb <frame count>
 * The frames show what was flushed to the screen, not the canvas; a difference
 * between the two is an error (return code 3).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "SplashDraw.h"

static UINT32 canvas[SPLASH_W * SPLASH_H], screen[SPLASH_W * SPLASH_H];
static long flushed;

static void flush(const SPLASH_RECT *r)
{
    if (r->X < 0 || r->Y < 0 || r->X + r->W > SPLASH_W || r->Y + r->H > SPLASH_H) exit(2);
    for (INTN y = r->Y; y < r->Y + r->H; y++)
        memcpy(&screen[y * SPLASH_W + r->X], &canvas[y * SPLASH_W + r->X], r->W * 4);
    flushed += r->W * r->H;
}

int main(int argc, char **argv)
{
    static UINT8 rgb[SPLASH_W * SPLASH_H * 3];
    int count = argc > 2 ? atoi(argv[2]) : 200, n, i;
    long most = 0;
    FILE *f = fopen(argv[1], "wb");

    if (f == NULL) return 1;
    SplashStart(canvas);
    for (n = 0; n < count; n++) {
        flushed = 0;
        SplashFrame(canvas, (UINT32)(n * 100 / 3), (UINT32)(n * 1000 / count), flush);
        if (memcmp(canvas, screen, sizeof canvas) != 0) {
            fprintf(stderr, "frame %d: screen differs from the canvas\n", n);
            return 3;
        }
        if (flushed > most) most = flushed;
        for (i = 0; i < SPLASH_W * SPLASH_H; i++) {
            rgb[i * 3] = screen[i] >> 16; rgb[i * 3 + 1] = screen[i] >> 8; rgb[i * 3 + 2] = screen[i];
        }
        fwrite(rgb, 1, sizeof rgb, f);
    }
    fclose(f);
    fprintf(stderr, "most pixels in one frame: %ld, last frame: %ld\n", most, flushed);
    return 0;
}
