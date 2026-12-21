/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments */
/* NOCLIP: hold HOME to open, turn SELECT for pages and K1..4 for
 * settings, tap HOME to close. The original SLOOP controls remain below. */
/* SLOOP menu (HOME held), in sections as the pages are (2.4): SCREEN (COLOR, ZOOM), LIGHTS (LIGHTS, KEYS, NOTES),
 * AUDIO (LOWCUT, USB AUDIO, USB SERIAL), SYSTEM (HARDWARE CALIBRATION, ABOUT). SELECT goes to the section
 * before / after (stopping at the ends), KNOB 1..3 set the section's settings in order (the knob's colour marks
 * its row), PRESETS moves the cursor; OCT+ steps the cursor's setting round or opens it (CALIBRATION, ABOUT),
 * OCT- closes (from ABOUT: back to the section). */
/* ------------------------------------------------------------ menu --- */
/* 0.7 (after SLOOP 2.7): SCREEN + KNOB ACCEL, AUDIO + USB RATE (four rows: the fourth takes the help's place), MIDI
 * (CLOCK OUT, MPE), SYS (2ND CORE, CALIBRATION, ABOUT) */
#ifndef UI_SMALL
#define UI_SMALL                                   /* (gfx.c: minsize on the device; a test alone: nothing) */
#endif
#if CLIPPER_SYNTH                                  /* Clipper 0.4: MPE (MIDI: OFF or the member channels' bend range) */
enum { MI_COLOR, MI_ZOOM, MI_ACCEL, MI_LIGHTS, MI_KEYS, MI_NOTES, MI_LOWCUT, MI_USB, MI_SERIAL, MI_RATE, MI_ADV, MI_CLKOUT,
       MI_MPE, MI_CPU1, MI_PANEL, MI_ABOUT, MI_ROLL, MI_EASE, MI_COUNT };
static const char *const MI_NAME[MI_COUNT] = {"COLOR", "ZOOM", "KNOB ACCEL", "LIGHTS", "KEYS", "NOTES", "SPEAKER LOWCUT",
                                              "USB AUDIO", "USB SERIAL", "USB RATE", "STEP ADVANCE", "CLOCK OUT (USB)",
                                              "MPE (CH 2-16)", "2ND CORE", "HARDWARE CALIBRATION", "ABOUT",
                                              "ROLLING NUMBERS", "SLIDER / LIST EASING"};
#else
enum { MI_COLOR, MI_ZOOM, MI_ACCEL, MI_LIGHTS, MI_KEYS, MI_NOTES, MI_LOWCUT, MI_USB, MI_SERIAL, MI_RATE, MI_ADV, MI_CLKOUT,
       MI_CPU1, MI_PANEL, MI_ABOUT, MI_COUNT };
static const char *const MI_NAME[MI_COUNT] = {"COLOR", "ZOOM", "KNOB ACCEL", "LIGHTS", "KEYS", "NOTES", "SPEAKER LOWCUT",
                                              "USB AUDIO", "USB SERIAL", "USB RATE", "STEP ADVANCE", "CLOCK OUT (USB)",
                                              "2ND CORE", "HARDWARE CALIBRATION", "ABOUT"};
#endif
/* Append DISPLAY to preserve all saved HOME shortcut IDs. */
#if CLIPPER_SYNTH
enum { MS_SCREEN, MS_LIGHTS, MS_AUDIO, MS_SEQ, MS_MIDI, MS_SYSTEM, MS_DISPLAY, MS_COUNT };
static const char *const MS_NAME[MS_COUNT] = {"SCREEN", "LIGHTS", "AUDIO", "SEQ", "MIDI", "SYS", "DISPLAY"};
static const uint8_t MS_FIRST[MS_COUNT + 1] = {MI_COLOR, MI_LIGHTS, MI_LOWCUT, MI_ADV, MI_CLKOUT, MI_CPU1, MI_ROLL, MI_COUNT};
#else
enum { MS_SCREEN, MS_LIGHTS, MS_AUDIO, MS_SEQ, MS_MIDI, MS_SYSTEM, MS_COUNT };
static const char *const MS_NAME[MS_COUNT] = {"SCREEN", "LIGHTS", "AUDIO", "SEQ", "MIDI", "SYS"};
static const uint8_t MS_FIRST[MS_COUNT + 1] = {MI_COLOR, MI_LIGHTS, MI_LOWCUT, MI_ADV, MI_CLKOUT, MI_CPU1, MI_COUNT};
#endif
UI_SMALL static int mi_cpu1_have(void)                      /* the second core is running (cpu1.c; the host tests have none) */
{
#if FELUCCA_CPU1
    return cpu1_state == CPU1_OK;
#else
    return 0;
#endif
}
#if !CLIPPER_SYNTH
static const char *const USB_RATE_NAME[3] = {"AUTO", "44.1 KHZ", "48 KHZ"};
#endif
static const char *const LIGHTS_NAME[LIGHTS_N] = {"OFF", "LOW", "MID", "HIGH"};   /* every button lit, the labels readable */
#if !CLIPPER_SYNTH
static const char *const KEYS_NAME[KEYS_N] = {"OFF", "C KEYS", "WHITE KEYS", "ALL KEYS"};      /* keys lit too, at the LIGHTS level */
#define MI_Y0 26                                   /* the first row, under the section tabs */
#define MI_DY 50                                   /* a row: the label, the value in large type */

#endif
UI_SMALL static uint32_t mi_sec(uint32_t i)                 /* the section of item i */
{
    uint32_t k = 0;
    while (k + 1u < MS_COUNT && i >= MS_FIRST[k + 1u])
        k++;
    return k;
}
UI_SMALL static uint32_t mi_row(uint32_t i) { return i - MS_FIRST[mi_sec(i)]; }   /* its row: KNOB 1 + row sets it */

#if CLIPPER_SYNTH
static const char *const N_EASE[] = {"OFF", "SLOW", "NORM", "FAST"};
static const char *const MENU_COLORS[] = {"GREEN", "AMBER", "CYAN", "RED", "MONO"};
static const char *const MENU_KEYS[] = {"OFF", "C KEYS", "WHITE", "ALL"};
static const char *const MENU_USB[] = {"MASTER", "FULL"};
static const char *const MENU_RATE[] = {"AUTO", "44.1K", "48K"};
static const param_desc_t MENU_ITEMS[MI_COUNT] = {
    [MI_COLOR]  = PE("COLOR", MENU_COLORS, 4),
    [MI_ZOOM]   = PE("ZOOM", N_ONOFF, 0),
    [MI_ACCEL]  = PE("ACCEL", N_ONOFF, 1),
    [MI_LIGHTS] = PE("LEVEL", LIGHTS_NAME, 0),
    [MI_KEYS]   = PE("KEYS", MENU_KEYS, 0),
    [MI_NOTES]  = PE("NOTE", N_ONOFF, 0),
    [MI_LOWCUT] = PE("LOCUT", N_ONOFF, 0),
    [MI_USB]    = PE("USB", MENU_USB, 0),
    [MI_SERIAL] = PE("SER", N_ONOFF, 0),
    [MI_RATE]   = PE("RATE", MENU_RATE, 0),
    [MI_ADV]    = PE("STEP", N_ONOFF, 1),
    [MI_CLKOUT] = PE("CLK", N_ONOFF, 0),
    [MI_MPE]    = PE("MPE", MPE_NAME, 0),
    [MI_CPU1]   = PE("CPU", N_ONOFF, 1),
    [MI_PANEL]  = PE("CAL", N_GO, 0),
    [MI_ABOUT]  = PE("ABOUT", N_GO, 0),
    [MI_ROLL]   = PE("ROLL", N_ONOFF, 1),
    [MI_EASE]   = PE("EASE", N_EASE, 2)
};

static void menu_title(char *title, char *number)
{
    uint32_t sec = ui.menu == 2 ? MS_SYSTEM : mi_sec(ui.menu_sel);
    str_cpy(title, ui.menu == 2 ? "ABOUT" : MS_NAME[sec], 20);
    fmt_int(number, sec + 1);
    str_cpy(number + str_len(number), "/", 2);
    fmt_int(number + str_len(number), MS_COUNT);
}

static const char *menu_caption(uint32_t k)
{
    uint32_t sec = mi_sec(ui.menu_sel), i = MS_FIRST[sec] + k;
    return i < MS_FIRST[sec + 1] ? MI_NAME[i] : "";
}

static int menu_value(uint32_t i)
{
    switch (i) {
    case MI_ROLL: return !counter_off;
    case MI_EASE: return ease_speed;
    case MI_COLOR: return settings.palette;
    case MI_ZOOM: return settings.zoom;
    case MI_ACCEL: return !knob_accel_off;
    case MI_LIGHTS: return lights_lvl;
    case MI_KEYS: return lights_keys;
    case MI_NOTES: return lights_notes;
    case MI_LOWCUT: return settings.lowcut;
    case MI_USB: return usb_full;
    case MI_SERIAL: return usb_serial;
    case MI_RATE: return usb_rate;
    case MI_ADV: return !step_adv_off;
    case MI_CLKOUT: return clk_out;
    case MI_MPE: return mpe_mode;
    case MI_CPU1: return !cpu1_off;
    default: return 0;
    }
}

UI_SMALL static void draw_settings(void)
{
    uint32_t sec = mi_sec(ui.menu_sel);
    if (ui.force) draw_frame();
    draw_head();
    for (uint32_t k = 0; k < 4; k++) {
        uint32_t i = MS_FIRST[sec] + k;
        if (i >= MS_FIRST[sec + 1]) {
            draw_column(k, "", "", "", C_HI, -1, ICON_AUTO);
            if (ui.force) lcd_fill(k * 60, Y_GRAPH, 60, H_GRAPH, C_BLACK);
            continue;
        }
        const param_desc_t *d = &MENU_ITEMS[i];
        int value = menu_value(i), count = choice_count(d);
        char pos[8] = "";
        if (d->names != N_GO) {
            fmt_int(pos, value + 1);
            str_cpy(pos + str_len(pos), "/", 2);
            fmt_int(pos + str_len(pos), count);
        }
        draw_column(k, d->label, pos, "", VAL(k), -1, ICON_AUTO);
        draw_choices(k, d, value, count);
    }
    draw_foot();
}
#else
/* item i's value as shown, and its colour */
UI_SMALL static const char *mi_value(uint32_t i, uint16_t *c)
{
    *c = C_HI;
    switch (i) {
    case MI_COLOR: return PALETTES[settings.palette].name;
    case MI_ZOOM: return settings.zoom ? "ON" : "OFF";
    case MI_LIGHTS: return LIGHTS_NAME[lights_lvl % LIGHTS_N];
    case MI_KEYS:
        *c = lights_lvl ? C_HI : C_DIM;               /* (needs LIGHTS) */
        return KEYS_NAME[lights_keys % KEYS_N];
    case MI_NOTES: return lights_notes ? "ON" : "OFF";
    case MI_LOWCUT: return settings.lowcut ? "ON" : "OFF";
    case MI_USB: return usb_full ? "FULL" : "MASTER";
    case MI_SERIAL: return usb_serial ? "ON" : "OFF";
    case MI_ACCEL: return knob_accel_off ? "OFF" : "ON";   /* (0.7) the knobs speed up with a fast turn */
    case MI_RATE: return USB_RATE_NAME[usb_rate % 3u];     /* (0.7) for hosts that record one rate badly */
    case MI_CPU1: return cpu1_off ? "OFF" : "ON";          /* (0.7) the second core renders half the voices */
    case MI_CLKOUT: return clk_out ? "ON" : "OFF";         /* (0.7) the MIDI clock out on USB while SYNC is INT */
    case MI_ADV: return step_adv_off ? "OFF" : "ON";       /* (1.0) the NOTES page's cursor moves on when the keys are let go */
    default:
        *c = C_DIM;
        return "";                                    /* (an action: OCT+ opens it) */
    }
}

#endif

UI_SMALL static void draw_menu(void)
{
#if CLIPPER_SYNTH
    if (ui.menu == 1) {
        draw_settings();
        return;
    }
    draw_head();
    if (!ui.force) return;
    lcd_fill(0, H_HEAD + 1 + 219, 240, 240 - (H_HEAD + 1 + 219), C_BLACK);
    uint32_t pass;
#else
    uint32_t i, pass, sec = mi_sec(ui.menu_sel % MI_COUNT);
    uint32_t sig = ui.menu * 7u + ui.menu_sel * 131u + settings.palette * 1009u + settings.lowcut * 7919u +
                   settings.zoom * 104729u + lights_lvl * 1299709u + lights_keys * 15485863u +
                   lights_notes * 32452843u + usb_full * 49979687u + usb_serial * 86028121u +
                   knob_accel_off * 179424673u + usb_rate * 373587883u + cpu1_off * 674506111u + clk_out * 982451653u +
                   step_adv_off * 236887691u;
    if (!ui.force && sig == ui.menu_sig)
        return;
    ui.menu_sig = sig;
    if (ui.force)                                   /* head + rule + two bands cover rows 0..229 */
        lcd_fill(0, H_HEAD + 1 + 124 + 95, 240, 240 - (H_HEAD + 1 + 124 + 95), C_BLACK);
    cv_begin(240, H_HEAD, C_BLACK);
    cv_text(4, 1, &FONT_S, ui.menu == 2 ? "ABOUT" : "MENU", C_HI);
    if (ui.menu != 2) {                             /* the section and its number, as a page's "ENV DEST 2/2" */
        char t[16];
        str_cpy(t, MS_NAME[sec], sizeof t);
        str_cpy(t + str_len(t), " ", 2);
        fmt_int(t + str_len(t), (int32_t)sec + 1);
        str_cpy(t + str_len(t), "/", 2);
        fmt_int(t + str_len(t), MS_COUNT);
        cv_text(236 - text_w(&FONT_S, t), 1, &FONT_S, t, C_GRAY);
    }
    cv_blit(0, Y_HEAD);
#endif
    lcd_fill(0, H_HEAD, 240, 1, C_LINE);
    for (pass = 0; pass < 2u; pass++) {             /* the canvas holds 124 rows: draw in two bands */
        cv_begin(240, pass ? 95u : 124u, C_BLACK);
        cv_oy = pass ? -124 : 0;
        if (ui.menu == 2) {
            cv_text(4, 4, &FONT_L, "NOCLIP", C_WHITE);
            for (int bar = 0; bar < 16; bar++) {
                static const uint8_t wave[] = {4,9,6,12,8,5,10,7,4,8,11,6,9,13,7,4};
                cv_rect(124 + bar*7, 18-wave[bar], 5, 2*wave[bar], TE_COL[bar/4]);
            }
            cv_text(4, 36, &FONT_S, "CLIPPER BY 3DSAM / SLOOP", C_AMB);
            cv_text(4, 54, &FONT_S, FELUCCA_VERSION, C_HI);
            cv_text(236 - text_w(&FONT_S, __DATE__), 54, &FONT_S, __DATE__, C_GRAY);   /* build date */
            cv_text(cv_text(4, 72, &FONT_S, "LEO KUROSHITA", C_HI) + 8, 72, &FONT_S, "@KUROGEDELIC", C_AMB);
            cv_text(4, 88, &FONT_S, "H\xDCGELTON INSTRUMENTS", C_HI);   /* Latin-1 U-umlaut */
            cv_text(4, 104, &FONT_S, "HUGELTON.COM", C_AMB);
            cv_text(4, 119, &FONT_S, "GPL-3.0, NO WARRANTY", C_HI);
#if FELUCCA_CPU1                                    /* (the host tests include this file without cpu1.c) */
            cv_text(236 - text_w(&FONT_S, cpu1_label()), 119, &FONT_S, cpu1_label(), C_AMB);   /* 2 CORES / 1 CORE */
#endif
            cv_text(4, 132, &FONT_S, "GITHUB.COM/ISOD89/CLIPPER-FM1", C_AMB);   /* (the source of this firmware) */
            cv_text(4, 146, &FONT_S, "FONT: TERMINUS (OFL)", C_DIM);
#if CLIPPER_SYNTH                                            /* (no built-in samples: the DSP's sources) */
            cv_text(4, 159, &FONT_S, "LADDER: ZAVALISHIN", C_DIM);
            cv_text(4, 172, &FONT_S, "PLATE: DATTORRO", C_DIM);
#else
            cv_text(4, 159, &FONT_S, "SAMPLES: VERSILIAN (CC0)", C_DIM);
            cv_text(4, 172, &FONT_S, "+ SONIC PI (CC0)", C_DIM);
#endif
            cv_text(4, 185, &FONT_S, "PHASE: CRISPYZEBRA (GPL)", C_DIM);
            cv_text(4, 198, &FONT_S, "VOICE: REF. KLATTSCH (MIT)", C_DIM);
        }
#if !CLIPPER_SYNTH
        else {
            int32_t x = 2;
            for (i = 0; i < MS_COUNT; i++) {        /* the sections as tabs: this one lit (1.0: six, 4 apart: the
                                                     * last ends at 240) */
                int32_t w = text_w(&FONT_S, MS_NAME[i]);
                if (i == sec)
                    cv_rect(x - 2, 3, w + 4, 18, C_LINE);
                cv_text(x, 4, &FONT_S, MS_NAME[i], i == sec ? C_WHITE : C_DIM);
                x += w + 4;
            }
            for (i = MS_FIRST[sec]; i < MS_FIRST[sec + 1u]; i++) {
                uint32_t r = i - MS_FIRST[sec];
                int32_t y = MI_Y0 + (int32_t)r * MI_DY, xv;
                int cur = i == ui.menu_sel;
                uint16_t vc;
                const char *v = mi_value(i, &vc);
                char k[4] = {'K', (char)('1' + r), 0, 0};
                cv_rect(4, y + 2, 4, MI_DY - 8, cur ? C_WHITE : TE_COL[r & 3u]);   /* the knob's colour */
                xv = cv_text(14, y, &FONT_S, k, TE_COL[r & 3u]);
                cv_text(xv + 6, y, &FONT_S, MI_NAME[i], cur ? C_WHITE : C_GRAY);
                if (v[0] && text_w(&FONT_L, v) <= 222) {
                    xv = cv_text(14, y + 16, &FONT_L, v, cur && vc == C_HI ? C_WHITE : vc);
                } else if (v[0]) {                      /* (too wide for the large type: WHITE KEYS) */
                    xv = cv_text(14, y + 24, &FONT_S, v, cur && vc == C_HI ? C_WHITE : vc);
                } else {
                    xv = cv_text(14, y + 24, &FONT_S, "OCT+ OPENS", cur ? C_WHITE : C_DIM);
                }
                if (i == MI_COLOR) {                    /* the palette's colours */
                    uint32_t q;
                    for (q = 0; q < 5u; q++)
                        cv_rect(xv + 10 + (int32_t)q * 14, y + 28, 10, 10, pal[q]);
                }
                if (i == MI_SERIAL && usb_serial != usb_cdc_now())
                    cv_text(xv + 8, y + 30, &FONT_S, "RESTART", C_AMB);   /* (usb.c: at the next start) */
                if (i == MI_RATE && usb_rate != usb_rate_now())
                    cv_text(xv + 8, y + 30, &FONT_S, "RESTART", C_AMB);
                if (i == MI_CPU1 && !cpu1_off && !mi_cpu1_have())
                    cv_text(xv + 8, y + 30, &FONT_S, "NOT RUNNING", C_AMB);   /* (cpu1.c: ABOUT says 1 CORE) */
            }
            if (MS_FIRST[sec + 1u] - MS_FIRST[sec] <= 3u) {   /* (a section of four rows: its fourth takes the help's place) */
                cv_text(4, MI_Y0 + 3 * MI_DY + 6, &FONT_S, "SELECT SECTION  KNOB SETS", C_DIM);
                cv_text(4, MI_Y0 + 3 * MI_DY + 22, &FONT_S, "OCT+ OK   OCT- CLOSE", C_DIM);   /* (rows .. 218) */
            }
        }
#endif
        cv_oy = 0;
        cv_blit(0, H_HEAD + 1 + pass * 124u);
    }
}

UI_SMALL static void enc_drop(void)                             /* knob turns nobody takes */
{
    uint32_t k;
    for (k = 0; k < NE; k++)
        panel_enc(k);
}

UI_SMALL static void menu_close(void)
{
    if (song.playing || transport_req)
        settings_later = 1;                            /* (a flash write stops the audio: once stopped) */
    else
        settings_save();                               /* palette / panel table, if changed */
#if CLIPPER_SYNTH
    ui.arm = ui.arm_t = ui.hot_t = ui.msg_t = 0;
#endif
    ui.menu = 0;
    ui.force = 1;
    go_home();
}

/* item i: a knob turned s (> 0 right, < 0 left), or 0: OCT+ (steps round, toggles, or opens) */
UI_SMALL static void mi_set(uint32_t i, int32_t s)
{
    uint32_t k = mi_row(i);
    (void)k;
#if CLIPPER_SYNTH
    int reset = fm1_in.shift && s;
    if (reset) s = MENU_ITEMS[i].def ? 1 : -1;
#else
    int reset = 0;
#endif
    switch (i) {
#if CLIPPER_SYNTH
    case MI_ROLL:
        counter_off = s < 0;
        panel_cc(k, !counter_off, 0, 1);
        break;
    case MI_EASE:
        ease_speed = reset ? MENU_ITEMS[i].def : clamp((int)ease_speed + s, 0, MENU_ITEMS[i].max);
        panel_cc(k, ease_speed, 0, MENU_ITEMS[i].max);
        break;
#endif
    case MI_COLOR:
#if CLIPPER_SYNTH
        settings.palette = reset ? MENU_ITEMS[i].def : clamp((int)settings.palette + (s < 0 ? -1 : 1), 0, NPALETTES - 1);
#else
        settings.palette = (settings.palette + (s < 0 ? NPALETTES - 1u : 1u)) % NPALETTES;
#endif
        palette_set(settings.palette);
        panel_cc(k, settings.palette, 0, NPALETTES - 1);
        break;
    case MI_ZOOM:
    case MI_LOWCUT: {                                  /* right ON, left OFF; OCT+ toggles */
        uint32_t *v = i == MI_LOWCUT ? &settings.lowcut : &settings.zoom;
        *v = s > 0 ? 1u : s < 0 ? 0u : !*v;
        fx_lowcut = (uint8_t)(settings.lowcut != 0);
        panel_cc(k, *v, 0, 1);
        break;
    }
    case MI_USB:                                       /* right FULL, left MASTER */
        usb_full = (uint8_t)(s > 0 ? 1u : s < 0 ? 0u : !usb_full);
        panel_cc(k, usb_full, 0, 1);
        break;
    case MI_SERIAL:
        usb_serial = (uint8_t)(s > 0 ? 1u : s < 0 ? 0u : !usb_serial);
        panel_cc(k, usb_serial, 0, 1);
        break;
    case MI_ACCEL:                                     /* (0.7) right ON, left OFF; OCT+ toggles */
        knob_accel_off = (uint8_t)(s > 0 ? 0u : s < 0 ? 1u : !knob_accel_off);
        panel_cc(k, !knob_accel_off, 0, 1);
        break;
    case MI_RATE:                                      /* (0.7) AUTO, 44.1, 48 (stops at the ends); OCT+ steps round */
        if (reset) usb_rate = 0;
        else if (s > 0 && usb_rate < 2u)
            usb_rate++;
        else if (s < 0 && usb_rate > 0u)
            usb_rate--;
        else if (!s)
            usb_rate = (uint8_t)((usb_rate + 1u) % 3u);
        panel_cc(k, usb_rate, 0, 2);
        break;
    case MI_ADV:                                       /* (1.0) right ON, left OFF; OCT+ toggles */
        step_adv_off = (uint8_t)(s > 0 ? 0u : s < 0 ? 1u : !step_adv_off);
        panel_cc(k, !step_adv_off, 0, 1);
        break;
    case MI_CLKOUT:                                    /* (0.7) right ON, left OFF; OCT+ toggles */
        clk_out = (uint8_t)(s > 0 ? 1u : s < 0 ? 0u : !clk_out);
        panel_cc(k, clk_out, 0, 1);
        break;
    case MI_CPU1:                                      /* (0.7) right ON, left OFF; OCT+ toggles: live (the next block) */
        cpu1_off = (uint8_t)(s > 0 ? 0u : s < 0 ? 1u : !cpu1_off);
        cpu1_units = cpu1_off ? 0 : -1;
        if (!cpu1_off && !cpu1_on())                   /* (core 1 starts at power-on only) */
            ui_message("AT THE NEXT POWER-ON");
        panel_cc(k, !cpu1_off, 0, 1);
        break;
#if CLIPPER_SYNTH
    case MI_MPE:                                       /* OFF, then the bend range; OCT+ steps round */
        if (reset) mpe_mode = 0;
        else if (s > 0 && mpe_mode + 1u < MPE_MODES)
            mpe_mode++;
        else if (s < 0 && mpe_mode > 0u)
            mpe_mode--;
        else if (!s)
            mpe_mode = (uint8_t)((mpe_mode + 1u) % MPE_MODES);
        mpe_reset();
        panel_cc(k, mpe_mode, 0, MPE_MODES - 1);
        break;
#endif
    case MI_NOTES:
        lights_notes = (uint8_t)(s > 0 ? 1u : s < 0 ? 0u : !lights_notes);
        panel_cc(k, lights_notes, 0, 1);
        break;
    case MI_LIGHTS:
    case MI_KEYS: {                                    /* brighter / dimmer (stops at the ends); OCT+ steps round */
        uint8_t *v = i == MI_LIGHTS ? &lights_lvl : &lights_keys;
        uint32_t n = i == MI_LIGHTS ? LIGHTS_N : KEYS_N;
        if (reset) *v = 0;
        else if (s > 0 && *v + 1u < n)
            (*v)++;
        else if (s < 0 && *v > 0u)
            (*v)--;
        else if (!s)
            *v = (uint8_t)((*v + 1u) % n);
        if (i == MI_KEYS && lights_keys && !lights_lvl)
            lights_lvl = LIGHTS_LOW;                   /* keys lit need a level: the lowest */
        panel_cc(k, *v, 0, n - 1);
        break;
    }
    case MI_PANEL:                                     /* actions: OCT+ only */
        if (!s) {
            panel_setup();
            ui.force = 1;
        }
        break;
    case MI_ABOUT:
        if (!s) {
            ui.menu = 2;
            ui.force = 1;
        }
        break;
    default:
        break;
    }
}

#if CLIPPER_SYNTH
UI_SMALL static void menu_input(uint32_t pressed)
{
    (void)pressed;
    int32_t s = panel_enc(EN_SELECT);
    uint32_t sec = mi_sec(ui.menu_sel);
    if (ui.menu == 2 || s) {
        if (s) {
            if (ui.menu == 2) {
                ui.menu = 1;
                ui.menu_sel = MI_ABOUT;
            } else {
                sec = clamp((int)sec + (s > 0 ? 1 : -1), 0, MS_COUNT - 1);
                ui.menu_sel = MS_FIRST[sec];
            }
            ui.arm = ui.arm_t = ui.hot_t = ui.msg_t = 0;
            ui.force = 1;
        }
        enc_drop();
        return;
    }
    for (uint32_t k = 0; k < MS_FIRST[sec + 1] - MS_FIRST[sec]; k++) {
        uint32_t i = MS_FIRST[sec] + k;
        s = panel_enc(EN_K1 + k);
        if (!s) continue;
        ui.menu_sel = i;
        ui.hot_col = k;
        ui.hot_t = 60;
        const param_desc_t *d = &MENU_ITEMS[i];
        if (d->names == N_GO) {
            if (s < 0 || fm1_in.shift) {
                ui.arm = ui.arm_t = ui.msg_t = 0;
                continue;
            }
            go_feedback(k);
            if (i == MI_PANEL && ui.arm != 0xff) {
                ui.arm = 0xff;
                ui.arm_t = 90;
                ui_message("AGAIN: CALIBRATE");
                continue;
            }
            ui.arm = ui.arm_t = ui.msg_t = ui.hot_t = 0;
            mi_set(i, 0);
            break;
        }
        ui.arm = ui.arm_t = ui.msg_t = 0;
        mi_set(i, s);
        if (i == MI_COLOR) ui.force = 1;
        if ((i == MI_RATE && usb_rate != usb_rate_now()) ||
            (i == MI_SERIAL && usb_serial != usb_cdc_now()))
            ui_message("RESTART REQUIRED");
        if (i == MI_CPU1 && !cpu1_off && !mi_cpu1_have())
            ui_message("CORE NOT RUNNING");
    }
    enc_drop();
}
#else
/* menu: SELECT the section, KNOB 1..3 its settings, PRESETS the cursor, OCT+ ok, OCT- close (ABOUT -> the section) */
UI_SMALL static void menu_input(uint32_t pressed)
{
    int32_t s;
    uint32_t k, ok = (pressed >> panel.btn[B_OCTUP]) & 1u, back = (pressed >> panel.btn[B_OCTDN]) & 1u;
    uint32_t sel = ui.menu_sel % MI_COUNT, sec = mi_sec(sel), n = MS_FIRST[sec + 1u] - MS_FIRST[sec];
    if (back) {
        if (ui.menu == 2)
            ui.menu = 1, ui.force = 1;
        else
            menu_close();
        return;
    }
    if (ui.menu != 1) {
        enc_drop();
        return;
    }
    if ((s = panel_enc(EN_SELECT)) != 0) {             /* the section before / after (stops at the ends) */
        int32_t to = clamp((int32_t)sec + (s > 0 ? 1 : -1), 0, MS_COUNT - 1);
        if ((uint32_t)to != sec) {
            ui.menu_sel = MS_FIRST[to];
            ui.force = 1;
        }
        enc_drop();
        return;
    }
    if ((s = panel_enc(EN_PRESET)) != 0)               /* the cursor, round the section's rows */
        ui.menu_sel = (uint8_t)(MS_FIRST[sec] + (sel - MS_FIRST[sec] + (s > 0 ? 1u : n - 1u)) % n);
    for (k = 0; k < 4u; k++)
        if ((s = panel_enc(EN_K1 + k)) != 0 && k < n) {
            ui.menu_sel = (uint8_t)(MS_FIRST[sec] + k);   /* (the cursor follows the knob turned) */
            mi_set(MS_FIRST[sec] + k, s);
        }
    if (ok)
        mi_set(ui.menu_sel % MI_COUNT, 0);
    enc_drop();                                        /* swallow the rest while the menu is up */
}
#endif
