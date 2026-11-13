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

/* Shared Sega top header bar for non-home menus. */
void cr_theme_header(int top, const char *title, const char *right)
{
    cr_theme_window(CR_TH_HDR_X, CR_TH_HDR_Y, CR_TH_HDR_W, CR_TH_HDR_H, top,
                    CR_TH_HDR_BG, CR_TH_BORDER, 0);
    if (title && title[0])
        cr_theme_text_bg(CR_TH_HDR_X + 6, CR_TH_HDR_Y + 5, top, title, 146, CR_TH_TITLE, CR_TH_HDR_BG);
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
    if (left && left[0])
        cr_theme_text_bg(CR_TH_FTR_X + 6, CR_TH_FTR_Y + 5, top, left,
                         right && right[0] ? 136 : 224, CR_TH_LABEL, CR_TH_HDR_BG);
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
    int ty = y + (bar_val >= 0 && h >= 28 ? 4 : (h - 12) / 2);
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

/* Desert Island themed loading screen strip (replaces ChoralRoot stripes/splash). */
void cr_theme_loading_strip(int top, const char *title, const char *sub, int pct)
{
    const char *hdr = (title && title[0]) ? title : "DESERT ISLAND";
    const char *st = (sub && sub[0]) ? sub : "LOADING...";

    cr_theme_bg(top);

    /* Outer Sega arcade frame */
    cr_theme_window(6, 6, 228, 228, top, CR_TH_WIN_BG, CR_TH_BORDER_ACT, 1);

    /* Top Sega title banner */
    cr_theme_window(14, 14, 212, 28, top, CR_TH_HDR_BG, CR_TH_BORDER, 0);
    cr_theme_text_m(26, 21, top, "DESERT ISLAND", 188, CR_TH_TITLE, CR_TH_HDR_BG);

    /* Framed island medallion in the centre (x=24..216, y=48..154) */
    cr_theme_window(24, 48, 192, 106, top, CR_TH_SKY_MID, CR_TH_BORDER, 0);
    /* Sky bands inside medallion (no clouds) */
    cv_rect(26, 50 - top, 188, 22, CR_TH_SKY_UPPER);
    cv_rect(26, 72 - top, 188, 20, CR_TH_SKY_MID);
    cv_rect(26, 92 - top, 188, 18, CR_TH_SKY_WARM);
    cv_rect(26, 110 - top, 188, 10, CR_TH_SKY_HORIZON);
    /* Setting sun */
    cv_rect(164, 62 - top, 18, 14, CR_TH_SUN_GLOW);
    cv_rect(166, 64 - top, 14, 10, CR_TH_SUN_CORE);
    /* Simpler water */
    cv_rect(26, 120 - top, 188, 16, CR_TH_SEA_TOP);
    cv_rect(26, 136 - top, 188, 16, CR_TH_SEA_DEEP);
    cv_rect(162, 125 - top, 22, 2, CR_TH_SEA_SHIMMER);
    /* Island mound */
    cv_rect(72, 118 - top, 86, 14, CR_TH_SAND_MID);
    cv_rect(82, 112 - top, 66, 8, CR_TH_SAND_HI);
    cv_rect(68, 131 - top, 94, 2, CR_TH_FOAM);
    /* Palm trunk & canopy */
    cv_rect(110, 74 - top, 6, 40, CR_TH_TRUNK_DARK);
    cv_rect(112, 74 - top, 3, 38, CR_TH_TRUNK_LIGHT);
    cv_rect(90, 66 - top, 46, 8, CR_TH_LEAF_DARK);
    cv_rect(94, 62 - top, 38, 6, CR_TH_LEAF_MID);
    cv_rect(100, 58 - top, 26, 4, CR_TH_LEAF_HI);

    /* Loading status window at bottom of frame */
    cr_theme_window(14, 160, 212, 64, top, CR_TH_HDR_BG, CR_TH_BORDER, 0);
    cr_theme_text_bg(24, 168, top, hdr, 192, CR_TH_TITLE, CR_TH_HDR_BG);
    cr_theme_text_bg(24, 184, top, st, 192, CR_TH_LABEL, CR_TH_HDR_BG);
    cr_theme_gauge(24, 204, 192, 10, top, pct < 0 ? 0 : pct > 100 ? 100 : pct, 100, CR_TH_ACCENT);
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
