/* SPDX-License-Identifier: GPL-3.0-only */
/* Included by cr_di_settings.c in the firmware unity build. Factory engine
 * numbers, preset indices and blobs remain unchanged. Old numbers below refer
 * to the captured 238-entry, bass-filtered catalog, before grouping. */
typedef struct {
    uint8_t engine, preset, group;
} cr_di_catalog_entry_t;
static const char *const cr_di_sound_groups[] = {
    "Organ", "Piano", "Pad", "Strings", "Brass", "Lead", "Flute", "Choir", "Synth",
#if FELUCCA_PROPHET || FELUCCA_GRAIN
    "Review",
#endif
#if FELUCCA_SAMPLE
    "Vibe",
#endif
};
static const cr_di_catalog_entry_t cr_di_catalog[] = {
    {ENGI_FM6, 6, 0}, /* old 6: FM6 / FM ORGAN */
    {ENGI_FM6, 14, 0}, /* old 13: FM6 / DRAWBARS */
    {ENGI_VA, 15, 0}, /* old 52: VA / ORGANISH */
    {ENGI_CZ, 33, 0}, /* old 86: CZ-1 / JAZZ ORGAN 1 */
    {ENGI_CZ, 34, 0}, /* old 87: CZ-1 / JAZZ ORGAN 2 */
    {ENGI_CZ, 35, 0}, /* old 88: CZ-1 / PIPE ORGAN 1 */
    {ENGI_CZ, 36, 0}, /* old 89: CZ-1 / PIPE ORGAN 2 */
#if FELUCCA_WHEEL
    {ENGI_WHEEL, 0, 0}, /* old 226: WHEEL / FULL ORGAN */
    {ENGI_WHEEL, 1, 0}, /* old 227: WHEEL / JAZZ PERC */
    {ENGI_WHEEL, 2, 0}, /* old 228: WHEEL / GOSPEL */
    {ENGI_WHEEL, 3, 0}, /* old 229: WHEEL / SOFT FLUTE */
    {ENGI_WHEEL, 4, 0}, /* old 230: WHEEL / ROCK DRIVE */
#endif
#if FELUCCA_SAMPLE
    {4, 0, NELEM(cr_di_sound_groups) - 1}, /* measurement: SAMPLE / D VIBES */
#endif
    {ENGI_FM6, 0, 1}, /* old 1: FM6 / TINE EP */
    {ENGI_FM6, 8, 1}, /* old 8: FM6 / DX TINE */
    {ENGI_FM6, 24, 1}, /* old 22: FM6 / PIANO */
    {ENGI_CZ, 26, 1}, /* old 79: CZ-1 / PIANO 2 */
    {ENGI_CZ, 28, 1}, /* old 81: CZ-1 / ELEC.PIANO */
    {ENGI_FM6, 4, 2}, /* old 4: FM6 / FM PAD */
    {ENGI_FM6, 16, 2}, /* old 15: FM6 / GLASS PAD */
    {ENGI_QUAD, 5, 2}, /* old 27: FM TONE / GLASS PAD */
    {ENGI_QUAD, 13, 2}, /* old 34: FM TONE / DRONE */
    {ENGI_VA, 0, 2}, /* old 37: VA / LUSH PAD */
    {ENGI_VA, 1, 2}, /* old 38: VA / WARM PAD */
    {ENGI_VA, 2, 2}, /* old 39: VA / GLASS PAD */
    {ENGI_VA, 13, 2}, /* old 50: VA / SWEEP PAD */
    {ENGI_VA, 20, 2}, /* old 53: VA / MORPH PAD */
    {ENGI_CZ, 61, 2}, /* old 114: CZ-1 / SWEEP 2 */
    {ENGI_FM6, 15, 3}, /* old 14: FM6 / STRINGS */
    {ENGI_QUAD, 11, 3}, /* old 32: FM TONE / STRINGS */
    {ENGI_VA, 3, 3}, /* old 40: VA / SLOW STRINGS */
    {ENGI_CZ, 4, 3}, /* old 61: CZ-1 / STRINGS 1 */
    {ENGI_CZ, 5, 3}, /* old 62: CZ-1 / STRINGS 2 */
    {ENGI_CZ, 6, 3}, /* old 63: CZ-1 / STRINGS 3 */
    {ENGI_CZ, 7, 3}, /* old 64: CZ-1 / STRINGS 4 */
    {ENGI_CZ, 19, 3}, /* old 72: CZ-1 / CELLO */
    {ENGI_CZ, 50, 3}, /* old 103: CZ-1 / FAT ENSEMBLE */
    {ENGI_FM6, 3, 4}, /* old 3: FM6 / BRASS */
    {ENGI_FM6, 9, 4}, /* old 9: FM6 / BRASS SECT */
    {ENGI_QUAD, 4, 4}, /* old 26: FM TONE / BRASS */
    {ENGI_VA, 6, 4}, /* old 43: VA / SOFT BRASS */
    {ENGI_CZ, 1, 4}, /* old 58: CZ-1 / BRASS 1 */
    {ENGI_CZ, 2, 4}, /* old 59: CZ-1 / BRASS 2 */
    {ENGI_CZ, 3, 4}, /* old 60: CZ-1 / BRASS 3 */
    {ENGI_CZ, 17, 4}, /* old 70: CZ-1 / BRASS 4 */
    {ENGI_FM6, 17, 5}, /* old 16: FM6 / SYNC LEAD */
    {ENGI_QUAD, 7, 5}, /* old 29: FM TONE / SQUARE LEAD */
    {ENGI_VA, 10, 5}, /* old 47: VA / SOFT LEAD */
    {ENGI_CZ, 53, 5}, /* old 106: CZ-1 / SYNTH.LEAD 2 */
    {ENGI_CZ, 54, 5}, /* old 107: CZ-1 / SYNTH.LEAD 3 */
    {ENGI_CZ, 55, 5}, /* old 108: CZ-1 / SYNTH.LEAD 4 */
    {ENGI_FM6, 20, 6}, /* old 19: FM6 / FLUTE */
    {ENGI_CZ, 20, 6}, /* old 73: CZ-1 / FLUTE */
    {ENGI_CZ, 21, 6}, /* old 74: CZ-1 / WHISTLE */
    {ENGI_CZ, 23, 6}, /* old 76: CZ-1 / RECORDER */
    {ENGI_VA, 14, 7}, /* old 51: VA / SOFT AAH */
    {ENGI_CZ, 38, 7}, /* old 91: CZ-1 / VOICE 1 */
    {ENGI_CZ, 39, 7}, /* old 92: CZ-1 / VOICE 2 */
    {ENGI_CZ, 40, 7}, /* old 93: CZ-1 / VOICE 3 */
    {ENGI_QUAD, 6, 8}, /* old 28: FM TONE / HOLLOW */
    {ENGI_VA, 7, 8}, /* old 44: VA / POLY KEYS */
    {ENGI_VA, 8, 8}, /* old 45: VA / PWM KEYS */
    {ENGI_VA, 11, 8}, /* old 48: VA / HOLLOW */
#if FELUCCA_PROPHET
    {ENGI_PROPHET, 1, 9}, /* old 118: P5 / ITS PROPHET5 */
    {ENGI_PROPHET, 2, 9}, /* old 119: P5 / AFTER RINGER */
    {ENGI_PROPHET, 3, 9}, /* old 120: P5 / FOREVER KEYS */
    {ENGI_PROPHET, 4, 9}, /* old 121: P5 / STABBY BRASS */
    {ENGI_PROPHET, 5, 9}, /* old 122: P5 / NO WHINING */
    {ENGI_PROPHET, 6, 9}, /* old 123: P5 / FANTASTIC 5 */
    {ENGI_PROPHET, 7, 9}, /* old 124: P5 / PDG ORGAN */
    {ENGI_PROPHET, 8, 9}, /* old 125: P5 / CLAVICLE */
    {ENGI_PROPHET, 9, 9}, /* old 126: P5 / BLOW BY BLOW */
    {ENGI_PROPHET, 10, 9}, /* old 127: P5 / TAARICHOIR */
    {ENGI_PROPHET, 11, 9}, /* old 128: P5 / REEDY STRPAD */
    {ENGI_PROPHET, 12, 9}, /* old 129: P5 / CANNED HAPPY */
    {ENGI_PROPHET, 13, 9}, /* old 130: P5 / SYNCHROTRILL */
    {ENGI_PROPHET, 14, 9}, /* old 131: P5 / BORN IN 80S */
    {ENGI_PROPHET, 18, 9}, /* old 134: P5 / WHINY OPENER */
    {ENGI_PROPHET, 19, 9}, /* old 135: P5 / SYNCTINK */
    {ENGI_PROPHET, 20, 9}, /* old 136: P5 / TREMBL ORGAN */
    {ENGI_PROPHET, 23, 9}, /* old 139: P5 / COCKTAIL HR */
    {ENGI_PROPHET, 24, 9}, /* old 140: P5 / NICE SMOOTH */
    {ENGI_PROPHET, 26, 9}, /* old 141: P5 / INTERNALIZED */
    {ENGI_PROPHET, 28, 9}, /* old 143: P5 / UWATER TRILL */
    {ENGI_PROPHET, 29, 9}, /* old 144: P5 / POLY MCFAT */
    {ENGI_PROPHET, 30, 9}, /* old 145: P5 / REED EP */
    {ENGI_PROPHET, 31, 9}, /* old 146: P5 / PIPE ORGANIS */
    {ENGI_PROPHET, 33, 9}, /* old 147: P5 / CHORAL VOICE */
    {ENGI_PROPHET, 34, 9}, /* old 148: P5 / HUM-ALONG */
    {ENGI_PROPHET, 35, 9}, /* old 149: P5 / AFTRBLW HORN */
    {ENGI_PROPHET, 36, 9}, /* old 150: P5 / MIDNIGHT PWM */
    {ENGI_PROPHET, 37, 9}, /* old 151: P5 / RIPPLES */
    {ENGI_PROPHET, 39, 9}, /* old 153: P5 / HARPSI-VIBE */
    {ENGI_PROPHET, 40, 9}, /* old 154: P5 / INSTABIL PAD */
    {ENGI_PROPHET, 41, 9}, /* old 155: P5 / VINTAGE WRLY */
    {ENGI_PROPHET, 42, 9}, /* old 156: P5 / PRESSURE PTS */
    {ENGI_PROPHET, 44, 9}, /* old 158: P5 / NURSERYCOMP */
    {ENGI_PROPHET, 45, 9}, /* old 159: P5 / HOUSE MOVER */
    {ENGI_PROPHET, 46, 9}, /* old 160: P5 / VOCAL PAD */
    {ENGI_PROPHET, 47, 9}, /* old 161: P5 / SQUARECLIFF */
    {ENGI_PROPHET, 48, 9}, /* old 162: P5 / UNDER ICE */
    {ENGI_PROPHET, 50, 9}, /* old 164: P5 / UNISAWYER */
    {ENGI_PROPHET, 51, 9}, /* old 165: P5 / RECORDER */
    {ENGI_PROPHET, 52, 9}, /* old 166: P5 / GHOSTLY GLOW */
    {ENGI_PROPHET, 54, 9}, /* old 167: P5 / RAVECAVE */
    {ENGI_PROPHET, 55, 9}, /* old 168: P5 / CELTIC MOON */
    {ENGI_PROPHET, 57, 9}, /* old 170: P5 / KYOTO */
    {ENGI_PROPHET, 58, 9}, /* old 171: P5 / ORGAN PERC */
    {ENGI_PROPHET, 61, 9}, /* old 174: P5 / VELO RES LD2 */
    {ENGI_PROPHET, 62, 9}, /* old 175: P5 / REGAL MOVMNT */
    {ENGI_PROPHET, 63, 9}, /* old 176: P5 / LOOSE SQUARE */
    {ENGI_PROPHET, 64, 9}, /* old 177: P5 / RUBBR BUMPER */
    {ENGI_PROPHET, 65, 9}, /* old 178: P5 / GALV BUCKET */
    {ENGI_PROPHET, 66, 9}, /* old 179: P5 / SOFT SWELL */
    {ENGI_PROPHET, 67, 9}, /* old 180: P5 / REVERB STRGS */
    {ENGI_PROPHET, 71, 9}, /* old 183: P5 / RISER CHORD */
    {ENGI_PROPHET, 77, 9}, /* old 189: P5 / FAINT MEMORY */
    {ENGI_PROPHET, 78, 9}, /* old 190: P5 / FULL HEXAGON */
    {ENGI_PROPHET, 79, 9}, /* old 191: P5 / ICONIC BRASS */
    {ENGI_PROPHET, 80, 9}, /* old 192: P5 / SYNC SWELLPD */
    {ENGI_PROPHET, 83, 9}, /* old 194: P5 / CHORUSLAYER */
    {ENGI_PROPHET, 84, 9}, /* old 195: P5 / BETTER WAYS */
    {ENGI_PROPHET, 86, 9}, /* old 196: P5 / DENOUEMENT */
    {ENGI_PROPHET, 87, 9}, /* old 197: P5 / SYNCWAVE */
    {ENGI_PROPHET, 88, 9}, /* old 198: P5 / ORGANIZER */
    {ENGI_PROPHET, 89, 9}, /* old 199: P5 / BULL BY HORN */
    {ENGI_PROPHET, 90, 9}, /* old 200: P5 / NAIVE MELODY */
    {ENGI_PROPHET, 91, 9}, /* old 201: P5 / POLY MORGUE */
    {ENGI_PROPHET, 92, 9}, /* old 202: P5 / SWITCHBACK */
    {ENGI_PROPHET, 94, 9}, /* old 204: P5 / CYBERIAN WND */
    {ENGI_PROPHET, 96, 9}, /* old 206: P5 / LOW STRINGS */
    {ENGI_PROPHET, 97, 9}, /* old 207: P5 / PERC E PIANO */
    {ENGI_PROPHET, 98, 9}, /* old 208: P5 / FLUTES */
    {ENGI_PROPHET, 99, 9}, /* old 209: P5 / PERC ORGAN */
    {ENGI_PROPHET, 100, 9}, /* old 210: P5 / UNISON GLIDE */
    {ENGI_PROPHET, 101, 9}, /* old 211: P5 / ORGAN W RES */
    {ENGI_PROPHET, 102, 9}, /* old 212: P5 / TOY PIANO */
    {ENGI_PROPHET, 103, 9}, /* old 213: P5 / TRUMPT FLUTE */
    {ENGI_PROPHET, 104, 9}, /* old 214: P5 / ELEC PIANO I */
    {ENGI_PROPHET, 105, 9}, /* old 215: P5 / OCTAVE SAWS */
    {ENGI_PROPHET, 106, 9}, /* old 216: P5 / DELAYED HARM */
    {ENGI_PROPHET, 107, 9}, /* old 217: P5 / ECHO REPEAT */
    {ENGI_PROPHET, 108, 9}, /* old 218: P5 / PULSE W MOD */
    {ENGI_PROPHET, 109, 9}, /* old 219: P5 / 4THS W RES */
    {ENGI_PROPHET, 110, 9}, /* old 220: P5 / SWEEP HARMS */
    {ENGI_PROPHET, 111, 9}, /* old 221: P5 / SLOW SYNC */
    {ENGI_PROPHET, 114, 9}, /* old 224: P5 / HOLLOW SOUND */
#endif
#if FELUCCA_GRAIN
    {ENGI_GRAIN, 0, 9}, /* old 231: GRAIN / CLOUD PAD */
    {ENGI_GRAIN, 1, 9}, /* old 232: GRAIN / SHIMMER */
    {ENGI_GRAIN, 2, 9}, /* old 233: GRAIN / BREATH PAD */
    {ENGI_GRAIN, 3, 9}, /* old 234: GRAIN / FROZEN */
    {ENGI_GRAIN, 5, 9}, /* old 236: GRAIN / SWARM */
#endif
};
/* Position is UI state, never inferred again after one of our own loads. The
 * observed identity detects external session/song restores without treating an
 * asynchronous engine switch (track.engine) as a selection change. */
static uint32_t cr_di_sound_selected[2];
static uint8_t cr_di_sound_observed_engine[2], cr_di_sound_observed_preset[2];
static uint8_t cr_di_sound_ready[2];
/* Defined later by cr_settings.c; positive means a saved session was applied. */
static int8_t css_last_rc;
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
static uint32_t cr_di_sound_total(void) { return NELEM(cr_di_catalog); }
/* Compatibility for the editor's engine picker: a bank is still an engine,
 * and its preset ordinal now visits that engine's entries in catalog order. */
static uint32_t cr_di_sound_banks(void) { return NELEM(ENGINE_ORDER); }
static uint32_t cr_di_sound_engine(uint32_t bank)
{ return bank < cr_di_sound_banks() ? ENGINE_ORDER[bank] : NENGINES; }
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
    for (i = 0; i < cr_di_sound_total(); i++)
        if (cr_di_catalog[i].engine == trk[l].eng_req && cr_di_catalog[i].preset == trk[l].preset) {
            cr_di_sound_remember(l, i);
            return i;
        }
    /* A removed factory sound or user patch keeps its complete restored state,
     * including its name. Only the picker position falls back to the start. */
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
static void cr_di_sound_defaults(void)
{
    uint32_t l;
    for (l = 0; l < 2u; l++) {
        if (css_last_rc > 0) {
            cr_di_sound_ready[l] = 0;
            (void)cr_di_sound_index_of(l);
        } else cr_di_sound_select(l, 0);
    }
}
