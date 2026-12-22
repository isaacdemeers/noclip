/* SPDX-License-Identifier: GPL-3.0-only */
/* NOCLIP controls, included by ui_draw.c. Read the same descriptors as the
 * encoders. Choices are presentation only, including bucketed INSERT values. */
/* Two panel controls share one signed DJ filter at each signal stage.
 * Keep the original data format, sequencer locks and MIDI mapping. */
UI_SMALL static int filter_side(const page_t *pg, uint32_t k)
{
    if (pg->scope == SC_GLOBAL && pg->id[k] == G_FILT)
        return k == 1 ? -1 : 1;
    if (pg->scope == SC_TRACK && pg->id[k] == P_TFLT)
        return k == 0 ? -1 : 1;
    return 0;
}

static const param_desc_t *filter_display(int side, int raw, int16_t *value)
{
    static const param_desc_t lp = {"LP", F_PCT, 0, FILTER_MAX, 0, 0, 0};
    static const param_desc_t hp = {"HP", F_PCT, 0, FILTER_MAX, FILTER_MAX, 0, 0};
    int bus = cur_page()->scope == SC_GLOBAL ? FILTER_BUS : FILTER_FX;
    *value = side < 0 ? clamp(-raw, 0, FILTER_MAX) : FILTER_MAX - filter_hp(bus, raw);
    return side < 0 ? &lp : &hp;
}

static const param_desc_t *control_desc(uint32_t k, int16_t **vp, int16_t *display)
{
    const param_desc_t *d = page_desc(cur_page(), k, vp);
    int side = filter_side(cur_page(), k);
    if (side && d && *vp) {
        d = filter_display(side, **vp, display);
        *vp = display;
    }
    return d;
}

UI_SMALL static int control_page(const page_t *pg)
{
    if (pg->fam == FAM_FX || pg->graph == GR_ARP) return 1;
    return pg->graph == GR_NONE && pg->scope != SC_SONG && pg->scope != SC_DRUM;
}

UI_SMALL static int is_toggle(const param_desc_t *d)
{
    return d->fmt == F_ONOFF || d->names == N_ONOFF;
}

UI_SMALL static int choice_count(const param_desc_t *d)
{
    if (is_toggle(d)) return 2;
    if (!d->names) return 0;
    if (d->fmt == F_ENUM) return d->max - d->min + 1;
    int n = 0;
    if (d->fmt == F_INT)
        while (d->names[n]) n++;
    return n;
}

UI_SMALL static int choice_index(const param_desc_t *d, int v, int count)
{
    return (clamp(v, d->min, d->max) - d->min) * count / (d->max - d->min + 1);
}

UI_SMALL static void choice_highlight(int y, uint16_t color)
{
    cv_rect(1, y + 3, 58, 14, color);
    cv_rect(2, y + 1, 56, 18, color);
    cv_rect(4, y, 52, 20, color);
}

/* A brief press and release on a clockwise detent. The idle chevrons
 * advance in a short wave, then rest. Only repaint on animation steps. */
static uint32_t go_press[4];
UI_SMALL static void go_feedback(uint32_t k)
{
    go_press[k] = ui.frame + 1;
}

UI_SMALL static int go_phase(uint32_t k)
{
    uint32_t elapsed = ui.frame - go_press[k];
    if (go_press[k] && elapsed < 10)
        return elapsed < 4 ? 6 : elapsed < 7 ? 5 : 4;
    unsigned tick = (ui.frame / 4u) % 24u;
    return tick < 3 ? tick + 1 : 0;
}

/* Scroll and move the highlight independently. Neither feeds back into the
 * encoder value. Skip animation when entering a page or changing lists. */
UI_SMALL static void draw_choices(uint32_t k, const param_desc_t *d, int v, int count)
{
    static struct {
        const param_desc_t *desc;
        uint32_t page, frame;
        int offset, marker, count, phase;
    } state[4];
    int phase = d->names == N_GO ? go_phase(k) : 0;
    int selected = choice_index(d, v, count);
    int rows = count < 5 ? count : 5;
    int first = clamp(selected - 2, 0, count - rows);
    int top = (H_GRAPH - 22 * 5) / 2;
    int offset = first * 22, marker = top + (selected - first) * 22;
    int continuous = state[k].desc == d && state[k].page == ui.page &&
                     state[k].count == count && ui.frame - state[k].frame == 1u;
    state[k].frame = ui.frame;
    if (continuous) {
        offset = ease_pixel(state[k].offset, offset);
        marker = ease_pixel(state[k].marker, marker);
        if (!ui.force && phase == state[k].phase && offset == state[k].offset && marker == state[k].marker)
            return;
    }
    state[k].phase = phase;
    state[k].desc = d;
    state[k].count = count;
    state[k].page = ui.page;
    state[k].offset = offset;
    state[k].marker = marker;
    cv_begin(60, H_GRAPH, C_BLACK);
    if (d->names == N_GO) {
        static const int8_t travel[] = {0, 2, 4, 2, 2, 5, 6};
        int y = top + (phase == 6 ? 2 : phase == 5);
        int x = 33 + travel[phase];
        uint16_t ink = phase == 6 ? TE_COL[k] : C_BLACK;
        choice_highlight(y, phase == 6 ? C_WHITE : TE_COL[k]);
        cv_text(10 + (phase >= 5 ? 2 : 0), y + 2, &FONT_S, "GO", ink);
        for (int j = -4; j <= 4; j++) {
            int dx = 4 - (j < 0 ? -j : j);
            cv_rect(x + dx, y + 10 + j, 3, 1, ink);
            cv_rect(x + 6 + dx, y + 10 + j, 3, 1, ink);
        }
    } else {
        const char *const *names = is_toggle(d) ? N_ONOFF : d->names;
        int accents = names == MENU_COLORS;
        choice_highlight(marker, accents ? C_WHITE : TE_COL[k]);
        for (int i = offset / 22; i < count && i <= offset / 22 + rows; i++) {
            int y = top + i * 22 - offset + 2;
            char s[8];
            str_cpy(s, names[i], sizeof s);
            int x = 30 - text_w(&FONT_S, s) / 2;
            if (accents) {
                cv_rect(5, y + 4, 8, 8, C_BLACK);
                cv_rect(6, y + 5, 6, 6, ACCENTS[i]);
                x = 15;
            }
            /* Invert only the glyph rows the moving selector overlaps. */
            int a = clamp(marker - y, 0, FONT_S.h);
            int b = clamp(marker + 20 - y, 0, FONT_S.h);
            if (a) cv_text_rows(x, y, &FONT_S, s, TE_G4, 0, a);
            if (b > a) cv_text_rows(x, y, &FONT_S, s, C_BLACK, a, b);
            if (b < FONT_S.h) cv_text_rows(x, y, &FONT_S, s, TE_G4, b, FONT_S.h);
        }
        if (offset > 0) {
            cv_rect(0, 0, 60, 6, C_BLACK);
            cv_rect(26, 2, 8, 2, TE_G3);
        }
        if (offset < (count - rows) * 22) {
            cv_rect(0, H_GRAPH - 6, 60, 6, C_BLACK);
            cv_rect(26, H_GRAPH - 4, 8, 2, TE_G3);
        }
    }
    cv_blit(k * 60, Y_GRAPH);
}

/* Longer captions for the short labels on the panel. */
static const char *control_name(uint32_t k)
{
    if (ui.menu) return menu_caption(k);
    if (monitor_open) return k == 2 ? "AUDIO SOURCE" : k ? "USB VOLUME" : "SYNTH VOLUME";
    const char *label = ui.big_l[k];
    const page_t *pg = cur_page();
    if (!ui.home) {
        int side = filter_side(pg, k);
        if (side) return side < 0 ? "LOW PASS FILTER" : "HIGH PASS FILTER";
        if (pg->graph == GR_ARP) {
            static const char *const names[] = {"ARPEGGIO MODE","ARPEGGIO RATE","OCTAVE RANGE","GATE LENGTH"};
            return names[k];
        }
        if (str_eq(pg->title, "SYSTEM")) {
            static const char *const names[] = {"MIDI OUTPUT","CLOCK SOURCE","MIDI INPUT","SYSTEM STATUS"};
            return names[k];
        }
        if (str_eq(pg->title, "REVERB")) {
            static const char *const names[] = {"REVERB TYPE","ROOM SIZE","DAMPING","PRE-DELAY"};
            return names[k];
        }
        if (str_eq(pg->title, "DLY")) {
            static const char *const names[] = {"DELAY TIME","FEEDBACK","DELAY COLOR","DELAY MIX"};
            return names[k];
        }
        if (str_eq(pg->title, "DLY 2")) return "DELAY MODE";
        if (str_eq(pg->title, "CHORUS")) return k ? "CHORUS DEPTH" : "CHORUS RATE";
        if (str_eq(pg->title, "EQ+COMP")) {
            static const char *const names[] = {"LOW GAIN","MID GAIN","HIGH GAIN","COMPRESSOR"};
            return names[k];
        }
        if (str_eq(pg->title, "MIDI")) {
            static const char *const names[] = {"MIDI INPUT CHANNEL","MIDI OUTPUT CHANNEL","PITCH BEND RANGE","LOCAL CONTROL"};
            return names[k];
        }
        if (str_eq(pg->title, "MIDI 2")) {
            static const char *const names[] = {"PROGRAM CHANGE","CONTROLLER OUTPUT","BREATH CONTROL",""};
            return names[k];
        }
        if (str_eq(pg->title, "MOD")) {
            static const char *const names[] = {"VELOCITY TO FILTER","MOD WHEEL DESTINATION","AFTERTOUCH DESTINATION",""};
            return names[k];
        }
    }
    static const char *const names[][2] = {
        {"ATK","ATTACK"},{"DEC","DECAY"},{"SUS","SUSTAIN"},{"REL","RELEASE"},
        {"PHS","PHASE"},{"WAVE","WAVEFORM"},{"FLT","FILTER"},{"FILT","FILTER"},
        {"PIT","PITCH"},{"SHP","SHAPE"},{"AMP","AMPLITUDE"},{"MODL","FILTER MODEL"},
        {"CUT","FILTER CUTOFF"},{"RES","RESONANCE"},{"DST","DISTORTION"},
        {"CHO","CHORUS"},{"DLY","DELAY"},{"REV","REVERB"},{"INSRT","INSERT TYPE"},
        {"VCE","VOICE MODE"},{"GLD","GLIDE TIME"},{"GLMOD","GLIDE MODE"},
        {"PRIO","NOTE PRIORITY"},{"DTUNE","DETUNE"},{"ALLOC","VOICE ALLOCATION"},
        {"SPRED","STEREO SPREAD"},{"VINTG","VINTAGE"},{"BRITE","BRIGHTNESS"},
        {"TIMBR","TIMBRE"},{"MOTN","MOTION"},{"BPM","TEMPO"},{"SWG","SWING"},
        {"SCL","SCALE"},{"TRN","TRANSPOSE"},{"ORD","NOTE ORDER"},{"OCT","OCTAVES"},
        {"LEN","LENGTH"},{"DIV","STEP DIVISION"},{"PROB","PROBABILITY"},
        {"LVL","LEVEL"},{"ALG","ALGORITHM"},{"SMTH","SMOOTHING"},{"FDBK","FEEDBACK"},
        {"SRC","SOURCE"},{"AMT","AMOUNT"},{"CLICK","METRONOME"},{"VLEAD","VOICE LEADING"},
        {"LPF","LOW PASS FILTER"},{"M1","MACRO 1"},{"M2","MACRO 2"},{"M3","MACRO 3"},{"M4","MACRO 4"}
    };
    for (uint32_t i = 0; i < NELEM(names); i++)
        if (str_eq(label, names[i][0])) return names[i][1];
    return label;
}
