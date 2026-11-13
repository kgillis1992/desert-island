/* SPDX-License-Identifier: GPL-3.0-only */
#include "cr_di_screen.h"
#if CR_DESERT_ISLAND
/* gfx.c provides the canvas, colours and native fonts. All text is clipped
 * to its card. No theme, engine, transport or mutable UI state is read. */

#define DI_COL_CARD      0x0886u
#define DI_COL_CARD_HI   0x10C9u
#define DI_COL_BORDER    0x2498u
#define DI_COL_HDR       0x0865u
#define DI_COL_WHITE     0xFFFFu
#define DI_COL_GOLD      0xFF20u
#define DI_COL_MUTED     0x8410u
#define DI_COL_CYAN      0x9FF3u
#define DI_COL_HI_BG     0x5200u
#define DI_COL_HI_FG     0xFFE0u

static const char *const di_note_names[12] = {
    "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"
};

static cr_di_slot_t di_prev_slots[11];
static int8_t di_prev_selected = -2;
static uint8_t di_changed_mask;
static uint8_t di_changed_ttl;

static void di_screen_text_bg(int x, int y, int top, const char *s, int width, uint16_t fg, uint16_t bg)
{
    cv_text_fit(x, y - top, &AF_S, s, fg, bg, width);
}

static void di_screen_text(int x, int y, int top, const char *s, int width, uint16_t fg)
{
    di_screen_text_bg(x, y, top, s, width, fg, 0);
}

/* Device-safe text helpers (no libc on the device: snprintf fails to link there). Bounded; always NUL-terminated. */
static void di_cat(char *out, unsigned n, const char *s)
{
    unsigned i = 0;
    if (!n) return;
    while (out[i] && i + 1 < n) i++;
    while (s && *s && i + 1 < n) out[i++] = *s++;
    out[i] = 0;
}

static void di_uint(char *out, unsigned n, unsigned v)
{
    char t[12], r[12];
    unsigned k = 0, j;
    do { t[k++] = (char)('0' + v % 10); v /= 10; } while (v && k < sizeof t - 1);
    for (j = 0; j < k; j++) r[j] = t[k - 1 - j];
    r[k] = 0;
    di_cat(out, n, r);
}

static void di_chr(char *out, unsigned n, char c)
{
    char b[2] = {c, 0};
    di_cat(out, n, b);
}

static void di_screen_chord(const cr_di_slot_t *p, char *out, unsigned n)
{
    static const char *const q[CR_Q_COUNT] = {
        "", "dim", "m", "", "sus", "+", "5", "m4", "6/3", "6/5", "m6/3", "m6/5", "7b9"
    };
    /* Extension numbers are explicit and deterministic, including unusual masks. */
    if (n) out[0] = 0;
    di_cat(out, n, di_note_names[p->root_pc % 12u]);
    di_cat(out, n, q[p->quality < CR_Q_COUNT ? p->quality : 0]);
    di_cat(out, n, p->ext & 1 ? "6" : "");
    di_cat(out, n, p->ext & 2 ? "7" : "");
    di_cat(out, n, p->ext & 4 ? "M7" : "");
    di_cat(out, n, p->ext & 8 ? "9" : "");
}

static const char *di_quality_label(uint8_t q)
{
    static const char *const ql[CR_Q_COUNT] = {
        "-", "dim", "min", "maj", "sus", "aug", "5", "m4", "6/3", "6/5", "m6/3", "m6/5", "7b9"
    };
    return q < CR_Q_COUNT ? ql[q] : "-";
}

static const char *di_key_mode(uint8_t q)
{
    switch (q) {
    case CR_Q_MIN:
    case CR_Q_MIN4:
    case CR_Q_M6_3:
    case CR_Q_M6_5:
        return "minor";
    case CR_Q_DIM:
        return "dim";
    case CR_Q_AUG:
        return "aug";
    case CR_Q_SUS:
        return "sus";
    case CR_Q_POW:
        return "5";
    default:
        return "major";
    }
}

static void di_format_ext(uint8_t ext, char *out, unsigned n)
{
    if (!n) return;
    out[0] = 0;
    if (!(ext & 15u)) {
        di_cat(out, n, "-");
        return;
    }
    if (ext & 1u) di_cat(out, n, "6");
    if (ext & 2u) { if (out[0]) di_chr(out, n, ' '); di_cat(out, n, "7"); }
    if (ext & 4u) { if (out[0]) di_chr(out, n, ' '); di_cat(out, n, "M7"); }
    if (ext & 8u) { if (out[0]) di_chr(out, n, ' '); di_cat(out, n, "9"); }
}

static void di_format_voicing(const cr_di_slot_t *p, char *out, unsigned n)
{
    uint8_t notes[CR_CHORD_MAX];
    int count = cr_di_notes_generate(60 + p->root_pc, p->quality, p->ext, p->inversion, notes);
    int i;
    if (!n) return;
    out[0] = 0;
    for (i = 0; i < count; i++) {
        if (i > 0) di_chr(out, n, ' ');
        di_cat(out, n, di_note_names[notes[i] % 12u]);
        if (notes[i] >= 12u) di_uint(out, n, (unsigned)(notes[i] / 12u - 1u));
    }
    if (!out[0]) di_cat(out, n, "--");
}

/* 4x4 pixel-art block helper on a 60x60 logical grid (0 extra RAM). */
static void di_px4(int gx, int gy, int gw, int gh, int top, uint16_t c)
{
    cv_rect(gx * 4, gy * 4 - top, gw * 4, gh * 4, c);
}

static void di_draw_card(int x, int y, int w, int h, int top, uint16_t bg, uint16_t border)
{
    cv_rect(x, y - top, w, h, bg);
    cv_rect(x, y - top, w, 1, border);
    cv_rect(x, y + h - 1 - top, w, 1, border);
    cv_rect(x, y - top, 1, h, border);
    cv_rect(x + w - 1, y - top, 1, h, border);
}

static void di_draw_island_bg(int top)
{
    /* Vibrant tropical sky bands */
    di_px4(0,  0, 60, 8, top, 0x1C9Fu);
    di_px4(0,  8, 60, 6, top, 0x2D5Fu);
    di_px4(0, 14, 60, 5, top, 0x4E5Fu);
    di_px4(0, 19, 60, 4, top, 0x7EFFu);
    di_px4(0, 23, 60, 2, top, 0xFED2u);

    /* Pixel-art sun in upper-right sky */
    di_px4(53, 7, 4, 6, top, 0xFD60u);
    di_px4(52, 8, 6, 4, top, 0xFD60u);
    di_px4(53, 8, 4, 4, top, 0xFFE0u);
    di_px4(54, 9, 2, 2, top, 0xFFF4u);

    /* Puffy pixel-art clouds (clear of the palm fronds) */
    di_px4(34,  7, 5, 1, top, 0xBDF7u);
    di_px4(35,  6, 3, 1, top, 0xFFFFu);
    di_px4(33,  7, 1, 1, top, 0xFFFFu);
    di_px4(50, 18, 5, 1, top, 0xBDF7u);
    di_px4(51, 17, 3, 1, top, 0xFFFFu);

    /* Tropical sea bands */
    di_px4(0, 25, 60,  4, top, 0x067Cu);
    di_px4(0, 29, 60,  8, top, 0x0539u);
    di_px4(0, 37, 60, 11, top, 0x0415u);
    di_px4(0, 48, 60, 12, top, 0x02F0u);

    /* Sun shimmer on horizon water */
    di_px4(53, 25, 4, 1, top, 0xFFE8u);
    di_px4(54, 26, 2, 1, top, 0xFFE8u);
    di_px4(55, 27, 1, 1, top, 0x9FF8u);

    /* Sparkling ocean waves */
    di_px4( 4, 27, 3, 1, top, 0x5FBFu);
    di_px4(20, 28, 4, 1, top, 0xFFFFu);
    di_px4(33, 31, 3, 1, top, 0x5FBFu);
    di_px4(50, 33, 4, 1, top, 0x5FBFu);
    di_px4( 8, 35, 3, 1, top, 0xFFFFu);
    di_px4(26, 40, 4, 1, top, 0x5FBFu);
    di_px4(45, 44, 3, 1, top, 0x5FBFu);
    di_px4(14, 52, 4, 1, top, 0x2559u);
    di_px4(38, 56, 5, 1, top, 0x2559u);
    di_px4(10, 58, 3, 1, top, 0x5FBFu);
    di_px4(48, 58, 4, 1, top, 0x5FBFu);

    /* Small sandy island + shallow lagoon foam */
    di_px4(36, 27, 19, 1, top, 0x5FBFu);
    di_px4(38, 26, 15, 1, top, 0xDC84u);
    di_px4(39, 25, 13, 1, top, 0xFE68u);
    di_px4(41, 24,  9, 1, top, 0xFF2Bu);
    di_px4(43, 23,  4, 1, top, 0x2665u); /* island grass tuft */

    /* ONE palm tree: curved trunk */
    di_px4(45, 22, 1, 2, top, 0x8A22u);
    di_px4(45, 20, 1, 2, top, 0xA2A3u);
    di_px4(44, 18, 1, 2, top, 0x8A22u);
    di_px4(44, 16, 1, 2, top, 0xA2A3u);
    di_px4(43, 14, 1, 2, top, 0x8A22u);
    di_px4(43, 13, 1, 1, top, 0xA2A3u);
    /* Bark highlight on sun-facing side */
    cv_rect(45 * 4 + 2, 20 * 4 - top, 2, 16, 0xC444u);
    cv_rect(44 * 4 + 2, 16 * 4 - top, 2, 16, 0xC444u);
    cv_rect(43 * 4 + 2, 13 * 4 - top, 2, 12, 0xC444u);

    /* Coconuts under crown */
    di_px4(42, 13, 1, 1, top, 0x6180u);
    di_px4(44, 13, 1, 1, top, 0x6180u);

    /* Vibrant palm fronds (deep emerald, leaf green, sunlit lime) */
    di_px4(41, 11, 5, 2, top, 0x14C3u);
    di_px4(42, 11, 3, 1, top, 0x2EC6u);
    /* Upper-left frond */
    di_px4(39, 10, 3, 1, top, 0x2EC6u);
    di_px4(38,  9, 3, 1, top, 0x7FE8u);
    di_px4(37, 10, 1, 1, top, 0x2EC6u);
    /* Mid-left frond */
    di_px4(38, 11, 3, 1, top, 0x2EC6u);
    di_px4(36, 12, 3, 1, top, 0x14C3u);
    di_px4(35, 13, 2, 1, top, 0x2EC6u);
    /* Lower-left frond */
    di_px4(39, 13, 3, 1, top, 0x14C3u);
    di_px4(37, 14, 2, 1, top, 0x14C3u);
    di_px4(36, 15, 1, 1, top, 0x2EC6u);
    /* Upper-right frond */
    di_px4(44, 10, 3, 1, top, 0x7FE8u);
    di_px4(46,  9, 3, 1, top, 0x7FE8u);
    di_px4(49, 10, 1, 1, top, 0x2EC6u);
    /* Mid-right frond */
    di_px4(46, 11, 3, 1, top, 0x7FE8u);
    di_px4(48, 12, 3, 1, top, 0x2EC6u);
    di_px4(50, 13, 2, 1, top, 0x2EC6u);
    /* Lower-right frond */
    di_px4(45, 13, 3, 1, top, 0x14C3u);
    di_px4(48, 14, 2, 1, top, 0x14C3u);
    di_px4(50, 15, 1, 1, top, 0x2EC6u);
}

static void di_update_changed(const cr_di_screen_t *s)
{
    unsigned i;
    if (di_prev_selected == -2) {
        for (i = 0; i < 11; i++) di_prev_slots[i] = s->settings.slots[i];
        di_prev_selected = s->settings.selected;
        di_changed_mask = 0;
        di_changed_ttl = 0;
        return;
    }
    if (s->settings.selected != di_prev_selected) {
        for (i = 0; i < 11; i++) di_prev_slots[i] = s->settings.slots[i];
        di_prev_selected = s->settings.selected;
        di_changed_mask = 0;
        di_changed_ttl = 0;
        return;
    }
    if (s->settings.selected >= 0) {
        const cr_di_slot_t *cur = &s->settings.slots[(unsigned)s->settings.selected];
        cr_di_slot_t *prv = &di_prev_slots[(unsigned)s->settings.selected];
        uint8_t mask = 0;
        if (cur->root_pc != prv->root_pc) mask |= 1u;
        if (cur->quality != prv->quality) mask |= 2u;
        if (cur->ext != prv->ext) mask |= 4u;
        if (cur->inversion != prv->inversion) mask |= 8u;
        if (mask) {
            di_changed_mask = mask;
            di_changed_ttl = 90;
            *prv = *cur;
        } else if (di_changed_ttl > 0) {
            di_changed_ttl--;
            if (di_changed_ttl == 0) di_changed_mask = 0;
        }
    }
    for (i = 0; i < 11; i++) di_prev_slots[i] = s->settings.slots[i];
}

int cr_di_screen_handle(cr_di_screen_t *s, unsigned key)
{
    if (key < CR_DI_SLOT_COUNT && s->settings.slots[key].assigned) {
        s->settings.selected = (int8_t)key;
        return 1;
    }
    if (key == CR_DI_SLOT_COUNT) {
        s->latch = s->settings.latch = !s->latch;
        return 1;
    }
    return 0;
}

void cr_di_screen_draw(const cr_di_screen_t *state)
{
    int top;
    unsigned i;
    cr_di_screen_t copy = *state;
    const cr_di_screen_t *s = &copy;
    cr_di_settings_clamp(&copy.settings);
    copy.sound_name[0][31] = copy.sound_name[1][31] = 0;
    di_update_changed(s);

    cv_oy = 0;
    cv_scroll = 0;
    for (top = 0; top < 240; top += 40) {
        cv_begin(240, 40, 0x1C9Fu);
        di_draw_island_bg(top);

        /* Header bar */
        cv_rect(0, 0 - top, 240, 22, DI_COL_HDR);
        cv_rect(0, 21 - top, 240, 1, DI_COL_BORDER);
        di_screen_text_bg(8, 4, top, "DESERT ISLAND", 142, DI_COL_WHITE, DI_COL_HDR);
        di_screen_text_bg(162, 4, top, s->latch ? "LATCH ON" : "LATCH OFF", 72,
                          s->latch ? DI_COL_GOLD : DI_COL_MUTED, DI_COL_HDR);

        /* All 11 chord slots in a compact 2-column card on the left */
        di_draw_card(6, 25, 124, 85, top, DI_COL_CARD, DI_COL_BORDER);
        for (i = 0; i < 11; i++) {
            char chord[24], line[36];
            const cr_di_slot_t *p = &s->settings.slots[i];
            int col = (int)(i / 6u), row = (int)(i % 6u);
            int x = 10 + col * 59, y = 27 + row * 13;
            int sel = (s->settings.selected == (int)i);
            if (p->assigned) di_screen_chord(p, chord, sizeof chord);
            else { chord[0] = 0; di_cat(chord, sizeof chord, "--"); }
            line[0] = 0;
            di_chr(line, sizeof line, sel ? '>' : ' ');
            di_uint(line, sizeof line, i + 1);
            di_chr(line, sizeof line, ' ');
            di_cat(line, sizeof line, chord);
            di_screen_text_bg(x, y, top, line, 57, sel ? DI_COL_GOLD : DI_COL_WHITE, DI_COL_CARD);
        }

        /* Active chord detail + dynamic Key (shown when a chord is selected/playing) */
        if (s->settings.selected >= 0) {
            const cr_di_slot_t *p = &s->settings.slots[(unsigned)s->settings.selected];
            char key_str[32], chord_str[24];
            char rt[16], ql[20], ad[24], inv[16], vc[48];
            uint16_t fg, bg;

            di_draw_card(6, 112, 228, 52, top, DI_COL_CARD_HI, DI_COL_BORDER);

            /* Row 1: Key from selected chord + full chord symbol */
            key_str[0] = 0;
            di_cat(key_str, sizeof key_str, "Key: ");
            di_cat(key_str, sizeof key_str, di_note_names[p->root_pc % 12u]);
            di_chr(key_str, sizeof key_str, ' ');
            di_cat(key_str, sizeof key_str, di_key_mode(p->quality));
            di_screen_text_bg(10, 115, top, key_str, 136, DI_COL_CYAN, DI_COL_CARD_HI);

            di_screen_chord(p, chord_str, sizeof chord_str);
            di_screen_text_bg(152, 115, top, chord_str, 76, DI_COL_GOLD, DI_COL_CARD_HI);

            /* Row 2: Root, Quality, Added notes, Inversion (each highlights on knob change) */
            rt[0] = 0; di_cat(rt, sizeof rt, "Rt:"); di_cat(rt, sizeof rt, di_note_names[p->root_pc % 12u]);
            fg = (di_changed_mask & 1u) ? DI_COL_HI_FG : DI_COL_WHITE;
            bg = (di_changed_mask & 1u) ? DI_COL_HI_BG : DI_COL_CARD_HI;
            if (di_changed_mask & 1u) cv_rect(9, 130 - top, 42, 14, bg);
            di_screen_text_bg(10, 130, top, rt, 40, fg, bg);

            ql[0] = 0; di_cat(ql, sizeof ql, "Ql:"); di_cat(ql, sizeof ql, di_quality_label(p->quality));
            fg = (di_changed_mask & 2u) ? DI_COL_HI_FG : DI_COL_WHITE;
            bg = (di_changed_mask & 2u) ? DI_COL_HI_BG : DI_COL_CARD_HI;
            if (di_changed_mask & 2u) cv_rect(53, 130 - top, 56, 14, bg);
            di_screen_text_bg(54, 130, top, ql, 54, fg, bg);

            ad[0] = 0; di_cat(ad, sizeof ad, "Ad:"); di_format_ext(p->ext, ad + 3, sizeof ad - 3);
            fg = (di_changed_mask & 4u) ? DI_COL_HI_FG : DI_COL_WHITE;
            bg = (di_changed_mask & 4u) ? DI_COL_HI_BG : DI_COL_CARD_HI;
            if (di_changed_mask & 4u) cv_rect(111, 130 - top, 76, 14, bg);
            di_screen_text_bg(112, 130, top, ad, 74, fg, bg);

            inv[0] = 0; di_cat(inv, sizeof inv, "In:"); di_uint(inv, sizeof inv, p->inversion);
            fg = (di_changed_mask & 8u) ? DI_COL_HI_FG : DI_COL_WHITE;
            bg = (di_changed_mask & 8u) ? DI_COL_HI_BG : DI_COL_CARD_HI;
            if (di_changed_mask & 8u) cv_rect(189, 130 - top, 40, 14, bg);
            di_screen_text_bg(190, 130, top, inv, 38, fg, bg);

            /* Row 3: Voicing notes */
            vc[0] = 0; di_cat(vc, sizeof vc, "Vc: ");
            di_format_voicing(p, vc + 4, sizeof vc - 4);
            fg = di_changed_mask ? DI_COL_HI_FG : DI_COL_CYAN;
            di_screen_text_bg(10, 146, top, vc, 220, fg, DI_COL_CARD_HI);
        }

        /* Chord and Lead layer readouts with sound names */
        for (i = 0; i < 2; i++) {
            char line[32];
            int y = 168 + (int)i * 34;
            const cr_di_settings_layer_t *p = &s->settings.layer[i];
            di_draw_card(6, y, 228, 30, top, DI_COL_CARD, DI_COL_BORDER);
            line[0] = 0;
            di_cat(line, sizeof line, i ? "LEAD" : "CHORD");
            di_cat(line, sizeof line, "  ");
            di_uint(line, sizeof line, p->level);
            di_cat(line, sizeof line, "  ");
            di_cat(line, sizeof line, p->mute ? "MUTE" : "ON");
            di_screen_text_bg(12, y + 2, top, line, 216, p->mute ? DI_COL_MUTED : DI_COL_WHITE, DI_COL_CARD);
            di_screen_text_bg(12, y + 15, top, s->sound_name[i], 216, DI_COL_CYAN, DI_COL_CARD);
        }

        cv_blit(0, top);
    }
}
#endif
