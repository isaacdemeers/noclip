/* SPDX-License-Identifier: GPL-3.0-only */
/* Clipper on the FM-1 (its 7 encoders: SELECT, ALGORITHM, PRESETS, KNOB 1..4, through panel.enc): every page, every
 * knob turned alone changes one value at most (sloop-pro #6, the same code here: on REC READY, KNOB 3 START also moved
 * the page's KNOB 3, KNOB 2 LENGTH the page's KNOB 2; the Clipper Pro version: the SMK-37's knobs). A turn is a detent at the read and one the scan ISR counts
 * right after it (as on the device, where the scan runs while a UI pass does: tests/ui_pages_test.c enc_late); the page,
 * HOME, the REC READY screen over each page, the synth and the drum track. What a turn changed: the global and track
 * parameters, the steps, the REC screen's MODE / LENGTH / START / QUANT, the track, the page.
 *   cc -O2 -w -DCLIPPER_SYNTH=1 -Ibuild/gen -Ifirmware/src -Ifirmware/hal tests/knob_walk_test.c -lm */
#define UI_PAGES_HARNESS_ONLY 1
#include "ui_pages_test.c"

typedef struct {
    int16_t g[G_COUNT], p[NTRK][P_COUNT];
    step_t step[NTRK][NSTEP];
    uint8_t eng[NTRK], preset[NTRK];
    int32_t x[12];
} snap_t;
static snap_t s0, s1;
static void snap(snap_t *s)
{
    uint32_t k;
    memcpy(s->g, song.g, sizeof s->g);
    for (k = 0; k < NTRK; k++) {
        memcpy(s->p[k], trk[k].p, sizeof s->p[k]);
        memcpy(s->step[k], trk[k].step, sizeof s->step[k]);
        s->eng[k] = trk[k].eng_req, s->preset[k] = trk[k].preset;
    }
    s->x[0] = rec_tempo, s->x[1] = rec_count, s->x[2] = rec_quant_off, s->x[3] = song.sel, s->x[4] = ui.page;
    s->x[5] = ui.home, s->x[6] = ui.step_page, s->x[7] = ui.cursor, s->x[8] = drum_page, s->x[9] = drum_cursor;
    s->x[10] = rec_wait, s->x[11] = ui.zoom;
}
/* the values a turn changed (a new sound, PRESETS: one), their names into what */
static uint32_t changed(char *what, size_t n)
{
    static const char *const XN[12] = {"MODE", "START", "QUANT", "track", "page", "home", "step page", "cursor",
                                       "drum page", "drum cursor", "rec arm", "zoom"};
    uint32_t c = 0, k, i;
    what[0] = 0;
#define NOTE(...) do { size_t l = strlen(what); c++; if (l + 24u < n) snprintf(what + l, n - l, __VA_ARGS__); } while (0)
    for (i = 0; i < G_COUNT; i++)
        if (s0.g[i] != s1.g[i])
            NOTE(" g%u", i);
    for (k = 0; k < NTRK; k++) {
        if (s0.eng[k] != s1.eng[k] || s0.preset[k] != s1.preset[k]) {
            NOTE(" t%u sound", k);
            continue;
        }
        for (i = 0; i < P_COUNT; i++)
            if (s0.p[k][i] != s1.p[k][i])
                NOTE(" t%u p%u%s", k, i, i == P_SLEN ? "(LEN)" : "");
        for (i = 0; i < NSTEP; i++)
            if (memcmp(&s0.step[k][i], &s1.step[k][i], sizeof s0.step[k][i])) {
                NOTE(" t%u steps", k);            /* (the pattern: one value; a note's LEN is its TIE steps) */
                break;
            }
    }
    for (i = 0; i < 12u; i++)
        if (s0.x[i] != s1.x[i] && !(i >= 4u && i <= 9u && s0.x[3] != s1.x[3]))
            NOTE(" %s", XN[i]);                   /* (ALGORITHM: the new track's page, ui.c page_fix, is the same move) */
#undef NOTE
    return c;
}
static uint32_t enc_of(uint32_t role)             /* the FM-1: the encoder of a role (EN_SELECT .. EN_K4) */
{
    return panel.enc[role] % 7u;
}
static int led_on(unsigned id)
{
    uint8_t q = led_pos[id];
    return q != 0xff && (fm1_led[q >> 3] & (1u << (q & 7)));
}
static uint32_t bad;
/* knob K(kn + 1) one detent (and a late one), on the screen as it is now; where: what is up */
static void turn(uint32_t kn, int32_t d, const char *where)
{
    char what[256];
    uint32_t e = enc_of(kn), c, i;
    for (i = 0; i < 7u; i++)
        encs[i] = enc_late[i] = 0;
    ui.hot_t = 0, ui.bpm_t = 0, ui.msg_t = 0, ui.arm = 0;
    frame();                                      /* (what the last turn left settles: GLO > MIDI's channels, ui.c
                                                   * midi_chan_fix, a frame later) */
    snap(&s0);
    encs[e] = d, enc_late[e] = d;
    frame();
    frame();                                      /* (a detent left for the next pass: read there) */
    snap(&s1);
    /* RAND and BACK each change one patch. Check all non-sound values
     * independently, including tempo and page, even on this action page. */
    unsigned patch = 0;
    if (!s0.x[5] && !s0.x[10] && (kn == EN_K3 || kn == EN_K4) &&
        PAGES[s0.x[4]].scope == SC_SYN && PAGES[s0.x[4]].id[2] == X_RNDGO) {
        for (i = 0; i < P_COUNT; i++)
            if (syn_sound_param(i) && s0.p[0][i] != s1.p[0][i]) {
                patch = 1;
                s0.p[0][i] = s1.p[0][i];
            }
    }
    /* K4 moves a step and follows it. Count the cursor as part of the
     * move only when the exact original chord arrived at that position. */
    if (!s0.x[5] && !s0.x[10] && kn == EN_K4 && PAGES[s0.x[4]].scope == SC_STEP &&
        s0.x[7] != s1.x[7] && s0.x[3] == s1.x[3]) {
        unsigned track = s0.x[3], from = s0.x[7], to = s1.x[7];
        int delta = (int)to - (int)from;
        if ((delta == d || delta == 2*d) && step_on(&s0.step[track][from]) &&
            !step_on(&s1.step[track][from]) &&
            !memcmp(&s0.step[track][from], &s1.step[track][to], sizeof(step_t)))
            s0.x[7] = to;
    }
    c = changed(what, sizeof what) + patch;
    if (c > 1u || (kn == EN_SELECT && c && (s0.x[5] || s0.x[4] == s1.x[4]))) {
        bad++;
        if (bad <= 60u)
            printf("knob_walk: %-26s %-9s %+d changed %u values:%s\n", where, E_NAME[kn % NE], d, c, what);
    }
}

static void check_master(const char *where)
{
    master_changed(64);
    ui_draw();
    if (screen[9*240+110] != swap16(C_HI) || screen[7*240+120] != swap16(C_BLACK) || screen[9*240+150] != swap16(TE_G3))
        check(0, where);
    fm1_ms += 1000;
    ui_draw();
    if (master_bar || (screen[9*240+110] == swap16(C_HI) && screen[9*240+150] == swap16(TE_G3)))
        check(0, where);
}

int main(int argc, char **argv)
{
    uint32_t i, pg, kn, t, rec;
    static track_t keep[NTRK];
    outdir = argc > 1 ? argv[1] : "build/host";
    panel = PANEL_DEFAULT;                        /* (the FM-1's: SELECT 0, ALGORITHM 1, PRESETS 6, KNOB 1..4 2..5) */
    bank_resolve();
    layers_init();
    settings.palette = 0;
    palette_set(0);
    check(battery_percent(0, 0) == -1 && battery_percent(490, 0) == 0 &&
          battery_percent(531, 0) == 25 && battery_percent(561, 0) == 50 &&
          battery_percent(591, 0) == 75, "battery estimate and missing sample");
    check(battery_percent(621, 0) == 99 && battery_percent(620, 29000) == 99 &&
          battery_percent(625, 30000) == 99 && battery_percent(625, 59999) == 99 &&
          battery_percent(625, 60000) == 100 && battery_percent(619, 61000) == 100 &&
          battery_percent(617, 62000) < 100, "battery full delay and hysteresis");
    int continuous = 1;
    uint16_t previous[19] = {0};
    for (int pct = 0; pct <= 100; ++pct) {
        cv_begin(240, H_HEAD, C_BLACK);
        draw_level_bar(217, 19, pct * 19 * 256 / 100, C_WHITE);
        uint16_t *bar = cv_px + 9 * 240 + 217;
        if (pct && !memcmp(previous, bar, sizeof previous)) continuous = 0;
        memcpy(previous, bar, sizeof previous);
        for (int j = 0; j < 19; ++j) {
            uint16_t pixel = bar[j];
            if ((j + 1) * 100 <= pct * 19 && pixel != swap16(C_WHITE)) continuous = 0;
            if (j * 100 >= pct * 19 && pixel != swap16(TE_G3)) continuous = 0;
        }
    }
    check(continuous, "continuous battery fill from 0 to 100 percent");
    host_tracks_init();
    for (i = 0; i < NPART; i++) { set_engine_of(&trk[i], TRK_DEF[i][0]); apply_preset_to(&trk[i], TRK_DEF[i][1]); trk[i].engine = trk[i].eng_req; }
    TDRUM->p[P_E0] = DRUM_DEFAULT_KIT;
    for (t = 0; t < NTRK; t++)                    /* a pattern on every track: the REC screen's LENGTH and START */
        for (i = 0; i < 16u; i += 4u) {
            if (t == TRK_DRUM) {
                dstep_set(&trk[t].dstep[i], 0, LV_NORM, 0);
            } else {
                trk[t].step[i].time = ST_NOTE; trk[t].step[i].n = 1; trk[t].step[i].note[0] = (uint8_t)(48 + i);
            }
        }
    memcpy(keep, trk, sizeof keep);
    go_home(); ui.force = 1; frame();
    {
        ppm("noclip-home");
        static uint16_t baseline[(Y_GRAPH + 54) * 240];
        memcpy(baseline, screen, sizeof baseline);
        for (i = 0; i < NPALETTES; ++i) {
            palette_set(i);
            ui.force = 1;
            ui_draw();
            check(!memcmp(baseline, screen, sizeof baseline), "accent leaves HOME type and knobs unchanged");
            check(screen[(Y_GRAPH + 90)*240 + 120] == swap16(ACCENTS[i]) &&
                  screen[(Y_FOOT + 2)*240 + 6] == swap16(ACCENTS[i]), "scope and steps use selected accent");
        }
        palette_set(0);
        uint32_t saved_ms = fm1_ms;
        fm1_ms = 600;
        usb.config = 1;
        song.batt_raw = 561;
        ui.force = 1;
        draw_head();
        int dot = 1;
        for (int y = 6; y <= 12; ++y)
            for (int x = 208; x <= 214; ++x)
                dot &= (screen[y*240+x] != 0) == (abs(x-211) + abs(y-9) <= 1);
        check(dot, "charge dot spans exactly three pixels like the bar");
        usb.config = 0;
        song.batt_raw = 0;
        fm1_ms = saved_ms;
        ui.force = 1;
        check_master("HOME");
        press(B_HOME); frames(48); release(B_HOME); frame();
        check(ui.menu == 1 && str_eq(page_number,"1/7"), "hold HOME opens SCREEN");
        check_master("settings");
        uint32_t original_zoom = settings.zoom;
        int octave = song.octave;
        tap(B_OCTUP); tap(B_OCTDN);
        check(ui.menu == 1 && !ui.menu_sel && song.octave == octave && settings.zoom == original_zoom,
              "octave keys do not navigate or edit settings");
        for (i = 0; i < NPALETTES; i++) { encs[enc_of(EN_K1)] = 1; frame(); }
        check(settings.palette == 6 && C_ACCENT == C_WHITE, "ACCENT stops at WHITE");
        for (i = 0; i < NPALETTES; i++) { encs[enc_of(EN_K1)] = -1; frame(); }
        check(!settings.palette, "COLOR stops at GREEN");
        fm1_in.shift = 1; encs[enc_of(EN_K1)] = -1; frame(); fm1_in.shift = 0;
        check(settings.palette == 0, "ACCENT resets to GREEN");
        encs[enc_of(EN_K2)] = 1; frame();
        check(settings.zoom && ui.hot_col == 1 && ui.hot_t, "settings follow the column knobs");
        encs[enc_of(EN_K2)] = original_zoom ? 1 : -1; frame(); frames(62);
        for (int section = 0; section < MS_COUNT; section++) {
            if (section) { encs[enc_of(EN_SELECT)] = 1; frame(); }
            char name[32], number[] = "1/7";
            number[0] += section;
            check(mi_sec(ui.menu_sel) == section && str_eq(page_number, number), MS_NAME[section]);
            snprintf(name,sizeof name,"ux5-%d",section); ppm(name);
        }
        encs[enc_of(EN_SELECT)] = -1; frame();
        check(mi_sec(ui.menu_sel) == MS_SYSTEM, "DISPLAY follows SYS");
        if (getenv("NOCLIP_GO_PREVIEW")) {
            for (int n = 0; n < 96; n++) {
                char path[32];
                if (n == 65) encs[enc_of(EN_K2)] = 1;
                if (n == 82) encs[enc_of(EN_K2)] = -1;
                frame();
                snprintf(path, sizeof path, "ux5-go-%02d", n);
                ppm(path);
            }
        }
        encs[enc_of(EN_K2)] = 1; frame();
        check(ui.arm && ui.menu == 1 && screen[(Y_GRAPH+13)*240+65] == swap16(C_WHITE),
              "CAL flashes on first turn and waits for confirmation");
        encs[enc_of(EN_K2)] = -1; frame();
        check(!ui.arm, "reverse cancels CAL");
        encs[enc_of(EN_K3)] = 1; frame();
        check(ui.menu == 2, "K3 opens ABOUT");
        check_master("ABOUT");
        tap(B_OCTDN); check(ui.menu == 2, "OCT- leaves ABOUT alone");
        encs[enc_of(EN_SELECT)] = -1; frame();
        check(ui.menu == 1 && ui.menu_sel == MI_ABOUT, "SELECT returns from ABOUT");
        /* Walk back, balancing SELECT's four net detents for the CC tests below. */
        for (int j = 0; j < 4; j++) { encs[enc_of(EN_SELECT)] = -1; frame(); }
        check(mi_sec(ui.menu_sel) == MS_LIGHTS, "SELECT walks settings backwards");
        tap(B_HOME); frame();
        check(!ui.menu && ui.home, "tap HOME closes system menu");
        press(B_HOME); frames(48); release(B_HOME); frame();
        ui.menu_sel = MI_ABOUT; ui.force = 1;
        encs[enc_of(EN_K3)] = 1; frame(); tap(B_HOME); frame();
        check(!ui.menu && ui.home, "tap HOME closes ABOUT");
        check(!counter_off, "rolling numbers default ON");
        open_family(FAM_GLO);
        for (i = 0; i < NPAGES; i++)
            if (PAGES[i].fam == FAM_GLO && str_eq(PAGES[i].title, "DISPLAY")) break;
        check(i == NPAGES, "DISPLAY removed from GLO");
        shortcut_open(page_first(FAM_SAVE) + 2); frame();
        check(cur_page()->fam == FAM_SAVE && shortcut_target() == page_first(FAM_SAVE)+2, "SAVE shortcut keeps old ID");
        shortcut_open(page_first(FAM_SAVE) + 1); frame();
        check(ui.menu && mi_sec(ui.menu_sel) == MS_DISPLAY, "old DISPLAY shortcut opens HOME settings");
        encs[enc_of(EN_K1)] = -1; frame();
        check(counter_off, "ROLL OFF");
        check(screen[(Y_GRAPH + 25)*240 + 5] == swap16(TE_COL[0]), "selector eases from ON toward OFF");
        frames(10);
        check(screen[(Y_GRAPH + 9)*240 + 5] == swap16(TE_COL[0]) &&
              screen[(Y_GRAPH + 7)*240 + 1] == swap16(C_BLACK), "rounded OFF selector settles");
        ppm("display-off");
        encs[enc_of(EN_K2)] = -2; frame();
        check(!ease_speed && ease_pixel(0,100) == 100, "EASE OFF snaps");
        encs[enc_of(EN_K2)] = 1; frame();
        check(ease_pixel(0,100) == 20, "EASE SLOW");
        encs[enc_of(EN_K2)] = 2; frame();
        check(ease_pixel(0,100) == 80, "EASE FAST");
        fm1_in.shift = 1; encs[enc_of(EN_K2)] = -1; frame();
        check(ease_speed == 2, "EASE reset to NORM");
        fm1_in.reserved_notes = 8; frames(47);
        check(shortcuts[0] == SCUT_MENU + MI_EASE && settings_later, "hold saves DISPLAY");
        fm1_in.reserved_notes = 0; frame();
        menu_close(); frame();
        fm1_in.reserved_notes = 8; frames(3);
        fm1_in.shift = 0; fm1_in.reserved_notes = 0; frame();
        check(ui.menu && mi_sec(ui.menu_sel) == MS_DISPLAY, "tap recalls DISPLAY after Shift release");
        menu_close(); frame();
        monitor_open = 1; fm1_in.shift = 2; fm1_in.reserved_notes = 8; frames(48);
        check(monitor_open && shortcuts[0] == SCUT_MIX, "hold overwrites without recall");
        fm1_in.reserved_notes = 0; frame();
        monitor_open = 0; frame();
        fm1_in.reserved_notes = 8; frame(); fm1_in.reserved_notes = 0; frame();
        check(monitor_open, "shortcut recalls mixer");
        monitor_open = 0; fm1_in.shift = 0; frame();
        uint8_t saved_rate = usb_rate, saved_send = midi_cc_out;
        int restored = 1;
        for (int off = 0; off <= 1; off++)
            for (int rate = 0; rate < 3; rate++)
                for (int send = 0; send <= SEND_OFF; send++) {
                    counter_off = off; usb_rate = rate; midi_cc_out = send;
                    uint8_t packed = panel_rate_flags();
                    counter_off = !off; usb_rate = 0; midi_cc_out = SEND_OFF;
                    panel_rate_restore(packed, send == SEND_CC ? 64 : 0);
                    restored &= counter_off == off && usb_rate == rate && midi_cc_out == send;
                }
        check(restored, "display preference survives settings round trip with all USB and MIDI modes");
        usb_rate = saved_rate; midi_cc_out = saved_send;
        counter_t demo = {0};
        counter_update(&demo, 1, "10", 0);
        ui.frame++;
        counter_update(&demo, 1, "11", 52);
        check(!demo.phase && demo.gauge > 0 && demo.gauge < 52, "ROLL OFF keeps gauge easing");
        shortcut_open(SCUT_MENU + MI_ROLL); frame();
        encs[enc_of(EN_K1)] = 1; frame();
        check(!counter_off, "ROLL ON restores rolling numbers");
        tap(B_HOME); frame();
        int16_t *macro;
        const param_desc_t *md = home_param(0, &macro);
        int original = *macro;
        *macro = md->min; frames(12);
        *macro = md->max; frame();
        check(columns[0].gauge > 0 && columns[0].gauge < 52 && *macro == md->max,
              "header gauge eases independently of sound");
        frames(12);
        check(columns[0].gauge == 52 && !columns[0].phase, "header animation settles");
        fm1_in.shift = 2;
        encs[enc_of(EN_K1)] = -1; frame();
        check(*macro == md->def && led_on(FM1_SHIFT_LEFT_ID), "left Shift resets HOME knob");
        fm1_in.shift = 0;
        *macro = original; frame();
        for (i = 0; i < NPAGES; i++) if (str_eq(PAGES[i].title,"MOD SEQ")) {
            ui.page = i; ui.home = 0; page_entered(); frame();
            int16_t *value;
            const param_desc_t *d = page_desc(cur_page(), 2, &value);
            check(slider_ratio(d,d->min)==0 && slider_ratio(d,0)==500 && slider_ratio(d,d->max)==1000,
                  "asymmetric bipolar range has exact endpoints and zero");
            int old = TSEL->ms[0][0];
            TSEL->ms[0][0] = -4; frames(18);
            int px = Y_GAUGE * 240 + 124;
            check(columns[2].gauge == 13 && screen[px+18] == swap16(TE_DIM[2]) &&
                  screen[px+26] == swap16(TE_G4) && screen[px+31] == swap16(C_BLACK), "negative header fills left of zero");
            ppm("ux6-negative");
            TSEL->ms[0][0] = 4; frames(18);
            check(columns[2].gauge > 26 && screen[px+18] == swap16(C_BLACK) &&
                  screen[px+31] == swap16(TE_DIM[2]), "positive header fills right of zero");
            TSEL->ms[0][0] = 0; frames(18);
            check(columns[2].gauge == 26, "header settles at exact zero");
            TSEL->ms[0][0] = old;
        }
        go_home(); frame();
        open_family(FAM_GLO);
        page_walk(-(int32_t)NPAGES);
        for (i = 0; i < NELEM(PAGES) && !str_eq(cur_page()->title, "MASTER"); i++)
            page_walk(1);
        frame();
        check(str_eq(cur_page()->title, "MASTER"), "GLO MASTER page");
        song.g[G_FILT] = 0;
        encs[enc_of(EN_K2)] = 32; frame(); frames(12);
        check(song.g[G_FILT] == -32 && str_eq(ui.big_l[1], "LP") && str_eq(ui.big_l[2], "HP"), "MASTER K2 low pass");
        encs[enc_of(EN_K3)] = -20; frame(); frames(12);
        check(song.g[G_FILT] == -32 && extra_hp[FILTER_BUS] == 20, "MASTER combines LP and HP");
        ppm("noclip-master");
        encs[enc_of(EN_K3)] = -20; frame(); frames(12);
        check(song.g[G_FILT] == -23 && extra_hp[FILTER_BUS] == 40, "HP pushes LP down");
        encs[enc_of(EN_K2)] = 10; frame(); frames(12);
        check(song.g[G_FILT] == -33 && extra_hp[FILTER_BUS] == 30, "LP pushes HP up");
        fm1_in.shift = 1; encs[enc_of(EN_K2)] = 1; frame();
        check(song.g[G_FILT] == 30, "LP reset leaves HP active");
        fm1_in.shift = 1; encs[enc_of(EN_K3)] = 1; frame(); fm1_in.shift = 0; frames(12);
        check(song.g[G_FILT] == 0, "Shift resets master filter to bypass");
        check(screen[(Y_GRAPH + 20) * 240 + 30] == swap16(TE_G2) &&
              screen[(Y_GRAPH + 116) * 240 + 90] == swap16(TE_MID[1]), "MASTER uses standard DUST and LP");
        go_home(); frame();
        for (i = 0; i < NPAGES; i++) if (str_eq(PAGES[i].title,"RANDOM")) {
            ui.page = i; ui.home = 0; page_entered(); frames(12); ppm("ux4-go");
        }
        go_home(); frame();
        int clear = 1;
        for (i = 0; i < NPAGES; i++) {
            if (PAGES[i].fam != FAM_FX || page_hidden(i))
                continue;
            ui.page = i; ui.home = 0; page_entered(); frame();
            char path[40];
            snprintf(path, sizeof path, "fx-ux3-%02u", (unsigned)i);
            ppm(path);
            int aligned = 1;
            for (unsigned k = 0; k < 4; k++) {
                int16_t *vp;
                int16_t display;
                const param_desc_t *d = control_desc(k, &vp, &display);
                int active = d && d->label && d->label[0] != '-';
                if (active && d->fmt == F_ENUM) {
                    int rows = d->max - d->min + 1;
                    if (rows > 5) rows = 5;
                    int selected = 0;
                    for (int j = 0; j < rows; j++)
                        selected += screen[(Y_GRAPH + 7 + j*22 + 1)*240 + 60*k + 2] == swap16(TE_COL[k]);
                    aligned &= selected == 1;
                    continue;
                }
                int drawn = screen[110 * 240 + 30 + 60*k] != swap16(C_BLACK);
                aligned &= drawn == active;
                if (active) {
                    int pos = Y_GRAPH + 116 - (108 * slider_ratio(d, *vp) + 500) / 1000;
                    aligned &= screen[pos * 240 + 30 + 60*k] == swap16(TE_MID[k]);
                    int icon = 0;
                    for (int y = Y_LABEL; y < Y_VALUE; y++)
                        for (int x = 4; x < 4 + ICON_CELL; x++)
                            icon |= screen[y * 240 + x + 60*k] == swap16(TE_COL[k]);
                    aligned &= icon;
                    int ticks = 0;
                    for (int y = Y_GRAPH + 8; y <= Y_GRAPH + 116; y++) {
                        for (int x = 1; x < 20; x++)
                            ticks += screen[y * 240 + 60*k + x] != swap16(C_BLACK) &&
                                     screen[y * 240 + 60*k + x - 1] == swap16(C_BLACK);
                        for (int x = 40; x < 60; x++)
                            aligned &= screen[y * 240 + 60*k + x] == swap16(C_BLACK);
                    }
                    if (d->fmt == F_PCT)
                        aligned &= ticks == 50;
                    aligned &= ticks <= 55;
                    int rows = 0;
                    for (int y = Y_GRAPH + 8; y <= Y_GRAPH + 116; y++) {
                        int px = y * 240 + 60*k + 17;
                        if (screen[px] != swap16(C_BLACK)) {
                            rows++;
                            aligned &= screen[px - 240] == swap16(C_BLACK);
                        }
                    }
                    aligned &= rows == ticks;
                    aligned &= screen[110 * 240 + 22 + 60*k] == swap16(C_BLACK) ||
                               (pos >= 109 && pos <= 112);
                }
            }
            check(aligned, PAGES[i].title);
            if (str_eq(PAGES[i].title, "FILTER")) {
                encs[enc_of(EN_K1)] = 17; frame();
                check(TSEL->p[P_TFLT] == -17 && song.g[G_FILT] == 0, "FX LP independent of master");
                encs[enc_of(EN_K2)] = -27; frame(); frames(12);
                check(TSEL->p[P_TFLT] == -17 && extra_hp[FILTER_FX] == 27, "FX combines HP and LP");
                ppm("ux3-filter");
                fm1_in.shift = 1; encs[enc_of(EN_K2)] = -1; frame(); fm1_in.shift = 0;
                check(TSEL->p[P_TFLT] == -17 && !extra_hp[FILTER_FX], "Shift resets only FX HP");
                fm1_in.shift = 1; encs[enc_of(EN_K1)] = 1; frame(); fm1_in.shift = 0;
                int old = TSEL->p[P_FMODEL];
                TSEL->p[P_FMODEL] = FM_SVF;
                frames(12);
                for (int n = 0; n < 48; n++) {
                    if (n == 3 || n == 11 || n == 19 || n == 27) encs[enc_of(EN_K3)] = 1;
                    if (n == 30) encs[enc_of(EN_K3)] = -4;
                    frame();
                    if (n == 19)
                        check(TSEL->p[P_FMODEL] == FM_SVF + 3, "list scrolling never delays the parameter");
                    if (getenv("NOCLIP_LIST_PREVIEW")) {
                        snprintf(path, sizeof path, "list-%02d", n);
                        ppm(path);
                    }
                }
                check(TSEL->p[P_FMODEL] == FM_SVF &&
                      screen[(Y_GRAPH + 9) * 240 + 125] == swap16(TE_COL[2]),
                      "long list reverses mid-scroll and returns to first choice");
                TSEL->p[P_FMODEL] = old;
            }
            if (str_eq(PAGES[i].title, "REVERB")) {
                int old = song.g[G_RSIZE];
                encs[enc_of(EN_K2)] = -1; frame(); frames(5);
                check(ui.hot_t && str_eq(control_name(ui.hot_col), "ROOM SIZE"), "reverb knob caption");
                ppm("ux3-focus");
                frames(12);
                int y = Y_GRAPH + 116 - (108 * RATIO(&GP[G_RSIZE], song.g[G_RSIZE]) + 500) / 1000;
                check(screen[y*240+90] == swap16(C_WHITE), "active slider is white");
                frames(60);
                check(screen[y*240+90] == swap16(TE_MID[1]), "idle slider returns to column shade without moving");
                fm1_in.shift = 2; encs[enc_of(EN_K2)] = -2; frame(); fm1_in.shift = 0;
                check(song.g[G_RSIZE] == GP[G_RSIZE].def, "Shift resets reverb size to its declared default");
                frames(60);
                int clean = 1;
                int number_visible = 0;
                for (int px = (Y_FOOT + 20) * 240; px < 240 * 240; px++) {
                    if (px % 240 < 200) clean &= screen[px] == swap16(C_BLACK);
                    else number_visible |= screen[px] != swap16(C_BLACK);
                }
                check(number_visible && str_eq(page_number, "7/9"), "page number stays at bottom right");
                check(clean && !ui.hot_t, "temporary caption clears");
                song.g[G_RSIZE] = old;
            }
            if (PAGES[i].id[0] == P_ITYPE && PAGES[i].scope == SC_TRACK) {
                int type = TSEL->p[P_ITYPE], a = TSEL->p[P_IA];
                TSEL->p[P_ITYPE] = 5; /* CRUSH, 16 named BITS positions */
                TSEL->p[P_IA] = 0; frame();
                int precise = 1;
                for (int n = 1; n <= 16; n++) {
                    encs[enc_of(EN_K2)] = 1; frame();
                    precise &= TSEL->p[P_IA] == n;
                }
                check(precise, "CRUSH BITS receives all raw detents between ticks");
                TSEL->p[P_ITYPE] = type; TSEL->p[P_IA] = a;
            }
            if (PAGES[i].graph == GR_FX) {
                int16_t old = TSEL->p[P_DIST];
                TSEL->p[P_DIST] = 0;
                for (int n = 0; n < 12; n++) frame();
                TSEL->p[P_DIST] = 127; frame();
                check(screen[(Y_GRAPH + 72) * 240 + 30] == swap16(TE_MID[0]), "FX eases toward full scale");
                frame();
                check(screen[(Y_GRAPH + 46) * 240 + 30] == swap16(TE_MID[0]), "FX slows near target");
                for (int n = 0; n < 10; n++) frame();
                check(screen[(Y_GRAPH + 8) * 240 + 30] == swap16(TE_MID[0]), "FX reaches exact target");
                TSEL->p[P_DIST] = old;
            }
        }
        go_home(); frame();
        for (i = 0; i < 16; i++)
            for (unsigned x = 0; x < 200; x++)
                clear &= screen[(Y_FOOT + 20 + i) * 240 + x] == swap16(C_BLACK);
        check(clear, "HOME footer left side is black");
        song.g[G_BPM] = 120;
        usb.config = 1;
        mo_r = mo_w;
        encs[enc_of(EN_SELECT)] = 1; frame();
        check(song.g[G_BPM] == 120, "SELECT alone leaves tempo unchanged");
        check(mo_w == mo_r + 1 && (midi_out_q[mo_r % MQ] >> 16) == (107u | 65u << 8),
              "SELECT alone sends CC107 on HOME");
        mo_r = mo_w;
        fm1_in.shift = 1;
        encs[enc_of(EN_SELECT)] = 1; frame();
        check(song.g[G_BPM] > 120 && ui.bpm_t, "Shift + SELECT sets tempo");
        check(mo_w == mo_r + 1 && (midi_out_q[mo_r % MQ] >> 16) == (107u | cc_of(&GP[G_BPM], song.g[G_BPM]) << 8),
              "Shift SELECT sends one CC107 with tempo");
        check(led_on(FM1_SHIFT_ID), "Shift key lights while held");
        int stable = 1;
        for (i = 0; i < 100; i++) {
            if (i % 10 == 0) encs[enc_of(EN_SELECT)] = 1;
            frame();
            stable &= screen[3*240+226] == swap16(C_ACCENT);
        }
        check(stable, "Shift remains in header through tempo and battery refreshes");
        fm1_in.shift = 0;
        usb.config = 0;
        int bpm = song.g[G_BPM];
        encs[enc_of(EN_SELECT)] = -1; frame();
        check(screen[3*240+226] != swap16(C_ACCENT), "Shift clears on release");
        check(!led_on(FM1_SHIFT_ID), "Shift LED clears on release outside mixer");
        check(song.g[G_BPM] == bpm, "SELECT idle again after Shift release");
        open_family(FAM_ENV); frame();
        unsigned first = ui.page;
        usb.config = 1; mo_r = mo_w;
        fm1_in.shift = 1;
        encs[enc_of(EN_SELECT)] = 1; frame();
        check(ui.page == first && song.g[G_BPM] == bpm, "Shift SELECT ignored in ENV");
        check(mo_w == mo_r + 1 && (midi_out_q[mo_r % MQ] >> 16) == (107u | 65u << 8),
              "Shift SELECT sends CC107 in ENV");
        fm1_in.shift = 0; frame();
        encs[enc_of(EN_SELECT)] = 1; frame();
        check(ui.page != first && song.g[G_BPM] == bpm, "SELECT advances a submenu without tempo change");
        encs[enc_of(EN_SELECT)] = -1; frame();
        check(ui.page == first, "SELECT returns to previous page");
        fm1_in.shift = 1; tap(B_GLO); fm1_in.shift = 0; frame();
        check(monitor_open && ui.page == first && ui.layer == LY_PLAY, "Shift GLO opens mixer only");
        check(led_on(FM1_SHIFT_ID) && led_on(panel.btn[B_GLO]) && !led_on(panel.btn[B_ENV]),
              "mixer lights Shift and GLO instead of the underlying page");
        usb.config = 1;
        mo_r = mo_w;
        encs[enc_of(EN_SELECT)] = -1; frame();
        check(mo_w == mo_r + 1 && (midi_out_q[mo_r % MQ] >> 16) == (107u | 64u << 8),
              "SELECT sends CC107 in mixer");
        mo_r = mo_w;
        encs[enc_of(EN_K1)] = -25; frame();
        check(mo_w == mo_r + 1 && (midi_out_q[mo_r % MQ] >> 16) == (102u | (95u << 8)),
              "mixer K1 sends CC102 scaled from 75 percent");
        usb.config = 0;
        check(monitor_pct[0] == 75 && monitor_pct[1] == 100, "independent synth volume");
        check_master("mixer");
        encs[enc_of(EN_K2)] = -40; frame();
        check(monitor_source == MON_SYNTH && monitor_pct[1] == 100 &&
              screen[140*240+90] == swap16(TE_G3), "USB greyed and locked at startup");
        ppm("mixer-synth");
        encs[enc_of(EN_K3)] = 1; frame();
        encs[enc_of(EN_K1)] = 10; frame();
        check(monitor_source == MON_USB && monitor_pct[0] == 75 &&
              screen[140*240+30] == swap16(TE_G3), "USB only preserves inactive synth");
        fm1_in.shift = 1; encs[enc_of(EN_K3)] = 1; frame(); fm1_in.shift = 0;
        check(monitor_source == MON_SYNTH, "Shift K3 restores synth monitoring");
        encs[enc_of(EN_K3)] = 2; frame();
        check(monitor_source == MON_BOTH, "K3 enables both sources");
        encs[enc_of(EN_K2)] = -40; frame();
        check(monitor_pct[1] == 60 && screen[(Y_GRAPH + 26) * 240 + 90] == swap16(C_WHITE),
              "USB gain immediate while slider eases");
        for (int n = 0; n < 12; n++) frame();
        ppm("mixer");
        master_changed(80); ui_draw(); ppm("mixer-master");
        fm1_ms += 1000; ui_draw();
        check(screen[(Y_FOOT + 2)*240 + 6] == swap16(TE_COL[0]), "mixer footer shows sequenced notes");
        song.playing = 1;
        TSEL->seq_idx = 1;
        ui_draw();
        check(screen[(Y_FOOT + 13)*240 + 20] == swap16(C_WHITE), "mixer playhead appears");
        TSEL->seq_idx = 2;
        ui_draw();
        ppm("mixer-playing");
        check(screen[(Y_FOOT + 13)*240 + 34] == swap16(C_WHITE) &&
              screen[(Y_FOOT + 13)*240 + 20] == swap16(C_BLACK), "mixer playhead advances");
        song.playing = 0;
        TSEL->seq_idx = 0;
        ui_draw();
        check(screen[118 * 240 + 30] == swap16(TE_COL[0]) && screen[118 * 240 + 90] == swap16(TE_G2) &&
              screen[140 * 240 + 90] == swap16(TE_COL[1]), "mixer faders fill upwards independently");
        check(monitor_pct[0] == 75 && monitor_pct[1] == 60, "independent USB volume");
        encs[enc_of(EN_K2)] = -100; frame();
        check(monitor_pct[1] == 0, "USB lower bound");

        check(columns[1].phase == 1 && columns[1].direction < 0, "USB number rolls down");
        encs[enc_of(EN_K1)] = 110; encs[enc_of(EN_K2)] = 110; frame();
        check(monitor_pct[0] == 100 && monitor_pct[1] == 100, "both upper bounds");
        check(columns[1].phase == 1 && columns[1].direction > 0, "number reverses immediately");
        /* 60% -> 0% -> 100% in two frames. The handle reverses without
         * jumping to either endpoint. */
        check(screen[(Y_GRAPH + 49) * 240 + 90] == swap16(C_WHITE), "USB slider reverses mid-motion");
        fm1_in.shift = 2; encs[enc_of(EN_K2)] = -10; frame(); fm1_in.shift = 0;
        check(monitor_pct[1] == 100, "Shift restores mixer unity gain");
        for (int n = 1; n <= 20; n++) {
            encs[enc_of(EN_K2)] = -1;
            frame();
            check(monitor_pct[1] == 100 - n, "one mixer detent per percent during animation");
        }
        encs[enc_of(EN_K2)] = 20; frame(); frames(12);
        check(!columns[1].phase && monitor_pct[1] == 100, "counter stops at latest value");
        int preview_frames = getenv("NOCLIP_COUNTER_PREVIEW") ? 48 : 0;
        for (int n = 0; n < preview_frames; n++) {
            char path[40];
            if (n == 4) encs[enc_of(EN_K1)] = -35;
            if (n == 12) encs[enc_of(EN_K2)] = -61;
            if (n == 22) encs[enc_of(EN_K2)] = 1;
            if (n == 32) encs[enc_of(EN_K1)] = 35, encs[enc_of(EN_K2)] = 60;
            frame();
            snprintf(path, sizeof path, "counter-%02d", n);
            ppm(path);
        }
        tap(B_HOME);
        check(!monitor_open && ui.page == first && !ui.home, "HOME returns from mixer to submenu");
        fm1_in.shift = 1; tap(B_GLO); tap(B_GLO); fm1_in.shift = 0; frame();
        check(!monitor_open && ui.page == first, "GLO closes mixer without a GLO tap");
        tap(B_GLO);
        check(cur_page()->fam == FAM_GLO, "GLO alone keeps global pages");
        for (unsigned fam = FAM_ENV; fam <= FAM_SEQ; fam++) {
            fm1_in.shift = 1; tap(B_GLO); fm1_in.shift = 0; frame();
            unsigned label = FAM_BTN[fam];
            press(label);
            unsigned page = ui.page;
            release(label);
            check(!monitor_open && cur_fam() == fam && ui.page == page && !led_on(FM1_SHIFT_ID) &&
                  led_on(panel.btn[label]) && (label == B_GLO || !led_on(panel.btn[B_GLO])),
                  B_NAME[label]);
        }
        go_home(); frame();
    }
    {   /* sloop-pro #6, on the FM-1: REC READY (a pattern: LENGTH, START, QUANT), KNOB 3 START */
        uint32_t ok;
        rec_count = 0; trk[0].p[P_SLEN] = 32; song.sel = 0;
        go_home(); rec_wait = 1; ui.force = 1; frame();
        {
            char what[256];
            snap(&s0);
            encs[enc_of(EN_K3)] = 1; enc_late[enc_of(EN_K3)] = 1; frame(); frame();
            snap(&s1);
            ok = rec_count == 1u && trk[0].p[P_SLEN] == 32 && changed(what, sizeof what) == 1u;
            if (!ok)
                printf("knob_walk: changed:%s\n", what);
        }
        check(ok, "#6 REC READY over HOME, KNOB 3 START -> count: nothing else (LENGTH, the HOME dial)");
        printf("knob_walk: (START %u, LENGTH %d steps)\n", rec_count, trk[0].p[P_SLEN]);
        rec_wait = 0; rec_count = 0; frame();
    }
    {   /* the count-in, a free take: KNOB 1..4 edit nothing (not the page under them either) */
        char what[256];
        uint32_t n = 0, w;
        for (w = 0; w < 2u; w++)
            for (kn = EN_K1; kn <= EN_K4; kn++) {
                go_home(); song.sel = 0; frame();
                rec_wait = (uint8_t)!w, ci_on = (uint8_t)!w, ft_on = (uint8_t)w;
                for (i = 0; i < 7u; i++)
                    encs[i] = enc_late[i] = 0;
                snap(&s0);
                encs[enc_of(kn)] = 1; enc_late[enc_of(kn)] = 1; frame(); frame();
                snap(&s1);
                n += changed(what, sizeof what) != 0u;
                rec_wait = 0, ci_on = 0, ft_on = 0; frame();
            }
        check(!n, "the count-in, a free take: KNOB 1..4 change nothing");
        memcpy(trk, keep, sizeof keep);
    }
    for (rec = 0; rec < 2u; rec++)
        for (t = 0; t < 2u; t++)
            for (pg = 0; pg <= NPAGES; pg++) {
                char where[48];
                const char *name;
                song.sel = (uint8_t)(t ? TRK_DRUM : 0u);
                song.playing = 0, transport_req = 0, song.rec = 0, ft_on = 0, ci_on = 0;
                ui.menu = 0; ui.layer = LY_PLAY; ui.sheet = 0; vis_on = 0;
                if (pg == NPAGES) {
                    go_home();
                    name = "HOME";
                } else {
                    ui.page = (uint8_t)pg; ui.home = 0; song.seq_mode = 0;
                    name = PAGES[pg].title;
                }
                rec_wait = (uint8_t)rec;
                ui.force = 1; frame();
                if (pg < NPAGES && (ui.page != pg || ui.home))
                    continue;                     /* (a page this track does not have) */
                if (rec && !rec_wait)
                    continue;                     /* (the song page: no arm) */
                snprintf(where, sizeof where, "%s%s %s", rec ? "REC READY over " : "", name, t ? "(drums)" : "(synth)");
                if (!t && (pg == NPAGES || !page_hidden(pg))) check_master(where);
                for (kn = 0; kn < NE; kn++) {     /* the roles, SELECT .. KNOB 4 (MASTER: a pot, main.c) */
                    uint32_t r = kn;
                    if (pg < NPAGES && !rec && r >= EN_K1 && PAGES[pg].scope == SC_GLOBAL &&
                        (PAGES[pg].id[r - EN_K1] == G_LOAD || PAGES[pg].id[r - EN_K1] == G_SAVE ||
                         PAGES[pg].id[r - EN_K1] == G_CLRSEQ || PAGES[pg].id[r - EN_K1] == G_INITSND ||
                         PAGES[pg].id[r - EN_K1] == G_NEWPRJ))
                        continue;                 /* (a GO: a detent arms, a second one acts on the whole pattern / project) */
                    turn(kn, 1, where);
                    turn(kn, -1, where);
                    song.sel = (uint8_t)(t ? TRK_DRUM : 0u);   /* (ALGORITHM: back to the track) */
                    if (pg < NPAGES && (ui.page != pg || ui.home))
                        break;                    /* (SELECT walked the pages) */
                }
                memcpy(trk, keep, sizeof keep);
                rec_wait = 0;
            }
    check(!bad, "every page, HOME, REC READY (synth, drums): each knob alone changes one value at most");
    printf("knob_walk: %s\n", fails ? "FAIL" : "ok");
    return fails != 0;
}
