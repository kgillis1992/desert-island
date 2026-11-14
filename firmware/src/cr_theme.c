/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef CR_THEME_C
#define CR_THEME_C

#include "cr_theme.h"

void cr_theme_cpy(char *dst, const char *src, int cap)
{
    int i = 0;
    if (cap <= 0)
        return;
    while (src && src[i] && i + 1 < cap) {
        dst[i] = src[i];
        i++;
    }
    dst[i] = '\0';
}

void cr_theme_cat(char *dst, const char *src, int cap)
{
    int i = 0;
    if (cap <= 0)
        return;
    while (i < cap && dst[i])
        i++;
    if (i < cap)
        cr_theme_cpy(dst + i, src, cap - i);
}

void cr_theme_int(char *dst, int val, int plus, int cap)
{
    char rev[16];
    int n = 0;
    int pos = 0;
    unsigned int u = (unsigned int)(val < 0 ? -val : val);

    if (cap <= 0)
        return;
    if (val < 0 && pos + 1 < cap)
        dst[pos++] = '-';
    else if (plus && val > 0 && pos + 1 < cap)
        dst[pos++] = '+';

    if (u == 0) {
        rev[n++] = '0';
    } else {
        while (u > 0 && n < (int)sizeof(rev)) {
            rev[n++] = (char)('0' + (u % 10u));
            u /= 10u;
        }
    }
    while (n > 0 && pos + 1 < cap)
        dst[pos++] = rev[--n];
    dst[pos] = '\0';
}

/* Non-home menu background: Sega 16-bit royal grid (no palm tree / ocean picture). */
void cr_theme_bg(int top)
{
    cv_rect(0, 0, CR_TH_W, CR_TH_STRIP_H, CR_TH_BG_DARK);
    for (int y = (top & ~7); y < top + CR_TH_STRIP_H; y += 8) {
        if (y >= top && y < CR_TH_H)
            cv_rect(0, y - top, CR_TH_W, 1, CR_TH_BG_GRID);
    }
    for (int x = 0; x < CR_TH_W; x += 16)
        cv_rect(x, 0, 1, CR_TH_STRIP_H, CR_TH_BG_GRID);
    /* Outer 1px dark screen frame */
    cv_rect(0, 0 - top, CR_TH_W, 1, CR_TH_BORDER);
    cv_rect(0, CR_TH_H - 1 - top, CR_TH_W, 1, CR_TH_BORDER);
    cv_rect(0, 0, 1, CR_TH_STRIP_H, CR_TH_BORDER);
    cv_rect(CR_TH_W - 1, 0, 1, CR_TH_STRIP_H, CR_TH_BORDER);
}

/* Signature Sega 16-bit double-beveled window with corner rivets and drop shadow. */
void cr_theme_window(int x, int y, int w, int h, int top, uint16_t fill, uint16_t border, int active)
{
    uint16_t outer_col;
    uint16_t inner_col;
    uint16_t corner_col;

    if (w <= 0 || h <= 0)
        return;
    if (y + h + 1 < top || y >= top + CR_TH_STRIP_H)
        return;

    outer_col = active ? CR_TH_BORDER_ACT : CR_TH_BORDER_HI;
    inner_col = active ? CR_TH_TITLE : border;
    corner_col = active ? CR_TH_TEXT : CR_TH_CORNER;

    /* 1px drop shadow */
    if (x + w < CR_TH_W && y + h < CR_TH_H) {
        cv_rect(x + 1, y + h - top, w, 1, CR_TH_SHADOW);
        cv_rect(x + w, y + 1 - top, 1, h, CR_TH_SHADOW);
    }

    /* Interior fill */
    cv_rect(x, y - top, w, h, fill);

    /* Outer 1px bright bevel */
    cv_rect(x, y - top, w, 1, outer_col);
    cv_rect(x, y + h - 1 - top, w, 1, inner_col);
    cv_rect(x, y - top, 1, h, outer_col);
    cv_rect(x + w - 1, y - top, 1, h, inner_col);

    /* Inner 1px Sega frame */
    if (w >= 6 && h >= 6) {
        cv_rect(x + 1, y + 1 - top, w - 2, 1, inner_col);
        cv_rect(x + 1, y + h - 2 - top, w - 2, 1, inner_col);
        cv_rect(x + 1, y + 1 - top, 1, h - 2, inner_col);
        cv_rect(x + w - 2, y + 1 - top, 1, h - 2, inner_col);

        /* Corner rivets */
        cv_pset(x + 1, y + 1 - top, corner_col);
        cv_pset(x + w - 2, y + 1 - top, corner_col);
        cv_pset(x + 1, y + h - 2 - top, corner_col);
        cv_pset(x + w - 2, y + h - 2 - top, corner_col);
    }
}

/* Compact Sega panel for dense lists (such as the 1..11 chord list). */
void cr_theme_panel(int x, int y, int w, int h, int top, uint16_t fill, uint16_t border)
{
    if (w <= 0 || h <= 0)
        return;
    if (y + h < top || y >= top + CR_TH_STRIP_H)
        return;
    cv_rect(x, y - top, w, h, fill);
    cv_rect(x, y - top, w, 1, border);
    cv_rect(x, y + h - 1 - top, w, 1, border);
    cv_rect(x, y - top, 1, h, border);
    cv_rect(x + w - 1, y - top, 1, h, border);
    if (w >= 4 && h >= 4) {
        cv_pset(x, y - top, CR_TH_BORDER_HI);
        cv_pset(x + w - 1, y - top, CR_TH_BORDER_HI);
    }
}

void cr_theme_text(int x, int y, int top, const char *s, int maxw, uint16_t fg)
{
    if (!s || !s[0] || maxw <= 0)
        return;
    if (y + 13 < top || y >= top + CR_TH_STRIP_H)
        return;
    cv_text_fit(x, y - top, CR_TH_FONT_S, s, fg, 0, maxw);
}

void cr_theme_text_bg(int x, int y, int top, const char *s, int maxw, uint16_t fg, uint16_t bg)
{
    if (!s || !s[0] || maxw <= 0)
        return;
    if (y + 13 < top || y >= top + CR_TH_STRIP_H)
        return;
    cv_text_fit(x, y - top, CR_TH_FONT_S, s, fg, bg, maxw);
}

void cr_theme_text_m(int x, int y, int top, const char *s, int maxw, uint16_t fg, uint16_t bg)
{
    if (!s || !s[0] || maxw <= 0)
        return;
    if (y + 16 < top || y >= top + CR_TH_STRIP_H)
        return;
    cv_text_fit(x, y - top, CR_TH_FONT_M, s, fg, bg, maxw);
}

void cr_theme_text_l(int x, int y, int top, const char *s, int maxw, uint16_t fg, uint16_t bg)
{
    if (!s || !s[0] || maxw <= 0)
        return;
    if (y + 29 < top || y >= top + CR_TH_STRIP_H)
        return;
    cv_text_fit(x, y - top, CR_TH_FONT_L, s, fg, bg, maxw);
}

/* Segmented 16-bit arcade level / parameter gauge bar. */
void cr_theme_gauge(int x, int y, int w, int h, int top, int val, int max, uint16_t fg)
{
    int inner_w;
    int fill_w;

    if (w <= 4 || h <= 2)
        return;
    if (y + h < top || y >= top + CR_TH_STRIP_H)
        return;

    if (val < 0)
        val = 0;
    if (max <= 0)
        max = 1;
    if (val > max)
        val = max;

    cv_rect(x, y - top, w, h, CR_TH_BAR_BG);
    cv_rect(x, y - top, w, 1, CR_TH_BORDER);
    cv_rect(x, y + h - 1 - top, w, 1, CR_TH_BORDER);
    cv_rect(x, y - top, 1, h, CR_TH_BORDER);
    cv_rect(x + w - 1, y - top, 1, h, CR_TH_BORDER);

    inner_w = w - 2;
    fill_w = (val * inner_w + max / 2) / max;
    if (val > 0 && fill_w == 0)
        fill_w = 1;

    for (int dx = 0; dx < fill_w; dx++) {
        if ((dx & 3) != 3 || dx + 1 == inner_w)
            cv_rect(x + 1 + dx, y + 1 - top, 1, h - 2, fg);
    }
}

/* Shared Sega top header bar for non-home menus. Titles are always shown in
 * capitals, as on every Desert Island page, including the shared Desert Island
 * pages (SAVE, Options) whose titles arrive in lower case. */
void cr_theme_header(int top, const char *title, const char *right)
{
    cr_theme_window(CR_TH_HDR_X, CR_TH_HDR_Y, CR_TH_HDR_W, CR_TH_HDR_H, top,
                    CR_TH_HDR_BG, CR_TH_BORDER, 0);
    if (title && title[0]) {
        char up[48];
        int i;
        for (i = 0; title[i] && i + 1 < (int)sizeof up; i++)
            up[i] = title[i] >= 'a' && title[i] <= 'z' ? (char)(title[i] - 32) : title[i];
        up[i] = '\0';
        cr_theme_text_bg(CR_TH_HDR_X + 6, CR_TH_HDR_Y + 5, top, up, 146, CR_TH_TITLE, CR_TH_HDR_BG);
    }
    if (right && right[0]) {
        int rw = (int)text_w(CR_TH_FONT_S, right);
        int rx = CR_TH_HDR_X + CR_TH_HDR_W - 6 - rw;
        int min_x = CR_TH_HDR_X + 116;
        if (rx < min_x)
            rx = min_x;
        cr_theme_text_bg(rx, CR_TH_HDR_Y + 5, top, right,
                         CR_TH_HDR_X + CR_TH_HDR_W - 5 - rx, CR_TH_LABEL, CR_TH_HDR_BG);
    }
}

/* Shared Sega bottom footer bar for non-home menus. */
void cr_theme_footer(int top, const char *left, const char *right)
{
    cr_theme_window(CR_TH_FTR_X, CR_TH_FTR_Y, CR_TH_FTR_W, CR_TH_FTR_H, top,
                    CR_TH_HDR_BG, CR_TH_BORDER, 0);
    if (left && left[0]) {
        /* Footer hints are shown in capitals like every DI footer, unless the
         * capitals would no longer fit (then the hint is left as written). */
        int maxw = right && right[0] ? 136 : 224;
        char up[48];
        int i;
        for (i = 0; left[i] && i + 1 < (int)sizeof up; i++)
            up[i] = left[i] >= 'a' && left[i] <= 'z' ? (char)(left[i] - 32) : left[i];
        up[i] = '\0';
        cr_theme_text_bg(CR_TH_FTR_X + 6, CR_TH_FTR_Y + 5, top,
                         !left[i] && (int)text_w(CR_TH_FONT_S, up) <= maxw ? up : left,
                         maxw, CR_TH_LABEL, CR_TH_HDR_BG);
    }
    if (right && right[0]) {
        int rw = (int)text_w(CR_TH_FONT_S, right);
        int rx = CR_TH_FTR_X + CR_TH_FTR_W - 6 - rw;
        if (rx < CR_TH_FTR_X + 120)
            rx = CR_TH_FTR_X + 120;
        cr_theme_text_bg(rx, CR_TH_FTR_Y + 5, top, right,
                         CR_TH_FTR_X + CR_TH_FTR_W - 5 - rx, CR_TH_TITLE, CR_TH_HDR_BG);
    }
}

/* Shared Sega menu row with optional active cursor and segmented gauge bar. */
void cr_theme_row(int x, int y, int w, int h, int top, const char *label, const char *val,
                  int hi, int bar_val, int bar_max, uint16_t bar_col)
{
    uint16_t bg = hi ? CR_TH_WIN_SEL : CR_TH_WIN_BG;
    uint16_t bdr = hi ? CR_TH_BORDER_ACT : CR_TH_BORDER;
    uint16_t lfg = hi ? CR_TH_TITLE : CR_TH_LABEL;
    uint16_t vfg = hi ? CR_TH_TEXT : CR_TH_TEXT;
    /* Centre the text in the space above the gauge (or in the whole row). */
    int ty = y + (bar_val >= 0 && h >= 28 ? (h - 21) / 2 : (h - 12) / 2);
    int lx = x + (hi ? 14 : 6);

    cr_theme_window(x, y, w, h, top, bg, bdr, hi);
    if (hi)
        cr_theme_text_bg(x + 5, ty, top, ">", 10, CR_TH_TITLE, bg);
    if (label && label[0])
        cr_theme_text_bg(lx, ty, top, label, w - (lx - x) - 6, lfg, bg);
    if (val && val[0]) {
        int vw = (int)text_w(CR_TH_FONT_S, val);
        int vx = x + w - 6 - vw;
        int min_vx = x + w / 2 - 8;
        if (vx < min_vx)
            vx = min_vx;
        cr_theme_text_bg(vx, ty, top, val, x + w - 5 - vx, vfg, bg);
    }
    if (bar_val >= 0 && bar_max > 0 && h >= 24)
        cr_theme_gauge(x + 6, y + h - 9, w - 12, 5, top, bar_val, bar_max, bar_col);
}

/* Floating Sega toast banner for momentary status messages. */
void cr_theme_toast(int top, const char *msg)
{
    if (!msg || !msg[0])
        return;
    cr_theme_window(12, 190, 216, 24, top, CR_TH_WIN_SEL, CR_TH_BORDER_ACT, 1);
    cr_theme_text_bg(20, 196, top, msg, 200, CR_TH_TITLE, CR_TH_WIN_SEL);
}

/* Filled disc clipped to the strip (loading-screen sun). */
static void cr_theme_disc(int cx, int cy, int r, int top, uint16_t col)
{
    for (int dy = -r; dy <= r; dy++) {
        int y = cy + dy, dx = 0;
        if (y < top || y >= top + CR_TH_STRIP_H)
            continue;
        while ((dx + 1) * (dx + 1) + dy * dy <= r * r)
            dx++;
        cv_rect(cx - dx, y - top, dx * 2 + 1, 1, col);
    }
}

/* A soft disc in 1/16 px (centre and radius), clipped to the strip. */
static void cr_theme_disc16(int cx16, int cy16, int r16, int top, uint16_t col)
{
    int x0 = (cx16 - r16) >> 4, x1 = (cx16 + r16) >> 4;
    int y0 = (cy16 - r16) >> 4, y1 = (cy16 + r16) >> 4;
    int rr = r16 * r16;
    if (y1 < top || y0 >= top + CR_TH_STRIP_H)
        return;
    if (y0 < top)
        y0 = top;
    if (y1 >= top + CR_TH_STRIP_H)
        y1 = top + CR_TH_STRIP_H - 1;
    for (int y = y0; y <= y1; y++) {
        int dy = y * 16 + 8 - cy16;
        for (int x = x0; x <= x1; x++) {
            int dx = x * 16 + 8 - cx16;
            if (dx * dx + dy * dy <= rr)
                cv_pset(x, y - top, col);
        }
    }
}

/* A full palm crown shared by the home art and the loading medallion. Eight
 * fronds arch out of the crown on quadratic spines (control point, tip; in
 * home-screen pixels, scaled by num/den). Each is a leaf that swells and then
 * tapers to a point: a shaded underside, a lit upper face and a fine midrib,
 * so the crown reads as one full, rounded palm top at 240x240. */
static void cr_theme_palm_crown(int cx, int cy, int num, int den, int top)
{
    static const int8_t fr[8][5] = {
        /* control dx, dy, tip dx, dy, widest radius (1/4 px) */
        { -8, -28, -30, -20, 10}, {  8, -28,  30, -18, 10},
        {-24, -26, -50,  -4, 13}, { 22, -26,  44,  -2, 13},
        {-32, -12, -62,  20, 13}, { 30, -10,  58,  22, 13},
        {-18,   0, -34,  34, 11}, { 18,   2,  32,  36, 11},
    };
    const int n = 56;
    /* small crowns keep most of their leaf width so they still read as full */
    int rnum = num * 3 + den, rden = den * 4;
    int ext = (cy + (36 * num) / den + 6);
    if (ext < top || cy - (34 * num) / den - 6 >= top + CR_TH_STRIP_H)
        return;
    for (int pass = 0; pass < 3; pass++) {
        for (int f = 0; f < 8; f++) {
            int c16x = fr[f][0] * 16 * num / den, c16y = fr[f][1] * 16 * num / den;
            int t16x = fr[f][2] * 16 * num / den, t16y = fr[f][3] * 16 * num / den;
            int rmax = fr[f][4] * 4 * rnum / rden;         /* 1/16 px */
            for (int t = 0; t <= n - 2; t++) {
                int a = 2 * (n - t) * t, b = t * t;
                int x16 = cx * 16 + 8 + (a * c16x + b * t16x) / (n * n);
                int y16 = cy * 16 + 8 + (a * c16y + b * t16y) / (n * n);
                /* leaf profile: 0.64 of full width at the crown, widest at
                 * 3/8 of the way out, a single pixel at the tip */
                int r16 = rmax * (n - t) * (4 * t + n) * 16 / (25 * n * n);
                if (r16 < 9)
                    r16 = 9;
                if (pass == 0)
                    cr_theme_disc16(x16, y16 + 16, r16, top, CR_TH_LEAF_DARK);
                else if (pass == 1)
                    cr_theme_disc16(x16, y16 - 4, r16 - 4 > 8 ? r16 - 4 : 8, top, CR_TH_LEAF_MID);
                else if (t > n / 10 && t < (n * 7) / 10)
                    cr_theme_disc16(x16, y16 - r16 / 2, 8, top, CR_TH_LEAF_HI);
            }
        }
    }
    /* The crown's knot and a cluster of three coconuts under it. */
    cr_theme_disc16(cx * 16 + 8, cy * 16 + 8 + 16, 40 * num / den + 8, top, CR_TH_LEAF_DARK);
    cr_theme_disc16((cx - 4 * num / den) * 16 + 8, (cy + 5 * num / den) * 16 + 8,
                    48 * num / den + 4, top, CR_TH_COCONUT);
    cr_theme_disc16((cx + 3 * num / den) * 16 + 8, (cy + 6 * num / den) * 16 + 8,
                    48 * num / den + 4, top, CR_TH_COCONUT);
    cr_theme_disc16(cx * 16 + 8, (cy + 9 * num / den) * 16 + 8,
                    44 * num / den + 4, top, CR_TH_COCONUT);
    if (den <= 2 * num) {
        cr_theme_disc16((cx - 5) * 16 + 8, (cy + 4) * 16 + 8, 13, top, CR_TH_TRUNK_MID);
        cr_theme_disc16((cx + 2) * 16 + 8, (cy + 5) * 16 + 8, 13, top, CR_TH_TRUNK_MID);
    }
}

/* Calm sea: a bright horizon line at y0, then three flat bands that deepen
 * toward the viewer (h1, h2, h3 rows). Glints are drawn by the caller. */
static void cr_theme_sea(int x0, int w, int y0, int h1, int h2, int h3, int top)
{
    cv_rect(x0, y0 - top, w, 1, CR_TH_SEA_HORIZON);
    cv_rect(x0, y0 + 1 - top, w, h1, CR_TH_SEA_TOP);
    cv_rect(x0, y0 + 1 + h1 - top, w, h2, CR_TH_SEA_MID);
    cv_rect(x0, y0 + 1 + h1 + h2 - top, w, h3, CR_TH_SEA_DEEP);
}

/* A short, single-pixel glint centred on cx. */
static void cr_theme_glint(int cx, int y, int w, int top)
{
    cv_rect(cx - w / 2, y - top, w, 1, CR_TH_SEA_SHIMMER);
}

/* Desert Island themed loading screen strip (replaces Desert Island stripes/splash).
 * The medallion is a small version of the home-screen island: sunset bands,
 * a round sun, quiet water, a rounded sandbank and a curved palm. */
void cr_theme_loading_strip(int top, const char *title, const char *sub, int pct)
{
    const char *hdr = (title && title[0]) ? title : "DESERT ISLAND";
    const char *st = (sub && sub[0]) ? sub : "LOADING...";
    const char *banner = "DESERT ISLAND";
    int dup = 1;
    int tw = (int)text_w(CR_TH_FONT_M, banner);
    for (int i = 0; dup && (hdr[i] || banner[i]); i++)
        dup = hdr[i] == banner[i];

    if (pct < 0)
        pct = 0;
    if (pct > 100)
        pct = 100;

    cr_theme_bg(top);

    /* Outer Sega arcade frame */
    cr_theme_window(6, 6, 228, 228, top, CR_TH_WIN_BG, CR_TH_BORDER_ACT, 1);

    /* Top Sega title banner, title centred */
    cr_theme_window(14, 14, 212, 28, top, CR_TH_HDR_BG, CR_TH_BORDER, 0);
    cr_theme_text_m(14 + (212 - tw) / 2, 20, top, banner, 200, CR_TH_TITLE, CR_TH_HDR_BG);

    /* Framed island medallion in the centre (x=24..216, y=48..154) */
    cr_theme_window(24, 48, 192, 106, top, CR_TH_SKY_MID, CR_TH_BORDER, 0);
    if (152 >= top && 50 < top + CR_TH_STRIP_H) {
        static const uint8_t shore[] = {16, 30, 38, 43, 46, 47, 47, 45, 41, 34, 22};
        /* Sky bands inside medallion (no clouds) */
        cv_rect(26, 50 - top, 188, 22, CR_TH_SKY_UPPER);
        cv_rect(26, 72 - top, 188, 20, CR_TH_SKY_MID);
        cv_rect(26, 92 - top, 188, 18, CR_TH_SKY_WARM);
        cv_rect(26, 110 - top, 188, 10, CR_TH_SKY_HORIZON);
        /* Setting sun with a warm rim */
        cr_theme_disc(176, 70, 10, top, CR_TH_SUN_GLOW);
        cr_theme_disc(175, 69, 8, top, CR_TH_SUN_CORE);
        /* The same calm three-band water as HOME, glints under the sun */
        cr_theme_sea(26, 188, 120, 8, 9, 14, top);
        cr_theme_glint(176, 123, 12, top);
        cr_theme_glint(177, 126, 8, top);
        cr_theme_glint(178, 129, 4, top);
        cr_theme_glint(48, 141, 8, top);
        cr_theme_glint(184, 144, 6, top);
        /* Rounded sandbank with a foam edge on its lower shore */
        for (int row = 0; row < (int)sizeof shore; row++) {
            int y = 117 + row, half = shore[row];
            if (y < top || y >= top + CR_TH_STRIP_H)
                continue;
            cv_rect(112 - half, y - top, half * 2, 1, row >= 9 ? CR_TH_FOAM : CR_TH_SAND_SHAD);
            if (row < 9) {
                cv_rect(112 - half + 2, y - top, half * 2 - 4, 1, CR_TH_SAND_MID);
                if (row < 7 && half > 6)
                    cv_rect(112 - half + 3, y - top, half * 2 - 9, 1, CR_TH_SAND_HI);
            }
        }
        /* Gently curved trunk */
        for (int i = 0; i <= 44; i++) {
            int y = 120 - i, x = 108 + (i * i * 7) / (44 * 44), w = 5 - (i * 2) / 44;
            if (y < top || y >= top + CR_TH_STRIP_H)
                continue;
            cv_rect(x, y - top, w, 1, CR_TH_TRUNK_DARK);
            cv_rect(x + 1, y - top, w - 2, 1, CR_TH_TRUNK_MID);
            cv_rect(x + 1, y - top, 1, 1, CR_TH_TRUNK_LIGHT);
        }
        /* The same full palm crown as HOME, at a little over half size */
        cr_theme_palm_crown(117, 76, 11, 20, top);
    }

    /* Loading status window at bottom of frame. The banner already names the
     * instrument, so a plain load shows its status and percentage instead. */
    cr_theme_window(14, 160, 212, 64, top, CR_TH_HDR_BG, CR_TH_BORDER, 0);
    if (dup) {
        char pc[8];
        cr_theme_int(pc, pct, 0, sizeof pc);
        cr_theme_cat(pc, "%", sizeof pc);
        cr_theme_text_bg(24, 168, top, st, 192, CR_TH_TITLE, CR_TH_HDR_BG);
        cr_theme_text_bg(24, 184, top, pc, 192, CR_TH_LABEL, CR_TH_HDR_BG);
    } else {
        cr_theme_text_bg(24, 168, top, hdr, 192, CR_TH_TITLE, CR_TH_HDR_BG);
        cr_theme_text_bg(24, 184, top, st, 192, CR_TH_LABEL, CR_TH_HDR_BG);
    }
    cr_theme_gauge(24, 204, 192, 10, top, pct, 100, CR_TH_ACCENT);
}

void cr_theme_loading_draw(const char *title, const char *sub, int pct)
{
    cv_oy = 0;
    cv_scroll = 0;
    for (int top = 0; top < CR_TH_H; top += CR_TH_STRIP_H) {
        cv_begin(CR_TH_W, CR_TH_STRIP_H, CR_TH_BG_DARK);
        cr_theme_loading_strip(top, title, sub, pct);
        cv_blit(0, top);
    }
}

#endif /* CR_THEME_C */
