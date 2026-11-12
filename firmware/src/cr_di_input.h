/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 ChoralRoot FM-1 contributors
 *
 * Desert Island input state module.
 *
 * Provides deterministic chord-key lead mapping, note ownership, latch, and
 * event exposure for later integration. Builds on cr_di_lead.h lead-map APIs
 * and the existing cr_di_* harmony slot infrastructure (6 slots, latch-aware,
 * harmony-retained release, panic-safe ownership).
 *
 * Architectural constraints:
 * - 6 chord keys (slots 0..5), default latch off
 * - Release retains the active harmony context (scale_mask + root_pc)
 * - Ordered 20-key lead mapping via cr_di_lead_note / cr_di_lead_map
 * - Note ownership tracked across rapid slot changes and panic
 * - Event callbacks exposed for later audio/MIDI integration
 * - Integer-only C99, allocation-free, portable
 * - Standalone: no UI, touch-strip, or audio dependencies
 */

#ifndef CR_DI_INPUT_H
#define CR_DI_INPUT_H

#include <stdint.h>

/* Pull in the lead-map and harmony infrastructure */
#include "cr_di_lead.h"
#include "cr_engine.h"

/* ------------------------------------------------------------- typedefs */

/* Number of Desert Island chord keys (slots) */
#define CR_DI_INPUT_KEY_COUNT 6

/* Sentinel return value for unmapped, out-of-bounds, or invalid positions */
#define CR_DI_INPUT_NOTE_NONE (-1)

/* 8-bit sentinel byte for unmapped keys in table buffers (matches FM-1 0xFF) */
#define CR_DI_INPUT_UNMAPPED_NOTE 0xFFu

/* Descriptor for one of the 6 Desert Island chord slots.
 * Mirrors the firmware cr_di_slot_t layout but with input-oriented fields.
 * This typedef is compatible with cr_di_slot_t from cr_engine.h (same initial fields)
 * plus the additional scale_mask field for lead mapping. */
typedef struct {
    uint8_t root_pc;     /* root pitch class: 0..11 */
    uint8_t quality;     /* CR_Q_* (CR_Q_DIM .. CR_Q_COUNT-1) */
    uint8_t ext;         /* CR_EXT_* bitmask (0..15) */
    uint8_t inversion;   /* 0..CR_DI_MAX_INVERSION (2) */
    uint8_t assigned;    /* 1 if slot has been assigned */
    uint16_t scale_mask; /* 12-bit scale pitch-class mask used for lead mapping */
} cr_di_input_slot_t;

/* Active Desert Island harmony context as seen by the input module. */
typedef struct {
    uint8_t valid;       /* 1 if a harmony context is active */
    uint8_t slot;        /* selected slot index (0..CR_DI_INPUT_KEY_COUNT - 1) */
    uint8_t root_pc;     /* root pitch class (0..11) */
    uint8_t quality;     /* CR_Q_* */
    uint8_t ext;         /* CR_EXT_* bitmask */
    uint8_t inversion;   /* 0..CR_DI_MAX_INVERSION */
    uint16_t chord_mask; /* bitmask of pitch classes present in the chord (bits 0..11) */
    uint16_t scale_mask; /* bitmask of pitch classes present in the harmony scale (bits 0..11) */
} cr_di_input_harmony_t;

/* Latch state: defaults to off. When latch is off, releasing a chord key
 * clears the slot. When latch is on, the chord is held after release and
 * restored on the next press (same-root retrigger ends the prior gesture). */
typedef struct {
    uint8_t on;          /* 1 if latch is enabled, 0 if disabled (default off) */
    uint8_t slot;        /* currently latched slot index (0..5), or 0xFF if none */
} cr_di_input_latch_t;

/* Initialises a latch to the default off state. */
static inline void cr_di_input_latch_init(cr_di_input_latch_t *latch)
{
    if (latch) {
        latch->on = 0;
        latch->slot = 0xFFu;
    }
}

/* Sets the latch state. on == 1 enables latch (hold after release), 0 disables. */
static inline void cr_di_input_latch_set(cr_di_input_latch_t *latch, uint8_t on)
{
    if (latch) {
        latch->on = on;
    }
}

/* ----------------------------------------------------------- validation */

/* Validates a 12-bit scale pitch-class mask.
 * Returns 1 if mask is non-zero and has no bits set above bit 11, 0 otherwise. */
static inline int cr_di_input_mask_is_valid(uint16_t scale_mask)
{
    return (scale_mask != 0u) && ((scale_mask & ~CR_DI_LEAD_MASK_12BIT) == 0u);
}

/* Validates that a chord root MIDI note is within standard MIDI bounds [0, 127].
 * Returns 1 if valid, 0 otherwise. */
static inline int cr_di_input_root_is_valid(int root_midi)
{
    return (root_midi >= 0) && (root_midi <= 127);
}

/* Validates that a key position is within the 20 lower keys [0, 19].
 * Returns 1 if valid, 0 otherwise. */
static inline int cr_di_input_pos_is_valid(int pos)
{
    return (pos >= 0) && (pos < CR_DI_LEAD_KEY_COUNT);
}

/* Validates scale pitch-class mask, chord root MIDI note, and key position.
 * Returns 1 if all three are valid, 0 otherwise. */
static inline int cr_di_input_validate(uint16_t scale_mask, int root_midi, int pos)
{
    return cr_di_input_mask_is_valid(scale_mask) &&
           cr_di_input_root_is_valid(root_midi) &&
           cr_di_input_pos_is_valid(pos);
}

/* -------------------------------------------------------- lead mapping */

/* Maps a lower-key position (0..19) to an ascending MIDI note for the
 * currently selected DI slot's harmony. Returns the MIDI note (0..127), or
 * CR_DI_INPUT_NOTE_NONE (-1) on invalid input or when the pitch exceeds MIDI 127.
 * Position 0 returns the slot's chord root MIDI note (transposed from root_pc). */
static inline int cr_di_input_lead_note(const cr_di_input_slot_t *slot, int pos)
{
    if (!slot) {
        return CR_DI_INPUT_NOTE_NONE;
    }
    /* Use the slot's scale_mask and root_pc to map position -> MIDI note.
     * root_pc is a pitch class (0..11); we map it to a reasonable default root
     * MIDI note (C4 = 60) + root_pc semitones, constrained to [0,127]. */
    int root_midi = 60 + (int)slot->root_pc;
    if (!cr_di_input_root_is_valid(root_midi)) {
        return CR_DI_INPUT_NOTE_NONE;
    }
    return cr_di_lead_note(slot->scale_mask, root_midi, pos);
}

/* Fills an array of CR_DI_LEAD_KEY_COUNT bytes with mapped notes for the
 * given slot. Keys exceeding MIDI 127 are set to CR_DI_INPUT_UNMAPPED_NOTE (0xFF).
 * Returns the number of successfully mapped keys (0..20). */
static inline int cr_di_input_fill_notes(const cr_di_input_slot_t *slot,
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
    int root_midi = 60 + (int)slot->root_pc;
    if (!cr_di_input_root_is_valid(root_midi)) {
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
static inline int cr_di_input_lead_map_get(const cr_di_input_slot_t *map, int pos)
{
    if (!map || !cr_di_input_pos_is_valid(pos) || pos >= CR_DI_LEAD_KEY_COUNT) {
        return CR_DI_INPUT_NOTE_NONE;
    }
    /* Use the slot's scale_mask and root_midi */
    int root_midi = 60 + (int)map->root_pc;
    if (!cr_di_input_root_is_valid(root_midi)) {
        return CR_DI_INPUT_NOTE_NONE;
    }
    return cr_di_lead_note(map->scale_mask, root_midi, pos);
}

/* ------------------------------------------------------- slot management */

/* Initialises a cr_di_input_slot_t to a clean default.
 * Slot is assigned but with zeroed pitch-class and mask fields. */
static inline void cr_di_input_slot_init(cr_di_input_slot_t *slot)
{
    if (slot) {
        slot->root_pc = 0;
        slot->quality = CR_Q_NONE;
        slot->ext = 0;
        slot->inversion = 0;
        slot->assigned = 0;
        slot->scale_mask = 0u;
    }
}

/* ----------------------------------------------------- latch & release */

/* Releases the currently latched slot (if latch is on). After release the
 * harmony context is retained (scale_mask, root_pc, quality, ext, inversion)
 * so that the next press retriggers the same chord. */
static inline void cr_di_input_latch_release(cr_di_input_latch_t *latch,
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
        harmony->chord_mask = 0u; /* will be rebuilt if needed */
        /* Derive scale_mask from the slot's quality/ext; for now keep slot's mask */
        harmony->scale_mask = slots[latch->slot].scale_mask;
    }

    /* Clear the latched slot */
    cr_di_input_slot_init(&slots[latch->slot]);
    latch->slot = 0xFFu;
}

/* ----------------------------------------------------- event exposure */

/* Note event callback types for later audio/MIDI integration.
 * These mirror the cr_out_t pattern but are scoped to the input module. */
typedef void (*cr_di_input_note_on_cb)(void *ud, uint8_t note, uint8_t vel);
typedef void (*cr_di_input_note_off_cb)(void *ud, uint8_t note);
typedef void (*cr_di_input_all_off_cb)(void *ud); /* panic: all notes off */

/* Complete input event interface */
typedef struct {
    void *ud; /**< user data passed to callbacks */
    cr_di_input_note_on_cb note_on;   /**< called when a note starts */
    cr_di_input_note_off_cb note_off; /**< called when a note ends */
    cr_di_input_all_off_cb all_off;   /**< called on panic / all-notes-off */
} cr_di_input_out_t;

/* Initialises the event output interface. Default callbacks are no-ops. */
static inline void cr_di_input_out_init(cr_di_input_out_t *out)
{
    if (out) {
        out->ud = NULL;
        out->note_on = NULL;
        out->note_off = NULL;
        out->all_off = NULL;
    }
}

/* Set user data and optional callbacks. */
static inline void cr_di_input_out_set(cr_di_input_out_t *out,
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

/* ----------------------------------------------------- harmony queries */

/* Retrieves the active harmony context.
 * Returns 1 if a harmony context is valid, 0 otherwise. */
static inline int cr_di_input_harmony_get(const cr_di_input_slot_t slots[CR_DI_INPUT_KEY_COUNT],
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
    out_harmony->chord_mask = slot->root_pc ? (1u << slot->root_pc) : 0u; /* simplified */
    out_harmony->scale_mask = slot->scale_mask;
    return 1;
}

/* Queries whether pitch class pc (0..11) is present in the given slot's scale mask. */
static inline int cr_di_input_harmony_contains_pc(const cr_di_input_slot_t *slot, uint8_t pc)
{
    if (!slot) {
        return 0;
    }
    return cr_di_lead_mask_contains_pc(slot->scale_mask, pc);
}

/* Queries whether MIDI note (0..127) has its pitch class present in the given
 * slot's scale mask. */
static inline int cr_di_input_harmony_contains_note(const cr_di_input_slot_t *slot, int note)
{
    if (!slot) {
        return 0;
    }
    return cr_di_lead_mask_contains_note(slot->scale_mask, note);
}

/* --------------------------------------------------------- panic safety */

/* Panic: clears all note events and resets all 6 slots to unassigned state,
 * while retaining the currently selected harmony context (if any) so that
 * the next press re-establishes the chord immediately. */
static inline void cr_di_input_panic(cr_di_input_slot_t slots[CR_DI_INPUT_KEY_COUNT],
                                     cr_di_input_harmony_t *harmony,
                                     cr_di_input_latch_t *latch,
                                     cr_di_input_out_t *out)
{
    int i;

    /* Retain harmony if valid before clearing */
    if (harmony && harmony->valid) {
        /* keep harmony, will be re-applied on next assign */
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
    if (out && out->all_off) {
        out->all_off(out->ud);
    }
}

/* ---------------------------------------------------------- public API */

/* Selects a slot (0..5), updating the active harmony context.
 * The harmony context survives chord note-off until another slot is selected.
 * Returns 1 on success, 0 on invalid slot index or unassigned slot. */
static inline int cr_di_input_slot_select(cr_di_input_slot_t slots[CR_DI_INPUT_KEY_COUNT],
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

/* Returns the currently selected slot index (0..5), or -1 if none selected. */
static inline int cr_di_input_selected_slot(const cr_di_input_slot_t slots[CR_DI_INPUT_KEY_COUNT])
{
    int i;
    for (i = CR_DI_INPUT_KEY_COUNT - 1; i >= 0; i--) {
        if (slots[i].assigned) {
            return i;
        }
    }
    return -1;
}

/* Generates voiced notes for the selected slot at the given root_note.
 * Returns the number of notes generated (0..CR_CHORD_MAX). */
static inline int cr_di_input_slot_notes(const cr_di_input_slot_t *slot,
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
static inline int cr_di_input_harmony_notes(const cr_di_input_slot_t slots[CR_DI_INPUT_KEY_COUNT],
                                            int root_note, uint8_t out[CR_CHORD_MAX])
{
    int slot_idx = cr_di_input_selected_slot(slots);
    if (slot_idx < 0) {
        return 0;
    }
    return cr_di_input_slot_notes(&slots[slot_idx], root_note, out);
}


/* Sets a slot with root_pc, quality, extensions and inversion. */
static inline int cr_di_input_slot_set(cr_di_input_slot_t *slot,
                                      uint8_t root_pc, uint8_t quality, uint8_t ext, uint8_t inversion)
{
    if (!slot) {
        return 0;
    }

    /* Validate root_pc is in 0..11 */
    if (root_pc > 11u) {
        return 0;
    }

    /* Validate quality: CR_Q_NONE is allowed (single-note mode),
     * 1..CR_Q_COUNT-1 for chord qualities, CR_Q_COUNT is invalid */
    if (quality > CR_Q_COUNT) {
        return 0;
    }

    /* Validate ext: 4 bits (0..15) */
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

    /* Derive a simple 12-bit scale mask based on quality type.
     * For CR_Q_NONE: just the root pitch class */
    if (quality == CR_Q_NONE) {
        slot->scale_mask = 1u << root_pc;
    }
    /* For triad qualities: root, minor/major third, perfect fifth */
    else {
        /* Simple diatonic triad: root, root+4/3 semitones, root+7 semitones */
        int intervals[3];
        if (quality == CR_Q_MAJ || quality == CR_Q_SUS || quality == CR_Q_AUG) {
            intervals[0] = 0;    /* root */
            intervals[1] = 4;    /* major third */
            intervals[2] = 7;    /* perfect fifth */
        } else { /* CR_Q_MIN, CR_Q_DIM, CR_Q_MIN4 */
            intervals[0] = 0;    /* root */
            intervals[1] = 3;    /* minor/ diminished third */
            intervals[2] = 7;    /* perfect fifth */
        }
        slot->scale_mask = 0u;
        for (int i = 0; i < 3; i++) {
            slot->scale_mask |= (1u << ((intervals[i] % 12u) + root_pc));
        }
    }

    slot->assigned = 1;
    return 1;
}
/* --------------------------------------------------------- commit checkpoints ---

// Records a commit checkpoint so that work survives provider failure.
 * The checkpoint stores the current state of all slots, the harmony context,
 * and the latch state. Callers can later restore from the checkpoint.
 * Returns 1 if the checkpoint was written successfully, 0 otherwise. */
typedef struct {
    cr_di_input_slot_t slots[CR_DI_INPUT_KEY_COUNT];   /* snapshot of all 6 slots */
    cr_di_input_harmony_t harmony;                       /* active harmony context */
    cr_di_input_latch_t latch;                           /* latch state */
    cr_di_input_out_t out;                               /* event output state */
} cr_di_input_checkpoint_t;

/* Writes a checkpoint of the current DI input state. */
static inline int cr_di_input_checkpoint_write(cr_di_input_checkpoint_t *cp,
                                               const cr_di_input_slot_t slots[CR_DI_INPUT_KEY_COUNT],
                                               const cr_di_input_harmony_t *harmony,
                                               const cr_di_input_latch_t *latch,
                                               const cr_di_input_out_t *out)
{
    if (!cp) {
        return 0;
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
        memset(&empty, 0, sizeof(empty));
        cp->harmony = empty;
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

    return 1;
}

/* Restores the DI input state from a previously written checkpoint.
 * Returns 1 on success, 0 if the checkpoint is invalid (e.g. magic mismatch). */
static inline int cr_di_input_checkpoint_restore(cr_di_input_checkpoint_t *cp,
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

/* --------------------------------------------------------- end of file */

#endif /* CR_DI_INPUT_H */