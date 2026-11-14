/* SPDX-License-Identifier: GPL-3.0-only */
/* Firmware unity build: included after cr_ui.c, through cr_di_settings.c.
 * Keep the standard engine tables, original preset indices and patch blobs
 * intact. Both layers address this same filtered factory catalog. */
/* Substring test (the firmware has no strstr): 1 when sub occurs in s. */
static int cr_di_sound_has(const char *s, const char *sub)
{
    const char *a, *b;
    for (; *s; s++) {
        a = s;
        b = sub;
        while (*b && *a == *b) {
            a++;
            b++;
        }
        if (!*b)
            return 1;
    }
    return 0;
}
static int cr_di_sound_is_bass(const char *name)
{
    /* Existing factory metadata marks mono leads as well as basses. It cannot
     * classify bass, so filter the factory program names, plus FM TONE's
     * explicitly documented WOBBLE bass. This is unrelated to voice caps. */
    return cr_di_sound_has(name, "BASS") || cr_di_sound_has(name, "Bass") ||
           cr_di_sound_has(name, "bass") || str_eq(name, "DEEP SUB") ||
           str_eq(name, "WOBBLE");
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
#if CR_DESERT_ISLAND
    cr_di_layer_set(&cr_di_layers, layer, CR_DI_SOUND, (int32_t)(preset + 1u));
#endif
    /* eng_req may still be fading toward this engine. Note dispatch chooses
     * the mode from the active engine once the switch has completed. */
}
static void cr_di_sound_name(uint32_t bank, uint32_t preset, char *out, uint32_t size)
{
    uint32_t e = cr_di_sound_engine(bank);
    uint32_t pos = cr_di_sound_pool_pos(bank, preset);
    if (!size) return;
    if (e >= NENGINES || !pos) { out[0] = 0; return; }
    /* "%02u %s": two-digit preset number, then the name (no snprintf on the chip) */
    char num[12];
    cu_int(num, (int32_t)(preset + 1u), 0, sizeof num);
    cu_cpy(out, preset + 1u < 10u ? "0" : "", size);
    cu_cat(out, num, size);
    cu_cat(out, " ", size);
    cu_cat(out, ENGINES[e]->presets[pool_f0(e) + pos - 1u].name, size);
}
static uint32_t cr_di_sound_total(void)
{
    uint32_t b, n = 0, nb = cr_di_sound_banks();
    for (b = 0; b < nb; b++)
        n += cr_di_sound_count(b);
    return n;
}
static int cr_di_sound_at(uint32_t index, uint32_t *bank_out, uint32_t *preset_out)
{
    uint32_t b, nb = cr_di_sound_banks();
    for (b = 0; b < nb; b++) {
        uint32_t n = cr_di_sound_count(b);
        if (index < n) {
            if (bank_out) *bank_out = b;
            if (preset_out) *preset_out = index;
            return 1;
        }
        index -= n;
    }
    return 0;
}
static uint32_t cr_di_sound_bank_of(uint32_t engine)
{
    uint32_t b, nb = cr_di_sound_banks(), e = engine % NENGINES;
    for (b = 0; b < nb; b++)
        if (cr_di_sound_engine(b) == e) return b;
    return 0;
}
static uint32_t cr_di_sound_preset_of(uint32_t layer)
{
    uint32_t l = layer & 1u;
    uint32_t b = cr_di_sound_bank_of(trk[l].eng_req);
    uint32_t n = cr_di_sound_count(b), p, best = 0;
    uint32_t raw_pos = cu_part_pos(l);
    if (!raw_pos || !n) return 0;
    for (p = 0; p < n; p++) {
        uint32_t pos = cr_di_sound_pool_pos(b, p);
        if (pos && pos <= raw_pos) best = p;
    }
    return best;
}
static uint32_t cr_di_sound_pos(uint32_t layer)
{
    return 1u + cr_di_sound_preset_of(layer);
}
static uint32_t cr_di_sound_index_of(uint32_t layer)
{
    uint32_t l = layer & 1u;
    uint32_t b = cr_di_sound_bank_of(trk[l].eng_req);
    uint32_t k, idx = 0;
    for (k = 0; k < b; k++)
        idx += cr_di_sound_count(k);
    return idx + cr_di_sound_preset_of(l);
}
static void cr_di_sound_select(uint32_t layer, uint32_t index)
{
    uint32_t b = 0, p = 0;
    if (cr_di_sound_at(index, &b, &p))
        cr_di_sound_load(layer, b, p);
}
static void cr_di_sound_step(uint32_t layer, int32_t step)
{
    uint32_t tot = cr_di_sound_total();
    int32_t idx;
    if (layer >= 2u || !tot) return;
    idx = (int32_t)cr_di_sound_index_of(layer) + step;
    if (idx < 0) idx = 0;
    if (idx >= (int32_t)tot) idx = (int32_t)tot - 1;
    cr_di_sound_select(layer, (uint32_t)idx);
}
static void cr_di_sound_defaults(void)
{
    uint32_t l;
    for (l = 0; l < 2u; l++)
        cr_di_sound_select(l, 0);   /* both layers start on the first shared sound */
}
