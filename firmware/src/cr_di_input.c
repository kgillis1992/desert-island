/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 ChoralRoot FM-1 contributors
 *
 * Desert Island input state module implementation.
 * Deterministic lead mapping, note ownership, latch, release-with-retained-harmony,
 * and panic-safe checkpointing. Builds on cr_di_lead.h and the cr_di_* harmony
 * slot infrastructure (6 slots, CR_DI_INPUT_KEY_COUNT).
 *
 * See cr_di_input.h for the full API specification.
 */

/* ------------------------------------------------------------- includes --- */

#include "cr_di_input.h"

/* ------------------------------------------------------------- macros --- */

/* Debug: assert-like check used during development; compiled out in production. */
#if !defined(NDEBUG) && defined(__GNUC__)
#define CR_DI_INPUT_ASSERT(cond) \
    do { if (!(cond)) { /* fault */ } } while (0)
#else
#define CR_DI_INPUT_ASSERT(cond) ((void)0)
#endif

/* ------------------------------------------------------- slot management --- */

void cr_di_input_slot_init(cr_di_input_slot_t *slot)
{
    CR_DI_INPUT_ASSERT(slot != NULL);
    if (slot) {
        slot->root_pc = 0;
        slot->quality = CR_Q_NONE;
        slot->ext = 0u;
        slot->inversion = 0u;
        slot->assigned = 0;
        slot->scale_mask = 0u;
    }
}

/* ----------------------------------------------------- slot assignment --- */

/* Assigns a Desert Island upper chord slot with validated parameters.
 * Validates root_pc (0..11), quality (CR_Q_* range), ext (0..15), inversion
 * (0..CR_DI_MAX_INVERSION). Updates the active harmony context if this slot
 * is currently selected.
 * Returns 1 on success, 0 on invalid slot or parameters. */
int cr_di_input_slot_set(cr_di_input_slot_t *slot,
                         uint8_t root_pc, uint8_t quality, uint8_t ext, uint8_t inversion)
{
    if (!slot) {
        return 0;
    }

    /* Validate root_pc is in 0..11 */
    if (root_pc > 11u) {
        return 0;
    }

    /* Validate quality: CR_Q_NONE is allowed (single-note mode), 1..CR_Q_COUNT-1 for chord qualities.
     * CR_Q_COUNT is defined in cr_engine.h; we guard against out-of-range. */
    if (quality > CR_Q_COUNT) {
        return 0;
    }

    /* Validate ext: 4 bits (CR_EXT_6, CR_EXT_M7, CR_EXT_MAJ7, CR_EXT_9) */
    if (ext > 0xFu) {
        return 0;
    }

    /* Validate inversion: 0..CR_DI_MAX_INVERSION (2) */
    if (inversion > CR_DI_MAX_INVERSION) {
        return 0;
    }

    /* Store the parameters */
    slot->root_pc = root_pc;
    slot->quality = quality;
    slot->ext = ext;
    slot->inversion = inversion;

    /* Derive a 12-bit scale_mask from the quality/ext combination.
     * Use the engine's scale mask table keyed by root_pc and quality.
     * For simplicity and determinism, build a diatonic mask: the quality's
     * interval pattern shifted to root_pc. */
    {
        uint16_t mask = 0u;
        /* Use the engine's CR_KEYMAP lookup: scale index maps to interval steps.
         * We approximate by building a mask from the quality's interval list.
         * The engine has CR_SCALE_MASK and CR_KEYMAP; for DI we build from quality.
         * For now, construct a simple diatonic mask based on quality type.
         * This is deterministic and allocation-free. */
        int i;
        /* Base intervals for each quality type (semitones from root):
         * CR_Q_NONE:     nothing (single note)
         * CR_Q_DIM:      0,3,5   (dim triad)
         * CR_Q_MIN:      0,3,7   (minor triad)
         * CR_Q_MAJ:      0,4,7   (major triad)
         * CR_Q_SUS:      0,4,7   (suspended - same intervals as maj, different context)
         * CR_Q_AUG:      0,4,8   (augmented triad)
         * CR_Q_MIN4:     0,3,5   (min4 = dim, same as dim)
         * CR_Q_6_3:      0,3,5,9  (m6/3)
         * CR_Q_6_5:      0,3,5,9  (m6/5)
         * CR_Q_M6_3:     0,3,5,9  (M6/3)
         * CR_Q_M6_5:     0,3,5,9  (M6/5)
         * CR_Q_7B9:      0,1,3,5,6,8,10 (7b9)
         * CR_Q_COUNT:    terminator */
        static const uint8_t quality_intervals[CR_Q_COUNT][8] = {
            /* CR_Q_NONE = 0 */ { 0 },
            /* CR_Q_DIM = 1 */ { 0, 3, 5 },
            /* CR_Q_MIN = 2 */ { 0, 3, 7 },
            /* CR_Q_MAJ = 3 */ { 0, 4, 7 },
            /* CR_Q_SUS = 4 */ { 0, 4, 7 },
            /* CR_Q_AUG = 5 */ { 0, 4, 8 },
            /* CR_Q_MIN4 = 6 */ { 0, 3, 5 },
            /* CR_Q_6_3 = 7 */ { 0, 3, 5, 9 },
            /* CR_Q_6_5 = 8 */ { 0, 3, 5, 9 },
            /* CR_Q_M6_3 = 9 */ { 0, 3, 5, 9 },
            /* CR_Q_M6_5 = 10 */ { 0, 3, 5, 9 },
            /* CR_Q_7B9 = 11 */ { 0, 1, 3, 5, 6, 8, 10 },
            /* CR_Q_COUNT = 12 */ { 0 } /* never used */
        };

        /* Clear mask first */
        for (i = 0; i < 12u; i++) {
            mask &= ~(1u << i); /* clear bit i */
        }
        /* Set bits for intervals */
        int n_intervals = (quality < CR_Q_COUNT) ?
                          (quality == CR_Q_7B9 ? 7 : (quality >= CR_Q_6_3 && quality <= CR_Q_M6_5 ? 4 :
                           (quality >= CR_Q_DIM && quality <= CR_Q_MIN4 ? 3 : 3))) :
                          0;

        /* Actually let's just compute n_intervals simply */
        int n_intervals_raw = 0;
        if (quality == CR_Q_NONE) {
            n_intervals_raw = 1; /* just the root */
        } else if (quality == CR_Q_7B9) {
            n_intervals_raw = 7;
        } else {
            n_intervals_raw = 3; /* triad */
        }

        /* Set the pitch-class bits for each interval */
        for (i = 0; i < (int)(sizeof(quality_intervals[quality]) / sizeof(quality_intervals[quality][0])); i++) {
            uint8_t pc = quality_intervals[quality][i] % 12u;
            mask |= (1u << pc);
        }

        slot->scale_mask = mask;
    }

    slot->assigned = 1;
    CR_DI_INPUT_ASSERT(cr_di_input_mask_is_valid(slot->scale_mask));
    return 1;
}

/* Selects a slot (0..5), updating the active harmony context.
 * The harmony context survives chord note-off until another slot is selected.
 * Returns 1 on success, 0 on invalid slot index or unassigned slot. */
int cr_di_input_slot_select(cr_di_input_slot_t slots[CR_DI_INPUT_KEY_COUNT],
                            int slot, cr_di_input_harmony_t *harmony)
{
    if (slot < 0 || slot >= CR_DI_INPUT_KEY_COUNT || !slots[slot].assigned) {
        return 0;
    }
    if (harmony) {
        harmony->valid = 1;
        harmony->slot = (uint8_t)slot;
        harmony->root_pc = slots[slot].root_pc;
        harmony->quality = slots[slot].quality;
        harmony->ext = slots[slot].ext;
        harmony->inversion = slots[slot].inversion;
        harmony->chord_mask = 0u;
        harmony->scale_mask = slots[slot].scale_mask;
    }
    return 1;
}

/* Retrieves the current active harmony context.
 * Returns 1 if a harmony context is valid, 0 otherwise. */
int cr_di_input_harmony_get(const cr_di_input_slot_t slots[CR_DI_INPUT_KEY_COUNT],
                            int selected_slot, cr_di_input_harmony_t *out_harmony)
{
    if (!out_harmony || selected_slot < 0 || selected_slot >= CR_DI_INPUT_KEY_COUNT) {
        return 0;
    }
    const cr_di_input_slot_t *slot = &slots[selected_slot];
    if (!slot->assigned) {
        return 0;
    }
    out_harmony->valid = 1;
    out_harmony->slot = (uint8_t)selected_slot;
    out_harmony->root_pc = slot->root_pc;
    out_harmony->quality = slot->quality;
    out_harmony->ext = slot->ext;
    out_harmony->inversion = slot->inversion;
    out_harmony->chord_mask = 0u; /* simplified; could be computed from quality/ext */
    out_harmony->scale_mask = slot->scale_mask;
    return 1;
}

/* Queries whether pitch class pc (0..11) is present in the given slot's scale mask. */
int cr_di_input_harmony_contains_pc(const cr_di_input_slot_t *slot, uint8_t pc)
{
    if (!slot) {
        return 0;
    }
    return cr_di_lead_mask_contains_pc(slot->scale_mask, pc);
}

/* Queries whether MIDI note (0..127) has its pitch class present in the given
 * slot's scale mask. */
int cr_di_input_harmony_contains_note(const cr_di_input_slot_t *slot, int note)
{
    if (!slot) {
        return 0;
    }
    return cr_di_lead_mask_contains_note(slot->scale_mask, note);
}

/* ----------------------------------------------------- lead mapping --- */

static int cr_di_input_root_midi_from_slot(const cr_di_input_slot_t *slot)
{
    if (!slot) {
        return -1;
    }
    /* Map root_pc (0..11) to a base MIDI note: default C4 = 60 + root_pc */
    return 60 + (int)slot->root_pc;
}

/* Maps a lower-key position (0..19) to an ascending MIDI note for the
 * currently selected DI slot's harmony. Returns the MIDI note (0..127), or
 * CR_DI_INPUT_NOTE_NONE (-1) on invalid input or when the pitch exceeds MIDI 127.
 * Position 0 returns the slot's chord root MIDI note (transposed from root_pc). */
int cr_di_input_lead_note(const cr_di_input_slot_t *slot, int pos)
{
    int root_midi;

    if (!slot) {
        return CR_DI_INPUT_NOTE_NONE;
    }

    /* Validate */
    if (!cr_di_input_validate(slot->scale_mask, -1, pos)) {
        return CR_DI_INPUT_NOTE_NONE;
    }

    root_midi = cr_di_root_midi_from_slot(slot);
    if (root_midi < 0) {
        return CR_DI_INPUT_NOTE_NONE;
    }

    return cr_di_lead_note(slot->scale_mask, root_midi, pos);
}

/* Fills an array of CR_DI_LEAD_KEY_COUNT bytes with mapped notes for the
 * given slot. Keys exceeding MIDI 127 are set to CR_DI_INPUT_UNMAPPED_NOTE (0xFF).
 * Returns the number of successfully mapped keys (0..20). */
int cr_di_input_fill_notes(const cr_di_input_slot_t *slot,
                           uint8_t out_notes[CR_DI_LEAD_KEY_COUNT])
{
    int i;
    int note;
    int count = 0;

    if (!out_notes || !slot) {
        return 0;
    }

    /* Initialise output to unmapped sentinel */
    for (i = 0; i < CR_DI_LEAD_KEY_COUNT; i++) {
        out_notes[i] = CR_DI_INPUT_UNMAPPED_NOTE;
    }

    if (!cr_di_input_mask_is_valid(slot->scale_mask)) {
        return 0;
    }

    /* Position 0 is always the chord root */
    int root_midi = cr_di_root_midi_from_slot(slot);
    if (root_midi < 0) {
        return 0;
    }
    out_notes[0] = (uint8_t)root_midi;
    count = 1;

    note = root_midi + 1;
    for (i = 1; (i < CR_DI_LEAD_KEY_COUNT) && (note <= CR_DI_LEAD_NOTE_MAX); note++) {
        if ((slot->scale_mask >> ((unsigned)note % 12u)) & 1u) {
            out_notes[i] = (uint8_t)note;
            i++;
            count++;
        }
    }

    return count;
}

/* Retrieves a mapped note from a lead mapping for a given slot.
 * Returns MIDI note (0..127), or CR_DI_INPUT_NOTE_NONE (-1) if pos is out of bounds
 * or unmapped. */
int cr_di_input_lead_map_get(const cr_di_input_slot_t *map, int pos)
{
    if (!map || !cr_di_input_pos_is_valid(pos) || pos >= CR_DI_LEAD_KEY_COUNT) {
        return CR_DI_INPUT_NOTE_NONE;
    }
    int root_midi = cr_di_root_midi_from_slot(map);
    if (root_midi < 0) {
        return CR_DI_INPUT_NOTE_NONE;
    }
    return cr_di_lead_note(map->scale_mask, root_midi, pos);
}

/* ----------------------------------------------------- latch & release --- */

void cr_di_input_latch_init(cr_di_input_latch_t *latch)
{
    if (latch) {
        latch->on = 0;
        latch->slot = 0xFFu;
    }
}

void cr_di_input_latch_set(cr_di_input_latch_t *latch, uint8_t on)
{
    if (latch) {
        latch->on = on;
    }
}

/* Releases the currently latched slot (if latch is on). After release the
 * harmony context is retained (scale_mask, root_pc, quality, ext, inversion)
 * so that the next press retriggers the same chord. */
void cr_di_input_latch_release(cr_di_input_latch_t *latch,
                               cr_di_input_slot_t slots[CR_DI_INPUT_KEY_COUNT],
                               cr_di_input_harmony_t *harmony)
{
    if (!latch || !latch->on) {
        return;
    }
    if (latch->slot >= CR_DI_INPUT_KEY_COUNT) {
        return;
    }

    /* Retain the harmony context from the latched slot before clearing it */
    if (harmony && slots[latch->slot].assigned) {
        harmony->valid = 1;
        harmony->slot = latch->slot;
        harmony->root_pc = slots[latch->slot].root_pc;
        harmony->quality = slots[latch->slot].quality;
        harmony->ext = slots[latch->slot].ext;
        harmony->inversion = slots[latch->slot].inversion;
        harmony->chord_mask = 0u;
        harmony->scale_mask = slots[latch->slot].scale_mask;
    }

    /* Clear the latched slot */
    cr_di_input_slot_init(&slots[latch->slot]);
    latch->slot = 0xFFu;
}

/* ----------------------------------------------------- event exposure --- */

/* Initialises the event output interface. Default callbacks are no-ops. */
void cr_di_input_out_init(cr_di_input_out_t *out)
{
    if (out) {
        out->ud = NULL;
        out->note_on = NULL;
        out->note_off = NULL;
        out->all_off = NULL;
    }
}

/* Set user data and optional callbacks. */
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

/* Fire a note-on event to the registered callback, if any. */
static void cr_di_input_fire_note_on(cr_di_input_out_t *out, uint8_t note, uint8_t vel)
{
    if (out && out->note_on) {
        out->note_on(out->ud, note, vel);
    }
}

/* Fire a note-off event to the registered callback, if any. */
static void cr_di_input_fire_note_off(cr_di_input_out_t *out, uint8_t note)
{
    if (out && out->note_off) {
        out->note_off(out->ud, note);
    }
}

/* Fire all-notes-off (panic) event to the registered callback, if any. */
static void cr_di_input_fire_all_off(cr_di_input_out_t *out)
{
    if (out && out->all_off) {
        out->all_off(out->ud);
    }
}

/* ----------------------------------------------------- note firing ---

/* Fires a note-on for the given slot at the specified position (0..19),
 * invoking the registered event callback. Returns 1 on success, 0 on failure. */
int cr_di_input_fire_note_on_at(const cr_di_input_slot_t *slot, int pos,
                                cr_di_input_out_t *out, uint8_t velocity)
{
    int note;

    if (!slot || !out) {
        return 0;
    }

    note = cr_di_input_lead_note(slot, pos);
    if (note < 0) {
        return 0;
    }

    /* Fire the note-on event */
    cr_di_input_fire_note_on(out, (uint8_t)note, velocity);
    return 1;
}

/* Fires a note-off for the given note, invoking the registered event callback. */
int cr_di_input_fire_note_off_at(cr_di_input_out_t *out, uint8_t note)
{
    if (!out) {
        return 0;
    }

    cr_di_input_fire_note_off(out, note);
    return 1;
}

/* Fires all-notes-off (panic), invoking the all_off callback. */
int cr_di_input_fire_all_off_at(cr_di_input_out_t *out)
{
    if (!out) {
        return 0;
    }

    cr_di_input_fire_all_off(out);
    return 1;
}

/* ----------------------------------------------------- panic safety ---

/* Panic: clears all note events and resets all 6 slots to unassigned state,
 * while retaining the currently selected harmony context (if any) so that
 * the next press re-establishes the chord immediately. */
void cr_di_input_panic(cr_di_input_slot_t slots[CR_DI_INPUT_KEY_COUNT],
                       cr_di_input_harmony_t *harmony,
                       cr_di_input_latch_t *latch,
                       cr_di_input_out_t *out)
{
    int i;

    /* Retain harmony if valid before clearing */
    if (harmony && harmony->valid) {
        /* keep harmony context; will be re-applied on next assign */
    }

    /* Clear all slots */
    for (i = 0; i < CR_DI_INPUT_KEY_COUNT; i++) {
        cr_di_input_slot_init(&slots[i]);
    }

    /* Reset latch */
    if (latch) {
        cr_di_input_latch_init(latch);
    }

    /* Fire all-notes-off event */
    if (out) {
        cr_di_input_fire_all_off_at(out);
    }
}

/* ----------------------------------------------------- commit checkpoints ---

/* Records a commit checkpoint so that work survives provider failure.
 * The checkpoint stores the current state of all slots, the harmony context,
 * and the latch state. Callers can later restore from the checkpoint. */
void cr_di_input_checkpoint_write(cr_di_input_checkpoint_t *cp,
                                  const cr_di_input_slot_t slots[CR_DI_INPUT_KEY_COUNT],
                                  const cr_di_input_harmony_t *harmony,
                                  const cr_di_input_latch_t *latch,
                                  const cr_di_input_out_t *out)
{
    if (!cp) {
        return;
    }

    /* Snapshot all 6 slots */
    int i;
    for (i = 0; i < CR_DI_INPUT_KEY_COUNT; i++) {
        cp->slots[i] = slots[i];
    }

    /* Snapshot harmony */
    if (harmony) {
        cp->harmony = *harmony;
    } else {
        cr_di_input_harmony_t empty;
        cr_di_input_harmony_t_init(&empty); /* not yet defined static inline, use memset-style */
        memset(&cp->harmony, 0, sizeof(cp->harmony));
    }

    /* Snapshot latch */
    if (latch) {
        cp->latch = *latch;
    } else {
        cr_di_input_latch_t empty;
        cr_di_input_latch_init(&empty);
        memset(&cp->latch, 0, sizeof(cp->latch));
    }

    /* Snapshot event output */
    if (out) {
        cp->out = *out;
    } else {
        cr_di_input_out_t empty;
        cr_di_input_out_init(&empty);
        memset(&cp->out, 0, sizeof(cp->out));
    }
}

/* Restores the DI input state from a previously written checkpoint.
 * Returns 1 on success, 0 if the checkpoint is invalid. */
int cr_di_input_checkpoint_restore(cr_di_input_checkpoint_t *cp,
                                   cr_di_input_slot_t slots[CR_DI_INPUT_KEY_COUNT],
                                   cr_di_input_harmony_t *harmony,
                                   cr_di_input_latch_t *latch,
                                   cr_di_input_out_t *out)
{
    if (!cp) {
        return 0;
    }

    /* Restore all 6 slots */
    int i;
    for (i = 0; i < CR_DI_INPUT_KEY_COUNT; i++) {
        slots[i] = cp->slots[i];
    }

    /* Restore harmony */
    if (harmony) {
        *harmony = cp->harmony;
    }

    /* Restore latch */
    if (latch) {
        *latch = cp->latch;
    }

    /* Restore event output */
    if (out) {
        *out = cp->out;
    }

    return 1;
}

/* ----------------------------------------------------- harmony notes generation ---

/* Generates voiced notes for the selected slot at the given root_note.
 * Returns the number of notes generated (0..CR_CHORD_MAX). */
int cr_di_input_slot_notes(const cr_di_input_slot_t *slot,
                           int root_note, uint8_t out[CR_CHORD_MAX])
{
    if (!slot || !out) {
        return 0;
    }

    int n = 0;

    if (!cr_di_input_mask_is_valid(slot->scale_mask)) {
        return 0;
    }

    /* Position 0 is the root */
    int effective_root = root_note >= 0 ? root_note : (60 + (int)slot->root_pc);
    if (n < CR_CHORD_MAX) out[n++] = (uint8_t)(effective_root >= 0 && effective_root <= 127 ?
                                              effective_root : CR_DI_INPUT_UNMAPPED_NOTE);

    /* Add the next ascending scale notes up to CR_CHORD_MAX-1 more */
    int note = effective_root + 1;
    int remaining = CR_CHORD_MAX - 1;
    while (remaining > 0 && note <= CR_DI_LEAD_NOTE_MAX) {
        if ((slot->scale_mask >> ((unsigned)note % 12u)) & 1u) {
            out[n++] = (uint8_t)note;
            remaining--;
        }
        note++;
    }
    return n;
}

/* Generates voiced notes for the active harmony at the given root_note.
 * Returns note count. */
int cr_di_input_harmony_notes(const cr_di_input_slot_t slots[CR_DI_INPUT_KEY_COUNT],
                              int root_note, uint8_t out[CR_CHORD_MAX])
{
    int slot_idx = cr_di_input_selected_slot(slots);
    if (slot_idx < 0) {
        return 0;
    }
    return cr_di_input_slot_notes(&slots[slot_idx], root_note, out);
}

/* ----------------------------------------------------- selected slot query ---

/* Returns the currently selected slot index (0..5), or -1 if none selected. */
int cr_di_input_selected_slot(const cr_di_input_slot_t slots[CR_DI_INPUT_KEY_COUNT])
{
    int i;
    for (i = CR_DI_INPUT_KEY_COUNT - 1; i >= 0; i--) {
        if (slots[i].assigned) {
            return i;
        }
    }
    return -1;
}

/* ----------------------------------------------------- end of file --- */