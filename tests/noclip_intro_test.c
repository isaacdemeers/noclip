/* SPDX-License-Identifier: GPL-3.0-only */
/* Exercise the actual LCD renderer and all eight keyboard scan phases. */
#define UI_PAGES_HARNESS_ONLY 1
#include "ui_pages_test.c"

static int level(unsigned key)
{
    int n = 0;
    uint8_t q = led_pos[14 + key];
    assert(q != 0xff && intro_bank);
    for (unsigned j = 0; j < 8; j++)
        n += (intro_masks[intro_bank-1][j][q>>3] >> (q&7)) & 1;
    return n;
}

int main(int argc, char **argv)
{
    outdir = argc > 1 ? argv[1] : "build";
    led_pos_init();
    int prev[27] = {0};
    for (int ms = 0; ms <= NC_END; ms++) {
        intro_keys(ms);
        for (int k = 0; k < 27; k++) {
            int v = level(k);
            assert(v == level(26-k));
            if (k && k <= 13) assert(v <= level(k-1));
            if (ms <= 1400) assert(v >= prev[k]);
            if (ms >= 1400 && ms <= 1900) assert(v == 8);
            if (ms > 1900) assert(v <= prev[k]);
            if (!ms || ms == NC_END) assert(!v);
            prev[k] = v;
        }
    }
    bank_resolve();
    panel = PANEL_DEFAULT;
    settings.palette = 0;
    palette_set(0);
    layers_init();
    host_tracks_init();
    for (unsigned i = 0; i < NPART; i++) {
        set_engine_of(&trk[i], TRK_DEF[i][0]);
        apply_preset_to(&trk[i], TRK_DEF[i][1]);
        trk[i].engine = trk[i].eng_req;
    }
    song.g[G_BPM] = 120;
    go_home();
    lights_lvl = LIGHTS_MID;
    lights_keys = KEYS_C;
    for (int ms = 0; ms <= NC_END; ms += 20) {
        char file[32];
        intro_keys(ms);
        if (ms >= 1900) ui_leds();
        if (ms < 2260) intro_draw(ms);
        else {
            home_fade = ms == NC_END ? 0 : 1 + (30 * intro_ease(ms-2260,140) >> 8);
            ui.force = 1;
            ui_draw();
        }
        if (ms == 1540 || ms == 1900) {
            unsigned left = 0, right = 0;
            for (int y = 144; y < 170; ++y)
                for (int x = 0; x < 60; ++x) {
                    left += screen[y*240+x] != 0;
                    right += screen[y*240+239-x] != 0;
                }
            assert(left && (ms == 1540 ? !right : right > 0));
        }
        if (ms == 1400 || ms == 1800) {
            unsigned word = 0, wave = 0;
            for (unsigned i = 0; i < 240*240; i++) {
                if (screen[i]) {
                    if (i/240 >= 144) wave++;
                    else word++;
                }
            }
            assert(word > 1000 && (ms == 1400 ? !wave : wave > 300));
        }
        if (argc > 1) {
            snprintf(file,sizeof file,"boot-%04d",ms);
            ppm(file);
            printf("%d",ms);
            for (int k = 0; k < 27; k++) {
                uint8_t q = led_pos[14+k];
                printf(" %d",level(k)*10 + ((fm1_led_bg[q>>3] >> (q&7)) & 1));
            }
            puts("");
        }
    }
    for (int mode = 0; mode < KEYS_N; mode++) {
        lights_keys = mode;
        ui_leds();
        for (int k = 0; k < 27; k++) {
            int pc = (53+k)%12, q = led_pos[14+k];
            int expected = mode == KEYS_C ? pc == 0 : mode == KEYS_ALL ? k != 1 && k != 25 :
                           mode == KEYS_WHITE ? (0xab5 >> pc) & 1 : 0;
            assert(((fm1_led_bg[q>>3] >> (q&7)) & 1) == expected);
        }
    }
    return 0;
}
