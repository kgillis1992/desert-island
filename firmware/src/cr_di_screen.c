/* SPDX-License-Identifier: GPL-3.0-only */
#include "cr_di_screen.h"
#if CR_DESERT_ISLAND
/* gfx.c provides the canvas, colours and native fonts. All text is clipped
 * to its card. No theme, engine, transport or mutable UI state is read. */
static void di_screen_text(int x, int y, int top, const char *s, int width, uint16_t fg)
{
    cv_text_fit(x, y - top, &AF_S, s, fg, 0, width);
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
    static const char *const root[12] = {"C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"};
    static const char *const q[CR_Q_COUNT] = {"", "dim", "m", "", "sus", "+", "5", "m4", "6/3", "6/5", "m6/3", "m6/5", "7b9"};
    /* Extension numbers are explicit and deterministic, including unusual masks. */
    if (n) out[0] = 0;
    di_cat(out, n, root[p->root_pc]); di_cat(out, n, q[p->quality]);
    di_cat(out, n, p->ext & 1 ? "6" : ""); di_cat(out, n, p->ext & 2 ? "7" : "");
    di_cat(out, n, p->ext & 4 ? "M7" : ""); di_cat(out, n, p->ext & 8 ? "9" : "");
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
    int top; unsigned i;
    cr_di_screen_t copy = *state;
    const cr_di_screen_t *s = &copy;
    cr_di_settings_clamp(&copy.settings);
    copy.sound_name[0][31] = copy.sound_name[1][31] = 0;
    cv_oy = 0; cv_scroll = 0;
    for (top = 0; top < 240; top += 40) {
        cv_begin(240, 40, 0);
        di_screen_text(12, 12, top, "DESERT ISLAND", 148, 0xffff);
        di_screen_text(162, 12, top, s->latch ? "LATCH ON" : "LATCH OFF", 70, s->latch ? 0xff20 : 0x8410);
        for (i = 0; i < 6; i++) {
            char chord[32], line[48];
            const cr_di_slot_t *p = &s->settings.slots[i];
            int x = 12 + (i % 2) * 114, y = 44 + (i / 2) * 30;
            if (p->assigned) di_screen_chord(p, chord, sizeof chord);
            else { chord[0] = 0; di_cat(chord, sizeof chord, "--"); }
            line[0] = 0;
            di_chr(line, sizeof line, s->settings.selected == (int)i ? '>' : ' ');
            di_uint(line, sizeof line, i + 1);
            di_cat(line, sizeof line, " "); di_cat(line, sizeof line, chord);
            di_screen_text(x, y, top, line, 106, s->settings.selected == (int)i ? 0xff20 : 0xffff);
        }
        for (i = 0; i < 2; i++) {
            char line[32]; int y = 144 + i * 46;
            const cr_di_settings_layer_t *p = &s->settings.layer[i];
            line[0] = 0;
            di_cat(line, sizeof line, i ? "LEAD" : "CHORD"); di_cat(line, sizeof line, "  ");
            di_uint(line, sizeof line, p->level); di_cat(line, sizeof line, "  ");
            di_cat(line, sizeof line, p->mute ? "MUTE" : "ON");
            di_screen_text(12, y, top, line, 216, p->mute ? 0x8410 : 0xffff);
            di_screen_text(12, y + 16, top, s->sound_name[i], 216, 0x9df3);
        }
        cv_blit(0, top);
    }
}
#endif
