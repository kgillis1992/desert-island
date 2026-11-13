/* SPDX-License-Identifier: GPL-3.0-only */
/* Firmware unity build: included after cr_ui.c, through cr_di_settings.c.
 * Keep the standard engine tables, original preset indices and patch blobs
 * intact. Both layers address this same filtered factory catalog. */
static int cr_di_sound_is_bass(const char *name)
{
    /* Existing factory metadata marks mono leads as well as basses. It cannot
     * classify bass, so filter the factory program names, plus FM TONE's
     * explicitly documented WOBBLE bass. This is unrelated to voice caps. */
    return strstr(name, "BASS") || strstr(name, "Bass") ||
           strstr(name, "bass") || !strcmp(name, "DEEP SUB") ||
           !strcmp(name, "WOBBLE");
}
static uint32_t cr_di_sound_count(uint32_t bank)
{
    uint32_t e = cr_di_sound_engine(bank), k, n = 0;
    if (e >= NENGINES) return 0;
    for (k = pool_f0(e); k < ENGINES[e]->npresets; k++)
        if (!cr_di_sound_is_bass(ENGINES[e]->presets[k].name)) n++;
    return n;
}
static uint32_t cr_di_sound_engine(uint32_t bank)
{
    uint32_t i;
    for (i = 0; i < NELEM(ENGINE_ORDER); i++) {
        uint32_t e = ENGINE_ORDER[i];
        if (!cu_engine_melodic(e)) continue;
        if (!bank--) return e;
    }
    return NENGINES;
}
static uint32_t cr_di_sound_banks(void)
{
    uint32_t n = 0;
    while (cr_di_sound_engine(n) < NENGINES) n++;
    return n;
}
static uint32_t cr_di_sound_pool_pos(uint32_t bank, uint32_t preset)
{
    uint32_t e = cr_di_sound_engine(bank), k;
    if (e >= NENGINES) return 0;
    for (k = pool_f0(e); k < ENGINES[e]->npresets; k++) {
        if (cr_di_sound_is_bass(ENGINES[e]->presets[k].name)) continue;
        if (!preset--) return 1u + k - pool_f0(e);
    }
    return 0;
}
static void cr_di_sound_load(uint32_t layer, uint32_t bank, uint32_t preset)
{
    uint32_t e = cr_di_sound_engine(bank);
    uint32_t pos = cr_di_sound_pool_pos(bank, preset);
    if (layer >= 2u || e >= NENGINES || !pos) return;
    /* Use the factory program itself; a user binding in the legacy pool may
     * replace a permitted program with a bass patch. */
    cu_load(&trk[layer], e, pool_f0(e) + pos - 1u, (int)layer);
    trk[layer].p[P_DIST] = 0; /* Dedicated DI lead insert owns Drive; chord stays clean. */
    trk[layer].trim = cb_trim(e, pool_f0(e) + pos - 1u);
    cu_pos_sync();
    /* eng_req may still be fading toward this engine. Note dispatch chooses
     * the mode from the active engine once the switch has completed. */
}
static void cr_di_sound_name(uint32_t bank, uint32_t preset, char *out, uint32_t size)
{
    uint32_t e = cr_di_sound_engine(bank);
    uint32_t pos = cr_di_sound_pool_pos(bank, preset);
    if (!size) return;
    if (e >= NENGINES || !pos) { out[0] = 0; return; }
    snprintf(out, size, "%02u %s", (unsigned)preset + 1u,
             ENGINES[e]->presets[pool_f0(e) + pos - 1u].name);
}
static void cr_di_sound_defaults(void)
{
    uint32_t l, b;
    for (l = 0; l < 2u; l++)
        for (b = 0; b < cr_di_sound_banks(); b++)
            if (cr_di_sound_engine(b) == trk[l].eng_req) {
                cr_di_sound_load(l, b, 0);
                break;
            }
}
