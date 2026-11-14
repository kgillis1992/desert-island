/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef CR_THEME_H
#define CR_THEME_H

#include <stdint.h>

/*
 * Desert Island shared Sega 16-bit menu theme (colours, fonts, window borders,
 * gauges, layout geometry, and loading screen). Every Desert Island page
 * (Home, Chord Edit, SEL Lead submenu, FX Sends, FX Routing, FX parameter
 * pages, ENV/LFO, Song Mode, SAVE, RECORD/Options, and loading screens) draws
 * through this module so look, typography, borders, and layout rules match.
 */

/* Screen & strip dimensions */
#define CR_TH_W            240
#define CR_TH_H            240
#define CR_TH_STRIP_H       40

/* Shared typography (from gfx.c / ui_fonts.h) */
#define CR_TH_FONT_S       (&AF_S)
#define CR_TH_FONT_M       (&AF_M)
#define CR_TH_FONT_L       (&AF_L)

/* Sega 16-bit menu colour palette (RGB565) */
#define CR_TH_BG_DARK      0x0843u /* Deep arcade midnight navy */
#define CR_TH_BG_GRID      0x10A6u /* Subtle menu scanline / grid navy */
#define CR_TH_WIN_BG       0x0908u /* Classic Sega royal blue window fill */
#define CR_TH_WIN_ALT      0x0885u /* Inset dark blue panel fill */
#define CR_TH_WIN_SEL      0x1A52u /* Active / highlighted row fill */
#define CR_TH_HDR_BG       0x114Bu /* Header / footer cobalt banner fill */
#define CR_TH_SHADOW       0x0001u /* Outer drop shadow */
#define CR_TH_BORDER_HI    0xDF7Fu /* Outer silver-ice bevel highlight */
#define CR_TH_BORDER       0x3DDFu /* Inner Sega electric cyan-blue border */
#define CR_TH_BORDER_ACT   0xFE60u /* Focused / active Sega arcade gold border */
#define CR_TH_CORNER       0xFE60u /* Corner rivet gold pixel accent */

/* Shared text & meter colours */
#define CR_TH_TEXT         0xFFFFu /* Crisp white for values & sound names */
#define CR_TH_TITLE        0xFE60u /* Sega arcade gold for titles & cursors */
#define CR_TH_LABEL        0x8F1Fu /* Ice cyan for field & knob labels */
#define CR_TH_ACCENT       0x47E9u /* Arcade emerald green for Chord / ON */
#define CR_TH_LEAD         0xFD20u /* Arcade warm amber-gold for Lead */
#define CR_TH_ALERT        0xF986u /* Arcade crimson-coral for MUTE / alert */
#define CR_TH_DIM          0x5B51u /* Muted steel blue-grey for inactive slots */
#define CR_TH_BAR_BG       0x0825u /* Dark navy gauge trough (an empty gauge must read as empty) */

/* Home screen Desert Island art palette (cloud-free sky, simpler water, bigger island) */
#define CR_TH_SKY_TOP      0x1086u
#define CR_TH_SKY_UPPER    0x194Au
#define CR_TH_SKY_MID      0x320Eu
#define CR_TH_SKY_WARM     0x62B0u
#define CR_TH_SKY_HORIZON  0x9B92u
#define CR_TH_SUN_CORE     0xFF74u
#define CR_TH_SUN_GLOW     0xFE4Au
#define CR_TH_SEA_HORIZON  0x5DFBu
#define CR_TH_SEA_TOP      0x0B72u
#define CR_TH_SEA_MID      0x0ACFu
#define CR_TH_SEA_DEEP     0x0A2Cu
#define CR_TH_SEA_SHIMMER  0xEF14u
#define CR_TH_FOAM         0xDF7Fu
#define CR_TH_SAND_HI      0xF690u
#define CR_TH_SAND_MID      0xE58Au
#define CR_TH_SAND_SHAD     0xBBE5u
#define CR_TH_TRUNK_DARK   0x59E2u
#define CR_TH_TRUNK_MID    0x7AC4u
#define CR_TH_TRUNK_LIGHT  0x9BC7u
#define CR_TH_COCONUT      0x4941u
#define CR_TH_LEAF_DARK    0x0B64u
#define CR_TH_LEAF_MID     0x1CE8u
#define CR_TH_LEAF_HI      0x668Au

/* Standard non-home page layout geometry */
#define CR_TH_HDR_X          2
#define CR_TH_HDR_Y          2
#define CR_TH_HDR_W        236
#define CR_TH_HDR_H         22

#define CR_TH_BODY_X         2
#define CR_TH_BODY_Y        26
#define CR_TH_BODY_W       236
#define CR_TH_BODY_H       188

#define CR_TH_FTR_X          2
#define CR_TH_FTR_Y        216
#define CR_TH_FTR_W        236
#define CR_TH_FTR_H         22

/* Home screen layout geometry */
#define CR_TH_SLOTS_X        2
#define CR_TH_SLOTS_Y        2
#define CR_TH_SLOTS_W       68
#define CR_TH_SLOT_H        11
#define CR_TH_SLOT_STEP     12

/* Key info bar directly above the side-by-side Chord and Lead boxes */
#define CR_TH_KEY_X          2
#define CR_TH_KEY_Y          2   /* key bar across the top, above the list and the island */
#define CR_TH_LIST_DY       28   /* island art and chord list sit below the key bar */
#define CR_TH_LIST_H       136   /* list backing: from the list's top to the chord cards */
#define CR_TH_KEY_W        236
#define CR_TH_KEY_H         26

/* Side-by-side half-width Chord and Lead boxes on one line */
#define CR_TH_BOX_Y        163
#define CR_TH_BOX_H         75
#define CR_TH_BOX_W        117
#define CR_TH_CHORD_X        2
#define CR_TH_LEAD_X       121

/* Four home knob labels */
#define CR_TH_KNOB_CHORD_VOL "Chord volume"
#define CR_TH_KNOB_CHORD_FX  "Chord FX/clean mix"
#define CR_TH_KNOB_LEAD_VOL  "Lead volume"
#define CR_TH_KNOB_LEAD_FX   "Lead FX mix"

/* String & number formatting helpers (no libc dependency) */
void cr_theme_cpy(char *dst, const char *src, int cap);
void cr_theme_cat(char *dst, const char *src, int cap);
void cr_theme_int(char *dst, int val, int plus, int cap);

/* Strip-aware Sega theme drawing primitives */
void cr_theme_bg(int top);
void cr_theme_window(int x, int y, int w, int h, int top, uint16_t fill, uint16_t border, int active);
void cr_theme_panel(int x, int y, int w, int h, int top, uint16_t fill, uint16_t border);
void cr_theme_text(int x, int y, int top, const char *s, int maxw, uint16_t fg);
void cr_theme_text_bg(int x, int y, int top, const char *s, int maxw, uint16_t fg, uint16_t bg);
void cr_theme_text_m(int x, int y, int top, const char *s, int maxw, uint16_t fg, uint16_t bg);
void cr_theme_text_l(int x, int y, int top, const char *s, int maxw, uint16_t fg, uint16_t bg);
void cr_theme_gauge(int x, int y, int w, int h, int top, int val, int max, uint16_t fg);
void cr_theme_header(int top, const char *title, const char *right);
void cr_theme_footer(int top, const char *left, const char *right);
void cr_theme_row(int x, int y, int w, int h, int top, const char *label, const char *val,
                  int hi, int bar_val, int bar_max, uint16_t bar_col);
void cr_theme_toast(int top, const char *msg);
void cr_theme_loading_strip(int top, const char *title, const char *sub, int pct);
void cr_theme_loading_draw(const char *title, const char *sub, int pct);

#endif /* CR_THEME_H */
