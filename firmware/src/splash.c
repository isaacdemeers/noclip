/* SPDX-License-Identifier: GPL-3.0-only */
#include "noclip_logo.h"
#include "fm1_intro.h"

enum { NC_W = 208, NC_H = 60, NC_ROWS = 80, NC_END = 2400 };
_Static_assert(NC_W * (NC_ROWS + NC_H) <= CV_MAX, "intro must fit in the LCD canvas");

/* Smoothstep, Q8. Use elapsed milliseconds so a slow LCD never delays the keys. */
static int intro_ease(int ms, int length)
{
    int x = clamp(ms, 0, length) * 256 / length;
    return (x * x * (768 - 2*x) + 32768) >> 16;
}

/* Transpose as we go. Two sliding windows give a separable blur, with
 * fractional outer taps to avoid visible jumps between integer radii. */
static void intro_blur(const uint8_t *src, uint8_t *dst, int w, int h, int radius)
{
    int r = radius >> 8, frac = radius & 255;
    int gain = (1 << 22) / (256 + 2 * radius);
    for (int y = 0; y < h; y++, src += w) {
        int sum = 0;
        for (int x = 0; x < r; x++) sum += src[x];
        for (int x = 0; x < w; x++) {
            if (x + r < w) sum += src[x+r];
            int outer = (x > r ? src[x-r-1] : 0) + (x+r+1 < w ? src[x+r+1] : 0);
            dst[x*h+y] = ((sum * 256 + outer * frac) * gain + (1 << 21)) >> 22;
            if (x >= r) sum -= src[x-r];
        }
    }
}

static void intro_draw(int ms)
{
    int focus = intro_ease(ms, 1400);
    int alpha = (26 + (230 * focus >> 8)) * (256 - intro_ease(ms-1900, 360)) >> 8;
    cv_begin(NC_W, NC_ROWS, C_BLACK);
    /* cv_begin waits for the previous DMA. The unused tail holds both passes. */
    uint8_t *a = (uint8_t *)(cv_px + NC_W * NC_ROWS), *b = a + NC_W * NC_H;
    memset(a, 0, NC_W * NC_H);
    int p = 0;
    for (unsigned i = 0; i < sizeof NC_WORD; i++) {
        int v = NC_WORD[i];
        for (int j = 0; j <= (v >> 4); j++, p++)
            a[(11 + p / 190) * NC_W + 9 + p % 190] = (v & 15) * 17;
    }
    int radius = 10 * (256 - focus);
    if (radius) {
        /* Repeated box blur softens the square corners of a single pass. */
        for (int pass = 0; pass < 2; pass++) {
            intro_blur(a,b,NC_W,NC_H,radius * 3 / 4);
            intro_blur(b,a,NC_H,NC_W,radius * 3 / 4);
        }
    }
    /* 104% to 100%, with subpixel sampling while the logo settles. */
    int scale = 4096 - ((256 - focus) * 158 >> 8);
    for (int y = 0; y < NC_H; y++) {
        int sy = (y - NC_H/2) * scale + (NC_H/2 << 12);
        int fy = (sy >> 4) & 255;
        for (int x = 0; x < NC_W; x++) {
            int sx = (x - NC_W/2) * scale + (NC_W/2 << 12);
            const uint8_t *s = a + (sy >> 12)*NC_W + (sx >> 12);
            int g = *s;
            if (scale != 4096) {
                int fx = (sx >> 4) & 255;
                int u = g * (256-fx) + s[1] * fx;
                int v = s[NC_W] * (256-fx) + s[NC_W+1] * fx;
                g = (u * (256-fy) + v * fy) >> 16;
            }
            g = g * alpha >> 8;
            cv_px[y*NC_W+x] = swap16(RGB(g,g,g));
        }
    }
    if (ms > 1400) {
        int edge = 104 * intro_ease(ms-1400, 340) >> 8;
        p = 0;
        for (unsigned i = 0; i < sizeof NC_WAVE; i++) {
            int v = NC_WAVE[i], ink = (v & 15) - 1;
            for (int j = 0; j <= (v >> 4); j++, p++) {
                if (ink < 0) continue;
                int x = p % 184, dist = x < 92 ? 91-x : x-92;
                int amount = alpha * clamp(edge-dist,0,12) * (1 + ink%3) / 36;
                uint32_t c = TE_COL[ink/3];
                cv_px[(54+p/184)*NC_W+12+x] = swap16(scale565(c, amount >> 3));
            }
        }
    }
    cv_blit(16,90);
}

static void intro_keys(int ms)
{
    static const uint8_t order[8] = {0,4,2,6,1,5,3,7};
    unsigned bank = intro_bank == 1;
    uint8_t (*m)[FM1_NCOL] = intro_masks[bank];
    memset(m, 0, sizeof intro_masks[0]);
    int fall = 256 - intro_ease(ms-1900, 490);
    for (int k = 0; k < 27; k++) {
        int pair = k < 14 ? k : 26-k;
        int rise = intro_ease(ms - pair*98, 126);
        int level = (rise*fall + 4096) >> 13;
        for (int j = 0; j < level; j++)
            led_put(m[order[j]], 14+k, 1);
    }
    intro_bank = bank + 1;
}
