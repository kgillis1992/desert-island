/* SPDX-License-Identifier: GPL-3.0-only */
#include "cr_di_settings.h"
#if CR_DESERT_ISLAND
#ifdef CR_DI_NLAYER
#include "cr_di_sound.c"
#endif
static unsigned di_limit(unsigned v, unsigned hi) { return v > hi ? hi : v; }
void cr_di_settings_defaults(cr_di_settings_t *s)
{
    unsigned i;
    static const uint8_t roots[11] = {0, 2, 4, 5, 7, 9, 11, 0, 2, 5, 7};
    *s = (cr_di_settings_t){0};
    for (i = 0; i < 11; i++) {
        s->slots[i].root_pc = roots[i];
        s->slots[i].quality = i == 1 || i == 2 || i == 5 ? CR_Q_MIN : CR_Q_MAJ;
        s->slots[i].assigned = 1;
    }
    s->selected = -1;
    for (i = 0; i < 2; i++) { s->layer[i].sound = 65535; s->layer[i].level = 100; }
}
void cr_di_settings_clamp(cr_di_settings_t *s)
{
    unsigned i, j;
    for (i = 0; i < 11; i++) {
        cr_di_slot_t *p = &s->slots[i];
        p->root_pc = di_limit(p->root_pc, 11);
        p->quality = p->quality < CR_Q_DIM ? CR_Q_DIM : di_limit(p->quality, CR_Q_COUNT - 1);
        p->ext = di_limit(p->ext, 15);
        p->inversion = di_limit(p->inversion, CR_DI_MAX_INVERSION);
        p->assigned = 1;
    }
    if (s->selected < -1) s->selected = -1;
    if (s->selected > 10) s->selected = 10;
    if (s->selected >= 0 && !s->slots[(unsigned)s->selected].assigned) s->selected = -1;
    s->latch = di_limit(s->latch, 1);
    for (i = 0; i < 2; i++) {
        cr_di_settings_layer_t *p = &s->layer[i];
        if (p->sound > CR_DI_SOUND_MAX) p->sound = CR_DI_SOUND_DEFAULT;
        p->level = di_limit(p->level, 100); p->mute = di_limit(p->mute, 1);
        p->glide_on = di_limit(p->glide_on, 1); p->glide_ms = di_limit(p->glide_ms, 2000);
        for (j = 0; j < 2; j++) p->fx[j] = di_limit(p->fx[j], 100);
    }
}
static uint32_t di_check(const uint8_t *b)
{
    unsigned i; uint32_t h = 2166136261u;
    for (i = 0; i < 60; i++) h = (h ^ b[i]) * 16777619u;
    return h;
}
void cr_di_settings_pack(const cr_di_settings_t *s, uint8_t out[64])
{
    unsigned i, k = 8; uint32_t h; cr_di_settings_t copy = *s;
    cr_di_settings_clamp(&copy); s = &copy;
    for (i = 0; i < 64; i++) out[i] = 0;
    out[0] = 'D'; out[1] = 'I'; out[2] = 'S'; out[3] = '1'; out[4] = CR_DI_SETTINGS_VERSION; out[5] = CR_DI_SETTINGS_SIZE;
    out[6] = (uint8_t)s->selected; out[7] = s->latch;
    for (i = 0; i < 11; i++) {
        const cr_di_slot_t *p = &s->slots[i];
        out[k++] = p->root_pc | (p->quality << 4);
        out[k++] = p->ext | (p->inversion << 4); out[k++] = p->assigned;
    }
    for (i = 0; i < 2; i++) {
        const cr_di_settings_layer_t *p = &s->layer[i];
        out[k++] = p->sound; out[k++] = p->sound >> 8;
        out[k++] = p->level; out[k++] = p->mute; out[k++] = p->glide_on;
        out[k++] = p->glide_ms; out[k++] = p->glide_ms >> 8;
        out[k++] = p->fx[0]; out[k++] = p->fx[1];
    }
    h = di_check(out);
    for (i = 0; i < 4; i++) out[60 + i] = h >> (8 * i);
}
int cr_di_settings_import(cr_di_settings_t *s, const void *data, unsigned n)
{
    const uint8_t *b = data; unsigned i, k = 8; uint32_t h = 0;
    cr_di_settings_defaults(s);
    if (!b || n != 64) return 0;
    for (i = 0; i < 4; i++) h |= (uint32_t)b[60 + i] << (8 * i);
    if (b[0] != 'D' || b[1] != 'I' || b[2] != 'S' || b[3] != '1' || (b[4] != 1 && b[4] != CR_DI_SETTINGS_VERSION) || b[5] != CR_DI_SETTINGS_SIZE || h != di_check(b)) return 0;
    s->selected = b[6] < 128 ? (int8_t)b[6] : (int8_t)((int)b[6] - 256); s->latch = b[7];
    for (i = 0; i < (b[4] == 1 ? 6u : 11u); i++) {
        cr_di_slot_t *p = &s->slots[i];
        if (b[4] == 1) {
            p->root_pc = b[k++]; p->quality = b[k++]; p->ext = b[k++];
            p->inversion = b[k++]; p->assigned = b[k++];
        } else {
            p->root_pc = b[k] & 15; p->quality = b[k++] >> 4;
            p->ext = b[k] & 15; p->inversion = b[k++] >> 4; p->assigned = b[k++];
        }
    }
    for (i = 0; i < 2; i++) {
        cr_di_settings_layer_t *p = &s->layer[i];
        p->sound = b[k] | (uint16_t)b[k+1] << 8; k += 2;
        p->level = b[k++]; p->mute = b[k++]; p->glide_on = b[k++];
        p->glide_ms = b[k] | (uint16_t)b[k+1] << 8; k += 2;
        p->fx[0] = b[k++]; p->fx[1] = b[k++];
    }
    cr_di_settings_clamp(s); return 1;
}
void cr_di_settings_apply(const cr_di_settings_t *s, cr_t *c)
{
    unsigned i; cr_di_settings_t copy = *s; cr_di_settings_clamp(&copy);
    for (i = 0; i < CR_DI_SLOT_COUNT; i++) c->di_slots[i] = copy.slots[i];
    c->di_selected = -1; c->di_harmony.valid = 0;
    if (copy.selected >= 0 && copy.selected < CR_DI_SLOT_COUNT) cr_di_slot_select(c, copy.selected);
    c->sticky = copy.latch;
}
void cr_di_settings_capture(cr_di_settings_t *s, const cr_t *c)
{
    unsigned i;
    for (i = 0; i < CR_DI_SLOT_COUNT; i++) s->slots[i] = c->di_slots[i];
    s->selected = c->di_selected; s->latch = c->sticky;
    cr_di_settings_clamp(s);
}
#endif
