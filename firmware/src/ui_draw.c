/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments */
/* Felucca UI drawing: status bar (top), columns + gauges, graphs, focus readout,
 * footer (steps + engine / preset / page). */
#ifndef UI_SMALL
#define UI_SMALL                                   /* (gfx.c: minsize on the device; a test alone: nothing) */
#endif
UI_SMALL static void draw_menu(void);
#if CLIPPER_SYNTH
UI_SMALL static void menu_title(char *title, char *number);
static const char *menu_caption(uint32_t k);
#endif
UI_SMALL static uint32_t str_hash(uint32_t h, const char *s);

/* --------------------------------------------------------- drawing --- */
UI_SMALL static int is_eng_name(const char *s)                 /* one of the ENGINES[]->name strings */
{
    uint32_t e;
    for (e = 0; e < NENGINES; e++)
        if (s == ENGINES[e]->name)
            return 1;
    return 0;
}

/* at most 5 characters, and no wider than maxw */
UI_SMALL static void fit(char *d, const char *src, const felucca_font_t *f, int32_t maxw)
{
    str_cpy(d, src, is_eng_name(src) ? 8 : 6);           /* engine names are kept whole */
    while (d[0] && text_w(f, d) > maxw)
        d[str_len(d) - 1u] = 0;
}

/* Provisional linear estimate. Old 531/561/591 thresholds map to quartiles.
 * No charger status pin. Require a sustained high reading before showing 100%. */
UI_SMALL static int battery_percent(int raw, uint32_t now)
{
    enum { EMPTY_ADC = 501, FULL_ADC = 621 };
    static int pending, full;
    static uint32_t since;
    if (raw < FULL_ADC) {
        pending = 0;
        if (raw < FULL_ADC - 3) full = 0;
    } else if (!pending) {
        pending = 1;
        since = now;
    } else if (now - since >= 30000u) {
        full = 1;
    }
    if (full) return 100;
    if (raw >= FULL_ADC) return 99;
    if (raw <= EMPTY_ADC) return raw ? 0 : -1;
    return (raw - EMPTY_ADC) * 100 / (FULL_ADC - EMPTY_ADC);
}

/* Visual state only. The parameter, MIDI and audio always use the full
 * encoder delta. Round toward the target so even one pixel settles. */
UI_SMALL static int32_t ease_pixel(int32_t from, int32_t to)
{
    int32_t delta = to - from;
    int speed = 2;
#if CLIPPER_SYNTH
    if (!ease_speed) return to;
    speed = ease_speed == 3 ? 4 : ease_speed;
#endif
    int32_t step = (speed * (delta < 0 ? -delta : delta) + 4) / 5;
    return from + (delta < 0 ? -step : step);
}

typedef struct {
    char old[10], value[10];
    uint32_t frame, context;
    int32_t gauge;
    int8_t direction;
    uint8_t phase;
} counter_t;
static counter_t columns[4], tempo_roll, preset_roll;

UI_SMALL static int digit_char(char c) { return c >= '0' && c <= '9'; }

/* Retarget immediately, without queueing turns. Phase 5 draws the final
 * upright digits before the normal display cache takes over. */
UI_SMALL static int counter_update(counter_t *m, uint32_t context, const char *value, int gauge)
{
    /* HOME's scope normally refreshes every other frame. */
    uint32_t elapsed = ui.frame - m->frame;
    int continuous = m->value[0] && m->context == context &&
                     (elapsed == 1u || (m == &preset_roll && elapsed == 2u));
    int old_gauge = m->gauge;
    m->frame = ui.frame;
    m->context = context;
    m->gauge = continuous && gauge >= 0 && old_gauge >= 0 ? ease_pixel(old_gauge, gauge) : gauge;
    if (counter_off) {
        int finishing = m->phase != 0;
        m->phase = 0;
        str_cpy(m->value, value, sizeof m->value);
        return finishing || old_gauge != m->gauge;
    }
    if (!continuous || !str_eq(value, m->value)) {
        int32_t a = 0, b = 0;
        for (const char *p = m->value; *p; p++)
            if (digit_char(*p)) a = a * 10 + *p - '0';
        for (const char *p = value; *p; p++)
            if (digit_char(*p)) b = b * 10 + *p - '0';
        if (m->value[0] == '-') a = -a;
        if (value[0] == '-') b = -b;
        m->direction = b > a ? 1 : -1;
        m->phase = continuous && a != b ? 1 : 0;
        str_cpy(m->old, m->value, sizeof m->old);
        str_cpy(m->value, value, sizeof m->value);
    } else if (m->phase)
        m->phase = m->phase == 5 ? 0 : m->phase + 1;
    return m->phase || old_gauge != m->gauge;
}

/* Clip each rolling digit to its cell. Units and unchanged digits stay put. */
UI_SMALL static int32_t counter_text(int32_t x, int32_t y, const felucca_font_t *f, const char *s,
                            uint16_t color, const counter_t *m)
{
    if (!m->phase || m->phase >= 5 || !str_eq(s, m->value))
        return cv_text(x, y, f, s, color);
    static const uint8_t travel[] = {0, 4, 9, 13, 15};
    int h = f->h, dy = h * travel[m->phase] / 16;
    int offset = (int)str_len(m->old) - (int)str_len(s);
    for (int i = 0; s[i]; i++) {
        char next[2] = {s[i], 0}, prev[2] = {i + offset >= 0 ? m->old[i + offset] : ' ', 0};
        if (!digit_char(next[0]) || prev[0] == next[0]) {
            x = cv_text(x, y, f, next, color);
            continue;
        }
        if (!digit_char(prev[0])) prev[0] = ' ';
        if (m->direction > 0) {
            cv_text_rows(x, y - dy, f, prev, color, dy, h);
            x = cv_text_rows(x, y + h - dy, f, next, color, 0, dy);
        } else {
            cv_text_rows(x, y + dy, f, prev, color, 0, h - dy);
            x = cv_text_rows(x, y + dy - h, f, next, color, h - dy, h);
        }
    }
    return x;
}

UI_SMALL static void page_title(char ti[20], char number[8])
{
    number[0] = 0;
    const page_t *pg = cur_page();
    const engine_t *e = ENGINES[TSEL->eng_req % NENGINES];
#if CLIPPER_SYNTH
    if (ui.menu) {
        menu_title(ti, number);
        return;
    }
    if (monitor_open) {
        str_cpy(ti, "AUDIO MIXER", 20);
        return;
    }
#endif
    if (ui.home) {
        str_cpy(ti, "HOME", 20);
    } else {                                           /* page title + number in its family: "ENV DEST 2/2" */
        uint32_t i, n = 0, k = 0;
        const char *pt = pg->scope == SC_ENGINE ? e->page_title[pg->id[0] != P_E0] : 0;   /* EDIT: the engine's */
        for (i = 0; i < NPAGES; i++)
            if (PAGES[i].fam == pg->fam && !page_hidden(i)) {
                n++;
                if (i == ui.page)
                    k = n;
            }
        str_cpy(ti, pt ? pt : pg->title, 12);
        if (n > 1) {
            fmt_int(number, (int32_t)k);
            str_cpy(number + str_len(number), "/", 2);
            fmt_int(number + str_len(number), (int32_t)n);
        }
    }
}

#if CLIPPER_SYNTH
#include "ui_controls.c"
static char page_number[8];
#endif

/* top bar: transport, BPM, octave | USB, battery, CPU; messages replace it */
UI_SMALL static void draw_head(void)
{
    char b[16];
    uint32_t i;
    int32_t x;
    int percent = battery_percent(song.batt_raw, fm1_ms);
    int powered = usb.config && !usb.suspended;
    int pulse = powered && percent >= 0 && percent < 100 && (fm1_ms / 600u % 2u);
    uint32_t rec = (song.rec >> song.sel) & 1u ? 2u : song.rec != 0u;   /* 2 the selected track armed, 1 another */
    uint32_t sig = (uint32_t)song.playing * 3u + rec * 5u + (uint32_t)(song.octave + 8) * 11u + song.sel * 13131u +
                   (uint32_t)TSEL->p[P_AHOLD] * 17u +
                   (ui.msg_t ? str_hash(7u, ui.msg) : 0u) + (uint32_t)song.g[G_BPM] * 101u + (ui.bpm_t != 0) * 31u +
                   (percent + 1u) * 7777u + pulse * 31337u;
#if CLIPPER_SYNTH
    char title[20];
    page_title(title, page_number);
    if (!ui.menu && !monitor_open && !ui.home && song.seq_mode) {
        const char *pattern = ab.pending ? (ab.active ? " B>A" : " A>B") : ab.active ? " B" : " A";
        str_cpy(title + str_len(title), pattern, sizeof title - str_len(title));
        str_cpy(title + str_len(title), ab.edit ? " EDIT" : ab.automatic ? " AUTO" : " MAN", sizeof title - str_len(title));
    }
    sig = str_hash(sig, title) + master_bar * 65537u;
#endif
    fmt_int(b, song.g[G_BPM]);
    int rolling = counter_update(&tempo_roll, 0, b, -1);
    if (!rolling && !ui.force && sig == ui.head_sig)
        return;
    ui.head_sig = sig;
    cv_begin(240, H_HEAD, C_BLACK);
    if (ui.msg_t && !master_bar) {
        cv_text(4, 1, &FONT_S, ui.msg, C_HI);
        cv_blit(0, Y_HEAD);
        return;
    }
    if (song.playing) {                               /* > play, square stop */
        for (i = 0; i < 5u; i++)
            cv_rect(4 + (int32_t)i * 2, 4 + (int32_t)i, 2, 10 - 2 * (int32_t)i, C_WHITE);
    } else {
        cv_rect(4, 5, 8, 8, C_HI);
    }
    if (rec)                                          /* recording armed: white = this track, gray = another */
        te_disc(21, 9, 4, rec == 2u ? TE_RED : C_GRAY);
#if CLIPPER_SYNTH
    if (ui.menu || monitor_open || !ui.home) {
        if (!master_bar) cv_text((240 - text_w(&FONT_S, title)) / 2, 1, &FONT_S, title, C_HI);
    } else
#endif
    {
        x = 32;
        if (FELUCCA_ICONS) {                              /* metronome, then the BPM */
            cv_icon(x, 2, ICON_TEMPO, C_GRAY);
            x += 14;
        }
        x = counter_text(x, 1, &FONT_S, b, ui.bpm_t ? C_WHITE : C_HI, &tempo_roll);   /* white while SELECT turns it */
        if (song.octave && !master_bar) {
            str_cpy(b, song.octave > 0 ? "+" : "", 4);
            fmt_int(b + str_len(b), song.octave);
            cv_text(x + 12, 1, &FONT_S, "OCT", C_GRAY);
            cv_text(x + 40, 1, &FONT_S, b, C_HI);
        }
        if (CLIPPER_SYNTH) {
            if (!master_bar && TSEL->p[P_AHOLD])
                cv_text(150, 1, &FONT_S, "HOLD", C_HI);
        } else if (FELUCCA_ICONS) {                       /* the selected track: tape + number */
            cv_icon(156, 2, ICON_TAPE, C_GRAY);
            b[0] = (char)('1' + song.sel);
            b[1] = 0;
            cv_rect(168, 2, 12, 16, TE_COL[song.sel & 3u]);
            cv_text(170, 1, &FONT_S, b, C_BLACK);
        } else {
            b[0] = 'T';
            b[1] = (char)('1' + song.sel);
            b[2] = 0;
            cv_text(158, 1, &FONT_S, b, C_HI);
        }
    }
    if (master_bar) draw_master_bar();
    if (percent >= 0) {
        uint16_t color = percent == 100 ? RGB(64, 220, 112) : C_HI;
        draw_level_bar(217, 19, percent * 19 * 256 / 100, color);
    }
    if (pulse && !cv_shift) {
        cv_rect(210, 9, 3, 1, C_WHITE);
        cv_rect(211, 8, 1, 3, C_WHITE);
    }
    cv_blit(0, Y_HEAD);
}
/* full redraw: the strips (head, columns, graph, foot) cover the rest, so only
 * the space between them is cleared, then the rules are drawn */
UI_SMALL static void draw_frame(void)
{
    uint32_t i;
    lcd_fill(0, H_HEAD, 240, Y_LABEL - H_HEAD, C_BLACK);
    lcd_fill(0, Y_SEP_END, 240, Y_GRAPH - Y_SEP_END, C_BLACK);
    lcd_fill(0, Y_GRAPH + H_GRAPH, 240, Y_FOOT - Y_GRAPH - H_GRAPH, C_BLACK);
    for (i = 0; i < 4u; i++)                            /* left inset of each column */
        lcd_fill(i * 60u, Y_LABEL, 4, Y_SEP_END - Y_LABEL, C_BLACK);
    lcd_fill(0, H_HEAD, 240, 1, C_LINE);
    lcd_fill(0, Y_FOOT - 2, 240, 1, C_LINE);
    for (i = 1; i < 4u; i++)
        lcd_fill(i * 60u - 1u, H_HEAD + 4, 1, Y_SEP_END - H_HEAD - 4, C_LINE);
}

/* one column: [icon] LABEL / value unit / gauge, redrawn only when it changed.
 * ratio: 0..1000 for the gauge, -1 = no gauge. icon: ICON_* (icons.c), ICON_AUTO = by label */
#define LABEL_X (FELUCCA_ICONS ? ICON_CELL + ICON_GAP : 0)
static int bipolar_param(const param_desc_t *d)
{
    return (d->min < 0 && d->max > 0) || d->fmt == F_CDB;
}

/* Signed ranges such as -64..63 need independent halves for an exact centre. */
static int slider_ratio(const param_desc_t *d, int v)
{
    if (d->min < 0 && d->max > 0)
        return 500 + 500 * clamp(v, d->min, d->max) / (v < 0 ? -d->min : d->max);
    return RATIO(d, v);
}

UI_SMALL static void draw_column_base(uint32_t c, const char *label, const char *val, const char *unit, uint16_t vc,
                        int32_t ratio, uint32_t icon, int bipolar)
{
    char l[8], v[8], u[8], key[32];
    int32_t x, gw = 52, fx;
    if (icon == ICON_AUTO)
        icon = icon_for_label(label);
    fit(l, label, &FONT_S, 54 - LABEL_X);
    fit(v, val, &FONT_S, is_eng_name(val) ? 56 : 40);   /* engine names whole */
    fit(u, unit, &FONT_S, 54 - text_w(&FONT_S, v) - 3);
    str_cpy(key, l, 8);                                 /* cache key: texts + colour + gauge */
    str_cpy(key + str_len(key), "|", 2);
    str_cpy(key + str_len(key), v, 8);
    str_cpy(key + str_len(key), "|", 2);
    str_cpy(key + str_len(key), u, 8);
    {
        uint32_t n = str_len(key);
        key[n] = (char)('A' + 4 * bipolar + (vc == C_WHITE) + (vc == C_DIM) * 2);
        key[n + 1] = (char)(' ' + (ratio < 0 ? 0 : 1 + ratio / 20));
        key[n + 2] = (char)(icon == ICON_NONE ? '~' : '!' + icon % 90u);   /* same label, other icon */
        key[n + 3] = 0;
    }
    if (c < 4u) {                                       /* (the big values: their own fit) */
        str_cpy(ui.big_l[c], l, 8);
        fit(ui.big_v[c], val, &FONT_L, 112 - (unit[0] ? 4 : 0));
        str_cpy(ui.big_u[c], unit, 8);
        ui.big_c[c] = vc;
    }
    if (c == ui.hot_col) {
        str_cpy(ui.focus_l, l, 8);
        str_cpy(ui.focus_v, v, 8);
        str_cpy(ui.focus_u, u, 8);
    }
    uint32_t context = ui.home ? NPAGES : ui.page;
#if CLIPPER_SYNTH
    if (ui.menu) context = NPAGES + 2;
    else if (monitor_open) context = NPAGES + 1;
#endif
    int moving = counter_update(&columns[c], str_hash(context, l), v, ratio < 0 ? -1 : ratio * gw / 1000);
    if (!moving && !ui.force && str_eq(key, ui.col[c]))
        return;
    str_cpy(ui.col[c], key, sizeof ui.col[c]);
    cv_begin(55, Y_SEP_END - Y_LABEL, C_BLACK);         /* x 4..58: the rule at 59 stays */
    if (FELUCCA_ICONS && icon != ICON_NONE && l[0])
        cv_icon(0, 1, icon, vc == C_DIM ? C_DIM : TE_COL[c & 3u]);            /* icon rows 1..10 = the label's cap height */
    cv_text(l[0] ? LABEL_X : 0, 0, &FONT_S, l, C_GRAY);
    x = counter_text(0, Y_VALUE - Y_LABEL, &FONT_S, v, vc, &columns[c]);
    cv_text(x + 3, Y_VALUE - Y_LABEL, &FONT_S, u, C_DIM);
    if (ratio >= 0) {                                   /* gauge: track, fill, 1 px end line */
        int32_t gy = Y_GAUGE - Y_LABEL;
        fx = columns[c].gauge;
        cv_rect(0, gy + 1, gw, 1, C_LINE);
        int zero = bipolar ? gw / 2 : 0;
        cv_rect(fx < zero ? fx : zero, gy, fx < zero ? zero - fx : fx - zero, 3,
                vc == C_DIM ? C_DIM : TE_DIM[c & 3u]);
        if (bipolar) cv_rect(zero, gy - 1, 1, 5, TE_G4);
        cv_rect(fx, gy - 1, 1, 5, vc == C_DIM ? C_HI : vc);
    }
    cv_blit(c * 60u + 4u, Y_LABEL);
}

static void draw_column(uint32_t c, const char *label, const char *val, const char *unit,
                        uint16_t vc, int32_t ratio, uint32_t icon)
{
    draw_column_base(c, label, val, unit, vc, ratio, icon, 0);
}

static void draw_param_column(uint32_t c, const param_desc_t *d, int value, const char *val,
                              const char *unit, int gauge)
{
    draw_column_base(c, d->label, val, unit, VAL(c), gauge ? slider_ratio(d, value) : -1,
                     param_icon(d, value), gauge && bipolar_param(d));
}

/* Matches voice.c: attack is linear, decay and release are exponential
 * (env += (target - env) * k each tick, ~99 % after the set time). Time
 * axis is the parameter value (the times themselves are exponential). */
UI_SMALL static void graph_adsr(const track_t *t, uint16_t c)
{
    const page_t *pg = cur_page();
    int32_t a = 4 + t->p[pg->id[0]] * 50 / 127, d = 6 + t->p[pg->id[1]] * 50 / 127, r = 6 + t->p[pg->id[3]] * 60 / 127;
    int32_t top = 8, bot = 90, sus = t->p[pg->id[2]] * 1000 / 127;          /* 0..1000 */
    int32_t x0 = 6, x1 = x0 + a, x3 = 232 - r, i, px, py;
    int32_t e = 32768;                                                  /* exp(-4.6 u), Q15 */
#define EGY(lvl) (bot - (lvl) * (bot - top) / 1000)
    cv_line(x0, bot, x1, top, c);                                       /* attack: linear */
    px = x1;
    py = top;
    for (i = 1; i <= d; i++) {                                          /* decay: exponential to SUS */
        int32_t lvl;
        e = (e * (32768 - 150733 / d)) >> 15;           /* k^d = exp(-4.6) */
        lvl = sus + ((1000 - sus) * e >> 15);
        cv_line(px, py, x1 + i, EGY(lvl), c);
        px = x1 + i;
        py = EGY(lvl);
    }
    cv_line(px, py, x3, EGY(sus), c);                                    /* sustain */
    px = x3;
    py = EGY(sus);
    e = 32768;
    for (i = 1; i <= r; i++) {                                          /* release: exponential to 0 */
        e = (e * (32768 - 150733 / r)) >> 15;
        cv_line(px, py, x3 + i, EGY(sus * e >> 15), c);
        px = x3 + i;
        py = EGY(sus * e >> 15);
    }
    cv_line(0, bot + 1, 239, bot + 1, C_LINE);
#undef EGY
}

UI_SMALL static void graph_lfo(const track_t *t, uint16_t c)
{
    int32_t x, py = 50;
    int wave = t->p[cur_page()->id[1]];
    uint32_t ph = cur_page()->id[1] == P_LWAVE ? (uint32_t)t->p[P_LPHASE] << 25 : 0;
    for (x = 0; x < 240; x++) {                      /* (lfo_wave only reads the track) */
        int32_t y = 50 - lfo_wave_n(wave, ph + (uint32_t)x * (0xFFFFFFFFu / 120u), 0) * 38 / 32768;
        if (wave == 4)
            y = 50 - ((int32_t)((x / 20 * 2654435761u) >> 16) - 32768) * 38 / 32768;
        if (x)
            cv_line(x - 1, py, x, y, c);
        py = y;
    }
    cv_line(0, 50, 239, 50, C_LINE);
}

UI_SMALL static void graph_steps(const track_t *t, uint16_t c)
{
    uint32_t i, len = (uint32_t)t->p[P_SLEN];
    for (i = 0; i < NSTEP; i++) {                    /* 4 rows of 16 thin bars */
        int32_t x = 6 + (int32_t)(i % 16u) * 14 + (int32_t)(i % 16u) / 4 * 4, y = 6 + (int32_t)(i / 16u) * 24;
        const step_t *st = &t->step[i];
        if (i >= len)
            continue;
        if (step_on(st))
            cv_rect(x, y, 1, 14, c);
        else if (st->time == ST_TIE)
            cv_rect(x, y + 6, 1, 8, C_DIM);
        else
            cv_rect(x, y + 13, 1, 1, C_DIM);
        if (st->flags & SF_ACCENT)
            cv_rect(x - 1, y - 2, 3, 1, c);
        if ((song.playing && i == t->seq_idx) || i == ui.cursor)
            cv_rect(x - 1, y + 16, 3, 3, C_WHITE);
    }
}
/* (1.0, after SLOOP 2.7.2) SEQ > NOTES: the pattern as a piano roll (cv_oy 0, the whole strip). Each note a bar as
 * long as its step and TIEs, its FORCE as its fill (GHOST dark, SOFT hollow, NORM / HARD full, ACC a white cap), a
 * SLIDE's line to the next; the note under edit outlined in white, its name over it; the C rows named on the left, the
 * beats ruled; the playhead a line. The rows follow the note under edit when the pattern spans more than 18 semitones */
UI_SMALL static void graph_roll(const track_t *t, uint16_t c)
{
    uint32_t len = trk_len(t), nv = NV_ZOOM[clamp(1 + (int8_t)ui.zoom, 0, 3)], v0, i, j;
    int32_t lo = 127, hi = 0, x0 = 22, w = 240 - 22 - 2, top = 14, bot = H_GRAPH - 4, rh, sel_note = last_note, cx;
    const step_t *cs = &t->step[ui.cursor];
    char b[12];
    if (nv > len)
        nv = len;
    v0 = ui.cursor / nv * nv;
    for (i = 0; i < len; i++)
        for (j = 0; j < t->step[i].n; j++) {
            if (t->step[i].note[j] < lo) lo = t->step[i].note[j];
            if (t->step[i].note[j] > hi) hi = t->step[i].note[j];
        }
    if (step_on(cs))
        sel_note = cs->note[ui.note_k % cs->n];
    if (lo > hi)
        lo = hi = sel_note;
    if (hi - lo < 11) {                                 /* (an octave at least: rows of a sane height) */
        lo = clamp((lo + hi) / 2 - 6, 0, 115);
        hi = lo + 11;
    }
    if (hi - lo > 17) {                                 /* (a wide pattern: 18 rows around the note under edit) */
        lo = clamp(sel_note - 8, lo, hi - 17);
        hi = lo + 17;
    }
    lo = clamp(lo - 1, 0, 127), hi = clamp(hi + 1, 0, 127);
    rh = (bot - top) / (hi - lo + 1);
    fmt_int(b, (int32_t)v0 + 1);
    str_cpy(b + str_len(b), "-", 2);
    fmt_int(b + str_len(b), (int32_t)(v0 + nv > len ? len : v0 + nv));
    cv_text(2, 0, &FONT_S, b, C_GRAY);
    str_cpy(b, "ZOOM ", 12);
    fmt_int(b + 5, (int32_t)nv);
    cv_text(238 - text_w(&FONT_S, b), 0, &FONT_S, b, C_DIM);
    for (i = (uint32_t)lo; i <= (uint32_t)hi; i++) {    /* rows: the black keys' bands, the C's ruled and named */
        int32_t y = bot - ((int32_t)i - lo + 1) * rh;
        uint32_t pc = i % 12u;
        if ((0x54Au >> pc) & 1u)
            cv_rect(x0, y, w, rh, TE_G1);
        if (!pc) {
            note_name(b, i);
            cv_text(0, y + rh / 2 - 6, &FONT_S, b, C_DIM);
            cv_rect(x0, y + rh - 1, w, 1, C_GRAY);
        }
    }
    for (i = 0; i <= nv; i++)                           /* the beats (4 steps), a tick on each step */
        if (i % 4u == 0u)
            cv_rect(x0 + (int32_t)i * w / (int32_t)nv, top, 1, bot - top, i % 16u ? C_DIM : C_GRAY);
        else if (nv <= 32u)
            cv_rect(x0 + (int32_t)i * w / (int32_t)nv, bot + 1, 1, 2, C_DIM);
    for (i = 0; i < len; i++) {                         /* the notes (one starting before the view: its part in it) */
        const step_t *st = &t->step[i];
        uint32_t n = note_len(t, i), f;
        int32_t xa, xb, y;
        if (!step_on(st) || i + n <= v0 || i >= v0 + nv)
            continue;
        xa = x0 + ((int32_t)i - (int32_t)v0) * w / (int32_t)nv + 1;
        xb = x0 + ((int32_t)(i + n) - (int32_t)v0) * w / (int32_t)nv - 1;
        xa = xa < x0 ? x0 : xa;
        xb = xb > x0 + w ? x0 + w : xb;
        for (j = 0; j < st->n; j++) {
            if (st->note[j] < lo || st->note[j] > hi)
                continue;
            y = bot - ((int32_t)st->note[j] - lo + 1) * rh + 1;
            f = note_force(st, j);
            cv_rect(xa, y, xb - xa, rh - 1, f ? c : (CLIPPER_SYNTH ? C_ACCENT_DIM : TE_DIM[song.sel & 3u]));
            if (f == 1u && rh > 4)                      /* SOFT: hollow */
                cv_rect(xa + 1, y + 1, xb - xa - 2, rh - 3, C_BLACK);
            if (f == 4u)                                /* ACC: a white cap */
                cv_rect(xa, y, xb - xa, 2, C_WHITE);
            if ((st->flags & SF_SLIDE) && j == 0u)
                cv_rect(xb, y + rh / 2 - 1, 4, 2, c);
            if (i == ui.cursor && j == ui.note_k % st->n) {   /* the note under edit */
                cv_rect(xa - 2, y - 2, xb - xa + 4, 1, C_WHITE), cv_rect(xa - 2, y + rh - 1, xb - xa + 4, 1, C_WHITE);
                cv_rect(xa - 2, y - 2, 1, rh + 2, C_WHITE), cv_rect(xb + 1, y - 2, 1, rh + 2, C_WHITE);
                note_name(b, st->note[j]);
                cv_text(xa, y - 15 < top ? y + rh + 1 : y - 15, &FONT_S, b, C_WHITE);
            }
        }
    }
    cx = x0 + ((int32_t)ui.cursor - (int32_t)v0) * w / (int32_t)nv;
    if (!step_on(cs) && sel_note >= lo && sel_note <= hi) {   /* an empty step: a frame where a note would go */
        int32_t y = bot - (sel_note - lo + 1) * rh + 1, xw = w / (int32_t)nv - 2;
        cv_rect(cx + 1, y - 1, xw, 1, C_WHITE), cv_rect(cx + 1, y + rh - 1, xw, 1, C_WHITE);
        cv_rect(cx + 1, y - 1, 1, rh, C_WHITE), cv_rect(cx + xw, y - 1, 1, rh, C_WHITE);
    }
    if (song.playing && t->seq_idx >= v0 && t->seq_idx < v0 + nv) {   /* the playhead */
        int32_t x = x0 + ((int32_t)t->seq_idx - (int32_t)v0) * w / (int32_t)nv;
        cv_rect(x, top, 1, bot - top, C_HI);
        cv_rect(x - 2, top, 5, 2, C_HI);
    }
    if (ui.sheet) {                                     /* OCT+ held: the note's sheet */
        char nu[8];
        const char *val[6] = {cs->flags & SF_SLIDE ? "ON" : "OFF", nu, FILL_N[step_fill(t, ui.cursor) % 3u], "", "", ""};
        fmt_int(nu, t->micro[ui.cursor]);
        if (t->micro[ui.cursor] > 0) { nu[0] = '+'; fmt_int(nu + 1, t->micro[ui.cursor]); }
        sheet_draw(112, 6, SHEET_N, val, ui.sheet - 1u, TE_DIM[song.sel & 3u]);
    }
}
UI_SMALL static void graph_scale(const track_t *t, uint16_t c)
{
    static const uint8_t BLACK[12] = {0, 1, 0, 1, 0, 0, 1, 0, 1, 0, 1, 0};
    uint32_t i, mask = scale_mask(t);
    for (i = 0; i < 12u; i++) {
        uint32_t deg = (i + 12u - (uint32_t)t->p[P_ROOT]) % 12u;
        int32_t x = 6 + (int32_t)i * 19;
        uint16_t col = (mask >> deg) & 1u ? (deg == 0u ? C_WHITE : c) : C_DIM;
        cv_rect(x, BLACK[i] ? 10 : 40, 16, 1, col);
        cv_rect(x + 7, BLACK[i] ? 10 : 40, 1, 40, col);
    }
}

UI_SMALL static void graph_fx(const track_t *t, uint16_t c)
{
    uint32_t i;
    for (i = 0; i < 4u; i++) {
        int32_t h = t->p[P_DIST + i] * 80 / 127, x = (int32_t)i * 60 + 28;
        cv_rect(x, 10, 1, 80, C_LINE);
        cv_rect(x, 90 - h, 1, h, c);
        cv_rect(x - 3, 90 - h, 7, 1, c);
    }
}
/* SLICER page: the pattern's 16 steps, a 'x' step a full bar; a '.' step: GATE a bar as high as
 * it stays open (DEPTH), STUT hatched (it repeats the last 'x'); the step playing underlined.
 * Grey when the SLICER is OFF. */
UI_SMALL static void graph_slicer(const track_t *t, uint16_t c)
{
    uint32_t i, pat = sl_pattern(t), mode = (uint32_t)t->p[P_SLCR], cur = sl[t - trk].idx;
    int32_t open = 70 - t->p[P_SLDEPTH] * 70 / 127;      /* px a closed GATE step keeps */
    uint16_t col = mode == SL_OFF ? C_DIM : c;
    for (i = 0; i < 16u; i++) {
        int32_t x = 4 + (int32_t)i * 14 + (int32_t)(i / 4u) * 2, y;
        if ((pat >> i) & 1u) {
            cv_rect(x, 10, 11, 70, col);
        } else if (mode == SL_STUT) {
            for (y = 10; y < 80; y += 4)
                cv_rect(x, y, 11, 1, col);
        } else {
            cv_rect(x, 79, 11, 1, C_LINE);
            if (open)
                cv_rect(x, 80 - open, 11, open, C_DIM);
        }
        if (mode != SL_OFF && i == cur)
            cv_rect(x, 85, 11, 3, C_WHITE);
    }
}
UI_SMALL static uint32_t steps_hash(const track_t *t)
{
    uint32_t h = 2166136261u, i;
    for (i = 0; i < NSTEP; i++) {
        const step_t *st = &t->step[i];
        h = (h ^ (st->note[0] + st->n * 128u + st->time * 1024u + st->flags * 4096u + st->note[1] * 65536u)) *
            16777619u;
    }
    return h;
}

UI_SMALL static uint32_t str_hash(uint32_t h, const char *s)
{
    while (*s)
        h = (h ^ (uint8_t)*s++) * 16777619u;
    return h;
}

/* a page drawn with its values large (graph_big) */
UI_SMALL static int big_page(const page_t *pg) { return pg->graph == GR_NONE && pg->scope != SC_SONG && pg->scope != SC_DRUM; }
UI_SMALL static uint32_t graph_signature(void)
{
    const page_t *pg = cur_page();
    const track_t *t = TSEL;
    uint32_t h = 2166136261u, i;
    if (ui.hot_t && settings.zoom)
        h = str_hash(str_hash(str_hash(h ^ 0x5555u, ui.focus_v), ui.focus_l), ui.focus_u);
    if (!ui.home && big_page(pg))                    /* the big values: as the columns show them */
        for (i = 0; i < 4u; i++)
            h = str_hash(str_hash(str_hash(h ^ ui.big_c[i] * 31u, ui.big_v[i]), ui.big_l[i]), ui.big_u[i]);
    if (ui.home)
        return h ^ (ui.frame / 2u);                  /* scope: redraw every other frame */
    h ^= (uint32_t)pg->graph * 131u + TSEL->eng_req + song.sel * 7777u;
    for (i = 0; i < P_COUNT; i++)
        h = (h ^ (uint32_t)t->p[i]) * 16777619u;
    h ^= (uint32_t)TSEL->preset * 7u + (uint32_t)song.g[G_SLOT] * 13u + TSEL->user * 257u + up_gen * 7919u + ui.uslot * 104729u;
#if CLIPPER_SYNTH
    if (pg->scope == SC_SYN)                         /* the layer's sound, A and B */
        h ^= syn_sig() * 2246822519u;
#endif
    if (pg->graph == GR_BROWSE) {                    /* (0.7) the favourites: the PRESETS list and its FAV column */
        uint32_t q;
        for (q = 0; q < FAV_N; q++)
            h = h * 31u + fav[q];
        h ^= (uint32_t)(fav_at + 1) * 2654435761u + br_eng * 40503u;
    }
    if (pg->graph == GR_SLCR && t->p[P_SLCR])        /* the SLICER's step playing */
        h ^= (sl[song.sel].idx + 1u) * 2654435761u;
    if (pg->graph == GR_SLOTS)                       /* (a checksum over each slot) */
        for (i = 0; i < 4u; i++)
            h ^= (uint32_t)project_used(i) << (20u + i);
    if (pg->graph == GR_STEPS || pg->graph == GR_ROLL) {
        uint32_t ph = song.playing ? t->seq_idx : 0xFFFFu;
        if (pg->graph == GR_ROLL)                    /* (1.0 NOTES: the note under edit, the zoom, the sheet) */
            h ^= ui.note_k * 104729u + ui.zoom * 7u + ui.sheet * 977u + (uint32_t)t->micro[ui.cursor] * 31337u +
                 step_fill(t, ui.cursor) * 3u + last_note * 65537u;
        h ^= steps_hash(t) + ph * 31u + ui.cursor * 7919u;
    }
    return h;
}
/* preset browser: the list by kind (ui.c BANK), the current one in white */
UI_SMALL static void graph_browse(void)
{
    uint32_t total, cur = preset_pos(&total), e, k, pos, cnt = br_count(&pos), first = cur;
    int32_t row, r0 = -3, r1 = 3;
    if (!total || !cnt)
        return;
    if (cnt < 7u) {                                  /* (1.0, a short filter: its sounds once, from the first) */
        first = br_walk(total - 1u, 1);
        r0 = -3, r1 = (int32_t)cnt - 4;
    }
    for (row = r0; row <= r1; row++) {
        int32_t y = 4 + (row + 3) * 17;
        char tag[5], nm[13];
        uint32_t n = cnt < 7u ? br_walk(first, row + 3) : br_walk(cur, row);
        int sel = n == cur;
        e = preset_at(n, &k);
        if (e == NENGINES) {                             /* user preset: "U07" and its name */
            up_slot_label(tag, k);
            up_name(k, nm);
        } else {                                         /* its kind: BASS, KEYS, PAD... */
            str_cpy(tag, preset_kind(n), sizeof tag);
            str_cpy(nm, ENGINES[e]->presets[k].name, sizeof nm);
        }
        if (sel)
            cv_rect(4, y + 6, 3, 3, C_WHITE);
        cv_text(14, y, &FONT_S, tag, sel ? C_GRAY : C_DIM);
        cv_text(54, y, &FONT_S, nm, sel ? C_WHITE : C_GRAY);
    }
}

/* user preset slots around the selected one: "U07  NAME" / EMPTY, the selected one in white */
UI_SMALL static void graph_user(void)
{
    int32_t row, first = clamp((int32_t)ui.uslot - 3, 0, UP_SLOTS - 7);
    for (row = 0; row < 7; row++) {
        uint32_t k = (uint32_t)(first + row);
        int32_t y = 4 + row * 17;
        char tag[4], nm[13];
        int sel = k == ui.uslot, used = up_used(k);
        up_slot_label(tag, k);
        if (used)
            up_name(k, nm);
        else
            str_cpy(nm, "EMPTY", sizeof nm);
        if (sel)
            cv_rect(4, y + 6, 3, 3, C_WHITE);
        cv_text(14, y, &FONT_S, tag, sel ? C_WHITE : C_GRAY);
        cv_text(54, y, &FONT_S, nm, used ? (sel ? C_WHITE : C_HI) : C_DIM);
    }
}

/* project slots: used / empty, the selected one in white */
UI_SMALL static void graph_slots(void)
{
    uint32_t i;
    for (i = 0; i < 4u; i++) {
        int32_t y = 8 + (int32_t)i * 26;
        char b[4];
        int sel = (int32_t)i + 1 == song.g[G_SLOT];
        b[0] = (char)('1' + i);
        b[1] = 0;
        if (sel)
            cv_rect(4, y + 6, 3, 3, C_WHITE);
        cv_text(14, y, &FONT_S, b, sel ? C_WHITE : C_GRAY);
        cv_text(40, y, &FONT_S, project_used(i) ? "USED" : "EMPTY", project_used(i) ? (sel ? C_WHITE : C_HI) : C_DIM);
    }
}

/* TRACKS page: four channel strips (mixer style), one under each column: number +
 * REC / ARM / MUTE, the sound's short name, then a level fader with the output meter
 * (note activity), the pattern over its LEN (time running down; bar width = notes in
 * the step) and the play head. The selected track is drawn bright. Every part is
 * its own small canvas with its own signature: while the transport runs only the
 * head markers and the meters move. (No ZOOM focus here.) */
#define TS_HEAD_Y (Y_GRAPH + 2)
#define TS_NAME_Y (Y_GRAPH + 20)
#define TS_Y (Y_GRAPH + 38)
#define TS_H 84                                      /* body: rows Y_GRAPH + 38 .. + 121 */
static struct {
    uint32_t head[NTRK], name[NTRK], fader[NTRK], ov[NTRK], mark[NTRK];
    uint8_t meter[NTRK];
} ts;

UI_SMALL static int32_t meter_px(int32_t a)                   /* |sample| (Q15) -> px: 6 dB = TS_H / 10 */
{
    int32_t lg = 0, v;
    if (a < 64)
        return 0;
    while ((a >> lg) > 1)
        lg++;
    v = lg * 8 + (((a << 3) >> lg) & 7);             /* 8 log2(a): 48 (-54 dB) .. 128 (+6 dB) */
    return clamp((v - 48) * (TS_H - 2) / 80, 0, TS_H - 2);
}

UI_SMALL static uint32_t trk_level(uint32_t c)                /* LEVEL 0..127 (the drum track: GLO > DRUMS LEVEL) */
{
    return (uint32_t)(c == TRK_DRUM ? song.g[G_DRLVL] : trk[c].p[P_LEVEL]) & 127u;
}

UI_SMALL static void trk_short_name(uint32_t c, char *b)      /* the track's sound, b holds 13 */
{
    const track_t *t = &trk[c];
    const engine_t *e = ENGINES[t->eng_req % NENGINES];
    if (c == TRK_DRUM)
        str_cpy(b, "DRUM", 13);
    else if (user_of(t) < UP_SLOTS)
        up_name(user_of(t), b);
    else if (e->npresets)
        str_cpy(b, e->presets[t->preset % e->npresets].name, 13);
    else
        str_cpy(b, e->name, 13);
}

UI_SMALL static void draw_tracks(void)
{
    uint32_t c;
    if (ui.force) {
        lcd_fill(0, Y_GRAPH, 240, H_GRAPH, C_BLACK);
        for (c = 0; c < NTRK; c++)
            ts.meter[c] = 0;
    }
    for (c = 0; c < NTRK; c++) {
        track_t *t = &trk[c];
        uint32_t x0 = c * 60u + 4u, sel = c == song.sel, lvl = trk_level(c), mute = !lvl || t->p[P_MUTE];
        uint32_t arm = (song.rec >> c) & 1u, st = arm ? (song.playing ? 1u : 2u) : mute ? 3u : 0u, sig;
        uint32_t len = t->p[P_SLEN] > 0 ? (uint32_t)t->p[P_SLEN] : 1u, row = 0xFFFFu;
        int32_t pk, m;
        char b[16];
        if (c == TRK_DRUM) {
            pk = drums.peak;
            drums.peak = 0;
        } else {
            pk = t->peak;
            t->peak = 0;
        }
        /* head: number (white = selected), REC / ARM / MUTE */
        sig = 1u + sel + st * 2u;
        if (ui.force || sig != ts.head[c]) {
            ts.head[c] = sig;
            b[0] = (char)('1' + c);
            b[1] = 0;
            cv_begin(54, 16, C_BLACK);
            cv_text(0, 0, &FONT_S, b, sel ? C_WHITE : C_GRAY);
            if (sel)
                cv_rect(0, 15, 8, 1, C_WHITE);
            if (st == 1u || st == 2u) {
                cv_rect(14, 5, 6, 6, st == 1u ? C_WHITE : C_AMB);
                cv_text(24, 0, &FONT_S, st == 1u ? "REC" : "ARM", st == 1u ? C_WHITE : C_AMB);
            } else if (st) {
                cv_text(14, 0, &FONT_S, "MUTE", C_DIM);
            }
            cv_blit(x0, TS_HEAD_Y);
        }
        /* the sound: preset name (user preset, DRUM), cut to the column */
        trk_short_name(c, b);
        while (b[0] && text_w(&FONT_S, b) > 54)
            b[str_len(b) - 1u] = 0;
        sig = str_hash(2u + sel, b);
        if (ui.force || sig != ts.name[c]) {
            ts.name[c] = sig;
            cv_begin(54, 16, C_BLACK);
            cv_text(0, 0, &FONT_S, b, sel ? C_HI : C_DIM);
            cv_blit(x0, TS_NAME_Y);
        }
        /* fader (LEVEL) + meter of the output */
        m = mute ? 0 : meter_px(pk);
        if (m < ts.meter[c] - 3)
            m = ts.meter[c] - 3;                     /* falls ~20 dB/s */
        ts.meter[c] = (uint8_t)(m < 0 ? 0 : m);
        sig = 1u + lvl + ts.meter[c] * 128u + sel * 65536u + (sel && ui.hot_t && ui.hot_col == 1u) * 131072u +
              (t->p[P_MUTE] != 0) * 262144u;
        if (ui.force || sig != ts.fader[c]) {
            int32_t fy = (int32_t)(TS_H - 2u) - (int32_t)lvl * (TS_H - 4) / 127;
            ts.fader[c] = sig;
            cv_begin(12, TS_H, C_BLACK);
            cv_rect(3, 0, 1, TS_H, C_LINE);
            if (lvl) {
                cv_rect(2, fy, 3, TS_H - fy, C_DIM);
                cv_rect(0, fy - 1, 7, 2, (sig & 131072u) ? C_WHITE : sel ? C_HI : C_GRAY);
            } else {
                cv_rect(0, TS_H - 2, 7, 2, C_DIM);
            }
            if (ts.meter[c])
                cv_rect(9, TS_H - ts.meter[c], 3, ts.meter[c], C_AMB);
            cv_blit(x0, TS_Y);
        }
        /* the pattern: one band per step over LEN, a note step as wide as its notes */
        sig = steps_hash(t) * 31u + len * 7u + sel;
        if (ui.force || sig != ts.ov[c]) {
            uint32_t i;
            ts.ov[c] = sig;
            cv_begin(34, TS_H, C_BLACK);
            cv_rect(17, 0, 1, TS_H, C_LINE);
            for (i = 0; i < len; i++) {
                const step_t *s = &t->step[i];
                int32_t r0 = (int32_t)(i * TS_H / len), r1 = (int32_t)((i + 1u) * TS_H / len), h = r1 - r0;
                if (h > 2)
                    h--;                             /* a gap between steps when there is room */
                if (h < 1)
                    h = 1;
                if (step_on(s)) {
                    int32_t w = 2 + 6 * (int32_t)s->n;
                    cv_rect(17 - w / 2, r0, w, h, (s->flags & SF_ACCENT) && sel ? C_WHITE : sel ? C_HI : C_GRAY);
                } else if (s->time == ST_TIE) {
                    cv_rect(16, r0, 3, r1 - r0, C_DIM);
                }
            }
            cv_blit(x0 + 14u, TS_Y);
        }
        /* play head: a small arrow right of the pattern (white while recording) */
        if (song.playing)
            row = ((t->seq_idx % len) * 2u + 1u) * TS_H / (2u * len);
        sig = 1u + row + (st == 1u) * 65536u;
        if (ui.force || sig != ts.mark[c]) {
            int32_t i;
            ts.mark[c] = sig;
            cv_begin(5, TS_H, C_BLACK);
            if (row != 0xFFFFu)
                for (i = -2; i <= 2; i++) {
                    int32_t w = 5 - 2 * (i < 0 ? -i : i);
                    cv_rect(5 - w, (int32_t)row + i, w, 1, st == 1u ? C_WHITE : C_AMB);
                }
            cv_blit(x0 + 49u, TS_Y);
        }
    }
}

/* oscilloscope of the output, triggered on a rising zero crossing */
UI_SMALL static void graph_scope(uint16_t c)
{
    static int16_t snap[SCOPE_N];
    uint32_t w = scope_w, i, trig = 0;
    int32_t py = 50, x, peak = 1500;
    for (i = 0; i < SCOPE_N; i++) {
        snap[i] = scope_buf[(w + i) & (SCOPE_N - 1u)];
        if (snap[i] > peak)
            peak = snap[i];
        else if (-snap[i] > peak)
            peak = -snap[i];
    }
    for (i = 1; i < SCOPE_N - 240u; i++)
        if (snap[i - 1] < 0 && snap[i] >= 0) {
            trig = i;
            break;
        }
    cv_line(0, 50, 239, 50, C_LINE);
    for (x = 0; x < 240; x++) {
        int32_t y = 50 - snap[trig + (uint32_t)x] * 44 / peak;   /* auto-scaled */
        if (x)
            cv_line(x - 1, py, x, y, c);
        py = y;
    }
}

/* Clipper: HOME, the instrument: the sound's name large, its kind and place in the list, its engine; the
 * scope under it (from the top of the graph strip: cv_oy 0) */
UI_SMALL static uint32_t preset_pos(uint32_t *total);
static const char *preset_kind(uint32_t n);
UI_SMALL static void graph_home(uint16_t c)
{
    static int16_t snap[SCOPE_N];
    char name[24], b[24];
    uint32_t total = 0, cur = preset_pos(&total), w = scope_w, i, trig = 0;
    const engine_t *e = ENGINES[TSEL->eng_req % NENGINES];
    const felucca_font_t *f = &FONT_L;
    int32_t x, py = 90, peak = 1500;
    name[0] = 0;
    if (user_of(TSEL) < UP_SLOTS)
        up_name(user_of(TSEL), name);
    else if (e->npresets)
        str_cpy(name, e->presets[TSEL->preset % e->npresets].name, sizeof name);
    if (text_w(f, name) > 228)
        f = &FONT_S;
    cv_text(8, f == &FONT_L ? 0 : 8, f, name, C_WHITE);
    x = cv_text(8, 36, &FONT_S, preset_kind(cur), C_HI);
    fmt_int(b, (int32_t)cur + 1);
    counter_update(&preset_roll, 0, b, -1);
    x = counter_text(x + 8, 36, &FONT_S, b, C_GRAY, &preset_roll);
    b[0] = '/';
    fmt_int(b + 1, (int32_t)total);
    x = cv_text(x, 36, &FONT_S, b, C_GRAY);
#if CLIPPER_SYNTH
    if (hist_cmp_on)                                 /* (0.7) COMPARE: the sound as loaded; else edited since */
        cv_text(x + 8, 36, &FONT_S, "ORIG", C_AMB);
    else if (hist_edited)
        cv_text(x + 8, 36, &FONT_S, "EDITED", C_AMB);
#endif
    cv_text(236 - text_w(&FONT_S, e->name), 36, &FONT_S, e->name, C_HI);
    for (i = 0; i < SCOPE_N; i++) {                  /* the scope, auto-scaled, triggered on a rising zero */
        snap[i] = scope_buf[(w + i) & (SCOPE_N - 1u)];
        if (snap[i] > peak)
            peak = snap[i];
        else if (-snap[i] > peak)
            peak = -snap[i];
    }
    for (i = 1; i < SCOPE_N - 240u; i++)
        if (snap[i - 1] < 0 && snap[i] >= 0) {
            trig = i;
            break;
        }
    cv_line(0, 90, 239, 90, C_LINE);
    for (x = 0; x < 240; x++) {
        int32_t y = 90 - snap[trig + (uint32_t)x] * 30 / peak;
        if (x)
            cv_line(x - 1, py, x, y, c);
        py = y;
    }
}

/* SLOOP 2.4: a page without a graph (EDIT, VOICE, the DEST pages, GLOBAL, MASTER, SYSTEM...): its values
 * large in the empty space, 2 x 2 as the knobs (KNOB 1 2 / KNOB 3 4), the one turned in white; one value
 * alone (FILTER) across the width. The columns (draw_columns, drawn first) fill ui.big_* */
UI_SMALL static void graph_big(void)
{
    uint32_t c, n = 0;
    for (c = 0; c < 4u; c++)
        n += ui.big_l[c][0] != 0;
    if (n > 1u) {
        cv_rect(119, 6, 1, 112, C_LINE);
        cv_rect(6, 62, 228, 1, C_LINE);
    }
    for (c = 0; c < 4u; c++) {
        int32_t x0 = c & 1u ? 126 : 6, y0 = c & 2u ? 64 : 2, x;
        if (!ui.big_l[c][0])
            continue;
        if (n == 1u) {                                  /* one value: in the middle */
            x0 = (240 - text_w(&FONT_L, ui.big_v[c]) - (ui.big_u[c][0] ? text_w(&FONT_S, ui.big_u[c]) + 4 : 0)) / 2;
            y0 = 30;
        }
        cv_text(x0, y0 + 2, &FONT_S, ui.big_l[c], TE_COL[c & 3u]);
        x = counter_text(x0, y0 + 20, &FONT_L, ui.big_v[c], ui.big_c[c] == C_DIM ? C_DIM : ui.big_c[c] == C_WHITE ? C_WHITE : C_HI, &columns[c]);
        if (ui.big_u[c][0])
            cv_text(x + 4, y0 + 34, &FONT_S, ui.big_u[c], C_GRAY);
    }
}

UI_SMALL static void draw_graph(void)
{
    const page_t *pg = cur_page();
    const track_t *t = TSEL;
    uint16_t c = CLIPPER_SYNTH ? C_ACCENT : TE_COL[song.sel & 3u];
    uint32_t sig, top, drum_note = !ui.home && is_drum(t) && !page_for_drum(pg);
    if (!ui.home && pg->graph == GR_TRK) {
        draw_tracks();
        ui.graph_top = 1;                            /* the next graph draws its top rows again */
        return;
    }
    sig = graph_signature();
    int rolling = ui.home && preset_roll.phase;
    if (!ui.home && big_page(pg))
        for (uint32_t k = 0; k < 4; k++)
            rolling |= columns[k].phase;
    if (ui.hot_t && settings.zoom && ui.hot_col < 4)
        rolling |= columns[ui.hot_col].phase;
    if (!rolling && !ui.force && sig == ui.graph_sig)
        return;
    ui.graph_sig = sig;
    cv_begin(240, H_GRAPH, C_BLACK);
    cv_oy = G_OY;
    if (ui.home && CLIPPER_SYNTH) {
        cv_oy = 0;
        graph_home(c);
    } else if (ui.home) {
        graph_scope(c);
    } else if (drum_note) {                          /* a page the drum track has no use for */
        static const char *const L[2] = {"DRUM TRACK", "SEQ  TRACKS  GLO DRUMS"};
        cv_text((240 - text_w(&FONT_S, L[0])) / 2, 26, &FONT_S, L[0], C_HI);
        cv_text((240 - text_w(&FONT_S, L[1])) / 2, 52, &FONT_S, L[1], C_DIM);
    } else {
        switch (pg->graph) {
        case GR_ADSR:
            graph_adsr(t, c);
            break;
        case GR_LFO:
            graph_lfo(t, c);
            break;
        case GR_STEPS:
            graph_steps(t, c);
            break;
        case GR_ROLL:
            cv_oy = 0;
            graph_roll(t, c);
            break;
        case GR_SCALE:
            graph_scale(t, c);
            break;
        case GR_FX:
            graph_fx(t, c);
            break;
        case GR_SLCR:
            graph_slicer(t, c);
            break;
        case GR_BROWSE:
            cv_oy = 0;
            graph_browse();
            break;
        case GR_SLOTS:
            cv_oy = 0;
            graph_slots();
            break;
        case GR_USER:
            cv_oy = 0;
            graph_user();
            break;
#if CLIPPER_SYNTH
        case GR_LAYER:
            graph_layer();
            break;
        case GR_MORPH:
            graph_morph();
            break;
        case GR_FMX:
            graph_fmx();
            break;
        case GR_MATRIX:
            graph_matrix();
            break;
        case GR_HIST:
            graph_hist();
            break;
        case GR_MSEQ:
            graph_mseq();
            break;
#endif
        default:
            if (big_page(pg)) {
                cv_oy = 0;
                graph_big();
            }
            break;
        }
    }
    top = (ui.home && CLIPPER_SYNTH) || (!ui.home && !drum_note && (pg->graph == GR_BROWSE || pg->graph == GR_SLOTS || pg->graph == GR_USER ||
                                     pg->graph == GR_ROLL || big_page(pg)));   /* these draw from the top */
    cv_oy = 0;
    if (ui.hot_t && settings.zoom && !(top && (big_page(pg) || pg->graph == GR_ROLL) && !drum_note)) {   /* (the big values show it already) */                 /* focus (menu ZOOM): the touched value, large and white */
        int32_t x;
        top = 1;
        cv_rect(0, 0, 150, 50, C_BLACK);
        cv_text(4, 0, &FONT_S, ui.focus_l, C_GRAY);
        x = counter_text(4, 16, &FONT_L, ui.focus_v, C_WHITE, &columns[ui.hot_col & 3u]);
        cv_text(x + 4, 30, &FONT_S, ui.focus_u, C_DIM);
    }
    /* graphs keep out of the top G_OY rows: skip them unless something is (or was) there */
    cv_blit_from(0, Y_GRAPH, top || ui.graph_top || ui.force ? 0u : G_OY);
    ui.graph_top = (uint8_t)top;
}

UI_SMALL static void draw_foot(void)
{
    char ti[20];
    const track_t *t = TSEL;
    uint32_t sig;
    uint32_t bank = ui.bank;
    int show_cursor = song.seq_mode;
#if !CLIPPER_SYNTH
    char number[8];
    page_title(ti, number);
    if (number[0]) {
        str_cpy(ti + str_len(ti), " ", 2);
        str_cpy(ti + str_len(ti), number, 20 - str_len(ti));
    }
#else
    str_cpy(ti, "HOME", sizeof ti);
    if (ui.menu || monitor_open) {
        show_cursor = 0;
        if (song.playing && t->seq_idx < NSTEP)
            bank = t->seq_idx / 16u;
    }
#endif
    {   /* step markers: the playhead only when it is in the shown bank, the cursor only in SEQ */
        uint32_t ph = song.playing && t->seq_idx / 16u == bank ? t->seq_idx : 0xFFu;
        sig = str_hash(0x9E3779B9u, ti) + song.sel * 13131u + ph * 97u + (show_cursor ? ui.cursor : 0xFFu) * 3001u + steps_hash(t) +
              bank * 7u + (uint32_t)t->p[P_SLEN] * 13u;
    }
#if CLIPPER_SYNTH
    int hint = ui.hot_t && ui.hot_col < 4 && ui.big_l[ui.hot_col][0];
    const char *description = hint ? control_name(ui.hot_col) : "";
    sig = str_hash(sig, page_number);
    sig = str_hash(sig, description) ^ (hint ? (ui.hot_col + 1u) << 24 : 0u);
    sig ^= ((uint32_t)song.octave << 15) ^ ((uint32_t)t->p[P_AHOLD] << 19);
#endif
    if (!ui.force && sig == ui.foot_sig)
        return;
    ui.foot_sig = sig;
    cv_begin(240, H_FOOT, C_BLACK);
    {
        uint32_t i;
        for (i = 0; i < 16u; i++) {                   /* row 1: the cursor's bank as 16 thin bars */
            uint32_t si = bank * 16u + i;
            int32_t sx = 6 + (int32_t)i * 14 + (int32_t)(i / 4u) * 4;
            const step_t *st = &t->step[si];
            if (si >= (uint32_t)t->p[P_SLEN])
                continue;
            if (step_on(st))
                cv_rect(sx, 2, 2, 9, CLIPPER_SYNTH ? C_ACCENT : TE_COL[song.sel & 3u]);
            else
                cv_rect(sx, 10, 1, 1, C_DIM);
            if ((song.playing && si == t->seq_idx) || (show_cursor && si == ui.cursor))
                cv_rect(sx - 1, 13, 3, 3, C_WHITE);
        }
    }
#if CLIPPER_SYNTH
    int number_x = 236 - text_w(&FONT_S, page_number);
    cv_text(number_x, 20, &FONT_S, page_number, TE_G4);
    if (hint) {
        char knob[] = "K1";
        knob[1] += ui.hot_col;
        cv_text(5, 20, &FONT_S, knob, TE_COL[ui.hot_col]);
        char caption[26];
        str_cpy(caption, description, (number_x - 36) / 8 + 1);
        cv_text(32, 20, &FONT_S, caption, C_WHITE);
    } else if (ui.menu || monitor_open || !ui.home) {
        if (song.octave) {
            char oct[8];
            fmt_int(oct, song.octave);
            cv_text(5, 20, &FONT_S, "OCT", C_GRAY);
            cv_text(37, 20, &FONT_S, oct, C_HI);
        }
        if (t->p[P_AHOLD])
            cv_text(number_x - 40, 20, &FONT_S, "HOLD", C_HI);
    } else
#endif
        cv_text(236 - text_w(&FONT_S, ti), 20, &FONT_S, ti, C_GRAY);
    cv_blit(0, Y_FOOT);
}
UI_SMALL static void draw_columns(void)
{
    uint32_t c;
    char val[12];
    const char *unit;
    if (ui.home) {
        for (c = 0; c < 4u; c++) {
            int16_t *vp;
            const param_desc_t *d = home_param(c, &vp);
            param_format(d, *vp, val, &unit);
            draw_param_column(c, d, *vp, val, unit, 1);
        }
        return;
    }
    if (is_drum(TSEL) && !page_for_drum(cur_page())) {   /* "DRUM TRACK" (the graph says so) */
        for (c = 0; c < 4u; c++)
            draw_column(c, "", "", "", C_HI, -1, ICON_AUTO);
        return;
    }
    if (cur_page()->scope == SC_TRK) {                 /* TRACK LEVEL LEN PAN of the selected track */
        const track_t *t = TSEL;
        uint32_t lvl = trk_level(song.sel);
        fmt_int(val, (int32_t)song.sel + 1);
        draw_column(0, "TRACK", val, "/4", VAL(0u), (int32_t)song.sel * 1000 / (NTRK - 1), ICON_AUTO);
        if (!lvl || t->p[P_MUTE]) {                    /* (MUTE: a turn of KNOB 2 unmutes, tracks_edit) */
            str_cpy(val, "MUTE", 12);
            unit = "";
        } else if (is_drum(t)) {
            fmt_int(val, (int32_t)lvl);
            unit = "";
        } else {
            param_format(&TP[P_LEVEL], (int32_t)lvl, val, &unit);
        }
        draw_column(1, "LEVEL", val, unit, lvl && !t->p[P_MUTE] ? VAL(1u) : C_DIM, (int32_t)lvl * 1000 / 127, ICON_AUTO);
        param_format(&TP[P_SLEN], t->p[P_SLEN], val, &unit);
        draw_column(2, "LEN", val, unit, VAL(2u), RATIO(&TP[P_SLEN], t->p[P_SLEN]), ICON_AUTO);
        param_format(&TP[P_PAN], t->p[P_PAN], val, &unit);
        draw_param_column(3, &TP[P_PAN], t->p[P_PAN], val, unit, 1);
        return;
    }
    if (cur_page()->graph == GR_BROWSE) {
        uint32_t total, cur = preset_pos(&total);
        char u[8];
        fmt_int(val, (int32_t)cur + 1);
        str_cpy(u, "/", 8);
        fmt_int(u + 1, (int32_t)total);
        if (br_eng != BR_ALL) {                          /* (1.0) the place in the engine's sounds */
            uint32_t pos, c = br_count(&pos);
            fmt_int(val, (int32_t)pos + 1);
            fmt_int(u + 1, (int32_t)c);
        }
        draw_column(0, "No.", val, u, VAL(0u), -1, ICON_NONE);
        draw_column(1, "ENG", br_eng == BR_ALL ? "ALL" : br_eng == NENGINES ? "USER" : ENGINES[br_eng]->name, "", VAL(1u), -1,
                    br_eng < NENGINES ? engine_icon(ENGINES[br_eng]->name) : ICON_NONE);   /* (1.0: the filter) */
        draw_column(2, "", "", "", C_HI, -1, ICON_AUTO);
        draw_column(3, "FAV", fav_has(fav_key()) ? "ON" : "--", "", VAL(3u), -1, ICON_NONE);   /* (0.7) KNOB 4 */
        return;
    }
    if (cur_page()->graph == GR_USER) {                  /* SLOT, then three GO buttons */
        int used = up_used(ui.uslot);
        up_slot_label(val, ui.uslot);
        draw_column(0, "SLOT", val, "", VAL(0u), (int32_t)ui.uslot * 1000 / (int32_t)(UP_SLOTS - 1u), ICON_AUTO);
        draw_column(1, "LOAD", "--", "", used ? C_HI : C_DIM, -1, ICON_AUTO);
        draw_column(2, "ERASE", "--", "", used ? C_HI : C_DIM, -1, ICON_AUTO);
        draw_column(3, "SAVE", "--", "", C_HI, -1, ICON_AUTO);
        return;
    }
    if (cur_page()->scope == SC_STEP) {                 /* (1.0, SLOOP 2.7.2) NOTES: NOTE PITCH LEN MOVE of the note under edit */
        const step_t *st = &TSEL->step[ui.cursor];
        char sn[8], sl[8], u[8], ln[8];
        int on = step_on(st);
        uint32_t k = on ? ui.note_k % st->n : 0u;
        fmt_int(sn, (int32_t)ui.cursor + 1);
        str_cpy(sl, "/", 8);
        fmt_int(sl + 1, TSEL->p[P_SLEN]);
        draw_column(0, "NOTE", sn, sl, VAL(0u), -1, ICON_AUTO);
        u[0] = 0;
        if (on) {
            note_name(val, st->note[k]);
            if (st->n > 1u) {                             /* a chord: which of its notes */
                fmt_int(u, (int32_t)k + 1);
                str_cpy(u + str_len(u), "/", 2);
                fmt_int(u + str_len(u), st->n);
            }
        } else {
            str_cpy(val, "--", 12);
        }
        draw_column(1, "PITCH", val, u, on ? VAL(1u) : C_DIM, -1, ICON_AUTO);
        if (on)
            fmt_int(ln, (int32_t)note_span(TSEL, ui.cursor));
        else
            str_cpy(ln, "--", 8);
        draw_column(2, "LEN", ln, on ? "STEP" : "", on ? VAL(2u) : C_DIM, -1, ICON_AUTO);
#if CLIPPER_SYNTH
        draw_column(3, "MOVE", on ? sn : "--", on ? "STEP" : "", on ? VAL(3u) : C_DIM, -1, ICON_SLIDE);
#else
        draw_column(3, "FORCE", on ? FORCE_N[note_force(st, k)] : "--", "", on ? VAL(3u) : C_DIM, -1, ICON_AUTO);
#endif
        return;
    }
    for (c = 0; c < 4u; c++) {
        int16_t *vp;
#if CLIPPER_SYNTH
        int16_t display;
        const param_desc_t *d = control_desc(c, &vp, &display);
#else
        const param_desc_t *d = page_desc(cur_page(), c, &vp);
#endif
        if (!d || !d->label || d->label[0] == '-') {
            draw_column(c, "", "", "", C_HI, -1, ICON_AUTO);
            continue;
        }
        if (cur_page()->id[c] == G_INFO && cur_page()->scope == SC_GLOBAL && (fm1_ms / 1500u) % 3u) {
            /* 0.5.1, the crackle hunt: the column turns CPU (or USB) -> LATE -> PEAK every 1.5 s. LATE: audio halves
             * rendered too late since power-on (each one a click); PEAK: the worst half of the last 4.5 s, % of its
             * time (render + the USB audio nested in it; over 100: late) */
            static uint8_t peak_shown;
            if ((fm1_ms / 1500u) % 3u == 1u) {
                fmt_int(val, (int32_t)diag_late);
                draw_column(c, "LATE", val, "", diag_late ? C_HI : VAL(c), -1, ICON_AUTO);
                peak_shown = 0;
            } else {
                static uint32_t pk;
                if (!peak_shown)
                    pk = diag_peak, diag_peak = 0, peak_shown = 1;   /* (one window's worth, then afresh) */
                fmt_int(val, (int32_t)pk);
                draw_column(c, "PEAK", val, "%", VAL(c), -1, ICON_AUTO);
            }
            continue;
        }
        if (cur_page()->id[c] == G_INFO && cur_page()->scope == SC_GLOBAL && !usb.config) {   /* not connected: the
                                                       * USB status instead of the CPU (2.4: MIDI is MIDI OUT, ROUT is IN) */
            str_cpy(val, !usb.up ? "OFF" : usb.config ? "MIDI" : usb.setups ? "ENUM" : usb.sof_seen ? "BUS" : "WAIT", 12);
            unit = "USB";
            draw_column(c, "USB", val, unit, C_HI, -1, ICON_AUTO);
            continue;
        }
        if (cur_page()->id[c] == G_INFO && cur_page()->scope == SC_GLOBAL) {
            fmt_int(val, (int32_t)(song.cpu_q8 * 100u / 256u));
            unit = "%";
        } else {
            param_format(d, *vp, val, &unit);
        }
        int vertical = 0;
#if CLIPPER_SYNTH
        vertical = control_page(cur_page());
        if (vertical && d->names == N_GO) val[0] = 0;
        else if (vertical && choice_count(d) > 1) {
            int n = choice_count(d);
            fmt_int(val, choice_index(d, *vp, n) + 1);
            str_cpy(val + str_len(val), "/", 2);
            fmt_int(val + str_len(val), n);
            unit = "";
        }
#endif
        int gauge = !vertical && !(d->fmt == F_ENUM && d->max < 2);
        draw_param_column(c, d, *vp, val, unit, gauge);
    }
}


/* the UI's timers, once a frame whatever the screen (a message, the BPM highlight, an armed GO, the
 * white value of the knob just turned) */
UI_SMALL static void ui_timers(void)
{
    if (ui.msg_t)
        ui.msg_t--;
    if (ui.bpm_t)
        ui.bpm_t--;
    if (ui.arm_t && !--ui.arm_t)
        ui.arm = 0;
    if (ui.hot_t)
        ui.hot_t--;
}

UI_SMALL static void vis_draw(void);                     /* ui_vis.c */
UI_SMALL static int vis_shown(void);
static uint8_t vis_on, vis_shown_last, vis_name_t;   /* the visualiser (ui_vis.c): on, drawn last frame, its name's time */
#if CLIPPER_SYNTH
/* A single left scale with at least one dark row between ticks.
 * Reduce dense ranges only for display, keeping both selector endpoints. */
UI_SMALL static void fader_ticks(int count, int percent)
{
    if (count < 2)
        return;
    int divisions = percent ? 50 : count - 1;
    while (divisions > 54)
        divisions = (divisions + 1) / 2;
    for (int step = percent; step <= divisions; step++) {
        int y = 116 - (108 * step + divisions / 2) / divisions;
        int major = divisions <= 24 || step % (percent ? 5 : 4) == 0 || step == divisions;
        int width = major ? 5 : 3;
        cv_rect(18 - width, y, width, 1, major ? TE_G3 : TE_G2);
    }
}

/* Labels and values live in the regular column header. Keep the fader
 * centered on the same 60 px column, including on the mixer. */
UI_SMALL static void fader_column(uint32_t k, int32_t ratio, int count, int percent, int bipolar)
{
    /* Display only. By default close 40% of the remaining pixel distance per frame,
     * rounding up so the last pixel settles. Never animate between pages. */
    static struct {
        uint32_t frame, page;
        int32_t pos, scale;
        uint16_t handle;
    } motion[4];
    uint32_t page = monitor_open ? NPAGES : ui.page;
    int32_t target = ratio < 0 ? -1 : 116 - (108 * clamp(ratio, 0, 1000) + 500) / 1000;
    int32_t old = motion[k].pos, pos = target;
    int scale = bipolar ? 10000 + count : percent ? -count : count;
    int continuous = motion[k].page == page && motion[k].scale == scale && ui.frame - motion[k].frame == 1u;
    motion[k].scale = scale;
    if (continuous && old >= 0 && target >= 0)
        pos = ease_pixel(old, target);
    motion[k].page = page;
    motion[k].frame = ui.frame;
    motion[k].pos = pos;
    int muted = monitor_open && !monitor_enabled(k);
    uint16_t fill = muted ? TE_G3 : TE_COL[k];
    uint16_t handle = muted ? TE_G4 : ui.hot_t && ui.hot_col == k ? C_WHITE : TE_MID[k];
    if (continuous && pos == old && motion[k].handle == handle && !ui.force)
        return;
    motion[k].handle = handle;
    cv_begin(60, H_GRAPH, C_BLACK);
    if (pos >= 0) {
        /* Inset the end rows after filling so the colour follows the
         * same rounded outline at every level. */
        cv_rect(24, 8, 12, 108, TE_G2);
        int zero = bipolar ? 62 : !monitor_open && filter_side(cur_page(), k) > 0 ? 8 : 116;
        if (pos < zero) cv_rect(24, pos, 12, zero - pos, fill);
        if (pos > zero) cv_rect(24, zero, 12, pos - zero, fill);
        if (bipolar) cv_rect(22, zero, 16, 1, TE_G4);
        for (int edge = 0; edge < 2; edge++) {
            int inset = 2 - edge;
            for (int side = 0; side < 2; side++) {
                int x = side ? 36 - inset : 24;
                cv_rect(x, 8 + edge, inset, 1, C_BLACK);
                cv_rect(x, 115 - edge, inset, 1, C_BLACK);
            }
        }
        fader_ticks(count, percent);
        cv_rect(21, pos - 2, 18, 4, handle);
        cv_rect(20, pos - 1, 20, 2, handle);
    }
    cv_blit(60 * k, Y_GRAPH);
}

UI_SMALL static void draw_controls(void)
{
    for (uint32_t k = 0; k < 4; k++) {
        int16_t *vp;
        int16_t display;
        const param_desc_t *d = control_desc(k, &vp, &display);
        if (!d || !vp || !d->label || d->label[0] == '-' || d->min >= d->max) {
            fader_column(k, -1, 0, 0, 0);
            continue;
        }
        int n = choice_count(d);
        if (n > 1) {
            draw_choices(k, d, *vp, n);
            continue;
        }
        int percent = d->fmt == F_PCT;
        int bipolar = bipolar_param(d);
        int ratio = slider_ratio(d, *vp);
        fader_column(k, ratio, percent ? 100 : d->max - d->min + 1, percent, bipolar);
    }
}

UI_SMALL static void draw_monitor(void)
{
    if (ui.force) {
        cv_begin(240, Y_GRAPH, C_BLACK);
        cv_rect(0, H_HEAD, 240, 1, C_LINE);
        for (int x = 59; x < 179; x += 60)
            cv_rect(x, H_HEAD + 4, 1, Y_SEP_END - H_HEAD - 4, C_LINE);
        cv_blit(0, 0);
        lcd_fill(60 * MON_COUNT, Y_GRAPH, 240 - 60 * MON_COUNT, H_GRAPH, C_BLACK);
        lcd_fill(0, Y_GRAPH + H_GRAPH, 240, Y_FOOT - Y_GRAPH - H_GRAPH, C_BLACK);
        lcd_fill(0, Y_FOOT - 2, 240, 1, C_LINE);
    }
    draw_head();
    for (uint32_t ch = 0; ch < MON_COUNT; ch++) {
        char value[8];
        fmt_int(value, monitor_pct[ch]);
        draw_column(ch, ch ? "USB" : "SYNTH", value, "%", monitor_enabled(ch) ? VAL(ch) : C_DIM, -1, ch ? ICON_MIDI : ICON_WAVE);
        fader_column(ch, monitor_pct[ch] * 10, 100, 1, 0);
    }
    static const char *const sources[] = {"SYNTH", "USB", "BOTH"};
    static const param_desc_t source = PE("SRC", sources, MON_SYNTH);
    char pos[] = "1/3";
    pos[0] += monitor_source;
    draw_column(2, source.label, pos, "", VAL(2), -1, ICON_MIX);
    draw_choices(2, &source, monitor_source, MON_BOTH + 1);
}
#endif

static uint32_t master_since;
UI_SMALL static void master_changed(uint32_t value)
{
    master_since = fm1_ms;
    master_bar = value + 1;
}

UI_SMALL static void ui_draw(void)
{
    if (master_bar && fm1_ms - master_since >= 1000u)
        master_bar = 0;
    uint8_t shift = fm1_in.shift;
    if (shift != cv_shift) {
        cv_shift = shift;
        ui.force = 1;
    }
    ui.frame++;
#if CLIPPER_SYNTH
    if (monitor_open && !ui.menu) {
        draw_monitor();
        draw_foot();
        ui_timers();
        ui.force = 0;
        return;
    }
#endif
    if (!ui.home && page_hidden(ui.page)) {            /* (0.6: the sound left FMX on one of its pages) */
        ui.page = (uint8_t)page_first(PAGES[ui.page].fam);
        page_entered();
    }
    pads_tick();
    if (rec_go) {                                       /* the take started: say so */
        rec_go = 0;
        ui_message("RECORDING");
    }
    if (ft_bars) {                                      /* a free take closed: the loop it made */
        char m[24];
        uint32_t n = ft_bars;
        ft_bars = 0;
        if (n == 0xFFu) {
            ui_message("TAKE DROPPED");
        } else {
            str_cpy(m, n == 1u ? "LOOP 1 BAR " : n == 2u ? "LOOP 2 BARS " : "LOOP 4 BARS ", sizeof m);
            fmt_int(m + str_len(m), song.g[G_BPM]);
            str_cpy(m + str_len(m), " BPM", sizeof m - str_len(m));
            ui_message(m);
        }
    }
    if (er_flash) {                                     /* EDIT + key took something out */
        er_flash = 0;
        if (!ui.msg_t)
            ui_message("ERASED");
    }
    if (!ui.menu && (ui.layer != LY_PLAY || ui.hold_kind)) {   /* a layer held / a hold to confirm */
        if (ui.hold_kind)
            hold_screen_draw();
        else
            layer_screen_draw();
        ui_timers();
        ui.force = 0;
        return;
    }
    if (layer_shown) {                                  /* back to the page */
        layer_shown = 0;
        lcd_fill(0, 0, 240, 240, C_BLACK);
        ui.force = 1;
    }
    if ((rec_wait || ft_on) && !ui.menu && !on_song_page()) {   /* armed / free take */
        rec_screen_draw();
        ui_timers();
        ui.force = 0;
        return;
    }
    if (rec_shown) {                                    /* back to the page */
        rec_shown = 0;
        lcd_fill(0, 0, 240, 240, C_BLACK);
        ui.force = 1;
    }
#if FELUCCA_ARRANGER
    if (!ui.menu && on_song_page()) {
        song_screen_draw();
        ui_timers();
        ui.force = 0;
        return;
    }
#endif
    if (ui.menu) {
        draw_menu();
        ui_timers();
        ui.force = 0;
        return;
    }
    if (vis_shown()) {                                  /* the visualiser over the TRACKS screen */
        vis_draw();
        ui_timers();
        ui.force = 0;
        return;
    }
    if (vis_shown_last) {                               /* back from it */
        vis_shown_last = 0;
        vis_on = 0;
        lcd_fill(0, 0, 240, 240, C_BLACK);
        ui.force = 1;
    }
    if (!ui.home && cur_page()->scope == SC_TRK) {
        studio_tracks_draw();
        ui_timers();
        ui.force = 0;
        return;
    }
    if (on_drum_page()) {
        drum_screen_draw();
        ui_timers();
        ui.force = 0;
        return;
    }
    cursor_fix();
    if (ui.force)
        draw_frame();
    felucca_dbg.stage = 3;
    draw_head();
    felucca_dbg.stage = 4;
    draw_columns();
    felucca_dbg.stage = 5;
#if CLIPPER_SYNTH
    if (!ui.home && control_page(cur_page()))
        draw_controls();
    else
#endif
        draw_graph();
    ui_timers();
    felucca_dbg.stage = 6;
    draw_foot();
    ui.force = 0;
}
