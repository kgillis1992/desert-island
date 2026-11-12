/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 ChoralRoot FM-1 contributors
 *
 * Desert Island ordered lower-key lead mapping primitive.
 * Maps the 20 existing lower keys on the FM-1 surface upwards from a selected chord
 * root MIDI note, constrained to a 12-bit scale pitch-class mask.
 *
 * Architectural constraints & requirements:
 * - Position 0 is always the selected chord root MIDI note.
 * - Each succeeding position (1..19) is the next ascending note in that harmony scale,
 *   with no out-of-scale notes.
 * - Safely stops at MIDI 127 when ascending scale pitches exceed the valid MIDI range.
 * - Validates 12-bit scale pitch-class mask, chord root MIDI bounds [0..127], and
 *   key positions [0..19].
 * - Standalone: no touch-strip assumptions, event ownership, UI, or audio dependencies.
 * - Portable integer-only C99, allocation-free, suitable for direct integration alongside
 *   cr_di_engine harmony APIs.
 */

#ifndef CR_DI_LEAD_H
#define CR_DI_LEAD_H

#include <stdint.h>

/* ------------------------------------------------------------- constants --- */

/* Number of existing lower keys on the FM-1 keyboard surface */
#define CR_DI_LEAD_KEY_COUNT      20

/* Standard MIDI note bounds */
#define CR_DI_LEAD_NOTE_MIN       0
#define CR_DI_LEAD_NOTE_MAX       127

/* Sentinel return value for unmapped, out-of-bounds, or invalid positions */
#define CR_DI_LEAD_NOTE_NONE      (-1)

/* 8-bit sentinel byte for unmapped keys in table buffers (matches FM-1 0xFF) */
#define CR_DI_LEAD_UNMAPPED_NOTE  0xFFu

/* 12-bit mask representing pitch classes 0..11 */
#define CR_DI_LEAD_MASK_12BIT     0x0FFFu

/* ----------------------------------------------------------- validation --- */

/* Validates a 12-bit scale pitch-class mask.
 * Returns 1 if mask is non-zero and has no bits set above bit 11, 0 otherwise. */
static inline int cr_di_lead_mask_is_valid(uint16_t scale_mask)
{
    return (scale_mask != 0u) && ((scale_mask & ~CR_DI_LEAD_MASK_12BIT) == 0u);
}

/* Validates that a chord root MIDI note is within standard MIDI bounds [0, 127].
 * Returns 1 if valid, 0 otherwise. */
static inline int cr_di_lead_root_is_valid(int root_midi)
{
    return (root_midi >= CR_DI_LEAD_NOTE_MIN) && (root_midi <= CR_DI_LEAD_NOTE_MAX);
}

/* Validates that a key position is within the 20 lower keys [0, CR_DI_LEAD_KEY_COUNT - 1].
 * Returns 1 if valid, 0 otherwise. */
static inline int cr_di_lead_pos_is_valid(int pos)
{
    return (pos >= 0) && (pos < CR_DI_LEAD_KEY_COUNT);
}

/* Validates scale pitch-class mask, chord root MIDI note, and key position.
 * Returns 1 if all three are valid, 0 otherwise. */
static inline int cr_di_lead_validate(uint16_t scale_mask, int root_midi, int pos)
{
    return cr_di_lead_mask_is_valid(scale_mask) &&
           cr_di_lead_root_is_valid(root_midi) &&
           cr_di_lead_pos_is_valid(pos);
}

/* ------------------------------------------------- pitch class queries --- */

/* Queries whether pitch class pc (0..11) is present in the 12-bit scale mask.
 * Returns 1 if present, 0 if not present or pc >= 12. */
static inline int cr_di_lead_mask_contains_pc(uint16_t scale_mask, uint8_t pc)
{
    return (pc < 12u) && ((scale_mask >> pc) & 1u);
}

/* Queries whether MIDI note (0..127) has its pitch class present in the 12-bit scale mask.
 * Returns 1 if present, 0 if out of bounds or not present. */
static inline int cr_di_lead_mask_contains_note(uint16_t scale_mask, int note)
{
    if (!cr_di_lead_root_is_valid(note)) {
        return 0;
    }
    return cr_di_lead_mask_contains_pc(scale_mask, (uint8_t)((unsigned)note % 12u));
}

/* Rotates a 12-bit scale pitch-class mask by a given pitch-class shift (0..11).
 * Returns the shifted 12-bit mask. */
static inline uint16_t cr_di_lead_rotate_mask(uint16_t mask, uint8_t shift)
{
    uint32_t m = (uint32_t)(mask & CR_DI_LEAD_MASK_12BIT);
    uint32_t s = (uint32_t)(shift % 12u);
    if (s == 0u) {
        return (uint16_t)m;
    }
    return (uint16_t)(((m << s) | (m >> (12u - s))) & CR_DI_LEAD_MASK_12BIT);
}

/* ---------------------------------------------------- lead note mapping --- */

/* Maps a lower-key position (0..19) to an ascending MIDI note.
 *
 * Position 0 returns the selected chord root MIDI note.
 * Succeeding positions (1..19) return the next ascending note in scale_mask strictly
 * above root_midi, with no out-of-scale notes.
 *
 * Safely stops at MIDI 127: returns CR_DI_LEAD_NOTE_NONE (-1) if the requested
 * position exceeds MIDI 127 or if any validation fails.
 */
static inline int cr_di_lead_note(uint16_t scale_mask, int root_midi, int pos)
{
    int note;
    int remaining;

    if (!cr_di_lead_validate(scale_mask, root_midi, pos)) {
        return CR_DI_LEAD_NOTE_NONE;
    }

    if (pos == 0) {
        return root_midi;
    }

    remaining = pos;
    for (note = root_midi + 1; note <= CR_DI_LEAD_NOTE_MAX; note++) {
        if ((scale_mask >> ((unsigned)note % 12u)) & 1u) {
            remaining--;
            if (remaining == 0) {
                return note;
            }
        }
    }

    return CR_DI_LEAD_NOTE_NONE;
}

/* Parity alias matching the cr_lead_note_at naming pattern. */
static inline int cr_di_lead_note_at(uint16_t scale_mask, int root_midi, int pos)
{
    return cr_di_lead_note(scale_mask, root_midi, pos);
}

/* Maps an arbitrary non-negative position without the 20-key bound.
 * Safely stops at MIDI 127. Returns CR_DI_LEAD_NOTE_NONE (-1) on invalid input
 * or when the pitch exceeds MIDI 127. */
static inline int cr_di_lead_note_unbounded(uint16_t scale_mask, int root_midi, int pos)
{
    int note;
    int remaining;

    if (!cr_di_lead_mask_is_valid(scale_mask) ||
        !cr_di_lead_root_is_valid(root_midi) ||
        pos < 0) {
        return CR_DI_LEAD_NOTE_NONE;
    }

    if (pos == 0) {
        return root_midi;
    }

    remaining = pos;
    for (note = root_midi + 1; note <= CR_DI_LEAD_NOTE_MAX; note++) {
        if ((scale_mask >> ((unsigned)note % 12u)) & 1u) {
            remaining--;
            if (remaining == 0) {
                return note;
            }
        }
    }

    return CR_DI_LEAD_NOTE_NONE;
}

/* ------------------------------------------------- bulk mapping structs --- */

/* Data structure capturing the 20 lower-key mapped notes */
typedef struct {
    uint8_t notes[CR_DI_LEAD_KEY_COUNT]; /* mapped MIDI notes (0..127) or 0xFF if stopped */
    uint8_t count;                       /* number of valid mapped keys (0..20) */
    uint8_t root_midi;                   /* chord root MIDI note */
    uint16_t scale_mask;                 /* 12-bit scale pitch-class mask used */
} cr_di_lead_map_t;

/* Populates a cr_di_lead_map_t for the 20 lower keys.
 * Returns 1 on success, 0 on invalid mask or root note. */
static inline int cr_di_lead_map(uint16_t scale_mask, int root_midi, cr_di_lead_map_t *out_map)
{
    int i;
    int note;

    if (!out_map) {
        return 0;
    }

    out_map->count = 0;
    out_map->scale_mask = scale_mask;
    out_map->root_midi = cr_di_lead_root_is_valid(root_midi) ? (uint8_t)root_midi : CR_DI_LEAD_UNMAPPED_NOTE;

    for (i = 0; i < CR_DI_LEAD_KEY_COUNT; i++) {
        out_map->notes[i] = CR_DI_LEAD_UNMAPPED_NOTE;
    }

    if (!cr_di_lead_mask_is_valid(scale_mask) || !cr_di_lead_root_is_valid(root_midi)) {
        return 0;
    }

    out_map->notes[0] = (uint8_t)root_midi;
    out_map->count = 1;

    note = root_midi + 1;
    for (i = 1; (i < CR_DI_LEAD_KEY_COUNT) && (note <= CR_DI_LEAD_NOTE_MAX); note++) {
        if ((scale_mask >> ((unsigned)note % 12u)) & 1u) {
            out_map->notes[i] = (uint8_t)note;
            i++;
            out_map->count++;
        }
    }

    return 1;
}

/* Retrieves a mapped note from a cr_di_lead_map_t.
 * Returns MIDI note (0..127), or CR_DI_LEAD_NOTE_NONE (-1) if pos is out of bounds
 * or unmapped. */
static inline int cr_di_lead_map_get(const cr_di_lead_map_t *map, int pos)
{
    if (!map || !cr_di_lead_pos_is_valid(pos) || pos >= (int)map->count) {
        return CR_DI_LEAD_NOTE_NONE;
    }
    return (int)map->notes[pos];
}

/* Fills an array of CR_DI_LEAD_KEY_COUNT bytes with mapped notes.
 * Keys exceeding MIDI 127 are set to CR_DI_LEAD_UNMAPPED_NOTE (0xFF).
 * Returns the number of successfully mapped keys (0..CR_DI_LEAD_KEY_COUNT). */
static inline int cr_di_lead_fill_notes(uint16_t scale_mask,
                                       int root_midi,
                                       uint8_t out_notes[CR_DI_LEAD_KEY_COUNT])
{
    int i;
    int note;
    int count = 0;

    if (!out_notes) {
        return 0;
    }

    for (i = 0; i < CR_DI_LEAD_KEY_COUNT; i++) {
        out_notes[i] = CR_DI_LEAD_UNMAPPED_NOTE;
    }

    if (!cr_di_lead_mask_is_valid(scale_mask) || !cr_di_lead_root_is_valid(root_midi)) {
        return 0;
    }

    out_notes[0] = (uint8_t)root_midi;
    count = 1;

    note = root_midi + 1;
    for (i = 1; (i < CR_DI_LEAD_KEY_COUNT) && (note <= CR_DI_LEAD_NOTE_MAX); note++) {
        if ((scale_mask >> ((unsigned)note % 12u)) & 1u) {
            out_notes[i] = (uint8_t)note;
            i++;
            count++;
        }
    }

    return count;
}

#endif /* CR_DI_LEAD_H */
