/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef CR_DI_SOUND_H
#define CR_DI_SOUND_H
#include "cr_di_layer.h"
/* WHEEL is unconditional in engines.c; these local catalog defaults name its
 * reserved slot and permit the catalog guard without changing build profiles. */
#ifndef ENGI_WHEEL
#define ENGI_WHEEL 7u
#endif
#ifndef FELUCCA_WHEEL
#define FELUCCA_WHEEL 1
#endif
/* Firmware unity-build API. Include after voice.c and the engine tables. */
static int16_t cr_di_sound_voice_mode(track_t *t)
{
    /* cap() may depend on the requested mode, so ask about POLY rather than
     * a factory program's UNISON stack. Preserve the caller's mode until it
     * commits the returned choice. */
#if CR_DESERT_ISLAND
    if (t == &trk[1] && !cr_di_layers.lead[CR_DI_POLYPHONY]) return V_MONO;
#endif
    int16_t saved = t->p[P_VOICE];
    uint32_t cap;
    t->p[P_VOICE] = V_POLY;
    /* The same count as trk_nvoice (voice.c), computed here: that function sits in
     * RAMTEXT, and a flash-side call to it is out of range on the chip's linker. */
    {
        const engine_t *e = ENGINES[t->engine];
        uint32_t c = e->cap ? e->cap(t) : e->poly;
        cap = !c ? NPOLY : c < NVOICE ? c : NVOICE;
    }
    t->p[P_VOICE] = saved;
    return cap > 1u ? V_POLY : V_MONO;
}
/* Ordered shared catalog. Bank/preset arguments remain editor-compatible
 * engine-bank and per-engine catalog ordinals; Home uses global positions.
 * Defined after the UI loaders by cr_di_sound.c. */
static int cr_di_sound_is_bass(const char *name);
static uint32_t cr_di_sound_banks(void);
static uint32_t cr_di_sound_engine(uint32_t bank);
static uint32_t cr_di_sound_count(uint32_t bank);
static uint32_t cr_di_sound_pool_pos(uint32_t bank, uint32_t preset);
static void cr_di_sound_name(uint32_t bank, uint32_t preset, char *out, uint32_t size);
static void cr_di_sound_load(uint32_t layer, uint32_t bank, uint32_t preset);
static void cr_di_sound_defaults(void);
static uint32_t cr_di_sound_total(void);
static int cr_di_sound_at(uint32_t index, uint32_t *bank_out, uint32_t *preset_out);
static uint32_t cr_di_sound_bank_of(uint32_t engine);
static uint32_t cr_di_sound_preset_of(uint32_t layer);
static uint32_t cr_di_sound_pos(uint32_t layer);
static uint32_t cr_di_sound_index_of(uint32_t layer);
static void cr_di_sound_select(uint32_t layer, uint32_t index);
static void cr_di_sound_step(uint32_t layer, int32_t step);
#endif
