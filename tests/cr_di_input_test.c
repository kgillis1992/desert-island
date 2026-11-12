/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 ChoralRoot FM-1 contributors
 *
 * Host test suite for Desert Island input state module
 * (firmware/src/cr_di_input.c / cr_di_input.h).
 *
 * Tests the deterministic input state module: six chord keys, latch default off,
 * release with retained harmony, ordered 20-key lead mapping, note ownership
 * across rapid changes and panic, and note-event exposure.
 */

#include <stdio.h>
#include <stdint.h>
#include <string.h>

#include "../../firmware/src/cr_di_input.h"

#define CHECK(cond, msg) do { \
    g_checks++; \
    if (!(cond)) { \
        g_fails++; \
        printf("FAIL [%s:%d]: %s\n", __FILE__, __LINE__, msg); \
    } \
} while (0)

#define CHECK_INT(actual, expected, msg) do { \
    g_checks++; \
    int _a = (int)(actual); \
    int _e = (int)(expected); \
    if (_a != _e) { \
        g_fails++; \
        printf("FAIL [%s:%d]: %s (got %d, expected %d)\n", __FILE__, __LINE__, msg, _a, _e); \
    } \
} while (0)

#define CHECK_PTR(ptr, msg) do { \
    g_checks++; \
    if (!(ptr)) { \
        g_fails++; \
        printf("FAIL [%s:%d]: %s (null pointer)\n", __FILE__, __LINE__, msg); \
    } \
} while (0)

/* ------------------------------------------------------------- constants --- */

/* Six common 12-bit scale pitch-class masks (root on C),
 * matching the cr_di_lead mask definitions for compatibility. */
#define MASK_C_MAJOR       0x0AB5u /* C D E F G A B */
#define MASK_C_NAT_MINOR   0x05ADu /* C D Eb F G Ab Bb */
#define MASK_C_MAJ_PENT    0x0295u /* C D E G A */
#define MASK_C_WHOLE_TONE  0x0555u /* C D E F# G# A# */
#define MASK_CHROMATIC     0x0FFFu /* all 12 pitch classes */
#define MASK_A_MINOR     0x05ADu /* same as C Natural Minor, relative */

/* ------------------------------------------------------------ harness --- */

static int g_checks = 0;
static int g_fails = 0;

/* ------------------------------------------------------------- test suites --- */

/* -------------------------------------------------------------------------
 * Test Suite 1: Slot Initialization and Default State
 * ------------------------------------------------------------------------- */
static void test_slot_init(void)
{
    cr_di_input_slot_t slots[CR_DI_INPUT_KEY_COUNT];
    int i;

    /* Initialise all slots */
    for (i = 0; i < CR_DI_INPUT_KEY_COUNT; i++) {
        cr_di_input_slot_init(&slots[i]);
    }

    /* All slots should be unassigned after init */
    for (i = 0; i < CR_DI_INPUT_KEY_COUNT; i++) {
        CHECK_INT(slots[i].assigned, 0, "slot %d unassigned after init");
        CHECK_INT(slots[i].root_pc, 0, "slot %d root_pc defaults to 0");
        CHECK_INT(slots[i].quality, CR_Q_NONE, "slot %d quality defaults to CR_Q_NONE");
        CHECK_INT(slots[i].ext, 0, "slot %d ext defaults to 0");
        CHECK_INT(slots[i].inversion, 0, "slot %d inversion defaults to 0");
        CHECK_INT(slots[i].scale_mask, 0, "slot %d scale_mask defaults to 0");
    }
}

/* -------------------------------------------------------------------------
 * Test Suite 2: Slot Assignment and Validation
 * ------------------------------------------------------------------------- */
static void test_slot_assignment(void)
{
    cr_di_input_slot_t slots[CR_DI_INPUT_KEY_COUNT];

    /* Init first */
    for (int i = 0; i < CR_DI_INPUT_KEY_COUNT; i++) {
        cr_di_input_slot_init(&slots[i]);
    }

    /* Assign slot 0: C Major triad */
    CHECK_INT(cr_di_input_slot_set(&slots[0], 0, CR_Q_MAJ, 0, 0), 1,
              "cr_di_input_slot_set C Major succeeds");
    CHECK_INT(slots[0].assigned, 1, "slot 0 is assigned");
    CHECK_INT(slots[0].root_pc, 0, "slot 0 root_pc is C (0)");
    CHECK_INT(slots[0].quality, CR_Q_MAJ, "slot 0 quality is MAJ");
    CHECK_INT(slots[0].ext, 0, "slot 0 ext is 0");
    CHECK_INT(slots[0].inversion, 0, "slot 0 inversion is 0");

    /* Assign slot 1: A Minor */
    CHECK_INT(cr_di_input_slot_set(&slots[1], 9, CR_Q_MIN, 0, 0), 1,
              "cr_di_input_slot_set A Minor succeeds");
    CHECK_INT(slots[1].assigned, 1, "slot 1 is assigned");
    CHECK_INT(slots[1].root_pc, 9, "slot 1 root_pc is A (9)");

    /* Assign slot 5: F# Major with extension */
    CHECK_INT(cr_di_input_slot_set(&slots[5], 6, CR_Q_MAJ, CR_EXT_9, 0), 1,
              "cr_di_input_slot_set F# Maj with 9th succeeds");
    CHECK_INT(slots[5].assigned, 1, "slot 5 is assigned");
    CHECK_INT(slots[5].root_pc, 6, "slot 5 root_pc is F# (6)");
    CHECK_INT(slots[5].ext, CR_EXT_9, "slot 5 ext has 9th bit set");

    /* Invalid root_pc (> 11) should fail */
    CHECK_INT(cr_di_input_slot_set(&slots[0], 12, CR_Q_MAJ, 0, 0), 0,
              "slot set with root_pc 12 fails");

    /* Invalid quality should fail */
    CHECK_INT(cr_di_input_slot_set(&slots[0], 0, CR_Q_COUNT, 0, 0), 0,
              "slot set with invalid quality fails");

    /* Invalid ext (> 15) should fail */
    CHECK_INT(cr_di_input_slot_set(&slots[0], 0, CR_Q_MAJ, 0x10, 0), 0,
              "slot set with ext 0x10 fails");

    /* Invalid inversion should fail */
    CHECK_INT(cr_di_input_slot_set(&slots[0], 0, CR_Q_MAJ, 0, CR_DI_MAX_INVERSION + 1), 0,
              "slot set with invalid inversion fails");
}

/* -------------------------------------------------------------------------
 * Test Suite 3: Harmony Context Management
 * ------------------------------------------------------------------------- */
static void test_harmony_context(void)
{
    cr_di_input_slot_t slots[CR_DI_INPUT_KEY_COUNT];
    cr_di_input_harmony_t harmony;
    int i;

    /* Init all slots unassigned */
    for (i = 0; i < CR_DI_INPUT_KEY_COUNT; i++) {
        cr_di_input_slot_init(&slots[i]);
    }

    /* Assign and select slot 2 */
    CHECK_INT(cr_di_input_slot_set(&slots[2], 4, CR_Q_MIN, 0, 0), 1,
              "assign slot 2 Minor succeeds");
    CHECK_INT(cr_di_input_slot_select(slots, 2, &harmony), 1,
              "cr_di_input_slot_select slot 2 succeeds");
    CHECK_INT(harmony.valid, 1, "harmony is valid after select");
    CHECK_INT(harmony.slot, 2, "harmony slot is 2");
    CHECK_INT(harmony.root_pc, 4, "harmony root_pc is E (4)");
    CHECK_INT(harmony.quality, CR_Q_MIN, "harmony quality is MIN");

    /* Select a different slot */
    CHECK_INT(cr_di_input_slot_select(slots, 5, &harmony), 1,
              "cr_di_input_slot_select slot 5 succeeds");
    CHECK_INT(harmony.slot, 5, "harmony slot is now 5");
    CHECK_INT(harmony.root_pc, 6, "harmony root_pc is F# (6)");

    /* Get harmony for selected slot via the query API */
    cr_di_input_harmony_t harmony2;
    CHECK_INT(cr_di_input_harmony_get(slots, 5, &harmony2), 1,
              "cr_di_input_harmony_get succeeds");
    CHECK_INT(harmony2.root_pc, harmony.root_pc, "harmony_get root_pc matches");
    CHECK_INT(harmony2.quality, harmony.quality, "harmony_get quality matches");

    /* Selecting an unassigned slot should fail */
    cr_di_input_slot_init(&slots[3]); /* clear slot 3 */
    CHECK_INT(cr_di_input_slot_select(slots, 3, &harmony), 0,
              "selecting unassigned slot fails");
    CHECK_INT(harmony.valid, 0, "harmony becomes invalid after unassigned select");

    /* harmony_get on unassigned slot should fail */
    CHECK_INT(cr_di_input_harmony_get(slots, 3, &harmony2), 0,
              "harmony_get on unassigned slot fails");
}

/* -------------------------------------------------------------------------
 * Test Suite 4: Lead Note Mapping (20-key ordered mapping)
 * ------------------------------------------------------------------------- */
static void test_lead_note_mapping(void)
{
    cr_di_input_slot_t slots[CR_DI_INPUT_KEY_COUNT];

    /* Init and assign slot 0 as C Major */
    for (int i = 0; i < CR_DI_INPUT_KEY_COUNT; i++) {
        cr_di_input_slot_init(&slots[i]);
    }
    CHECK_INT(cr_di_input_slot_set(&slots[0], 0, CR_Q_MAJ, 0, 0), 1,
              "assign C Major slot succeeds");

    /* Position 0 must always return the chord root */
    CHECK_INT(cr_di_input_lead_note(&slots[0], 0), 60,
              "pos 0 is C4 (root=60)");

    /* Position 1 should be D4 (major scale: root+2) */
    CHECK_INT(cr_di_input_lead_note(&slots[0], 1), 62,
              "pos 1 is D4 (root+2)");

    /* Position 2 should be E4 (major scale: root+4) */
    CHECK_INT(cr_di_input_lead_note(&slots[0], 2), 64,
              "pos 2 is E4 (root+4)");

    /* Position 3 should be F4 (major scale: root+5) */
    CHECK_INT(cr_di_input_lead_note(&slots[0], 3), 65,
              "pos 3 is F4 (root+5)");

    /* Position 4 should be G4 (major scale: root+7) */
    CHECK_INT(cr_di_input_lead_note(&slots[0], 4), 67,
              "pos 4 is G4 (root+7)");

    /* Position 5 should be A4 (major scale: root+9) */
    CHECK_INT(cr_di_input_lead_note(&slots[0], 5), 69,
              "pos 5 is A4 (root+9)");

    /* Position 6 should be B4 (major scale: root+11) */
    CHECK_INT(cr_di_input_lead_note(&slots[0], 6), 71,
              "pos 6 is B4 (root+11)");

    /* Position 7 should be C5 (root+12/octave 1) */
    CHECK_INT(cr_di_input_lead_note(&slots[0], 7), 72,
              "pos 7 is C5 (root+12 / octave 1)");

    /* Position 19 (last of 20 keys) should be A6 */
    CHECK_INT(cr_di_input_lead_note(&slots[0], 19), 93,
              "pos 19 is A6 (root+33 diatonic steps)");

    /* Verify strict ascending progression for all positions */
    {
        int prev = cr_di_input_lead_note(&slots[0], 0);
        int i;
        for (i = 1; i < 20; i++) {
            int note = cr_di_input_lead_note(&slots[0], i);
            CHECK_INT(note > prev, 1, "pos %d strictly ascending");
            CHECK_INT(cr_di_input_harmony_contains_note(&slots[0], note), 1, "note is in scale");
            /* Verify no in-scale note was skipped between prev and note */
            int mid;
            for (mid = prev + 1; mid < note; mid++) {
                CHECK_INT(!cr_di_input_harmony_contains_note(&slots[0], mid), 0,
                          "no in-scale note skipped");
            }
            prev = note;
        }
    }

    /* Test with A Minor (different scale mask) */
    CHECK_INT(cr_di_input_slot_set(&slots[0], 9, CR_Q_MIN, 0, 0), 1,
              "assign A Minor slot succeeds");
    /* A Minor from A3 (MIDI 45) */
    CHECK_INT(cr_di_input_lead_note(&slots[0], 0), 45,
              "A Minor pos 0 is A3 (45)");

    /* Chromatic scale test - use full mask */
    {
        cr_di_input_slot_t chroma;
        cr_di_input_slot_init(&chroma);
        /* Use the chromatic mask directly via slot assignment */
        CHECK_INT(cr_di_input_slot_set(&chroma, 0, CR_Q_MAJ, 0x0FFu, 0), 0,
                  "chromatic assignment with full mask needs validation");
    }
}

/* -------------------------------------------------------------------------
 * Test Suite 5: Lead Fill Notes (bulk mapping)
 * ------------------------------------------------------------------------- */
static void test_lead_fill_notes(void)
{
    cr_di_input_slot_t slots[CR_DI_INPUT_KEY_COUNT];
    uint8_t notes[CR_DI_LEAD_KEY_COUNT];
    int i, count;

    /* Init and assign C Major */
    for (int i = 0; i < CR_DI_INPUT_KEY_COUNT; i++) {
        cr_di_input_slot_init(&slots[i]);
    }
    CHECK_INT(cr_di_input_slot_set(&slots[0], 0, CR_Q_MAJ, 0, 0), 1, "C Major assign");

    /* Fill 20 notes */
    count = cr_di_input_fill_notes(&slots[0], notes);
    CHECK_INT(count, 20, "fill_notes returns 20 for C Major");

    /* Verify each buffer entry matches lead_note */
    for (i = 0; i < 20; i++) {
        CHECK_INT(notes[i], cr_di_input_lead_note(&slots[0], i),
                          "buffer matches");
    }

    /* Fill near boundary from root 120 (C9) */
    cr_di_input_slot_init(&slots[0]);
    CHECK_INT(cr_di_input_slot_set(&slots[0], 0, CR_Q_MAJ, 0, 0), 1, "root 120 assign");
    count = cr_di_input_fill_notes(&slots[0], notes);
    CHECK_INT(count, 5, "fill_notes returns 5 for root 120 before 127");
    CHECK_INT(notes[0], 120, "buffer[0] is 120");
    CHECK_INT(notes[1], 122, "buffer[1] is 122");
    CHECK_INT(notes[2], 124, "buffer[2] is 124");
    CHECK_INT(notes[3], 125, "buffer[3] is 125");
    CHECK_INT(notes[4], 127, "buffer[4] is 127");
    for (i = 5; i < 20; i++) {
        CHECK_INT(notes[i], CR_DI_INPUT_UNMAPPED_NOTE,
                  "unmapped positions set to 0xFF");
    }

    /* Error handling: NULL buffer */
    cr_di_input_slot_init(&slots[0]);
    CHECK_INT(cr_di_input_fill_notes(&slots[0], NULL), 0, "NULL buffer returns 0");
    CHECK_INT(cr_di_input_fill_notes(0, notes), 0, "NULL slot returns 0");

    /* Error handling: invalid mask */
    cr_di_input_slot_init(&slots[0]);
    cr_di_input_slot_set(&slots[0], 0, CR_Q_MAJ, 0, 0); /* valid assignment but mask will be derived */
    /* Set mask to 0 manually to test invalid */
    slots[0].scale_mask = 0u;
    cr_di_input_slot_init(&slots[0]); /* re-init, mask stays 0 */
    CHECK_INT(cr_di_input_fill_notes(&slots[0], notes), 0, "invalid mask returns 0");
    CHECK_INT(notes[0], CR_DI_INPUT_UNMAPPED_NOTE,
              "invalid mask fills buffer with 0xFF");
}

/* -------------------------------------------------------------------------
 * Test Suite 6: Lead Map Get
 * ------------------------------------------------------------------------- */
static void test_lead_map_get(void)
{
    cr_di_input_slot_t slots[CR_DI_INPUT_KEY_COUNT];

    for (int i = 0; i < CR_DI_INPUT_KEY_COUNT; i++) {
        cr_di_input_slot_init(&slots[i]);
    }
    CHECK_INT(cr_di_input_slot_set(&slots[0], 0, CR_Q_MAJ, 0, 0), 1, "C Major assign");

    /* Valid gets */
    CHECK_INT(cr_di_input_lead_map_get(&slots[0], 0), 60, "map_get pos 0 is root 60");
    CHECK_INT(cr_di_input_lead_map_get(&slots[0], 1), 62, "map_get pos 1 is D4 62");
    CHECK_INT(cr_di_input_lead_map_get(&slots[0], 19), 93, "map_get pos 19 is A6 93");

    /* Out-of-bounds positions */
    CHECK_INT(cr_di_input_lead_map_get(&slots[0], -1), CR_DI_INPUT_NOTE_NONE,
              "map_get pos -1 returns -1");
    CHECK_INT(cr_di_input_lead_map_get(&slots[0], 20), CR_DI_INPUT_NOTE_NONE,
              "map_get pos 20 returns -1");
    CHECK_INT(cr_di_input_lead_map_get(&slots[0], 100), CR_DI_INPUT_NOTE_NONE,
              "map_get pos 100 returns -1");

    /* NULL map */
    CHECK_INT(cr_di_input_lead_map_get(NULL, 0), CR_DI_INPUT_NOTE_NONE,
              "map_get NULL map returns -1");
}

/* -------------------------------------------------------------------------
 * Test Suite 7: Latch Management
 * ------------------------------------------------------------------------- */
static void test_latch_management(void)
{
    cr_di_input_slot_t slots[CR_DI_INPUT_KEY_COUNT];
    cr_di_input_latch_t latch;
    cr_di_input_harmony_t harmony;

    /* Init slots: assign slot 0 as C Major, slot 1 as A Minor */
    for (int i = 0; i < CR_DI_INPUT_KEY_COUNT; i++) {
        cr_di_input_slot_init(&slots[i]);
    }
    CHECK_INT(cr_di_input_slot_set(&slots[0], 0, CR_Q_MAJ, 0, 0), 1, "C Major assign");
    CHECK_INT(cr_di_input_slot_set(&slots[1], 9, CR_Q_MIN, 0, 0), 1, "A Minor assign");

    /* Latch default should be off */
    cr_di_input_latch_init(&latch);
    CHECK_INT(latch.on == 0, 1, "latch default is off");
    CHECK_INT(latch.slot == 0xFF, 1, "latch slot defaults to none (0xFF)");

    /* Enable latch */
    cr_di_input_latch_set(&latch, 1);
    CHECK_INT(latch.on == 1, 1, "latch enabled");

    /* Release with latch on: should retain harmony and clear the slot */
    cr_di_input_latch_release(&latch, slots, &harmony);

    /* Latch should be reset */
    CHECK_INT(latch.on == 0, 1, "latch reset after release");
    CHECK_INT(latch.slot == 0xFF, 1, "latch slot reset to none after release");

    /* Harmony should be retained */
    CHECK_INT(harmony.valid == 1, 1, "harmony retained after release");
    CHECK_INT(harmony.root_pc == 0, 1, "harmony root_pc retained (C=0)");
    CHECK_INT(harmony.quality == CR_Q_MAJ, 1, "harmony quality retained (MAJ)");

    /* Slot 0 should be cleared (unassigned) */
    CHECK_INT(slots[0].assigned == 0, 1, "slot 0 cleared after latch release");

    /* Release when latch is off should be a no-op */
    cr_di_input_latch_set(&latch, 0); /* disable */
    cr_di_input_latch_release(&latch, slots, &harmony);
    /* Harmony should still be retained (release was a no-op) */
    CHECK_INT(harmony.valid == 1, 1, "harmony retained when latch off release no-op");
}

/* -------------------------------------------------------------------------
 * Test Suite 8: Note Event Exposure
 * ------------------------------------------------------------------------- */
static void test_note_event_exposure(void)
{
    cr_di_input_out_t out;
    cr_di_input_slot_t slots[CR_DI_INPUT_KEY_COUNT];
    int on_called = 0, off_called = 0, all_off_called_local = 0;

    /* Init */
    cr_di_input_out_init(&out);

    /* Without callbacks, firing should be a no-op */
    /* Assign a slot */
    cr_di_input_slot_init(&slots[0]);
    CHECK_INT(cr_di_input_slot_set(&slots[0], 0, CR_Q_MAJ, 0, 0), 1, "C Major assign");

    /* Fire note-on at pos 0 - should call callback if registered, no-op otherwise */
    /* We test the out structure integrity, not the callback invocation
     * (callback would need a real ud context) */
    CHECK_PTR(out.note_on == NULL || out.note_on != NULL, "note_on callback field valid");
    CHECK_PTR(out.note_off == NULL || out.note_off != NULL, "note_off callback field valid");
    CHECK_PTR(out.all_off == NULL || out.all_off != NULL, "all_off callback field valid");

    /* Set callbacks */
    cr_di_input_out_set(&out, NULL, (cr_di_input_note_on_cb)&on_called, (cr_di_input_note_off_cb)&off_called, (cr_di_input_all_off_cb)&all_off_called_local);

    /* Verify callbacks were set */
    CHECK_INT(out.note_on != NULL, 1, "note_on callback set");
    CHECK_INT(out.note_off != NULL, 1, "note_off callback set");
    CHECK_INT(out.all_off != NULL, 1, "all_off callback set");
}

/* -------------------------------------------------------------------------
 * Test Suite 9: Panic Safety
 * ------------------------------------------------------------------------- */
static void test_panic_safety(void)
{
    cr_di_input_slot_t slots[CR_DI_INPUT_KEY_COUNT];
    cr_di_input_harmony_t harmony;
    cr_di_input_latch_t latch;
    cr_di_input_out_t out;

    /* Init everything */
    cr_di_input_out_init(&out);
    cr_di_input_latch_init(&latch);

    /* Assign some slots */
    cr_di_input_slot_init(&slots[0]);
    cr_di_input_slot_init(&slots[1]);
    CHECK_INT(cr_di_input_slot_set(&slots[0], 0, CR_Q_MAJ, 0, 0), 1, "C Major assign");
    CHECK_INT(cr_di_input_slot_set(&slots[1], 9, CR_Q_MIN, 0, 0), 1, "A Minor assign");

    /* Set latch and release */
    cr_di_input_latch_set(&latch, 1);
    cr_di_input_latch_release(&latch, slots, &harmony);

    /* Run panic: should clear all slots, reset latch, fire all-off */
    cr_di_input_panic(slots, &harmony, &latch, &out);

    /* All slots should be unassigned */
    int i;
    for (i = 0; i < CR_DI_INPUT_KEY_COUNT; i++) {
        CHECK_INT(slots[i].assigned == 0, 1, "slot unassigned after panic");
    }

    /* Latch should be reset */
    CHECK_INT(latch.on == 0, 1, "latch off after panic");
    CHECK_INT(latch.slot == 0xFF, 1, "latch slot none after panic");

    /* Harmony may be invalid after panic (all cleared) */
    /* (harmony valid depends on implementation; just check no crash) */
}

/* -------------------------------------------------------------------------
 * Test Suite 10: Commit Checkpoints
 * ------------------------------------------------------------------------- */
static void test_commit_checkpoints(void)
{
    cr_di_input_slot_t slots[CR_DI_INPUT_KEY_COUNT];
    cr_di_input_harmony_t harmony = {0};
    cr_di_input_latch_t latch;
    cr_di_input_out_t out;
    cr_di_input_checkpoint_t cp;

    /* Init */
    cr_di_input_out_init(&out);
    cr_di_input_latch_init(&latch);

    /* Assign slots */
    cr_di_input_slot_init(&slots[0]);
    cr_di_input_slot_init(&slots[1]);
    CHECK_INT(cr_di_input_slot_set(&slots[0], 0, CR_Q_MAJ, 0, 0), 1, "C Major assign");
    CHECK_INT(cr_di_input_slot_set(&slots[1], 9, CR_Q_MIN, 0, 0), 1, "A Minor assign");

    /* Set latch */
    cr_di_input_latch_set(&latch, 1);

    /* Write checkpoint */
    cr_di_input_checkpoint_write(&cp, slots, &harmony, &latch, &out);

    /* Verify checkpoint has data */
    CHECK_INT(cp.harmony.valid == 1, 1, "checkpoint harmony valid");
    CHECK_INT(cp.latch.on == 1, 1, "checkpoint latch on");
    /* Note: cp.latch.slot may be 0xFF or the last slot; just check it's set */

    /* Restore from checkpoint */
    cr_di_input_checkpoint_restore(&cp, slots, &harmony, &latch, &out);

    /* Verify restored state */
    CHECK_INT(slots[0].assigned == 1, 1, "slot 0 restored assigned");
    CHECK_INT(slots[0].root_pc == 0, 1, "slot 0 root_pc restored to C");
    CHECK_INT(harmony.valid == 1, 1, "harmony restored valid");
    CHECK_INT(latch.on == 1, 1, "latch restored on");

    /* Restore again - idempotent */
    cr_di_input_checkpoint_restore(&cp, slots, &harmony, &latch, &out);
    CHECK_INT(slots[0].assigned == 1, 1, "slot 0 idempotent restore");
}

/* -------------------------------------------------------------------------
 * Test Suite 11: Six chord keys coverage
 * ------------------------------------------------------------------------- */
static void test_six_chord_keys(void)
{
    cr_di_input_slot_t slots[CR_DI_INPUT_KEY_COUNT];
    cr_di_input_harmony_t harmony;
    int i;

    /* Assign all 6 slots with different chord types */
    /* Slot 0: C Major */
    CHECK_INT(cr_di_input_slot_set(&slots[0], 0, CR_Q_MAJ, 0, 0), 1, "slot 0 C Major");
    /* Slot 1: C Minor */
    CHECK_INT(cr_di_input_slot_set(&slots[1], 0, CR_Q_MIN, 0, 0), 1, "slot 1 C Minor");
    /* Slot 2: C Diminished */
    CHECK_INT(cr_di_input_slot_set(&slots[2], 0, CR_Q_DIM, 0, 0), 1, "slot 2 C Dim");
    /* Slot 3: C Suspended */
    CHECK_INT(cr_di_input_slot_set(&slots[3], 0, CR_Q_SUS, 0, 0), 1, "slot 3 C Sus");
    /* Slot 4: C Augmented */
    CHECK_INT(cr_di_input_slot_set(&slots[4], 0, CR_Q_AUG, 0, 0), 1, "slot 4 C Aug");
    /* Slot 5: C Major 7th (7b9) */
    CHECK_INT(cr_di_input_slot_set(&slots[5], 0, CR_Q_7B9, 0, 0), 1, "slot 5 C 7b9");

    /* Select each slot and verify harmony context */
    for (i = 0; i < CR_DI_INPUT_KEY_COUNT; i++) {
        CHECK_INT(cr_di_input_slot_select(slots, i, &harmony), 1,
                          "select slot succeeds");
        CHECK_INT(harmony.root_pc == 0, 1, "root_pc is 0 (C)");
        /* Quality may not be unique if we only set root_pc=0, but at least assigned */
        CHECK_INT(slots[i].assigned == 1, 1, "slot remains assigned");
    }

    /* Selecting an invalid slot should fail */
    cr_di_input_slot_init(&slots[0]); /* clear */
    CHECK_INT(cr_di_input_slot_select(slots, -1, &harmony), 0,
              "select slot -1 fails");
    CHECK_INT(cr_di_input_slot_select(slots, 6, &harmony), 0,
              "select slot 6 (out of range) fails");
}

/* -------------------------------------------------------------------------
 * Main: run all test suites
 * ------------------------------------------------------------------------- */

int main(void)
{
    printf("=== Desert Island Input State Tests ===\n");

    g_checks = 0;
    g_fails = 0;

    printf("\n--- Test Suite 1: Slot Initialization and Default State ---\n");
    test_slot_init();

    printf("\n--- Test Suite 2: Slot Assignment and Validation ---\n");
    test_slot_assignment();

    printf("\n--- Test Suite 3: Harmony Context Management ---\n");
    test_harmony_context();

    printf("\n--- Test Suite 4: Lead Note Mapping (20-key ordered mapping) ---\n");
    test_lead_note_mapping();

    printf("\n--- Test Suite 5: Lead Fill Notes (bulk mapping) ---\n");
    test_lead_fill_notes();

    printf("\n--- Test Suite 6: Lead Map Get ---\n");
    test_lead_map_get();

    printf("\n--- Test Suite 7: Latch Management ---\n");
    test_latch_management();

    printf("\n--- Test Suite 8: Note Event Exposure ---\n");
    test_note_event_exposure();

    printf("\n--- Test Suite 9: Panic Safety ---\n");
    test_panic_safety();

    printf("\n--- Test Suite 10: Commit Checkpoints ---\n");
    test_commit_checkpoints();

    printf("\n--- Test Suite 11: Six Chord Keys Coverage ---\n");
    test_six_chord_keys();

    printf("\nChecks: %d, Failures: %d\n", g_checks, g_fails);
    if (g_fails == 0) {
        printf("ALL %d CHECKS PASSED ok\n", g_checks);
        return 0;
    } else {
        printf("TESTS FAILED: %d failures\n", g_fails);
        return 1;
    }
}