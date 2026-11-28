/* SPDX-License-Identifier: GPL-3.0-only */
/* Factory catalog in Home order. Preset numbers are indices in each engine's table. */
#if FELUCCA_SAMPLE && !defined(SMP_HAS_CELLO)
#error "felucca_samples.h (SMP_HAS_CELLO) must be included before cr_di_sound.c"
#endif
typedef struct {
    uint8_t engine, preset, group;
} cr_di_catalog_entry_t;
enum {
    DI_ORGAN, DI_PIANO, DI_VIBE, DI_PAD, DI_STRINGS,
    DI_BRASS, DI_LEAD, DI_FLUTE, DI_CHOIR, DI_SYNTH
};
static const char *const cr_di_sound_groups[] = {
    "Organ", "Piano", "Vibe", "Pad", "Strings", "Brass", "Lead", "Flute", "Choir", "Synth",
};
static const cr_di_catalog_entry_t cr_di_catalog[] = {
    {ENGI_VA, 15, DI_ORGAN}, /* ORGANISH */
    {ENGI_CZ, 33, DI_ORGAN}, /* JAZZ ORGAN 1 */
    {ENGI_CZ, 34, DI_ORGAN}, /* JAZZ ORGAN 2 */
    {ENGI_CZ, 35, DI_ORGAN}, /* PIPE ORGAN 1 */
    {ENGI_CZ, 36, DI_ORGAN}, /* PIPE ORGAN 2 */
    {ENGI_WHEEL, 0, DI_ORGAN}, /* FULL ORGAN */
    {ENGI_WHEEL, 1, DI_ORGAN}, /* JAZZ PERC */
    {ENGI_WHEEL, 2, DI_ORGAN}, /* GOSPEL */
    {ENGI_WHEEL, 3, DI_ORGAN}, /* SOFT FLUTE */
    {ENGI_WHEEL, 4, DI_ORGAN}, /* ROCK DRIVE */
    {ENGI_CZ, 26, DI_PIANO}, /* PIANO 2 */
    {ENGI_CZ, 28, DI_PIANO}, /* ELEC.PIANO */
#if FELUCCA_SAMPLE
    {ENGI_SAMPLE, 0, DI_VIBE}, /* D VIBES */
#endif
    {ENGI_CZ, 42, DI_VIBE}, /* VIBRAPHONE (CZ-1 factory list 41 + INIT TONE) */
    {ENGI_VA, 0, DI_PAD}, /* LUSH PAD */
    {ENGI_VA, 1, DI_PAD}, /* WARM PAD */
    {ENGI_VA, 2, DI_PAD}, /* GLASS PAD */
    {ENGI_VA, 13, DI_PAD}, /* SWEEP PAD */
    {ENGI_VA, 20, DI_PAD}, /* MORPH PAD */
    {ENGI_CZ, 61, DI_PAD}, /* SWEEP 2 */
#if FELUCCA_SAMPLE && SMP_HAS_CELLO
    {ENGI_SAMPLE, SMP_CELLO_SET, DI_STRINGS}, /* C CELLO: Strings 1 when the sample header has it */
#endif
    {ENGI_VA, 3, DI_STRINGS}, /* SLOW STRINGS */
    {ENGI_CZ, 4, DI_STRINGS}, /* STRINGS 1 */
    {ENGI_CZ, 5, DI_STRINGS}, /* STRINGS 2 */
    {ENGI_CZ, 6, DI_STRINGS}, /* STRINGS 3 */
    {ENGI_CZ, 7, DI_STRINGS}, /* STRINGS 4 */
    {ENGI_CZ, 19, DI_STRINGS}, /* CELLO */
    {ENGI_CZ, 50, DI_STRINGS}, /* FAT ENSEMBLE */
    {ENGI_VA, 6, DI_BRASS}, /* SOFT BRASS */
    {ENGI_CZ, 1, DI_BRASS}, /* BRASS 1 */
    {ENGI_CZ, 2, DI_BRASS}, /* BRASS 2 */
    {ENGI_CZ, 3, DI_BRASS}, /* BRASS 3 */
    {ENGI_CZ, 17, DI_BRASS}, /* BRASS 4 */
    {ENGI_VA, 10, DI_LEAD}, /* SOFT LEAD */
    {ENGI_CZ, 53, DI_LEAD}, /* SYNTH.LEAD 2 */
    {ENGI_CZ, 54, DI_LEAD}, /* SYNTH.LEAD 3 */
    {ENGI_CZ, 55, DI_LEAD}, /* SYNTH.LEAD 4 */
#if FELUCCA_SAMPLE
    {ENGI_SAMPLE, 1, DI_FLUTE}, /* A FLUTE */
#endif
    {ENGI_CZ, 20, DI_FLUTE}, /* FLUTE */
    {ENGI_CZ, 21, DI_FLUTE}, /* WHISTLE */
    {ENGI_CZ, 23, DI_FLUTE}, /* RECORDER */
    {ENGI_VA, 14, DI_CHOIR}, /* SOFT AAH */
    {ENGI_CZ, 38, DI_CHOIR}, /* VOICE 1 */
    {ENGI_CZ, 39, DI_CHOIR}, /* VOICE 2 */
    {ENGI_CZ, 40, DI_CHOIR}, /* VOICE 3 */
    {ENGI_VA, 7, DI_SYNTH}, /* POLY KEYS */
    {ENGI_VA, 8, DI_SYNTH}, /* PWM KEYS */
    {ENGI_VA, 11, DI_SYNTH}, /* HOLLOW */
};
/* Position is UI state, never inferred again after one of our own loads. The
 * observed identity detects external session/song restores without treating an
 * asynchronous engine switch (track.engine) as a selection change. */
static uint32_t cr_di_sound_selected[2];
static uint8_t cr_di_sound_observed_engine[2], cr_di_sound_observed_preset[2];
static uint8_t cr_di_sound_ready[2];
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
    /* Factory metadata also marks mono leads. Check program names for basses. */
    return cr_di_sound_has(name, "BASS") || cr_di_sound_has(name, "Bass") ||
           cr_di_sound_has(name, "bass") || str_eq(name, "DEEP SUB") ||
           str_eq(name, "WOBBLE");
}
static uint32_t cr_di_sound_total(void) { return NELEM(cr_di_catalog); }
/* Compatibility for the editor's engine picker: a bank is still an engine,
 * and its preset ordinal now visits that engine's entries in catalog order. */
static const uint8_t cr_di_sound_engines[] = {
#if FELUCCA_SAMPLE
    ENGI_SAMPLE,
#endif
    ENGI_VA, ENGI_CZ, ENGI_WHEEL,
};
static uint32_t cr_di_sound_banks(void) { return NELEM(cr_di_sound_engines); }
static uint32_t cr_di_sound_engine(uint32_t bank)
{ return bank < cr_di_sound_banks() ? cr_di_sound_engines[bank] : NENGINES; }
static uint32_t cr_di_sound_bank_of(uint32_t engine)
{
    uint32_t b;
    for (b = 0; b < cr_di_sound_banks(); b++)
        if (cr_di_sound_engine(b) == engine) return b;
    return 0;
}
static uint32_t cr_di_sound_count(uint32_t bank)
{
    uint32_t i, n = 0, e = cr_di_sound_engine(bank);
    for (i = 0; i < cr_di_sound_total(); i++) n += cr_di_catalog[i].engine == e;
    return n;
}
static uint32_t cr_di_sound_find(uint32_t bank, uint32_t preset)
{
    uint32_t i, e = cr_di_sound_engine(bank);
    for (i = 0; i < cr_di_sound_total(); i++)
        if (cr_di_catalog[i].engine == e && !preset--) return i;
    return cr_di_sound_total();
}
static uint32_t cr_di_sound_pool_pos(uint32_t bank, uint32_t preset)
{
    uint32_t i = cr_di_sound_find(bank, preset);
    if (i == cr_di_sound_total()) return 0;
    return 1u + cr_di_catalog[i].preset - pool_f0(cr_di_catalog[i].engine);
}
static int cr_di_sound_at(uint32_t index, uint32_t *bank_out, uint32_t *preset_out)
{
    uint32_t i, p = 0;
    if (index >= cr_di_sound_total()) return 0;
    for (i = 0; i < index; i++)
        p += cr_di_catalog[i].engine == cr_di_catalog[index].engine;
    if (bank_out) *bank_out = cr_di_sound_bank_of(cr_di_catalog[index].engine);
    if (preset_out) *preset_out = p;
    return 1;
}
static void cr_di_sound_catalog_name(uint32_t index, char *out, uint32_t size)
{
    uint32_t i, n = 1, g;
    char num[12];
    if (!size) return;
    if (index >= cr_di_sound_total()) { out[0] = 0; return; }
    g = cr_di_catalog[index].group;
    for (i = 0; i < index; i++) n += cr_di_catalog[i].group == g;
    cu_int(num, (int32_t)n, 0, sizeof num);
    cu_cpy(out, cr_di_sound_groups[g], size);
    cu_cat(out, " ", size);
    cu_cat(out, num, size);
}
static void cr_di_sound_name(uint32_t bank, uint32_t preset, char *out, uint32_t size)
{ cr_di_sound_catalog_name(cr_di_sound_find(bank, preset), out, size); }
static void cr_di_sound_remember(uint32_t layer, uint32_t index)
{
    cr_di_sound_selected[layer] = index;
    cr_di_sound_observed_engine[layer] = trk[layer].eng_req;
    cr_di_sound_observed_preset[layer] = trk[layer].preset;
    cr_di_sound_ready[layer] = 1;
    cr_di_sound_catalog_name(index, psnd[layer].name, sizeof psnd[layer].name);
    cr_di_layer_set(&cr_di_layers, layer, CR_DI_SOUND, (int32_t)(index + 1u));
}
static void cr_di_sound_select(uint32_t layer, uint32_t index)
{
    const cr_di_catalog_entry_t *c;
    if (layer >= 2u || index >= cr_di_sound_total()) return;
    c = &cr_di_catalog[index];
    cu_load(&trk[layer], c->engine, c->preset, (int)layer);
    trk[layer].p[P_DIST] = 0; /* DI lead insert owns Drive; chord stays clean. */
    trk[layer].trim = cb_trim(c->engine, c->preset);
    cu_pos_sync();
    cr_di_sound_remember(layer, index);
}
static void cr_di_sound_load(uint32_t layer, uint32_t bank, uint32_t preset)
{ cr_di_sound_select(layer, cr_di_sound_find(bank, preset)); }
static uint32_t cr_di_sound_find_factory(uint32_t engine, uint32_t preset)
{
    uint32_t i;
    for (i = 0; i < cr_di_sound_total(); i++)
        if (cr_di_catalog[i].engine == engine && cr_di_catalog[i].preset == preset)
            break;
    return i;
}
static uint32_t cr_di_sound_index_of(uint32_t layer)
{
    uint32_t l = layer & 1u, i;
    char name[32];
    cr_di_sound_catalog_name(cr_di_sound_selected[l], name, sizeof name);
    if (cr_di_sound_ready[l] && trk[l].eng_req == cr_di_sound_observed_engine[l] &&
        trk[l].preset == cr_di_sound_observed_preset[l] && str_eq(psnd[l].name, name))
        return cr_di_sound_selected[l];
    /* An external saved sound is identified by engine and factory preset,
     * never its old position or name. Preserve its edited patch parameters. */
    i = cr_di_sound_find_factory(trk[l].eng_req, trk[l].preset);
    if (psnd[l].kind == PK_FACTORY && i < cr_di_sound_total()) {
        cr_di_sound_remember(l, i);
        return i;
    }
    /* Restored user patches may have no factory position. */
    cr_di_sound_selected[l] = 0;
    cr_di_sound_observed_engine[l] = trk[l].eng_req;
    cr_di_sound_observed_preset[l] = trk[l].preset;
    cr_di_sound_ready[l] = 1;
    cr_di_layer_set(&cr_di_layers, l, CR_DI_SOUND, 1);
    return 0;
}
static uint32_t cr_di_sound_preset_of(uint32_t layer)
{
    uint32_t p;
    cr_di_sound_at(cr_di_sound_index_of(layer), 0, &p);
    return p;
}
static uint32_t cr_di_sound_pos(uint32_t layer)
{ return cr_di_sound_index_of(layer) + 1u; }
static void cr_di_sound_step(uint32_t layer, int32_t step)
{
    int32_t index;
    if (layer >= 2u) return;
    /* Do not read the loaded engine/preset here: a refused or pending load
     * must never pin navigation to the last successfully loaded sound. */
    index = (int32_t)cr_di_sound_selected[layer];
    if (step < -index) index = 0;
    else if (step >= (int32_t)cr_di_sound_total() - index)
        index = (int32_t)cr_di_sound_total() - 1;
    else index += step;
    cr_di_sound_select(layer, (uint32_t)index);
}
