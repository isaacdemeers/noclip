/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments */
/* Small-canvas renderer (no full framebuffer). Draw text/lines into
 * an off-screen strip, then blit it in one DMA transfer. Pixels are stored
 * byte-swapped (the panel takes RGB565 big-endian). */
/* UI_SMALL: the screens', the editor's and the projects' functions (ui*.c, icons.c, editor*.c, project.c, upreset.c,
 * console.c; never the audio path) are compiled for size (clang minsize, as -Oz), as SLOOP 2.7 does. Clipper 1.2: SLOOP
 * 2.8.3's fixes made the FM-1 image overflow the flash (XIP) by 4.4 KB; this gives it back with nothing taken out. */
#ifndef UI_SMALL
#if defined(__clang__)
#define UI_SMALL __attribute__((minsize))
#else
#define UI_SMALL
#endif
#endif
typedef struct {               /* proportional, see tools/gen_font.py */
    uint8_t h;
    uint8_t pad;               /* bitmap starts this many pixels left of the pen */
    uint8_t first, last;
    uint8_t sh;                /* 1: the bitmaps are another font's, drawn at 2x (L = S at 2x, no copy) */
    const uint8_t *adv;        /* advance per glyph */
    const uint8_t *bw;         /* bitmap width per glyph (starts FONT_PAD left of the pen) */
    const uint16_t *off;       /* byte offset of each glyph */
    const uint8_t *data;
    uint8_t bits;              /* 1 = 1 bit a pixel (a pixel font: glyph rows one after the other, high
                                * bit first, each glyph from a whole byte); 0 = 2 pixels a byte, alpha 0..15 */
} felucca_font_t;
#include "felucca_font.h"

#define CV_MAX (240u * 124u)      /* the graph strip is 240 x 124 */
static uint16_t cv_px[CV_MAX] __attribute__((section(".pool")));
static uint32_t cv_w, cv_h;
static int32_t cv_oy;            /* y offset for graph drawing */

#define RGB(r, g, b) ((uint16_t)((((r) >> 3) << 11) | (((g) >> 2) << 5) | ((b) >> 3)))
/* NOCLIP screen palette, converted to LCD RGB565. */
#define C_BLACK 0x0000u
#define ACCENT(r,g,b,n) RGB((r)*(n)/3, (g)*(n)/3, (b)*(n)/3)
#define SEAGRASS(n) ACCENT(0, 248, 156, n)
#define APRICOT(n)  ACCENT(255, 196, 16, n)
#define CORAL(n)    ACCENT(255, 56, 48, n)
#define CYAN(n)     ACCENT(0, 212, 255, n)
#define TE_SHADES(n) { SEAGRASS(n), APRICOT(n), CORAL(n), CYAN(n) }
static const uint16_t TE_COL[4] = TE_SHADES(3);
#define C_WHITE 0xFFFFu              /* accent only: what is being touched / where we are */
/* Keep type and chrome neutral. Only standalone graphics follow ACCENT. */
#define C_LINE RGB(40,40,40)
#define C_DIM RGB(80,80,80)
#define C_GRAY RGB(130,130,130)
#define C_AMB RGB(186,186,186)
#define C_HI RGB(226,226,226)
static const char *const MENU_COLORS[] = {"GREEN", "GOLD", "CORAL", "CYAN", "LILAC", "PINK", "WHITE"};
static const uint16_t ACCENTS[] = {
    SEAGRASS(3), APRICOT(3), CORAL(3), CYAN(3), RGB(172, 124, 255), RGB(255, 88, 176), C_WHITE
};
_Static_assert(sizeof MENU_COLORS / sizeof MENU_COLORS[0] == sizeof ACCENTS / sizeof ACCENTS[0], "accent labels");
#define NPALETTES (sizeof ACCENTS / sizeof ACCENTS[0])
static uint8_t accent_index;
#define C_ACCENT ACCENTS[accent_index]
#define C_ACCENT_DIM scale565(C_ACCENT, 11)
static void palette_set(uint32_t i)
{
    accent_index = i < NPALETTES ? i : 0;
}

static inline uint16_t swap16(uint32_t c) { return (uint16_t)(((c >> 8) & 0xFFu) | ((c & 0xFFu) << 8)); }

static void cv_begin(uint32_t w, uint32_t h, uint16_t bg)
{
    uint32_t i, n;
    if (w * h > CV_MAX)
        h = CV_MAX / w;
    lcd_sync();                     /* the last blit may still read cv_px */
    cv_w = w;
    cv_h = h;
    n = w * h;
    for (i = 0; i < n; i++)
        cv_px[i] = swap16(bg);
}

/* Composite Shift before DMA, including on alternate screens. A second
 * transfer after the header would expose the battery underneath each time. */
static uint8_t cv_shift;
static uint8_t home_fade; /* 1..31 during the first HOME frames, zero otherwise */
static uint16_t scale565(uint16_t c, unsigned level)
{
    return (uint16_t)((((c & 0xf81fu) * level >> 5) & 0xf81fu) |
                      (((c & 0x07e0u) * level >> 5) & 0x07e0u));
}
static void cv_blit(uint32_t x, uint32_t y)
{
    if (cv_shift && !x && !y && cv_w == 240 && cv_h >= 16) {
        static const uint16_t arrow[12] = {
            0x020, 0x070, 0x0F8, 0x1FC, 0x3FE, 0x7FF,
            0x0F8, 0x0F8, 0x0F8, 0, 0x0F8, 0
        };
        uint32_t row, col;
        for (row = 0; row < 12; row++)
            for (col = 0; col < 19; col++)
                cv_px[(row + 3) * 240 + 217 + col] =
                    (arrow[row] << 4) & (1u << col) ? swap16(C_ACCENT) : swap16(C_BLACK);
    }
    if (home_fade)
        for (unsigned i = 0; i < cv_w*cv_h; i++)
            cv_px[i] = swap16(scale565(swap16(cv_px[i]), home_fade));
    lcd_blit(x, y, cv_w, cv_h, cv_px);
}

/* canvas rows r0 .. cv_h-1 only, to screen row y + r0 */
static void cv_blit_from(uint32_t x, uint32_t y, uint32_t r0)
{
    if (r0 < cv_h)
        lcd_blit(x, y + r0, cv_w, cv_h - r0, cv_px + r0 * cv_w);
}

static inline void cv_pset(int32_t x, int32_t y, uint16_t c)
{
    y += cv_oy;
    if ((uint32_t)x < cv_w && (uint32_t)y < cv_h)
        cv_px[(uint32_t)y * cv_w + (uint32_t)x] = swap16(c);
}

static void cv_rect(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t c)
{
    int32_t x1 = x + w, y1 = y + h + cv_oy, i;
    uint16_t sc = swap16(c);
    y += cv_oy;                             /* clipped once, then filled row by row */
    if (x < 0)
        x = 0;
    if (y < 0)
        y = 0;
    if (x1 > (int32_t)cv_w)
        x1 = (int32_t)cv_w;
    if (y1 > (int32_t)cv_h)
        y1 = (int32_t)cv_h;
    for (; y < y1; y++)
        for (i = x; i < x1; i++)
            cv_px[(uint32_t)y * cv_w + (uint32_t)i] = sc;
}

/* Zero hides the bar. 1..128 represent the filtered physical position, including mute. */
static uint32_t master_bar;
static uint16_t mix565(uint16_t a, uint16_t b, int32_t k)              /* a -> b, k 0..256 */
{
    int32_t r = (a >> 11) + ((((b >> 11) - (a >> 11)) * k) >> 8);
    int32_t g = ((a >> 5) & 63) + (((((b >> 5) & 63) - ((a >> 5) & 63)) * k) >> 8);
    int32_t bl = (a & 31) + ((((b & 31) - (a & 31)) * k) >> 8);
    return (uint16_t)(r << 11 | g << 5 | bl);
}

/* Fractional pixel coverage keeps a short bar responsive to small changes. */
UI_SMALL static void draw_level_bar(int x, int length, int width_q8, uint16_t color)
{
    int width = width_q8 >> 8, fraction = width_q8 & 255;
    uint16_t track = RGB(118, 118, 126);
    uint16_t edge = mix565(track, color, fraction);
    for (int row = 0; row < 3; row++) {
        int inset = row != 1;
        cv_rect(x + inset, 8 + row, length - 2 * inset, 1, track);
        if (width > 2 * inset)
            cv_rect(x + inset, 8 + row, width - 2 * inset, 1, color);
        if (fraction && width >= 2 * inset)
            cv_pset(x + width - inset, 8 + row, edge);
    }
}

UI_SMALL static void draw_master_bar(void)
{
    draw_level_bar(80, 80, (((master_bar - 1) * 80 + 63) / 127) * 256, C_HI);
}

static void cv_line(int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint16_t c)
{
    int32_t dx = x1 > x0 ? x1 - x0 : x0 - x1, sx = x0 < x1 ? 1 : -1;
    int32_t dy = y1 > y0 ? y0 - y1 : y1 - y0, sy = y0 < y1 ? 1 : -1;
    int32_t err = dx + dy, guard = 2000;
    while (guard--) {                       /* bounded: a line is never longer than 480 px */
        int32_t e2 = 2 * err;               /* both tests use the same error value */
        cv_pset(x0, y0, c);
        if (x0 == x1 && y0 == y1)
            break;
        if (e2 >= dy) {
            err += dy;
            x0 += sx;
        }
        if (e2 <= dx) {
            err += dx;
            y0 += sy;
        }
    }
}

/* glyph index of a character: lower case folds to upper case when the font
 * has none, anything missing (and C1 controls) draws as '?' */
static uint32_t glyph(const felucca_font_t *f, uint32_t ch)
{
    if (ch >= 'a' && ch <= 'z' && f->last < 'a')
        ch -= 32u;
    if (ch < f->first || ch > f->last || (ch >= 127u && ch < 160u))
        ch = '?';
    return ch - f->first;
}

/* text, alpha-blended onto black with colour c; returns the end x */
static int32_t cv_text_rows(int32_t x, int32_t y, const felucca_font_t *f, const char *s, uint16_t c, uint32_t first, uint32_t last)
{
    uint16_t ramp[16];
    uint32_t r = c >> 11, g = (c >> 5) & 63u, b = c & 31u, a;
    for (a = 0; a < 16u; a++)
        ramp[a] = (uint16_t)(((r * a / 15u) << 11) | ((g * a / 15u) << 5) | (b * a / 15u));
    for (; *s; s++) {
        uint32_t gi = glyph(f, (uint8_t)*s), gx, gy, w, bpr;
        const uint8_t *gd;
        w = f->bw[gi];
        gd = f->data + f->off[gi];
        if (f->bits == 1u) {                           /* on / off pixels: full colour where a bit is set */
            uint32_t sw = w >> f->sh;
            for (gy = first; gy < last; gy++)
                for (gx = 0; gx < w; gx++) {
                    uint32_t i = (gy >> f->sh) * sw + (gx >> f->sh);
                    if ((gd[i >> 3] >> (7u - (i & 7u))) & 1u)
                        cv_pset(x - f->pad + (int32_t)gx, y + (int32_t)gy, ramp[15]);
                }
            x += f->adv[gi];
            continue;
        }
        bpr = ((w >> f->sh) + 1u) / 2u;
        for (gy = first; gy < last; gy++)
            for (gx = 0; gx < w; gx++) {
                uint32_t sx = gx >> f->sh, v = gd[(gy >> f->sh) * bpr + sx / 2u];
                v = (sx & 1u) ? (v & 15u) : (v >> 4);
                if (v)
                    cv_pset(x - f->pad + (int32_t)gx, y + (int32_t)gy, ramp[v]);
            }
        x += f->adv[gi];
    }
    return x;
}

static int32_t cv_text(int32_t x, int32_t y, const felucca_font_t *f, const char *s, uint16_t c)
{
    return cv_text_rows(x, y, f, s, c, 0, f->h);
}

static int32_t text_w(const felucca_font_t *f, const char *s)
{
    int32_t w = 0;
    for (; *s; s++)
        w += f->adv[glyph(f, (uint8_t)*s)];
    return w;
}

/* one-shot: text in a box, cleared to black, blitted */
static void draw_text_box(uint32_t x, uint32_t y, uint32_t w, const felucca_font_t *f, const char *s,
                          uint16_t c, int align)
{
    int32_t tw = text_w(f, s), tx = 0;
    cv_begin(w, f->h, C_BLACK);
    if (align == 1)
        tx = ((int32_t)w - tw) / 2;
    else if (align == 2)
        tx = (int32_t)w - tw;
    cv_text(tx, 0, f, s, c);
    cv_blit(x, y);
    lcd_sync();                     /* one-shots (boot, crash, UBOOT, update) finish here */
}
