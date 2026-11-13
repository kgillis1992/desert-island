/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 ChoralRoot FM-1 contributors
 *
 * Desert Island input state module implementation.
 *
 * Chord-key press/release, latch, retained harmony, ordered lead mapping and
 * refcounted note ownership. The chord and scale tables are the engine's
 * (cr_chord_base, cr_scale_bits), so a slot's scale is the engine's scale for
 * that chord transposed to the slot's own root.
 *
 * See cr_di_input.h for the API contract.
 */

/* No <string.h>: the device build is freestanding (firmware/src/libc.c), so nothing here may need a libc header. */
#include "cr_di_input.h"
#if CR_DESERT_ISLAND && defined(CR_DI_NLAYER)
#include "cr_di_layer.h"
#endif

/* ------------------------------------------------------------- helpers --- */

/* The scale a chord of this quality / extension belongs to, as in the engine's
 * Desert Island harmony (cr_engine.c crx_di_scale_for_chord). */
static cr_scale_t crx_input_scale_for_chord(uint8_t quality, uint8_t ext)
{
    if (quality == CR_Q_DIM) {
        return (ext & CR_EXT_M7) ? CR_SCALE_LOCRIAN : CR_SCALE_DIM_WH;
    }
    if (quality == CR_Q_AUG) {
        return CR_SCALE_WHOLE_TONE;
    }
    if (quality == CR_Q_MIN || quality == CR_Q_MIN4 || quality == CR_Q_M6_3 ||
        quality == CR_Q_M6_5 || quality == CR_Q_6_3 || quality == CR_Q_6_5) {
        if (ext & CR_EXT_MAJ7) {
            return CR_SCALE_HARM_MINOR;
        }
        if (ext & CR_EXT_6) {
            return CR_SCALE_DORIAN;
        }
        return CR_SCALE_MINOR;
    }
    if ((ext & CR_EXT_M7) || quality == CR_Q_7B9) {
        return CR_SCALE_MIXOLYDIAN;
    }
    return CR_SCALE_MAJOR;
}

/* Pitch-class mask of the chord's own notes, voiced at root_pc. */
static uint16_t crx_input_chord_mask(uint8_t root_pc, uint8_t quality, uint8_t ext)
{
    uint8_t base[CR_CHORD_MAX];
    uint16_t mask = 0u;
    int n, i;

    if (quality == CR_Q_NONE || quality >= CR_Q_COUNT) {
        return (uint16_t)(1u << (root_pc % 12u));
    }
    n = cr_chord_base((int)(root_pc % 12u), quality, ext, base);
    for (i = 0; i < n; i++) {
        mask |= (uint16_t)(1u << (base[i] % 12u));
    }
    return mask;
}

/* The slot's scale: the engine's scale for this chord, transposed to the slot's
 * root, widened by the chord's own notes so every chord tone stays lead-legal. */
static uint16_t crx_input_scale_mask(uint8_t root_pc, uint8_t quality, uint8_t ext)
{
    uint16_t chord;

    if (quality == CR_Q_NONE || quality >= CR_Q_COUNT) {
        return (uint16_t)(1u << (root_pc % 12u));
    }
    chord = crx_input_chord_mask(root_pc, quality, ext);
    return (uint16_t)((cr_scale_bits((uint8_t)(root_pc % 12u),
                                     (uint8_t)crx_input_scale_for_chord(quality, ext)) |
                       chord) & CR_DI_LEAD_MASK_12BIT);
}

/* The MIDI note a slot's root is voiced from when no explicit root is given. */
static int crx_input_default_root(const cr_di_input_slot_t *slot)
{
    return CR_DI_INPUT_ROOT_BASE + (int)(slot->root_pc % 12u);
}

/* Voices a slot's chord at root_midi, independent of which slot is selected, so
 * a press can be validated before it changes any state. */
static int crx_input_voice_slot(const cr_di_input_slot_t *s, int root_midi,
                                uint8_t out[CR_CHORD_MAX])
{
    if (!s || !out || !cr_di_input_root_is_valid(root_midi)) {
        return 0;
    }
    if (s->quality == CR_Q_NONE) {
        out[0] = (uint8_t)root_midi; /* a single note */
        return 1;
    }
    return cr_di_notes_generate(root_midi, s->quality, s->ext, s->inversion, out);
}

/* Copies a slot's chord into the harmony context. */
static void crx_input_harmony_from_slot(cr_di_input_harmony_t *h,
                                        const cr_di_input_slot_t *slot,
                                        int slot_index,
                                        int root_midi)
{
    h->valid = 1;
    h->slot = (uint8_t)slot_index;
    h->root_pc = slot->root_pc;
    h->quality = slot->quality;
    h->ext = slot->ext;
    h->inversion = slot->inversion;
    h->root_midi = (int16_t)root_midi;
    h->chord_mask = slot->chord_mask;
    h->scale_mask = slot->scale_mask;
}

/* ------------------------------------------------------- note ownership --- */

/* Finds the ownership entry for `note`, or -1. */
static int crx_input_owner_find(const cr_di_input_t *in, int note)
{
    int i;

    for (i = 0; i < (int)in->nowners; i++) {
        if ((int)in->owners[i].note == note) {
            return i;
        }
    }
    return -1;
}

/* Starts `note` on behalf of one key. The first holder fires note-on; a second
 * holder of the same note only raises the refcount, so a lead key landing on a
 * chord tone neither restarts it nor doubles its velocity. */
static void crx_input_acquire(cr_di_input_t *in, int note, uint8_t vel)
{
    int idx;

    if (note < 0 || note > 127) {
        return;
    }
    idx = crx_input_owner_find(in, note);
    if (idx >= 0) {
        if (in->owners[idx].refs < 0xFFu) {
            in->owners[idx].refs++;
        }
        return;
    }
    if (in->nowners >= CR_DI_INPUT_OWNER_MAX) {
        return; /* table full: the note is not started rather than silently lost */
    }
    in->owners[in->nowners].note = (uint8_t)note;
    in->owners[in->nowners].refs = 1u;
    in->nowners++;
    if (in->out.note_on) {
        in->out.note_on(in->out.ud, (uint8_t)note, vel);
    }
}

/* Drops one key's hold on `note`. The last holder fires note-off. */
static void crx_input_release(cr_di_input_t *in, int note)
{
    int idx;

    if (note < 0 || note > 127) {
        return;
    }
    idx = crx_input_owner_find(in, note);
    if (idx < 0) {
        return;
    }
    if (in->owners[idx].refs > 1u) {
        in->owners[idx].refs--;
        return;
    }
    /* Last holder: drop the entry (swap the tail in, order is not significant
     * here because cr_di_input_owned_notes sorts on the way out). */
    in->owners[idx] = in->owners[in->nowners - 1u];
    in->nowners--;
    if (in->out.note_off) {
        in->out.note_off(in->out.ud, (uint8_t)note);
    }
}

/* Stops the notes a chord key started, as recorded when it went down. */
static void crx_input_stop_key_notes(cr_di_input_t *in, int slot)
{
    int i;

    for (i = 0; i < (int)in->chord_nnotes[slot]; i++) {
        crx_input_release(in, (int)in->chord_notes[slot][i]);
    }
    in->chord_nnotes[slot] = 0u;
}

/* --------------------------------------------------------- construction --- */

void cr_di_input_init(cr_di_input_t *in)
{
    int i;

    if (!in) {
        return;
    }
    {
        static const cr_di_input_t zero;      /* all-zero start state, without memset's header */
        *in = zero;
    }
    for (i = 0; i < CR_DI_INPUT_KEY_COUNT; i++) {
        in->slots[i].quality = CR_Q_NONE;
        in->slots[i].assigned = 0u;
    }
    in->selected = -1;
    in->harmony.valid = 0u;
    in->harmony.root_midi = (int16_t)CR_DI_INPUT_ROOT_BASE;
    cr_di_input_latch_init(&in->latch);
    cr_di_input_out_init(&in->out);
}

void cr_di_input_latch_init(cr_di_input_latch_t *latch)
{
    if (latch) {
        latch->on = 0u;
        latch->slot = CR_DI_INPUT_NO_SLOT;
    }
}

void cr_di_input_latch_set(cr_di_input_latch_t *latch, uint8_t on)
{
    if (latch) {
        latch->on = on ? 1u : 0u;
    }
}

void cr_di_input_out_init(cr_di_input_out_t *out)
{
    if (out) {
        out->ud = 0;
        out->note_on = 0;
        out->note_off = 0;
        out->all_off = 0;
    }
}

void cr_di_input_out_set(cr_di_input_out_t *out,
                         void *ud,
                         cr_di_input_note_on_cb note_on,
                         cr_di_input_note_off_cb note_off,
                         cr_di_input_all_off_cb all_off)
{
    if (out) {
        out->ud = ud;
        out->note_on = note_on;
        out->note_off = note_off;
        out->all_off = all_off;
    }
}

/* ------------------------------------------------------------ validation --- */

int cr_di_input_mask_is_valid(uint16_t scale_mask)
{
    return (scale_mask != 0u) && ((scale_mask & (uint16_t)~CR_DI_LEAD_MASK_12BIT) == 0u);
}

int cr_di_input_root_is_valid(int root_midi)
{
    return (root_midi >= CR_DI_LEAD_NOTE_MIN) && (root_midi <= CR_DI_LEAD_NOTE_MAX);
}

int cr_di_input_pos_is_valid(int pos)
{
    return (pos >= 0) && (pos < CR_DI_LEAD_KEY_COUNT);
}

int cr_di_input_validate(uint16_t scale_mask, int root_midi, int pos)
{
    return cr_di_input_mask_is_valid(scale_mask) &&
           cr_di_input_root_is_valid(root_midi) &&
           cr_di_input_pos_is_valid(pos);
}

/* ------------------------------------------------------- slot management --- */

int cr_di_input_slot_set(cr_di_input_t *in, int slot,
                         uint8_t root_pc, uint8_t quality, uint8_t ext, uint8_t inversion)
{
    cr_di_input_slot_t *s;

    if (!in || slot < 0 || slot >= CR_DI_INPUT_KEY_COUNT) {
        return 0;
    }
    if (root_pc > 11u) {
        return 0;
    }
    if (quality >= CR_Q_COUNT) {
        return 0;
    }
    if (ext & (uint8_t)~(CR_EXT_6 | CR_EXT_M7 | CR_EXT_MAJ7 | CR_EXT_9)) {
        return 0;
    }
#if !CR_DESERT_ISLAND
    if (quality != CR_Q_NONE) {
        uint8_t base[CR_CHORD_MAX];
        int n = cr_chord_base((int)root_pc, quality, ext, base);
        if (n <= 0 || (int)inversion >= n) {
            return 0;
        }
    } else if (inversion != 0u) {
        return 0; /* a single note has nothing to invert */
    }
#endif
    if (inversion > CR_DI_MAX_INVERSION) {
        return 0;
    }

    s = &in->slots[slot];
    s->root_pc = root_pc;
    s->quality = quality;
    s->ext = ext;
    s->inversion = inversion;
    s->chord_mask = crx_input_chord_mask(root_pc, quality, ext);
    s->scale_mask = crx_input_scale_mask(root_pc, quality, ext);
    s->assigned = 1u;

    /* A reassignment of the selected slot updates the live harmony context, so
     * the lead keys follow the new chord without a re-press. */
    if (in->selected == slot) {
        crx_input_harmony_from_slot(&in->harmony, s, slot, crx_input_default_root(s));
    }
    return 1;
}

int cr_di_input_slot_select(cr_di_input_t *in, int slot)
{
    if (!in || slot < 0 || slot >= CR_DI_INPUT_KEY_COUNT) {
        return 0;
    }
    if (!in->slots[slot].assigned) {
        return 0;
    }
    in->selected = (int8_t)slot;
    crx_input_harmony_from_slot(&in->harmony, &in->slots[slot], slot,
                                crx_input_default_root(&in->slots[slot]));
    return 1;
}

int cr_di_input_selected_slot(const cr_di_input_t *in)
{
    if (!in) {
        return -1;
    }
    return (int)in->selected;
}

int cr_di_input_harmony_get(const cr_di_input_t *in, cr_di_input_harmony_t *out_harmony)
{
    if (!in || !out_harmony || !in->harmony.valid) {
        return 0;
    }
    *out_harmony = in->harmony;
    return 1;
}

/* ------------------------------------------------------------ chord keys --- */

int cr_di_input_key_down(cr_di_input_t *in, int slot, uint8_t vel)
{
    cr_di_input_slot_t *s;
    uint8_t notes[CR_CHORD_MAX];
    int n, i, root_midi;

    if (!in || slot < 0 || slot >= CR_DI_INPUT_KEY_COUNT) {
        return 0;
    }
    s = &in->slots[slot];
    if (!s->assigned) {
        return 0;
    }
    if (in->key_down[slot]) {
        return 0; /* already held: no retrigger */
    }

    /* A press always begins a new gesture: end whatever the latch was holding. */
    (void)cr_di_input_latch_release(in);
    /* Chord gestures replace one another even when the old key is still held.
     * Its later release must not relatch or stop the new chord. */
    for (i = 0; i < CR_DI_INPUT_KEY_COUNT; i++) {
        crx_input_stop_key_notes(in, i);
        in->key_down[i] = 0;
    }

    root_midi = crx_input_default_root(s);

    /* Voice the chord before touching any state, so a press that cannot be
     * voiced leaves the selection and the harmony exactly as they were. */
    n = crx_input_voice_slot(s, root_midi, notes);
    if (n <= 0) {
        return 0;
    }

    /* The pressed key becomes the selected slot and the live harmony. */
    in->selected = (int8_t)slot;
    crx_input_harmony_from_slot(&in->harmony, s, slot, root_midi);

    /* Record what this key sounds, so its release frees exactly these notes. */
    in->chord_nnotes[slot] = (uint8_t)n;
    for (i = 0; i < n; i++) {
        in->chord_notes[slot][i] = notes[i];
    }
    in->key_down[slot] = 1u;

    for (i = 0; i < n; i++) {
        crx_input_acquire(in, (int)notes[i], vel);
    }
    return 1;
}

int cr_di_input_key_up(cr_di_input_t *in, int slot)
{
    if (!in || slot < 0 || slot >= CR_DI_INPUT_KEY_COUNT) {
        return 0;
    }
    if (!in->key_down[slot]) {
        return 0;
    }
    in->key_down[slot] = 0u;

    if (in->latch.on) {
        /* Hold the chord: its notes stay owned and the slot becomes the latched
         * one. Only one chord latches, so end any previously latched slot. */
        if (in->latch.slot != CR_DI_INPUT_NO_SLOT && in->latch.slot != (uint8_t)slot) {
            crx_input_stop_key_notes(in, (int)in->latch.slot);
        }
        in->latch.slot = (uint8_t)slot;
        /* The harmony context is already this slot's and survives the release. */
        return 1;
    }
    /* Latch off: the chord stops, the harmony context stays for the lead keys. */
    crx_input_stop_key_notes(in, slot);
    return 1;
}

int cr_di_input_key_is_down(const cr_di_input_t *in, int slot)
{
    if (!in || slot < 0 || slot >= CR_DI_INPUT_KEY_COUNT) {
        return 0;
    }
    return in->key_down[slot] ? 1 : 0;
}

/* ---------------------------------------------------------------- latch --- */

int cr_di_input_latch_release(cr_di_input_t *in)
{
    int slot;

    if (!in || in->latch.slot == CR_DI_INPUT_NO_SLOT) {
        return 0;
    }
    slot = (int)in->latch.slot;
    if (slot >= CR_DI_INPUT_KEY_COUNT) {
        in->latch.slot = CR_DI_INPUT_NO_SLOT;
        return 0;
    }

    /* Stop the latched chord's notes. The harmony context is deliberately kept:
     * the lead keys keep their scale and the next press retriggers the chord. */
    crx_input_stop_key_notes(in, slot);
    in->key_down[slot] = 0u;
    in->latch.slot = CR_DI_INPUT_NO_SLOT;
    return 1;
}

int cr_di_input_latched_slot(const cr_di_input_t *in)
{
    if (!in || in->latch.slot == CR_DI_INPUT_NO_SLOT) {
        return -1;
    }
    if (in->latch.slot >= CR_DI_INPUT_KEY_COUNT) {
        return -1;
    }
    return (int)in->latch.slot;
}

/* ----------------------------------------------------------- lead keys --- */

int cr_di_input_lead_note(const cr_di_input_t *in, int pos)
{
    if (!in || !cr_di_input_pos_is_valid(pos)) {
        return CR_DI_INPUT_NOTE_NONE;
    }
    /* No harmony context: nothing to map against. */
    if (!in->harmony.valid || !cr_di_input_mask_is_valid(in->harmony.scale_mask)) {
        return CR_DI_INPUT_NOTE_NONE;
    }
    if (!cr_di_input_root_is_valid((int)in->harmony.root_midi)) {
        return CR_DI_INPUT_NOTE_NONE;
    }
    uint16_t mask = in->harmony.scale_mask;
#if CR_DESERT_ISLAND && defined(CR_DI_NLAYER)
    if (cr_di_layers.lead[CR_DI_SCALE_MODE] == CR_DI_ARPEGGIO)
        mask = in->harmony.chord_mask;
    else if (cr_di_layers.lead[CR_DI_SCALE_MODE] == CR_DI_PENTATONIC) {
        /* Major 1 2 3 5 6, minor 1 b3 4 5 b7; infer the third
         * from the retained harmony, including suspended chord scales. */
        unsigned root = in->harmony.root_pc;
        int minor = !(mask & (1u << ((root + 4u) % 12u)));
        mask = cr_di_lead_rotate_mask(minor ? 0x4a9u : 0x295u, root);
    }
#endif
    return cr_di_lead_note_unbounded(mask, (int)in->harmony.root_midi, pos);
}

int cr_di_input_lead_down(cr_di_input_t *in, int pos, uint8_t vel)
{
    int note;

    if (!in || !cr_di_input_pos_is_valid(pos)) {
        return 0;
    }
    if (in->lead_down[pos]) {
        return 0; /* already held */
    }
    note = cr_di_input_lead_note(in, pos);
    if (note == CR_DI_INPUT_NOTE_NONE) {
        return 0;
    }
    in->lead_down[pos] = 1u;
    in->lead_notes[pos] = (uint8_t)note;
    crx_input_acquire(in, note, vel);
    return 1;
}

int cr_di_input_lead_up(cr_di_input_t *in, int pos)
{
    if (!in || !cr_di_input_pos_is_valid(pos)) {
        return 0;
    }
    if (!in->lead_down[pos]) {
        return 0;
    }
    in->lead_down[pos] = 0u;

    /* Free the note this key actually sounded, not whatever the mapping says
     * now: a chord change while the key was held must not strand the old note. */
    crx_input_release(in, (int)in->lead_notes[pos]);
    return 1;
}

int cr_di_input_lead_is_down(const cr_di_input_t *in, int pos)
{
    if (!in || !cr_di_input_pos_is_valid(pos)) {
        return 0;
    }
    return in->lead_down[pos] ? 1 : 0;
}

int cr_di_input_fill_notes(const cr_di_input_t *in,
                           uint8_t out_notes[CR_DI_LEAD_KEY_COUNT])
{
    int i, count = 0;

    if (!in || !out_notes) {
        return 0;
    }
    for (i = 0; i < CR_DI_LEAD_KEY_COUNT; i++) {
        int note = cr_di_input_lead_note(in, i);
        if (note == CR_DI_INPUT_NOTE_NONE) {
            out_notes[i] = CR_DI_INPUT_UNMAPPED_NOTE;
        } else {
            out_notes[i] = (uint8_t)note;
            count++;
        }
    }
    return count;
}

/* ---------------------------------------------------------- ownership --- */

int cr_di_input_note_refs(const cr_di_input_t *in, int note)
{
    int idx;

    if (!in) {
        return 0;
    }
    idx = crx_input_owner_find(in, note);
    return idx < 0 ? 0 : (int)in->owners[idx].refs;
}

int cr_di_input_owned_count(const cr_di_input_t *in)
{
    return in ? (int)in->nowners : 0;
}

int cr_di_input_owned_notes(const cr_di_input_t *in, uint8_t out[CR_DI_INPUT_OWNER_MAX])
{
    int i, j, n;

    if (!in || !out) {
        return 0;
    }
    n = (int)in->nowners;
    for (i = 0; i < n; i++) {
        out[i] = in->owners[i].note;
    }
    /* Ascending, so callers see a stable order regardless of acquisition order. */
    for (i = 1; i < n; i++) {
        uint8_t v = out[i];
        j = i - 1;
        while (j >= 0 && out[j] > v) {
            out[j + 1] = out[j];
            j--;
        }
        out[j + 1] = v;
    }
    return n;
}

/* -------------------------------------------------------- harmony queries --- */

int cr_di_input_harmony_contains_pc(const cr_di_input_t *in, uint8_t pc)
{
    if (!in || !in->harmony.valid || pc >= 12u) {
        return 0;
    }
    return cr_di_lead_mask_contains_pc(in->harmony.scale_mask, pc);
}

int cr_di_input_harmony_contains_note(const cr_di_input_t *in, int note)
{
    if (!in || !in->harmony.valid) {
        return 0;
    }
    return cr_di_lead_mask_contains_note(in->harmony.scale_mask, note);
}

int cr_di_input_harmony_contains_chord_pc(const cr_di_input_t *in, uint8_t pc)
{
    if (!in || !in->harmony.valid || pc >= 12u) {
        return 0;
    }
    return (int)((in->harmony.chord_mask >> pc) & 1u);
}

int cr_di_input_slot_notes(const cr_di_input_t *in, int root_note,
                           uint8_t out[CR_CHORD_MAX])
{
    const cr_di_input_slot_t *s;

    if (!in || !out || in->selected < 0 || in->selected >= CR_DI_INPUT_KEY_COUNT) {
        return 0;
    }
    s = &in->slots[in->selected];
    if (!s->assigned) {
        return 0;
    }
    if (root_note < 0) {
        root_note = crx_input_default_root(s);
    }
    return crx_input_voice_slot(s, root_note, out);
}

int cr_di_input_harmony_notes(const cr_di_input_t *in, int root_note,
                              uint8_t out[CR_CHORD_MAX])
{
    if (!in || !out || !in->harmony.valid) {
        return 0;
    }
    if (root_note < 0) {
        root_note = (int)in->harmony.root_midi;
    }
    if (!cr_di_input_root_is_valid(root_note)) {
        return 0;
    }
    if (in->harmony.quality == CR_Q_NONE) {
        out[0] = (uint8_t)root_note;
        return 1;
    }
    return cr_di_notes_generate(root_note, in->harmony.quality, in->harmony.ext,
                                in->harmony.inversion, out);
}

/* ------------------------------------------------------------- panic --- */

int cr_di_input_panic(cr_di_input_t *in)
{
    int i, stopped;

    if (!in) {
        return 0;
    }
    stopped = (int)in->nowners;

    /* Every sounding note stops, every key is released, the latch clears.
     * The harmony context and the slot assignments are deliberately kept: the
     * harmony must survive, so the lead keys and the next press pick up where
     * they were. */
    in->nowners = 0u;
    for (i = 0; i < CR_DI_INPUT_KEY_COUNT; i++) {
        in->key_down[i] = 0u;
        in->chord_nnotes[i] = 0u;
    }
    for (i = 0; i < CR_DI_LEAD_KEY_COUNT; i++) {
        in->lead_down[i] = 0u;
    }
    in->latch.slot = CR_DI_INPUT_NO_SLOT;

    if (in->out.all_off) {
        in->out.all_off(in->out.ud);
    }
    return stopped;
}

/* ------------------------------------------------------------ end of file --- */
