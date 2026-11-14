/* SPDX-License-Identifier: GPL-3.0-only */
#include "cr_di_screen.h"
#include "cr_theme.c"

/* Compatibility colour aliases mapped to the shared Sega theme in cr_theme.h */
#define DI_COL_CARD        CR_TH_WIN_BG
#define DI_COL_CARD_ACT    CR_TH_WIN_SEL
#define DI_COL_CARD_EMPTY  CR_TH_WIN_ALT
#define DI_COL_BORDER      CR_TH_BORDER
#define DI_COL_BORDER_HI   CR_TH_BORDER_ACT
#define DI_COL_BORDER_DIM  CR_TH_DIM
#define DI_COL_WHITE       CR_TH_TEXT
#define DI_COL_GOLD        CR_TH_TITLE
#define DI_COL_CYAN        CR_TH_LABEL
#define DI_COL_GREEN       CR_TH_ACCENT
#define DI_COL_CORAL       CR_TH_ALERT
#define DI_COL_MUTED       CR_TH_DIM
#define DI_COL_HI_BG       CR_TH_WIN_SEL
#define DI_COL_HI_FG       CR_TH_TITLE

static const char *const di_root_names[12] = {
    "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"
};

static const char *const di_qual_short[13] = {
    "1", "dim", "m", "", "sus", "aug", "5", "m4", "6/3", "6/5", "m6/3", "m6/5", "7b9"
};

static const char *const di_qual_full[13] = {
    "Note", "Dim", "Min", "Maj", "Sus", "Aug", "5th", "mAdd4", "6/3", "6/5", "m6/3", "m6/5", "7b9"
};

static const char *const di_inv_names[4] = {
    "Root", "1st", "2nd", "3rd"
};

static void di_screen_cpy(char *dst, const char *src, int cap)
{
    cr_theme_cpy(dst, src, cap);
}

static void di_screen_cat(char *dst, const char *src, int cap)
{
    cr_theme_cat(dst, src, cap);
}

static void di_screen_int(char *dst, int val, int plus, int cap)
{
    cr_theme_int(dst, val, plus, cap);
}

static void di_chord_symbol(const cr_di_slot_t *slot, char *out, int cap)
{
    uint8_t q;
    uint8_t ext;
    if (!slot || !slot->assigned) {
        di_screen_cpy(out, "-", cap);
        return;
    }
    q = slot->quality < 13u ? slot->quality : 3u;
    ext = slot->ext;
    di_screen_cpy(out, di_root_names[slot->root_pc % 12u], cap);
    di_screen_cat(out, di_qual_short[q], cap);
    if (ext & CR_EXT_MAJ7)
        di_screen_cat(out, "M7", cap);
    else if (ext & CR_EXT_M7)
        di_screen_cat(out, "7", cap);
    if (ext & CR_EXT_6)
        di_screen_cat(out, "6", cap);
    if (ext & CR_EXT_9)
        di_screen_cat(out, "9", cap);
    if (slot->inversion > 0 && slot->inversion <= 3) {
        char inv[4];
        inv[0] = '/';
        inv[1] = (char)('0' + slot->inversion);
        inv[2] = '\0';
        di_screen_cat(out, inv, cap);
    }
}

static void di_voicing_label(const cr_di_slot_t *slot, char *out, int cap)
{
    uint8_t q;
    uint8_t ext;
    if (!slot || !slot->assigned) {
        di_screen_cpy(out, "-", cap);
        return;
    }
    q = slot->quality < 13u ? slot->quality : 3u;
    ext = slot->ext;
    di_screen_cpy(out, di_qual_full[q], cap);
    if (ext & CR_EXT_MAJ7)
        di_screen_cat(out, "+M7", cap);
    else if (ext & CR_EXT_M7)
        di_screen_cat(out, "+7", cap);
    if (ext & CR_EXT_6)
        di_screen_cat(out, "+6", cap);
    if (ext & CR_EXT_9)
        di_screen_cat(out, "+9", cap);
}

static void di_draw_disc(int cx, int cy, int r, int top, uint16_t col)
{
    int r2 = r * r;
    if (cy + r < top || cy - r >= top + CR_TH_STRIP_H)
        return;
    for (int dy = -r; dy <= r; dy++) {
        int y = cy + dy;
        if (y < top || y >= top + CR_TH_STRIP_H)
            continue;
        for (int dx = -r; dx <= r; dx++) {
            if (dx * dx + dy * dy <= r2)
                cv_pset(cx + dx, y - top, col);
        }
    }
}

/* Home art stays inside the open space beside the chord list. All shapes are
 * scanlines or short curves: no framebuffer, heap allocation or bitmap assets. */
static void di_draw_island_bg(int top)
{
    /* Preserve the broad sunset stripes and the quiet, straight horizon. */
    cv_rect(0, 0 - top, 240, 22, CR_TH_SKY_TOP);
    cv_rect(0, 22 - top, 240, 22, CR_TH_SKY_UPPER);
    cv_rect(0, 44 - top, 240, 20, CR_TH_SKY_MID);
    cv_rect(0, 64 - top, 240, 18, CR_TH_SKY_WARM);
    cv_rect(0, 82 - top, 240, 14, CR_TH_SKY_HORIZON);

    /* A thin warm rim, with the light falling on the upper-left of the sun. */
    di_draw_disc(211, 25, 14, top, CR_TH_SUN_GLOW);
    di_draw_disc(210, 24, 12, top, CR_TH_SUN_CORE);

    cv_rect(0, 96 - top, 240, 1, CR_TH_SEA_HORIZON);
    cv_rect(0, 97 - top, 240, 22, CR_TH_SEA_TOP);
    cv_rect(0, 119 - top, 240, 44, CR_TH_SEA_DEEP);
    cv_rect(202, 101 - top, 18, 1, CR_TH_SEA_SHIMMER);
    cv_rect(199, 107 - top, 24, 1, CR_TH_SEA_SHIMMER);
    cv_rect(210, 115 - top, 17, 1, CR_TH_SEA_SHIMMER);

    /* Rounded, low sandbank. The 29-byte profile gives deliberate pixel steps
     * at the tips and an uninterrupted curve instead of a flat foam platform. */
    if (133 >= top && 103 < top + CR_TH_STRIP_H) {
        static const uint8_t shore[] = {
            12, 24, 32, 38, 43, 47, 51, 54, 57, 59,
            61, 62, 63, 64, 64, 64, 63, 62, 60, 58,
            55, 52, 48, 43, 37, 30, 21, 11, 4
        };
        for (int row = 0; row < (int)sizeof shore; row++) {
            int y = 103 + row;
            int half = shore[row];
            if (y < top || y >= top + CR_TH_STRIP_H)
                continue;
            /* Foam follows only the lower shore; warm shadow sits above it. */
            cv_rect(153 - half, y - top, half * 2, 1,
                    row >= 25 ? CR_TH_FOAM : CR_TH_SAND_SHAD);
            if (row < 25) {
                int inset = row > 20 ? 5 : 2;
                cv_rect(153 - half + inset, y - top, (half - inset) * 2, 1,
                        CR_TH_SAND_MID);
                if (row < 19 && half > 8)
                    cv_rect(153 - half + 3, y - top, half * 2 - 11, 1,
                            CR_TH_SAND_HI);
            }
        }
        /* Small cast shadow anchors the trunk to the sand. */
        cv_rect(143, 113 - top, 20, 1, CR_TH_SAND_MID);
        cv_rect(139, 114 - top, 27, 2, CR_TH_SAND_MID);
        cv_rect(143, 116 - top, 19, 1, CR_TH_SAND_MID);
    }

    /* One gently bent trunk, tapered from ten pixels to five. The shaded edge
     * is continuous; sparse short growth rings leave the lit edge intact. */
    if (115 >= top && 34 < top + CR_TH_STRIP_H) {
        for (int i = 0; i <= 80; i++) {
            int y = 114 - i;
            int x = 144 + (i * i * 12) / (80 * 80);
            int w = 10 - (i * 5) / 80;
            if (y < top || y >= top + CR_TH_STRIP_H)
                continue;
            cv_rect(x, y - top, w, 1, CR_TH_TRUNK_DARK);
            cv_rect(x + 1, y - top, w - 3, 1, CR_TH_TRUNK_MID);
            cv_rect(x + 1, y - top, 2, 1, CR_TH_TRUNK_LIGHT);
            if (i > 5 && i % 12 == 0)
                cv_rect(x + 3, y - top, w - 4, 1, CR_TH_TRUNK_DARK);
        }
    }

    /* Seven arcing, pointed fronds. Each quadratic spine carries a tapered
     * blade, a dark underside and a fine upper highlight. No hanging combs.
     * Values are tip dx, initial rise, and downward bend (relative to crown). */
    if (77 >= top && 7 < top + CR_TH_STRIP_H) {
        static const int8_t fronds[7][3] = {
            {-61, -24, 50}, {-52, -62, 58}, {-29, -75, 54},
            {  5, -76, 51}, { 36, -68, 52}, { 58, -43, 49},
            { 62, -10, 49}
        };
        /* Rounded leaf crown: a filled dome that the fronds grow out of. */
        for (int yy = 20; yy <= 36; yy++) {
            int dy = yy - 28;
            int hw = 15 - (dy * dy) / 12;
            if (hw < 2 || yy < top || yy >= top + CR_TH_STRIP_H)
                continue;
            cv_rect(158 - hw, yy - top, hw * 2, 1, CR_TH_LEAF_MID);
            if (dy >= 3)
                cv_rect(158 - hw + 1, yy - top, hw * 2 - 2, 1, CR_TH_LEAF_DARK);
            if (dy <= -4)
                cv_rect(158 - hw + 3, yy - top, hw * 2 - 6, 1, CR_TH_LEAF_HI);
        }
        for (int f = 0; f < 7; f++) {
            for (int t = 0; t <= 64; t++) {
                int x = 158 + (fronds[f][0] * t) / 64;
                int y = 34 + (fronds[f][1] * t) / 64 +
                        (fronds[f][2] * t * t) / (64 * 64);
                /* Broad near the crown, narrowing to a single pixel tip. */
                int blade = 1 + (5 * (64 - t) * (t + 16)) / (40 * 40);
                if (f == 2 || f == 3) {
                    /* Upright blades need width across their steep spine. */
                    cv_rect(x - blade / 2, y - top, blade + (t < 60), 1,
                            CR_TH_LEAF_DARK);
                    cv_rect(x - blade / 2, y - top, blade, 1, CR_TH_LEAF_MID);
                    if (t > 5 && t < 48)
                        cv_rect(x - blade / 2, y - top, 1, 1, CR_TH_LEAF_HI);
                } else {
                    cv_rect(x, y - top, 1, blade + (t < 60), CR_TH_LEAF_DARK);
                    cv_rect(x, y - top, 1, blade, CR_TH_LEAF_MID);
                    if (t > 5 && t < 48)
                        cv_rect(x, y - top, 1, 1, CR_TH_LEAF_HI);
                }
            }
        }
        /* Coconuts sit below the canopy, rather than being painted over. */
        di_draw_disc(154, 39, 3, top, CR_TH_COCONUT);
        di_draw_disc(161, 40, 3, top, CR_TH_COCONUT);
        cv_rect(153, 37 - top, 2, 1, CR_TH_TRUNK_LIGHT);
        cv_rect(160, 38 - top, 2, 1, CR_TH_TRUNK_MID);
    }
}

static void di_draw_card(int x, int y, int w, int h, int top, uint16_t bg, uint16_t border)
{
    cr_theme_window(x, y, w, h, top, bg, border, border == CR_TH_BORDER_ACT);
}

static void di_screen_text(int x, int y, int top, const char *s, int maxw, uint16_t fg)
{
    cr_theme_text(x, y, top, s, maxw, fg);
}

static void di_screen_text_bg(int x, int y, int top, const char *s, int maxw, uint16_t fg, uint16_t bg)
{
    cr_theme_text_bg(x, y, top, s, maxw, fg, bg);
}

/*
 * Condensed 1..11 chord list on the left (x=2, w=68, y=2..133, 12px pitch)
 * to free horizontal and vertical room for the bigger island/palm tree and
 * the Key Info bar above the side-by-side Chord/Lead boxes.
 */
#define DI_SLOT_COUNT 11

static void di_draw_chord_slots(const cr_di_screen_t *s, int top)
{
    for (int i = 0; i < DI_SLOT_COUNT; i++) {
        int y = CR_TH_SLOTS_Y + i * CR_TH_SLOT_STEP;
        const cr_di_slot_t *slot = &s->settings.slots[i];
        int active = (s->active_slot == i);
        uint16_t bg = active ? CR_TH_WIN_SEL : (slot->assigned ? CR_TH_WIN_BG : CR_TH_WIN_ALT);
        uint16_t border = active ? CR_TH_BORDER_ACT : (slot->assigned ? CR_TH_BORDER : CR_TH_DIM);
        uint16_t num_fg = active ? CR_TH_TITLE : (slot->assigned ? CR_TH_LABEL : CR_TH_DIM);
        uint16_t sym_fg = active ? CR_TH_TITLE : (slot->assigned ? CR_TH_TEXT : CR_TH_DIM);
        char num[4];
        char sym[16];

        if (y + CR_TH_SLOT_H < top || y >= top + CR_TH_STRIP_H)
            continue;

        /* An 11 px row cannot hold a 12 px font between two border lines, so
         * each row is a filled tile with a side tab (gold when active) and the
         * glyphs sit clear of any line. Numbers are right-aligned so "10" and
         * "11" never run into their chord. */
        cv_rect(CR_TH_SLOTS_X, y - top, CR_TH_SLOTS_W, CR_TH_SLOT_H, bg);
        cv_rect(CR_TH_SLOTS_X, y - top, active ? 3 : 2, CR_TH_SLOT_H, border);
        cv_rect(CR_TH_SLOTS_X + CR_TH_SLOTS_W - 1, y - top, 1, CR_TH_SLOT_H, border);
        if (active) {
            cv_rect(CR_TH_SLOTS_X, y - top, CR_TH_SLOTS_W, 1, border);
            cv_rect(CR_TH_SLOTS_X, y + CR_TH_SLOT_H - 1 - top, CR_TH_SLOTS_W, 1, border);
        }
        di_screen_int(num, i + 1, 0, sizeof(num));
        di_chord_symbol(slot, sym, sizeof(sym));
        di_screen_text_bg(CR_TH_SLOTS_X + 18 - (int)text_w(CR_TH_FONT_S, num), y - 3, top,
                          num, 16, num_fg, bg);
        di_screen_text_bg(CR_TH_SLOTS_X + 22, y - 3, top, sym, CR_TH_SLOTS_W - 24, sym_fg, bg);
    }
}

/*
 * Key info moved directly ABOVE the Chord and Lead boxes:
 * Full width (x=2, w=236), compact height (y=136, h=26), no wasted space
 * and no decorative divider lines that do nothing.
 * Shows: Key: C major, Rt, Ql, Ad, In, Vc.
 */
/* The scale the lower keys follow for this chord (cr_di_input.c
 * crx_input_scale_for_chord), shortened to fit the key line. */
static const char *di_key_scale(const cr_di_slot_t *slot)
{
    uint8_t q = slot->quality, ext = slot->ext;
    if (q == CR_Q_DIM)
        return (ext & CR_EXT_M7) ? "locrian" : "dim";
    if (q == CR_Q_AUG)
        return "whole tone";
    if (q == CR_Q_MIN || q == CR_Q_MIN4 || q == CR_Q_M6_3 || q == CR_Q_M6_5 ||
        q == CR_Q_6_3 || q == CR_Q_6_5)
        return (ext & CR_EXT_MAJ7) ? "harm minor" : (ext & CR_EXT_6) ? "dorian" : "minor";
    if ((ext & CR_EXT_M7) || q == CR_Q_7B9)
        return "mixolydian";
    return "major";
}

static void di_draw_key_box(const cr_di_screen_t *s, int top)
{
    const cr_di_slot_t *slot = 0;
    int slot_idx = -1;
    char rt_val[8];
    char ql_val[12];
    char ad_val[12];
    char in_val[12];
    char vc_val[16];
    char badge[20];
    char key[24];
    int y1 = CR_TH_KEY_Y;
    int y2 = CR_TH_KEY_Y + 10;

    if (CR_TH_KEY_Y + CR_TH_KEY_H < top || CR_TH_KEY_Y >= top + CR_TH_STRIP_H)
        return;

    cr_theme_window(CR_TH_KEY_X, CR_TH_KEY_Y, CR_TH_KEY_W, CR_TH_KEY_H, top,
                    CR_TH_WIN_BG, CR_TH_BORDER, 0);

    if (s->active_slot >= 0 && s->active_slot < DI_SLOT_COUNT &&
        s->settings.slots[(int)s->active_slot].assigned) {
        slot_idx = (int)s->active_slot;
        slot = &s->settings.slots[slot_idx];
    } else {
        for (int i = 0; i < DI_SLOT_COUNT; i++) {
            if (s->settings.slots[i].assigned) {
                slot_idx = i;
                slot = &s->settings.slots[i];
                break;
            }
        }
    }

    if (slot && slot->assigned) {
        uint8_t q = slot->quality < 13u ? slot->quality : 3u;
        uint8_t ext = slot->ext;
        di_screen_cpy(rt_val, di_root_names[slot->root_pc % 12u], sizeof(rt_val));
        di_screen_cpy(ql_val, di_qual_full[q], sizeof(ql_val));

        ad_val[0] = '\0';
        if (ext & CR_EXT_6)
            di_screen_cat(ad_val, "6", sizeof(ad_val));
        if (ext & CR_EXT_M7)
            di_screen_cat(ad_val, "7", sizeof(ad_val));
        if (ext & CR_EXT_MAJ7)
            di_screen_cat(ad_val, "M7", sizeof(ad_val));
        if (ext & CR_EXT_9)
            di_screen_cat(ad_val, "9", sizeof(ad_val));
        if (!ad_val[0])
            di_screen_cpy(ad_val, "-", sizeof(ad_val));

        di_screen_cpy(in_val, di_inv_names[slot->inversion & 3u], sizeof(in_val));
        di_voicing_label(slot, vc_val, sizeof(vc_val));
        di_screen_cpy(key, "Key: ", sizeof(key));
        di_screen_cat(key, rt_val, sizeof(key));
        di_screen_cat(key, " ", sizeof(key));
        di_screen_cat(key, di_key_scale(slot), sizeof(key));
    } else {
        di_screen_cpy(key, "Key: -", sizeof(key));
        di_screen_cpy(rt_val, "-", sizeof(rt_val));
        di_screen_cpy(ql_val, "-", sizeof(ql_val));
        di_screen_cpy(ad_val, "-", sizeof(ad_val));
        di_screen_cpy(in_val, "-", sizeof(in_val));
        di_screen_cpy(vc_val, "-", sizeof(vc_val));
    }

    /* Line 1: Key name, then Rt and Ql.   Line 2: In, Vc, Ad.
     * The right edge (x 186..234) is a reserved badge slot: LATCH, or the
     * active chord slot when latch is off. Nothing crosses the box border. */
    di_screen_text_bg(CR_TH_KEY_X + 4, y1, top, key, 94, CR_TH_TITLE, CR_TH_WIN_BG);
    di_screen_text_bg(CR_TH_KEY_X + 100, y1, top, "Rt", 18, CR_TH_LABEL, CR_TH_WIN_BG);
    di_screen_text_bg(CR_TH_KEY_X + 118, y1, top, rt_val, 26, CR_TH_TEXT, CR_TH_WIN_BG);
    di_screen_text_bg(CR_TH_KEY_X + 134, y1, top, "Ql", 18, CR_TH_LABEL, CR_TH_WIN_BG);
    di_screen_text_bg(CR_TH_KEY_X + 150, y1, top, ql_val, 30, CR_TH_TEXT, CR_TH_WIN_BG);

    di_screen_text_bg(CR_TH_KEY_X + 4, y2, top, "In", 18, CR_TH_LABEL, CR_TH_WIN_BG);
    di_screen_text_bg(CR_TH_KEY_X + 22, y2, top, in_val, 44, CR_TH_TEXT, CR_TH_WIN_BG);
    di_screen_text_bg(CR_TH_KEY_X + 70, y2, top, "Vc", 18, CR_TH_LABEL, CR_TH_WIN_BG);
    di_screen_text_bg(CR_TH_KEY_X + 88, y2, top, vc_val, 34, CR_TH_TEXT, CR_TH_WIN_BG);
    di_screen_text_bg(CR_TH_KEY_X + 126, y2, top, "Ad", 18, CR_TH_LABEL, CR_TH_WIN_BG);
    di_screen_text_bg(CR_TH_KEY_X + 144, y2, top, ad_val, 36, CR_TH_TEXT, CR_TH_WIN_BG);

    {
        /* Badge slot: 48x20 inside the border, text centred vertically. */
        const int bx = CR_TH_KEY_X + 186, by = CR_TH_KEY_Y + 4, bw = 48, bh = 18;
        badge[0] = '\0';
        if (s->latch) {
            di_screen_cpy(badge, "LATCH", sizeof(badge));
            cv_rect(bx, by - top, bw, bh, CR_TH_ACCENT);
            di_screen_text_bg(bx + 7, by + 4, top, badge, bw - 8, CR_TH_WIN_BG, CR_TH_ACCENT);
        } else if (slot_idx >= 0) {
            char sym[12];
            di_screen_cpy(badge, "#", sizeof(badge));
            di_screen_int(sym, slot_idx + 1, 0, sizeof(sym));
            di_screen_cat(badge, sym, sizeof(badge));
            di_screen_cat(badge, " ", sizeof(badge));
            di_chord_symbol(slot, sym, sizeof(sym));
            di_screen_cat(badge, sym, sizeof(badge));
            cv_rect(bx, by - top, bw, 1, CR_TH_TITLE);
            cv_rect(bx, by + bh - 1 - top, bw, 1, CR_TH_TITLE);
            cv_rect(bx, by - top, 1, bh, CR_TH_TITLE);
            cv_rect(bx + bw - 1, by - top, 1, bh, CR_TH_TITLE);
            di_screen_text_bg(bx + 5, by + 4, top, badge, bw - 8, CR_TH_TITLE, CR_TH_WIN_BG);
        }
    }
}

static int di_has_pos_prefix(const char *s)
{
    int i = 0;
    if (!s || s[0] < '0' || s[0] > '9')
        return 0;
    while (s[i] >= '0' && s[i] <= '9')
        i++;
    if (s[i] != '/')
        return 0;
    i++;
    if (s[i] < '0' || s[i] > '9')
        return 0;
    return 1;
}

static void di_parse_layer_sound(const cr_di_screen_t *s, int l, int *fx_out, char *snd_out, int cap)
{
    const char *raw = s->sound_name[l];
    const char *name_part = raw;
    int fx_val = (int)s->fx_mix[l];

    /* Parse optional "FX MIX <n>  <sound>" encoded by cu_di_home_state */
    if (raw[0] == 'F' && raw[1] == 'X' && raw[2] == ' ' &&
        raw[3] == 'M' && raw[4] == 'I' && raw[5] == 'X' && raw[6] == ' ') {
        int i = 7;
        int v = 0;
        while (raw[i] >= '0' && raw[i] <= '9') {
            v = v * 10 + (raw[i] - '0');
            i++;
        }
        fx_val = v;
        while (raw[i] == ' ')
            i++;
        name_part = raw + i;
    }

    /* Same fallback names as cu_di_sound_label; never a bass tone. */
    if (!name_part || !name_part[0])
        name_part = l == 0 ? "TINE EP" : "LUSH PAD";

    if (di_has_pos_prefix(name_part)) {
        di_screen_cpy(snd_out, name_part, cap);
    } else {
        char num[12];
        /* settings.layer.sound is a packed engine/pool code (65535 = UI default),
         * not a list position: without sound_pos the list starts at preset 1. */
        int pos = s->sound_pos[l] ? (int)s->sound_pos[l] : 1;
        int tot = s->sound_total[l] ? (int)s->sound_total[l] : 24;
        if (pos < 1)
            pos = 1;
        if (tot < pos)
            tot = pos;
        di_screen_int(snd_out, pos, 0, cap);
        di_screen_cat(snd_out, "/", cap);
        di_screen_int(num, tot, 0, sizeof(num));
        di_screen_cat(snd_out, num, cap);
        di_screen_cat(snd_out, " ", cap);
        di_screen_cat(snd_out, name_part, cap);
    }

    if (fx_val < 0)
        fx_val = 0;
    if (fx_val > 127)
        fx_val = 127;
    *fx_out = fx_val;
}

/*
 * Chord and Lead as TWO BOXES SIDE BY SIDE on one line, each half the width:
 * - Left box:  x=2,   y=163, w=117, h=75 (Chord)
 * - Right box: x=121, y=163, w=117, h=75 (Lead)
 * Shows each sound's position in the list before its name (e.g. 7/24 DRAWBARS)
 * and the layer volume & FX mix with the four home knobs labelled:
 *   Chord volume, Chord FX/clean mix, Lead volume, Lead FX mix.
 */
static void di_draw_layer_boxes(const cr_di_screen_t *s, int top)
{
    static const int box_x[2] = {CR_TH_CHORD_X, CR_TH_LEAD_X};
    static const char *const hdr_title[2] = {"CHORD", "LEAD"};
    static const char *const vol_label[2] = {CR_TH_KNOB_CHORD_VOL, CR_TH_KNOB_LEAD_VOL};
    static const char *const fx_label[2] = {CR_TH_KNOB_CHORD_FX, CR_TH_KNOB_LEAD_FX};

    if (CR_TH_BOX_Y + CR_TH_BOX_H < top || CR_TH_BOX_Y >= top + CR_TH_STRIP_H)
        return;

    for (int l = 0; l < 2; l++) {
        int bx = box_x[l];
        int by = CR_TH_BOX_Y;
        const cr_di_settings_layer_t *ly = &s->settings.layer[l];
        int fx_val = 0;
        char snd_line[36];
        char hdr[16];
        char v_str[12];
        char fx_str[12];
        uint16_t bar_col = l == 0 ? CR_TH_ACCENT : CR_TH_LEAD;

        di_parse_layer_sound(s, l, &fx_val, snd_line, sizeof(snd_line));

        cr_theme_window(bx, by, CR_TH_BOX_W, CR_TH_BOX_H, top,
                        CR_TH_WIN_BG, CR_TH_BORDER, 0);

        /* Row 1 (by + 1): Layer title + octave on left, MUTE / ON status on right */
        di_screen_cpy(hdr, hdr_title[l], sizeof(hdr));
        if (s->octave[l] != 0) {
            char oct[8];
            di_screen_cat(hdr, " ", sizeof(hdr));
            di_screen_int(oct, s->octave[l], 1, sizeof(oct));
            di_screen_cat(hdr, oct, sizeof(hdr));
        }
        di_screen_text_bg(bx + 4, by + 2, top, hdr, 74, CR_TH_TITLE, CR_TH_WIN_BG);
        if (ly->mute)
            di_screen_text_bg(bx + 80, by + 2, top, "MUTE", 34, CR_TH_ALERT, CR_TH_WIN_BG);
        else
            di_screen_text_bg(bx + 92, by + 2, top, "ON", 22, bar_col, CR_TH_WIN_BG);

        /* Row 2 (by + 13): Sound position + sound name (e.g. "7/24 DRAWBARS") */
        di_screen_text_bg(bx + 4, by + 14, top, snd_line, CR_TH_BOX_W - 8, CR_TH_TEXT, CR_TH_WIN_BG);

        /* Row 3 (by + 25): Volume knob label ("Chord volume" / "Lead volume") */
        di_screen_text_bg(bx + 4, by + 26, top, vol_label[l], CR_TH_BOX_W - 8, CR_TH_LABEL, CR_TH_WIN_BG);

        /* Row 4 (by + 36): Layer volume value + segmented level gauge */
        di_screen_int(v_str, ly->level, 0, sizeof(v_str));
        di_screen_text_bg(bx + 4, by + 37, top, v_str, 26,
                          ly->mute ? CR_TH_ALERT : CR_TH_TEXT, CR_TH_WIN_BG);
        cr_theme_gauge(bx + 30, by + 40, CR_TH_BOX_W - 34, 7, top,
                       ly->mute ? 0 : (int)ly->level, 127, bar_col);

        /* Row 5 (by + 47): FX mix knob label ("Chord FX/clean mix" / "Lead FX mix") */
        di_screen_text_bg(bx + 4, by + 48, top, fx_label[l], CR_TH_BOX_W - 8, CR_TH_LABEL, CR_TH_WIN_BG);

        /* Row 6 (by + 58): FX mix value + segmented FX gauge */
        di_screen_int(fx_str, fx_val, 0, sizeof(fx_str));
        di_screen_text_bg(bx + 4, by + 59, top, fx_str, 26, CR_TH_TEXT, CR_TH_WIN_BG);
        cr_theme_gauge(bx + 30, by + 62, CR_TH_BOX_W - 34, 7, top,
                       fx_val, 127, CR_TH_BORDER);
    }
}

void cr_di_loading_draw(const char *status)
{
    cr_theme_loading_draw("DESERT ISLAND", status && status[0] ? status : "LOADING...", 100);
}

void cr_di_screen_draw(const cr_di_screen_t *s)
{
    if (!s)
        return;
    cv_oy = 0;
    cv_scroll = 0;
    for (int top = 0; top < CR_TH_H; top += CR_TH_STRIP_H) {
        cv_begin(CR_TH_W, CR_TH_STRIP_H, CR_TH_BG_DARK);
        di_draw_island_bg(top);
        di_draw_chord_slots(s, top);
        di_draw_key_box(s, top);
        di_draw_layer_boxes(s, top);
        cv_blit(0, top);
    }
}
