/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 ChoralRoot FM-1 contributors
 *
 * Desert Island input state module.
 *
 * Owns the play state behind the six Desert Island chord keys and the 20
 * lower-key lead mapping: which chord is sounding, which slot is selected,
 * which notes are owned by which key, the latch, and the harmony context that
 * survives a release.
 *
 * Architectural constraints:
 * - 6 chord keys (slots 0..5), latch off by default
 * - Releasing a chord key retains the harmony context (root + scale mask), so
 *   the 20 lead keys keep mapping to the same scale with no chord held
 * - Ordered 20-key lead mapping via cr_di_lead_note
 * - Note ownership is refcounted: a note sounds while at least one key holds it
 * - Panic stops every note and clears the latch, and keeps the harmony context
 *   and the slot assignments
 * - Integer-only C99, allocation-free, portable
 * - Standalone: no UI, touch-strip, or audio dependencies
 *
 * This header declares the API only. The definitions live in cr_di_input.c.
 */

#ifndef CR_DI_INPUT_H
#define CR_DI_INPUT_H

#include <stdint.h>

/* Pull in the lead-map and harmony infrastructure */
#include "cr_di_lead.h"
#include "cr_engine.h"

/* ------------------------------------------------------------- constants */

/* Number of Desert Island chord keys (slots): the engine's six slots */
#define CR_DI_INPUT_KEY_COUNT CR_DI_SLOT_COUNT

/* Sentinel return value for unmapped, out-of-bounds, or invalid positions */
#define CR_DI_INPUT_NOTE_NONE (-1)

/* 8-bit sentinel byte for unmapped keys in table buffers (matches FM-1 0xFF) */
#define CR_DI_INPUT_UNMAPPED_NOTE 0xFFu

/* Sentinel slot / position index meaning "none" */
#define CR_DI_INPUT_NO_SLOT 0xFFu

/* Capacity of the note-ownership table: 6 chord keys x CR_CHORD_MAX notes plus
 * the 20 lead keys is 68 distinct notes at most; 96 leaves headroom. */
#define CR_DI_INPUT_OWNER_MAX 96

/* The MIDI note a slot's root_pc is voiced from when no explicit root is given:
 * C4 (60) + root_pc, so C4..B4. */
#define CR_DI_INPUT_ROOT_BASE 60

/* ------------------------------------------------------------- typedefs */

/* Descriptor for one of the 6 Desert Island chord slots.
 * Mirrors the firmware cr_di_slot_t layout plus the derived masks the input
 * module needs for voicing and lead mapping. */
typedef struct {
    uint8_t root_pc;     /* root pitch class: 0..11 */
    uint8_t quality;     /* CR_Q_* (CR_Q_NONE..CR_Q_COUNT-1) */
    uint8_t ext;         /* CR_EXT_* bitmask (0..15) */
    uint8_t inversion;   /* 0..CR_DI_MAX_INVERSION */
    uint8_t assigned;    /* 1 if slot has been assigned */
    uint16_t scale_mask; /* 12-bit scale pitch-class mask, transposed to root_pc */
    uint16_t chord_mask; /* 12-bit mask of the chord's own pitch classes */
} cr_di_input_slot_t;

/* Active Desert Island harmony context as seen by the input module.
 * Retained across chord-key release so the lead keys keep their scale. */
typedef struct {
    uint8_t valid;       /* 1 if a harmony context is active */
    uint8_t slot;        /* slot the context came from (0..5) */
    uint8_t root_pc;     /* root pitch class (0..11) */
    uint8_t quality;     /* CR_Q_* */
    uint8_t ext;         /* CR_EXT_* bitmask */
    uint8_t inversion;   /* 0..CR_DI_MAX_INVERSION */
    int16_t root_midi;   /* MIDI note the lead mapping ascends from */
    uint16_t chord_mask; /* bitmask of pitch classes present in the chord (bits 0..11) */
    uint16_t scale_mask; /* bitmask of pitch classes present in the harmony scale (bits 0..11) */
} cr_di_input_harmony_t;

/* Latch state: defaults to off. When latch is off, releasing a chord key stops
 * the chord. When latch is on, the chord keeps sounding after release and is
 * ended by the next chord key, by cr_di_input_latch_release, or by panic. */
typedef struct {
    uint8_t on;   /* 1 if latch is enabled, 0 if disabled (default off) */
    uint8_t slot; /* currently latched slot index (0..5), or CR_DI_INPUT_NO_SLOT */
} cr_di_input_latch_t;

/* One entry of the note-ownership table: a sounding note and how many keys hold it. */
typedef struct {
    uint8_t note; /* MIDI note 0..127 */
    uint8_t refs; /* number of keys currently holding this note (>= 1) */
} cr_di_input_owner_t;

/* Note event callback types for later audio/MIDI integration. */
typedef void (*cr_di_input_note_on_cb)(void *ud, uint8_t note, uint8_t vel);
typedef void (*cr_di_input_note_off_cb)(void *ud, uint8_t note);
typedef void (*cr_di_input_all_off_cb)(void *ud); /* panic: all notes off */

/* Complete input event interface */
typedef struct {
    void *ud;                         /**< user data passed to callbacks */
    cr_di_input_note_on_cb note_on;   /**< called when a note starts */
    cr_di_input_note_off_cb note_off; /**< called when a note ends */
    cr_di_input_all_off_cb all_off;   /**< called on panic / all-notes-off */
} cr_di_input_out_t;

/* The whole Desert Island input state. The caller allocates one. */
typedef struct {
    cr_di_input_slot_t slots[CR_DI_INPUT_KEY_COUNT]; /* the six chord slots */
    int8_t selected;                                 /* selected slot, or -1 */
    cr_di_input_harmony_t harmony;                   /* retained harmony context */
    cr_di_input_latch_t latch;                       /* latch state */
    cr_di_input_out_t out;                           /* event callbacks */
    cr_di_input_owner_t owners[CR_DI_INPUT_OWNER_MAX]; /* sounding notes, refcounted */
    uint8_t nowners;                                 /* entries in use in owners[] */
    uint8_t key_down[CR_DI_INPUT_KEY_COUNT];         /* 1 while a chord key is held */
    uint8_t lead_down[CR_DI_LEAD_KEY_COUNT];         /* 1 while a lead key is held */
    /* What each chord key actually sounded when it went down, so its release
     * frees exactly those notes even if the slot was reassigned meanwhile. */
    uint8_t chord_notes[CR_DI_INPUT_KEY_COUNT][CR_CHORD_MAX];
    uint8_t chord_nnotes[CR_DI_INPUT_KEY_COUNT];
    /* The note each lead key sounded when it went down, so its release frees
     * that note even if the harmony moved the mapping under the held key. */
    uint8_t lead_notes[CR_DI_LEAD_KEY_COUNT];
} cr_di_input_t;

/* --------------------------------------------------------- construction */

/* Initialises the whole input state: no slots assigned, no selection, no
 * harmony, latch off, no owned notes, no callbacks. */
void cr_di_input_init(cr_di_input_t *in);

/* Initialises a latch to the default off state. */
void cr_di_input_latch_init(cr_di_input_latch_t *latch);

/* Sets the latch state. on == 1 enables latch (hold after release), 0 disables.
 * Disabling the latch does not stop a chord that is already latched. */
void cr_di_input_latch_set(cr_di_input_latch_t *latch, uint8_t on);

/* Initialises the event output interface to no user data and no callbacks. */
void cr_di_input_out_init(cr_di_input_out_t *out);

/* Sets user data and optional callbacks on an event output interface. */
void cr_di_input_out_set(cr_di_input_out_t *out,
                         void *ud,
                         cr_di_input_note_on_cb note_on,
                         cr_di_input_note_off_cb note_off,
                         cr_di_input_all_off_cb all_off);

/* ----------------------------------------------------------- validation */

/* Validates a 12-bit scale pitch-class mask: non-zero, no bits above bit 11. */
int cr_di_input_mask_is_valid(uint16_t scale_mask);

/* Validates a chord root MIDI note within [0, 127]. */
int cr_di_input_root_is_valid(int root_midi);

/* Validates a key position within the 20 lower keys [0, 19]. */
int cr_di_input_pos_is_valid(int pos);

/* Validates scale mask, chord root MIDI note, and key position together. */
int cr_di_input_validate(uint16_t scale_mask, int root_midi, int pos);

/* ------------------------------------------------------- slot management */

/* Assigns a slot's chord: root_pc (0..11), quality (CR_Q_*, CR_Q_NONE allowed
 * as a single note), ext (CR_EXT_* mask), inversion (0..CR_DI_MAX_INVERSION).
 * Derives the slot's chord and scale masks, transposed to root_pc.
 * If the slot is the selected one, the harmony context is updated.
 * Returns 1 on success, 0 on invalid parameters. */
int cr_di_input_slot_set(cr_di_input_t *in, int slot,
                         uint8_t root_pc, uint8_t quality, uint8_t ext, uint8_t inversion);

/* Selects a slot (0..5), updating the harmony context.
 * Returns 1 on success, 0 on invalid or unassigned slot. */
int cr_di_input_slot_select(cr_di_input_t *in, int slot);

/* Returns the selected slot index (0..5), or -1 if none is selected. */
int cr_di_input_selected_slot(const cr_di_input_t *in);

/* Copies the active harmony context out.
 * Returns 1 if a context is valid, 0 otherwise. */
int cr_di_input_harmony_get(const cr_di_input_t *in, cr_di_input_harmony_t *out_harmony);

/* ------------------------------------------------------------ chord keys */

/* Presses chord key `slot`: selects the slot, voices its chord at the slot's
 * root and starts its notes. A latched chord is ended first, so a press always
 * begins a new gesture. Returns 1 on success, 0 on invalid/unassigned slot. */
int cr_di_input_key_down(cr_di_input_t *in, int slot, uint8_t vel);

/* Releases chord key `slot`. With the latch off the chord's notes stop and the
 * harmony context is retained. With the latch on the chord keeps sounding and
 * the slot becomes the latched slot. Returns 1 if the key was down, 0 otherwise. */
int cr_di_input_key_up(cr_di_input_t *in, int slot);

/* Returns 1 while chord key `slot` is physically held. */
int cr_di_input_key_is_down(const cr_di_input_t *in, int slot);

/* ---------------------------------------------------------------- latch */

/* Ends the latched chord, if there is one: its notes stop, the key is released
 * and the latched slot is cleared. The harmony context is retained.
 * Returns 1 if a latched chord was ended, 0 if nothing was latched. */
int cr_di_input_latch_release(cr_di_input_t *in);

/* Returns the latched slot index (0..5), or -1 if nothing is latched. */
int cr_di_input_latched_slot(const cr_di_input_t *in);

/* ----------------------------------------------------------- lead keys */

/* Maps a lower-key position (0..19) to an ascending MIDI note in the active
 * harmony. Position 0 is the harmony root. Returns the MIDI note, or
 * CR_DI_INPUT_NOTE_NONE when there is no harmony or the pitch passes 127. */
int cr_di_input_lead_note(const cr_di_input_t *in, int pos);

/* Presses lead key `pos`: starts its mapped note. Returns 1 on success, 0 when
 * the position is invalid, nothing is mapped, or the key is already down. */
int cr_di_input_lead_down(cr_di_input_t *in, int pos, uint8_t vel);

/* Releases lead key `pos`. Returns 1 if the key was down, 0 otherwise. */
int cr_di_input_lead_up(cr_di_input_t *in, int pos);

/* Returns 1 while lead key `pos` is physically held. */
int cr_di_input_lead_is_down(const cr_di_input_t *in, int pos);

/* Fills out_notes[0..19] with the current lead mapping, CR_DI_INPUT_UNMAPPED_NOTE
 * where nothing maps. Returns the number of mapped keys (0..20). */
int cr_di_input_fill_notes(const cr_di_input_t *in,
                           uint8_t out_notes[CR_DI_LEAD_KEY_COUNT]);

/* ---------------------------------------------------------- ownership */

/* Returns how many keys currently hold `note` (0 when it is not sounding). */
int cr_di_input_note_refs(const cr_di_input_t *in, int note);

/* Returns the number of distinct notes currently sounding. */
int cr_di_input_owned_count(const cr_di_input_t *in);

/* Copies the sounding notes into out[0..CR_DI_INPUT_OWNER_MAX-1], ascending.
 * Returns the number written. */
int cr_di_input_owned_notes(const cr_di_input_t *in, uint8_t out[CR_DI_INPUT_OWNER_MAX]);

/* -------------------------------------------------------- harmony queries */

/* Whether pitch class pc (0..11) is in the active harmony's scale mask. */
int cr_di_input_harmony_contains_pc(const cr_di_input_t *in, uint8_t pc);

/* Whether MIDI note (0..127) has its pitch class in the active harmony's scale. */
int cr_di_input_harmony_contains_note(const cr_di_input_t *in, int note);

/* Whether pitch class pc (0..11) is one of the active chord's own notes. */
int cr_di_input_harmony_contains_chord_pc(const cr_di_input_t *in, uint8_t pc);

/* Voices the selected slot's chord at root_note (or the slot's default root when
 * root_note < 0) into out[0..CR_CHORD_MAX-1]. Returns the note count. */
int cr_di_input_slot_notes(const cr_di_input_t *in, int root_note,
                           uint8_t out[CR_CHORD_MAX]);

/* Voices the active harmony at root_note (or its own root when root_note < 0).
 * Returns the note count. */
int cr_di_input_harmony_notes(const cr_di_input_t *in, int root_note,
                              uint8_t out[CR_CHORD_MAX]);

/* ------------------------------------------------------------- panic */

/* Stops every sounding note, releases every held key, clears the latch and
 * fires the all-notes-off callback. The harmony context and the slot
 * assignments are kept, so the next press or lead key picks up where it was.
 * Returns the number of notes that were stopped. */
int cr_di_input_panic(cr_di_input_t *in);

#endif /* CR_DI_INPUT_H */
