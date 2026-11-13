/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef CR_DI_SOUND_H
#define CR_DI_SOUND_H
/* Firmware unity-build API. Include after voice.c and the engine tables. */
static int16_t cr_di_sound_voice_mode(track_t *t)
{
    /* cap() may depend on the requested mode, so ask about POLY rather than
     * a factory program's UNISON stack. Preserve the caller's mode until it
     * commits the returned choice. */
    int16_t saved = t->p[P_VOICE];
    uint32_t cap;
    t->p[P_VOICE] = V_POLY;
    cap = trk_nvoice(t);
    t->p[P_VOICE] = saved;
    return cap > 1u ? V_POLY : V_MONO;
}
/* Shared factory catalog, zero-based bank/preset indices; display preset + 1.
 * Each bank follows ENGINE_ORDER. INIT and synth bass programs are omitted.
 * These helpers are defined by cr_di_sound.c after the UI's sound loaders. */
static uint32_t cr_di_sound_banks(void);
static uint32_t cr_di_sound_engine(uint32_t bank);
static uint32_t cr_di_sound_count(uint32_t bank);
static uint32_t cr_di_sound_pool_pos(uint32_t bank, uint32_t preset);
static void cr_di_sound_name(uint32_t bank, uint32_t preset, char *out, uint32_t size);
static void cr_di_sound_load(uint32_t layer, uint32_t bank, uint32_t preset);
static void cr_di_sound_defaults(void);
#endif
