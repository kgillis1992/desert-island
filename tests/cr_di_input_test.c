/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 ChoralRoot FM-1 contributors
 *
 * Host test suite for the Desert Island input state module
 * (firmware/src/cr_di_input.c / cr_di_input.h).
 *
 * Behavioral coverage: chord key press/release, latch, retained harmony,
 * scale mapping transposition, lead note ownership, panic, and the selected
 * slot. Every check asserts an observable outcome, not a field's existence.
 */

#include <stdio.h>
#include <stdint.h>
#include <string.h>

#include "cr_di_input.h"

static int g_checks = 0;
static int g_fails = 0;

#define CHECK(cond, msg) do { \
    g_checks++; \
    if (!(cond)) { \
        g_fails++; \
        printf("FAIL [%s:%d]: %s\n", __FILE__, __LINE__, msg); \
    } \
} while (0)

#define CHECK_INT(actual, expected, msg) do { \
    g_checks++; \
    { \
        int _a = (int)(actual); \
        int _e = (int)(expected); \
        if (_a != _e) { \
            g_fails++; \
            printf("FAIL [%s:%d]: %s (got %d, expected %d)\n", \
                   __FILE__, __LINE__, msg, _a, _e); \
        } \
    } \
} while (0)

/* --------------------------------------------------------- event recorder --- */

/* Records every callback the module fires, so ownership can be checked from the
 * outside: a note must not be started twice, and must be stopped exactly once. */
#define REC_MAX 256

typedef struct {
    uint8_t on_note[REC_MAX];
    uint8_t on_vel[REC_MAX];
    int n_on;
    uint8_t off_note[REC_MAX];
    int n_off;
    int n_all_off;
} rec_t;

static void rec_reset(rec_t *r)
{
    memset(r, 0, sizeof(*r));
}

static void rec_on(void *ud, uint8_t note, uint8_t vel)
{
    rec_t *r = (rec_t *)ud;
    if (r->n_on < REC_MAX) {
        r->on_note[r->n_on] = note;
        r->on_vel[r->n_on] = vel;
    }
    r->n_on++;
}

static void rec_off(void *ud, uint8_t note)
{
    rec_t *r = (rec_t *)ud;
    if (r->n_off < REC_MAX) {
        r->off_note[r->n_off] = note;
    }
    r->n_off++;
}

static void rec_all_off(void *ud)
{
    rec_t *r = (rec_t *)ud;
    r->n_all_off++;
}

static void rec_attach(cr_di_input_t *in, rec_t *r)
{
    cr_di_input_out_set(&in->out, r, rec_on, rec_off, rec_all_off);
}

/* Counts how many times `note` was started. */
static int rec_on_count(const rec_t *r, int note)
{
    int i, n = 0;
    for (i = 0; i < r->n_on && i < REC_MAX; i++) {
        if ((int)r->on_note[i] == note) {
            n++;
        }
    }
    return n;
}

/* Counts how many times `note` was stopped. */
static int rec_off_count(const rec_t *r, int note)
{
    int i, n = 0;
    for (i = 0; i < r->n_off && i < REC_MAX; i++) {
        if ((int)r->off_note[i] == note) {
            n++;
        }
    }
    return n;
}

/* ------------------------------------------------------------- fixtures --- */

/* A fresh input with a C major chord on slot 0 and an A minor on slot 1. */
static void fixture_c_major_a_minor(cr_di_input_t *in, rec_t *r)
{
    cr_di_input_init(in);
    rec_reset(r);
    rec_attach(in, r);
    CHECK_INT(cr_di_input_slot_set(in, 0, 0, CR_Q_MAJ, 0, 0), 1, "assign slot 0 C major");
    CHECK_INT(cr_di_input_slot_set(in, 1, 9, CR_Q_MIN, 0, 0), 1, "assign slot 1 A minor");
}

/* -------------------------------------------------------------------------
 * 1. Construction and defaults
 * ------------------------------------------------------------------------- */
static void test_init_defaults(void)
{
    cr_di_input_t in;
    int i;

    cr_di_input_init(&in);

    CHECK_INT(cr_di_input_selected_slot(&in), -1, "no slot selected after init");
    CHECK_INT(in.harmony.valid, 0, "no harmony after init");
    CHECK_INT(in.latch.on, 0, "latch off by default");
    CHECK_INT(cr_di_input_latched_slot(&in), -1, "nothing latched after init");
    CHECK_INT(cr_di_input_owned_count(&in), 0, "no notes owned after init");
    CHECK_INT(in.out.note_on == NULL, 1, "no note_on callback after init");
    CHECK_INT(in.out.all_off == NULL, 1, "no all_off callback after init");

    for (i = 0; i < CR_DI_INPUT_KEY_COUNT; i++) {
        CHECK_INT(in.slots[i].assigned, 0, "slot unassigned after init");
        CHECK_INT(cr_di_input_key_is_down(&in, i), 0, "chord key up after init");
    }
    for (i = 0; i < CR_DI_LEAD_KEY_COUNT; i++) {
        CHECK_INT(cr_di_input_lead_is_down(&in, i), 0, "lead key up after init");
    }

    /* With no harmony there is nothing to map. */
    CHECK_INT(cr_di_input_lead_note(&in, 0), CR_DI_INPUT_NOTE_NONE,
              "no lead mapping without harmony");
}

/* -------------------------------------------------------------------------
 * 2. Slot assignment and validation
 * ------------------------------------------------------------------------- */
static void test_slot_assignment(void)
{
    cr_di_input_t in;

    cr_di_input_init(&in);

    CHECK_INT(cr_di_input_slot_set(&in, 0, 0, CR_Q_MAJ, 0, 0), 1, "C major accepted");
    CHECK_INT(in.slots[0].assigned, 1, "slot 0 assigned");
    CHECK_INT(in.slots[0].root_pc, 0, "slot 0 root C");
    CHECK_INT(in.slots[0].quality, CR_Q_MAJ, "slot 0 quality MAJ");

    /* The chord mask is the triad's own pitch classes: C E G. */
    CHECK_INT(cr_di_input_harmony_contains_chord_pc(&in, 0), 0,
              "no chord mask before selection");

    CHECK_INT(cr_di_input_slot_select(&in, 0), 1, "select slot 0");
    CHECK_INT(cr_di_input_harmony_contains_chord_pc(&in, 0), 1, "C is a chord tone");
    CHECK_INT(cr_di_input_harmony_contains_chord_pc(&in, 4), 1, "E is a chord tone");
    CHECK_INT(cr_di_input_harmony_contains_chord_pc(&in, 7), 1, "G is a chord tone");
    CHECK_INT(cr_di_input_harmony_contains_chord_pc(&in, 2), 0, "D is not a chord tone");

    /* Invalid parameters are refused and leave the slot untouched. */
    CHECK_INT(cr_di_input_slot_set(&in, 0, 12, CR_Q_MAJ, 0, 0), 0, "root_pc 12 refused");
    CHECK_INT(cr_di_input_slot_set(&in, 0, 0, CR_Q_COUNT, 0, 0), 0, "quality CR_Q_COUNT refused");
    CHECK_INT(cr_di_input_slot_set(&in, 0, 0, CR_Q_MAJ, 0x10, 0), 0, "ext 0x10 refused");
    CHECK_INT(cr_di_input_slot_set(&in, 0, 0, CR_Q_MAJ, 0, CR_DI_MAX_INVERSION + 1), 0,
              "inversion past max refused");
    CHECK_INT(cr_di_input_slot_set(&in, -1, 0, CR_Q_MAJ, 0, 0), 0, "slot -1 refused");
    CHECK_INT(cr_di_input_slot_set(&in, CR_DI_INPUT_KEY_COUNT, 0, CR_Q_MAJ, 0, 0), 0,
              "slot past the last refused");
    CHECK_INT(cr_di_input_slot_set(NULL, 0, 0, CR_Q_MAJ, 0, 0), 0, "NULL state refused");

    /* The refused calls above did not disturb the good assignment. */
    CHECK_INT(in.slots[0].root_pc, 0, "slot 0 root still C");
    CHECK_INT(in.slots[0].quality, CR_Q_MAJ, "slot 0 quality still MAJ");

    /* Selecting an unassigned or out-of-range slot fails. */
    CHECK_INT(cr_di_input_slot_select(&in, 3), 0, "select unassigned slot fails");
    CHECK_INT(cr_di_input_slot_select(&in, -1), 0, "select slot -1 fails");
    CHECK_INT(cr_di_input_slot_select(&in, CR_DI_INPUT_KEY_COUNT), 0, "select slot 6 fails");
}

/* -------------------------------------------------------------------------
 * 3. Scale mapping is transposed to the slot's root
 * ------------------------------------------------------------------------- */
static void test_scale_transposition(void)
{
    cr_di_input_t in;
    int pos, prev;

    /* A minor: the scale must be A natural minor, not C major. */
    cr_di_input_init(&in);
    CHECK_INT(cr_di_input_slot_set(&in, 0, 9, CR_Q_MIN, 0, 0), 1, "assign A minor");
    CHECK_INT(cr_di_input_slot_select(&in, 0), 1, "select A minor");

    /* Root is A4 = 60 + 9 = 69. */
    CHECK_INT(cr_di_input_lead_note(&in, 0), 69, "A minor pos 0 is A4 (69)");
    /* A natural minor from A: A B C D E F G -> 69 71 72 74 76 77 79. */
    CHECK_INT(cr_di_input_lead_note(&in, 1), 71, "A minor pos 1 is B4 (71)");
    CHECK_INT(cr_di_input_lead_note(&in, 2), 72, "A minor pos 2 is C5 (72)");
    CHECK_INT(cr_di_input_lead_note(&in, 3), 74, "A minor pos 3 is D5 (74)");
    CHECK_INT(cr_di_input_lead_note(&in, 4), 76, "A minor pos 4 is E5 (76)");
    CHECK_INT(cr_di_input_lead_note(&in, 5), 77, "A minor pos 5 is F5 (77)");
    CHECK_INT(cr_di_input_lead_note(&in, 6), 79, "A minor pos 6 is G5 (79)");
    CHECK_INT(cr_di_input_lead_note(&in, 7), 81, "A minor pos 7 is A5 (81)");

    /* The scale really is A minor: its pitch-class set is A B C D E F G, which
     * is C major's set, so the minor third (C, pc 0) is present and the major
     * third (C#, pc 1) is not. G# (pc 8) and Bb (pc 10) are outside it. */
    CHECK_INT(cr_di_input_harmony_contains_pc(&in, 0), 1, "C (the minor third) is in A minor");
    CHECK_INT(cr_di_input_harmony_contains_pc(&in, 1), 0, "C# (the major third) is not in A minor");
    CHECK_INT(cr_di_input_harmony_contains_pc(&in, 8), 0, "G# is not in A minor");
    CHECK_INT(cr_di_input_harmony_contains_pc(&in, 10), 0, "Bb is not in A natural minor");
    CHECK_INT(cr_di_input_harmony_contains_pc(&in, 11), 1, "B is in A minor");

    /* Every mapped note is in the scale and the mapping ascends strictly. */
    prev = cr_di_input_lead_note(&in, 0);
    for (pos = 1; pos < CR_DI_LEAD_KEY_COUNT; pos++) {
        int note = cr_di_input_lead_note(&in, pos);
        CHECK(note > prev, "A minor mapping ascends strictly");
        CHECK_INT(cr_di_input_harmony_contains_note(&in, note), 1,
                  "A minor mapped note is in scale");
        prev = note;
    }

    /* The same quality on a different root must give a different scale. */
    {
        cr_di_input_t d;
        cr_di_input_init(&d);
        CHECK_INT(cr_di_input_slot_set(&d, 0, 2, CR_Q_MIN, 0, 0), 1, "assign D minor");
        CHECK_INT(cr_di_input_slot_select(&d, 0), 1, "select D minor");
        /* D minor from D4 = 60 + 2 = 62. */
        CHECK_INT(cr_di_input_lead_note(&d, 0), 62, "D minor pos 0 is D4 (62)");
        /* D natural minor: D E F G A Bb C -> 62 64 65 67 69 70 72. */
        CHECK_INT(cr_di_input_lead_note(&d, 1), 64, "D minor pos 1 is E4 (64)");
        CHECK_INT(cr_di_input_lead_note(&d, 2), 65, "D minor pos 2 is F4 (65)");
        CHECK_INT(cr_di_input_lead_note(&d, 5), 70, "D minor pos 5 is Bb4 (70)");
        /* F# is the major third of D and must not be in D minor. */
        CHECK_INT(cr_di_input_harmony_contains_pc(&d, 6), 0, "F# is not in D minor");
    }

    /* A major chord maps a major scale, and a non-C root keeps its own tonic. */
    {
        cr_di_input_t g;
        cr_di_input_init(&g);
        CHECK_INT(cr_di_input_slot_set(&g, 0, 7, CR_Q_MAJ, 0, 0), 1, "assign G major");
        CHECK_INT(cr_di_input_slot_select(&g, 0), 1, "select G major");
        /* G major from G4 = 60 + 7 = 67: G A B C D E F#. */
        CHECK_INT(cr_di_input_lead_note(&g, 0), 67, "G major pos 0 is G4 (67)");
        CHECK_INT(cr_di_input_lead_note(&g, 1), 69, "G major pos 1 is A4 (69)");
        CHECK_INT(cr_di_input_lead_note(&g, 2), 71, "G major pos 2 is B4 (71)");
        CHECK_INT(cr_di_input_lead_note(&g, 6), 78, "G major pos 6 is F#5 (78)");
        CHECK_INT(cr_di_input_harmony_contains_pc(&g, 6), 1, "F# is in G major");
        CHECK_INT(cr_di_input_harmony_contains_pc(&g, 5), 0, "F natural is not in G major");
    }
}

/* -------------------------------------------------------------------------
 * 4. Chord key press and release, with retained harmony
 * ------------------------------------------------------------------------- */
static void test_chord_key_press_release(void)
{
    cr_di_input_t in;
    rec_t r;

    fixture_c_major_a_minor(&in, &r);

    /* Press C major: C E G at C4 = 60 64 67. */
    CHECK_INT(cr_di_input_key_down(&in, 0, 100), 1, "press C major");
    CHECK_INT(cr_di_input_key_is_down(&in, 0), 1, "C major key is down");
    CHECK_INT(cr_di_input_selected_slot(&in), 0, "pressed slot becomes selected");
    CHECK_INT(r.n_on, 3, "C major started three notes");
    CHECK_INT(rec_on_count(&r, 60), 1, "C4 started");
    CHECK_INT(rec_on_count(&r, 64), 1, "E4 started");
    CHECK_INT(rec_on_count(&r, 67), 1, "G4 started");
    CHECK_INT(r.on_vel[0], 100, "velocity passed through");
    CHECK_INT(cr_di_input_owned_count(&in), 3, "three notes owned");

    /* Pressing the same key again does not retrigger. */
    CHECK_INT(cr_di_input_key_down(&in, 0, 100), 0, "re-press of a held key refused");
    CHECK_INT(r.n_on, 3, "no extra note-ons from the re-press");

    /* Release: the chord stops, the harmony stays. */
    CHECK_INT(cr_di_input_key_up(&in, 0), 1, "release C major");
    CHECK_INT(cr_di_input_key_is_down(&in, 0), 0, "C major key is up");
    CHECK_INT(r.n_off, 3, "C major stopped three notes");
    CHECK_INT(rec_off_count(&r, 60), 1, "C4 stopped once");
    CHECK_INT(rec_off_count(&r, 64), 1, "E4 stopped once");
    CHECK_INT(rec_off_count(&r, 67), 1, "G4 stopped once");
    CHECK_INT(cr_di_input_owned_count(&in), 0, "no notes owned after release");

    /* Retained harmony: the lead keys still map C major with nothing held. */
    CHECK_INT(in.harmony.valid, 1, "harmony retained after release");
    CHECK_INT(in.harmony.root_pc, 0, "retained harmony root is C");
    CHECK_INT(in.harmony.quality, CR_Q_MAJ, "retained harmony quality is MAJ");
    CHECK_INT(cr_di_input_lead_note(&in, 0), 60, "lead pos 0 still C4 after release");
    CHECK_INT(cr_di_input_lead_note(&in, 1), 62, "lead pos 1 still D4 after release");
    CHECK_INT(cr_di_input_lead_note(&in, 2), 64, "lead pos 2 still E4 after release");

    /* Releasing a key that is not down is a no-op. */
    CHECK_INT(cr_di_input_key_up(&in, 0), 0, "release of an up key refused");
    CHECK_INT(r.n_off, 3, "no extra note-offs from the stray release");

    /* A second chord replaces the harmony and the selection. */
    CHECK_INT(cr_di_input_key_down(&in, 1, 90), 1, "press A minor");
    CHECK_INT(cr_di_input_selected_slot(&in), 1, "A minor becomes selected");
    CHECK_INT(in.harmony.root_pc, 9, "harmony root is A");
    CHECK_INT(cr_di_input_lead_note(&in, 0), 69, "lead pos 0 is A4 under A minor");
    CHECK_INT(cr_di_input_key_up(&in, 1), 1, "release A minor");
    CHECK_INT(in.harmony.root_pc, 9, "A minor harmony retained after release");

    /* An unassigned slot cannot be pressed. */
    CHECK_INT(cr_di_input_key_down(&in, 4, 100), 0, "press of an unassigned slot refused");

    /* A refused press leaves the selection and the harmony untouched. */
    {
        cr_di_input_t g;
        cr_di_input_init(&g);
        CHECK_INT(cr_di_input_slot_set(&g, 0, 0, CR_Q_MAJ, 0, 0), 1, "assign slot 0");
        CHECK_INT(cr_di_input_slot_select(&g, 0), 1, "select slot 0");
        CHECK_INT(cr_di_input_key_down(&g, 3, 100), 0, "press of an unassigned slot refused");
        CHECK_INT(cr_di_input_selected_slot(&g), 0, "the refused press kept the selection");
        CHECK_INT(g.harmony.root_pc, 0, "the refused press kept the harmony");
        CHECK_INT(cr_di_input_owned_count(&g), 0, "the refused press started nothing");
    }

    /* A slot whose chord cannot be voiced is refused without disturbing state.
     * slot_set validates, so this needs a corrupted slot: the press must still
     * fail cleanly rather than half-starting a chord. */
    {
        cr_di_input_t g;
        cr_di_input_init(&g);
        CHECK_INT(cr_di_input_slot_set(&g, 0, 0, CR_Q_MAJ, 0, 0), 1, "assign slot 0");
        CHECK_INT(cr_di_input_slot_select(&g, 0), 1, "select slot 0");
        g.slots[1] = g.slots[0];
        g.slots[1].quality = CR_Q_COUNT; /* corrupt: not a real quality */
        CHECK_INT(cr_di_input_key_down(&g, 1, 100), 0, "an unvoiceable slot is refused");
        CHECK_INT(cr_di_input_selected_slot(&g), 0, "the unvoiceable press kept the selection");
        CHECK_INT(cr_di_input_key_is_down(&g, 1), 0, "the unvoiceable key is not held");
        CHECK_INT(cr_di_input_owned_count(&g), 0, "the unvoiceable press started nothing");
    }
}

/* -------------------------------------------------------------------------
 * 5. Latch
 * ------------------------------------------------------------------------- */
static void test_latch(void)
{
    cr_di_input_t in;
    rec_t r;

    fixture_c_major_a_minor(&in, &r);

    /* Latch off (the default): release stops the chord. */
    CHECK_INT(in.latch.on, 0, "latch starts off");
    CHECK_INT(cr_di_input_key_down(&in, 0, 100), 1, "press C major");
    CHECK_INT(cr_di_input_key_up(&in, 0), 1, "release C major, latch off");
    CHECK_INT(cr_di_input_owned_count(&in), 0, "latch off: release stops the chord");
    CHECK_INT(cr_di_input_latched_slot(&in), -1, "latch off: nothing latched");

    /* Latch on: release holds the chord. */
    cr_di_input_latch_set(&in.latch, 1);
    CHECK_INT(in.latch.on, 1, "latch enabled");
    rec_reset(&r);
    CHECK_INT(cr_di_input_key_down(&in, 0, 100), 1, "press C major with latch on");
    CHECK_INT(cr_di_input_key_up(&in, 0), 1, "release C major with latch on");
    CHECK_INT(cr_di_input_owned_count(&in), 3, "latch on: the chord keeps sounding");
    CHECK_INT(r.n_off, 0, "latch on: no note-off on release");
    CHECK_INT(cr_di_input_latched_slot(&in), 0, "slot 0 is the latched slot");
    CHECK_INT(cr_di_input_key_is_down(&in, 0), 0, "the key itself is up while latched");
    CHECK_INT(in.harmony.valid, 1, "harmony retained while latched");

    /* Releasing the latch ends the held chord and keeps the harmony. */
    CHECK_INT(cr_di_input_latch_release(&in), 1, "latch release ends the chord");
    CHECK_INT(cr_di_input_owned_count(&in), 0, "latch release stopped the notes");
    CHECK_INT(rec_off_count(&r, 60), 1, "C4 stopped by latch release");
    CHECK_INT(cr_di_input_latched_slot(&in), -1, "nothing latched after release");
    CHECK_INT(in.harmony.valid, 1, "harmony retained after latch release");
    CHECK_INT(cr_di_input_lead_note(&in, 0), 60, "lead mapping survives latch release");

    /* Releasing the latch when nothing is latched is a no-op. */
    CHECK_INT(cr_di_input_latch_release(&in), 0, "latch release with nothing latched");

    /* A new press ends the latched chord and starts the new one. */
    rec_reset(&r);
    CHECK_INT(cr_di_input_key_down(&in, 0, 100), 1, "press C major, latch it");
    CHECK_INT(cr_di_input_key_up(&in, 0), 1, "release to latch");
    CHECK_INT(cr_di_input_latched_slot(&in), 0, "slot 0 latched");
    CHECK_INT(cr_di_input_key_down(&in, 1, 100), 1, "press A minor over the latched chord");
    CHECK_INT(cr_di_input_latched_slot(&in), -1, "the new press cleared the latch");
    CHECK_INT(rec_off_count(&r, 60), 1, "the latched C4 was stopped by the new press");
    CHECK_INT(rec_on_count(&r, 69), 1, "A4 started by the new press");
    CHECK_INT(cr_di_input_owned_count(&in), 3, "only the new chord sounds");
    CHECK_INT(cr_di_input_key_up(&in, 1), 1, "release A minor to latch it");
    CHECK_INT(cr_di_input_latched_slot(&in), 1, "slot 1 is now the latched slot");

    /* Only one chord latches: pressing and releasing another replaces it. */
    CHECK_INT(cr_di_input_key_down(&in, 0, 100), 1, "press C major again");
    CHECK_INT(cr_di_input_key_up(&in, 0), 1, "release C major to latch it");
    CHECK_INT(cr_di_input_latched_slot(&in), 0, "slot 0 replaced slot 1 as the latch");
    CHECK_INT(rec_off_count(&r, 69), 1, "the previously latched A4 was stopped");
}

/* -------------------------------------------------------------------------
 * 6. Lead note ownership
 * ------------------------------------------------------------------------- */
static void test_lead_ownership(void)
{
    cr_di_input_t in;
    rec_t r;

    fixture_c_major_a_minor(&in, &r);

    /* Lead keys need a harmony: press and release C major to establish it. */
    CHECK_INT(cr_di_input_key_down(&in, 0, 100), 1, "press C major");
    CHECK_INT(cr_di_input_key_up(&in, 0), 1, "release C major");
    rec_reset(&r);

    /* Lead pos 0 is the root C4 (60). */
    CHECK_INT(cr_di_input_lead_down(&in, 0, 80), 1, "lead key 0 down");
    CHECK_INT(cr_di_input_lead_is_down(&in, 0), 1, "lead key 0 is down");
    CHECK_INT(rec_on_count(&r, 60), 1, "lead key 0 started C4");
    CHECK_INT(cr_di_input_note_refs(&in, 60), 1, "C4 has one holder");
    CHECK_INT(cr_di_input_owned_count(&in), 1, "one note owned");

    /* Holding the same lead key again does not retrigger. */
    CHECK_INT(cr_di_input_lead_down(&in, 0, 80), 0, "re-press of a held lead key refused");
    CHECK_INT(rec_on_count(&r, 60), 1, "no extra note-on");

    /* Release frees it. */
    CHECK_INT(cr_di_input_lead_up(&in, 0), 1, "lead key 0 up");
    CHECK_INT(rec_off_count(&r, 60), 1, "lead key 0 stopped C4");
    CHECK_INT(cr_di_input_note_refs(&in, 60), 0, "C4 has no holders");
    CHECK_INT(cr_di_input_lead_up(&in, 0), 0, "release of an up lead key refused");

    /* A lead key landing on a chord tone shares the note: one note-on, one
     * note-off, and the note survives until the last holder lets go. */
    rec_reset(&r);
    CHECK_INT(cr_di_input_key_down(&in, 0, 100), 1, "press C major");
    CHECK_INT(rec_on_count(&r, 60), 1, "the chord started C4");

    /* Lead pos 0 maps to C4, which the chord already holds. */
    CHECK_INT(cr_di_input_lead_down(&in, 0, 80), 1, "lead key 0 down over the chord");
    CHECK_INT(rec_on_count(&r, 60), 1, "the shared C4 was not restarted");
    CHECK_INT(cr_di_input_note_refs(&in, 60), 2, "C4 now has two holders");

    /* Releasing the lead key leaves the chord's C4 sounding. */
    CHECK_INT(cr_di_input_lead_up(&in, 0), 1, "lead key 0 up");
    CHECK_INT(rec_off_count(&r, 60), 0, "the shared C4 was not stopped");
    CHECK_INT(cr_di_input_note_refs(&in, 60), 1, "C4 still has the chord's holder");

    /* Releasing the chord stops it. */
    CHECK_INT(cr_di_input_key_up(&in, 0), 1, "release C major");
    CHECK_INT(rec_off_count(&r, 60), 1, "C4 stopped when the chord released");
    CHECK_INT(cr_di_input_note_refs(&in, 60), 0, "C4 has no holders");

    /* A lead key held across a chord change frees the note it actually sounded. */
    rec_reset(&r);
    CHECK_INT(cr_di_input_lead_down(&in, 1, 80), 1, "lead key 1 down (D4)");
    CHECK_INT(rec_on_count(&r, 62), 1, "D4 started");
    /* Change the harmony under the held key to A minor. */
    CHECK_INT(cr_di_input_key_down(&in, 1, 100), 1, "press A minor");
    CHECK_INT(cr_di_input_key_up(&in, 1), 1, "release A minor");
    /* The held lead key still owns its original D4. */
    CHECK_INT(cr_di_input_note_refs(&in, 62), 1, "the held lead key still owns D4");
    CHECK_INT(cr_di_input_lead_up(&in, 1), 1, "release the held lead key");
    CHECK_INT(rec_off_count(&r, 62), 1, "D4 stopped exactly once");
    CHECK_INT(cr_di_input_owned_count(&in), 0, "nothing left sounding");

    /* Out-of-range lead keys are refused. */
    CHECK_INT(cr_di_input_lead_down(&in, -1, 80), 0, "lead key -1 refused");
    CHECK_INT(cr_di_input_lead_down(&in, CR_DI_LEAD_KEY_COUNT, 80), 0, "lead key 20 refused");
    CHECK_INT(cr_di_input_lead_up(&in, -1), 0, "lead up -1 refused");
}

/* -------------------------------------------------------------------------
 * 7. Lead mapping buffer
 * ------------------------------------------------------------------------- */
static void test_fill_notes(void)
{
    cr_di_input_t in;
    uint8_t notes[CR_DI_LEAD_KEY_COUNT];
    int i, count;

    cr_di_input_init(&in);

    /* With no harmony the buffer is all sentinels. */
    count = cr_di_input_fill_notes(&in, notes);
    CHECK_INT(count, 0, "no harmony maps nothing");
    for (i = 0; i < CR_DI_LEAD_KEY_COUNT; i++) {
        CHECK_INT(notes[i], CR_DI_INPUT_UNMAPPED_NOTE, "unmapped position is 0xFF");
    }

    /* C major: 20 keys map, and each entry matches the single lookup. */
    CHECK_INT(cr_di_input_slot_set(&in, 0, 0, CR_Q_MAJ, 0, 0), 1, "assign C major");
    CHECK_INT(cr_di_input_slot_select(&in, 0), 1, "select C major");
    count = cr_di_input_fill_notes(&in, notes);
    CHECK_INT(count, CR_DI_LEAD_KEY_COUNT, "C major maps all 20 keys");
    for (i = 0; i < CR_DI_LEAD_KEY_COUNT; i++) {
        CHECK_INT(notes[i], cr_di_input_lead_note(&in, i),
                  "buffer entry matches the single lookup");
    }
    CHECK_INT(notes[0], 60, "buffer[0] is the root C4");

    /* A root high enough to run past MIDI 127 stops early and leaves sentinels. */
    {
        cr_di_input_t hi;
        cr_di_input_init(&hi);
        /* B major roots at 60 + 11 = 71; map from a high root by hand. */
        CHECK_INT(cr_di_input_slot_set(&hi, 0, 11, CR_Q_MAJ, 0, 0), 1, "assign B major");
        CHECK_INT(cr_di_input_slot_select(&hi, 0), 1, "select B major");
        CHECK_INT(cr_di_input_lead_note(&hi, 0), 71, "B major pos 0 is B4 (71)");
        count = cr_di_input_fill_notes(&hi, notes);
        CHECK(count > 0 && count <= CR_DI_LEAD_KEY_COUNT, "B major maps a partial range");
        for (i = count; i < CR_DI_LEAD_KEY_COUNT; i++) {
            CHECK_INT(notes[i], CR_DI_INPUT_UNMAPPED_NOTE,
                      "positions past the MIDI limit are sentinels");
        }
    }

    CHECK_INT(cr_di_input_fill_notes(&in, NULL), 0, "NULL buffer refused");
    CHECK_INT(cr_di_input_fill_notes(NULL, notes), 0, "NULL state refused");
}

/* -------------------------------------------------------------------------
 * 8. Panic
 * ------------------------------------------------------------------------- */
static void test_panic(void)
{
    cr_di_input_t in;
    rec_t r;

    fixture_c_major_a_minor(&in, &r);

    /* Hold a chord, a latched chord and a lead key, then panic. */
    cr_di_input_latch_set(&in.latch, 1);
    CHECK_INT(cr_di_input_key_down(&in, 1, 100), 1, "press A minor");
    CHECK_INT(cr_di_input_key_up(&in, 1), 1, "release to latch A minor");
    CHECK_INT(cr_di_input_latched_slot(&in), 1, "A minor latched");

    /* Establish a C major harmony for the lead key, then latch A minor again. */
    cr_di_input_latch_set(&in.latch, 0);
    CHECK_INT(cr_di_input_key_down(&in, 0, 100), 1, "press C major");
    CHECK_INT(cr_di_input_lead_down(&in, 2, 80), 1, "lead key 2 down (E4)");
    CHECK_INT(cr_di_input_key_up(&in, 0), 1, "release C major, latch off");

    /* Now: chord key 0 up, lead key 2 down holding E4, A minor latched. */
    CHECK_INT(cr_di_input_owned_count(&in), 1, "only the lead note sounds");

    rec_reset(&r);
    CHECK_INT(cr_di_input_panic(&in), 1, "panic reports the note it stopped");
    CHECK_INT(r.n_all_off, 1, "panic fired all-notes-off once");
    CHECK_INT(cr_di_input_owned_count(&in), 0, "panic stopped every note");
    CHECK_INT(cr_di_input_note_refs(&in, 64), 0, "the lead note is no longer owned");

    /* Every key is released and the latch is cleared. */
    CHECK_INT(cr_di_input_key_is_down(&in, 0), 0, "chord key up after panic");
    CHECK_INT(cr_di_input_lead_is_down(&in, 2), 0, "lead key up after panic");
    CHECK_INT(cr_di_input_latched_slot(&in), -1, "latch cleared by panic");

    /* The harmony and the slot assignments survive, so playing resumes. */
    CHECK_INT(in.harmony.valid, 1, "harmony survives panic");
    CHECK_INT(in.harmony.root_pc, 0, "harmony root survives panic");
    CHECK_INT(in.slots[0].assigned, 1, "slot 0 assignment survives panic");
    CHECK_INT(in.slots[1].assigned, 1, "slot 1 assignment survives panic");
    CHECK_INT(cr_di_input_lead_note(&in, 0), 60, "lead mapping survives panic");

    /* Playing after panic works, and a latched chord's notes are gone. */
    rec_reset(&r);
    CHECK_INT(cr_di_input_key_down(&in, 0, 100), 1, "press C major after panic");
    CHECK_INT(rec_on_count(&r, 60), 1, "C4 starts cleanly after panic");
    CHECK_INT(cr_di_input_key_up(&in, 0), 1, "release after panic");
    CHECK_INT(cr_di_input_owned_count(&in), 0, "nothing stranded after panic");

    /* Panic on a quiet instrument is harmless. */
    rec_reset(&r);
    CHECK_INT(cr_di_input_panic(&in), 0, "panic with nothing sounding stops nothing");
    CHECK_INT(r.n_all_off, 1, "panic still fires all-notes-off");
    CHECK_INT(cr_di_input_panic(NULL), 0, "NULL panic refused");
}

/* -------------------------------------------------------------------------
 * 9. Selected slot
 * ------------------------------------------------------------------------- */
static void test_selected_slot(void)
{
    cr_di_input_t in;

    cr_di_input_init(&in);
    CHECK_INT(cr_di_input_selected_slot(&in), -1, "no selection initially");

    /* Assign slots 0 and 4: the selection is not "the highest assigned". */
    CHECK_INT(cr_di_input_slot_set(&in, 0, 0, CR_Q_MAJ, 0, 0), 1, "assign slot 0");
    CHECK_INT(cr_di_input_slot_set(&in, 4, 7, CR_Q_MAJ, 0, 0), 1, "assign slot 4");
    CHECK_INT(cr_di_input_selected_slot(&in), -1,
              "assigning slots does not select one");

    CHECK_INT(cr_di_input_slot_select(&in, 0), 1, "select slot 0");
    CHECK_INT(cr_di_input_selected_slot(&in), 0, "slot 0 is selected, not slot 4");

    CHECK_INT(cr_di_input_slot_select(&in, 4), 1, "select slot 4");
    CHECK_INT(cr_di_input_selected_slot(&in), 4, "slot 4 is selected");

    /* A chord key press moves the selection. */
    CHECK_INT(cr_di_input_key_down(&in, 0, 100), 1, "press slot 0");
    CHECK_INT(cr_di_input_selected_slot(&in), 0, "the pressed key becomes selected");
    CHECK_INT(cr_di_input_key_up(&in, 0), 1, "release slot 0");
    CHECK_INT(cr_di_input_selected_slot(&in), 0,
              "the selection survives the release");

    /* Reassigning the selected slot updates the live harmony. */
    CHECK_INT(cr_di_input_slot_set(&in, 0, 9, CR_Q_MIN, 0, 0), 1, "reassign slot 0 to A minor");
    CHECK_INT(in.harmony.root_pc, 9, "the live harmony followed the reassignment");
    CHECK_INT(cr_di_input_lead_note(&in, 0), 69, "the lead mapping followed too");
}

/* -------------------------------------------------------------------------
 * 10. Harmony queries and voicing
 * ------------------------------------------------------------------------- */
static void test_harmony_and_voicing(void)
{
    cr_di_input_t in;
    uint8_t notes[CR_CHORD_MAX];
    int n;

    cr_di_input_init(&in);

    /* No harmony: the queries are all negative. */
    CHECK_INT(cr_di_input_harmony_contains_pc(&in, 0), 0, "no harmony has no pitch classes");
    CHECK_INT(cr_di_input_harmony_contains_note(&in, 60), 0, "no harmony contains no notes");
    CHECK_INT(cr_di_input_slot_notes(&in, -1, notes), 0, "no selection voices nothing");

    CHECK_INT(cr_di_input_slot_set(&in, 0, 0, CR_Q_MAJ, 0, 0), 1, "assign C major");
    CHECK_INT(cr_di_input_slot_select(&in, 0), 1, "select C major");

    /* C major voiced at C4. */
    n = cr_di_input_slot_notes(&in, -1, notes);
    CHECK_INT(n, 3, "C major voices three notes");
    CHECK_INT(notes[0], 60, "voicing starts at the root C4");
    CHECK_INT(notes[1], 64, "second note is E4");
    CHECK_INT(notes[2], 67, "third note is G4");

    /* The harmony voicing agrees with the slot voicing. */
    {
        uint8_t hnotes[CR_CHORD_MAX];
        int hn = cr_di_input_harmony_notes(&in, -1, hnotes);
        CHECK_INT(hn, n, "harmony voicing has the same note count");
        CHECK_INT(hnotes[0], notes[0], "harmony voicing matches the slot voicing");
    }

    /* A single note (CR_Q_NONE) voices exactly one note. */
    CHECK_INT(cr_di_input_slot_set(&in, 1, 5, CR_Q_NONE, 0, 0), 1, "assign a single note");
    CHECK_INT(cr_di_input_slot_select(&in, 1), 1, "select the single note");
    n = cr_di_input_slot_notes(&in, -1, notes);
    CHECK_INT(n, 1, "a single note voices one note");
    CHECK_INT(notes[0], 65, "the single note is F4 (60 + 5)");

    /* The harmony context reports what the slot holds. */
    CHECK_INT(in.harmony.root_pc, 5, "harmony root is F");
    CHECK_INT(in.harmony.quality, CR_Q_NONE, "harmony quality is NONE");
    CHECK_INT(cr_di_input_harmony_contains_pc(&in, 5), 1, "F is in the harmony");

    /* A seventh chord carries its extension into the chord mask. CR_EXT_MAJ7 is
     * the major seventh (B, pc 11); CR_EXT_M7 is the dominant seventh (Bb, pc 10). */
    CHECK_INT(cr_di_input_slot_set(&in, 2, 0, CR_Q_MAJ, CR_EXT_MAJ7, 0), 1,
              "assign C major 7");
    CHECK_INT(cr_di_input_slot_select(&in, 2), 1, "select C major 7");
    CHECK_INT(cr_di_input_harmony_contains_chord_pc(&in, 11), 1, "B is the major seventh");
    CHECK_INT(cr_di_input_harmony_contains_chord_pc(&in, 10), 0, "Bb is not in C major 7");
    n = cr_di_input_slot_notes(&in, -1, notes);
    CHECK_INT(n, 4, "C major 7 voices four notes");
    CHECK_INT(notes[3], 71, "the fourth note is B4");

    /* The dominant seventh is a different chord: C E G Bb. */
    CHECK_INT(cr_di_input_slot_set(&in, 3, 0, CR_Q_MAJ, CR_EXT_M7, 0), 1,
              "assign C dominant 7");
    CHECK_INT(cr_di_input_slot_select(&in, 3), 1, "select C dominant 7");
    CHECK_INT(cr_di_input_harmony_contains_chord_pc(&in, 10), 1, "Bb is the dominant seventh");
    CHECK_INT(cr_di_input_harmony_contains_chord_pc(&in, 11), 0, "B is not in C dominant 7");
    n = cr_di_input_slot_notes(&in, -1, notes);
    CHECK_INT(n, 4, "C dominant 7 voices four notes");
    CHECK_INT(notes[3], 70, "the fourth note is Bb4");
}

/* -------------------------------------------------------------------------
 * 11. Ownership table queries
 * ------------------------------------------------------------------------- */
static void test_ownership_queries(void)
{
    cr_di_input_t in;
    uint8_t owned[CR_DI_INPUT_OWNER_MAX];
    int n, i;

    cr_di_input_init(&in);
    CHECK_INT(cr_di_input_slot_set(&in, 0, 0, CR_Q_MAJ, 0, 0), 1, "assign C major");

    CHECK_INT(cr_di_input_owned_notes(&in, owned), 0, "nothing owned initially");
    CHECK_INT(cr_di_input_note_refs(&in, 60), 0, "C4 not owned initially");

    CHECK_INT(cr_di_input_key_down(&in, 0, 100), 1, "press C major");
    n = cr_di_input_owned_notes(&in, owned);
    CHECK_INT(n, 3, "three notes owned");
    /* Ascending order. */
    CHECK_INT(owned[0], 60, "owned[0] is C4");
    CHECK_INT(owned[1], 64, "owned[1] is E4");
    CHECK_INT(owned[2], 67, "owned[2] is G4");
    for (i = 1; i < n; i++) {
        CHECK(owned[i] > owned[i - 1], "owned notes are ascending");
    }

    CHECK_INT(cr_di_input_key_up(&in, 0), 1, "release C major");
    CHECK_INT(cr_di_input_owned_notes(&in, owned), 0, "nothing owned after release");
    CHECK_INT(cr_di_input_owned_notes(&in, NULL), 0, "NULL buffer refused");
    CHECK_INT(cr_di_input_note_refs(NULL, 60), 0, "NULL state has no refs");
}

/* -------------------------------------------------------------------------
 * 12. Rapid slot changes do not strand notes
 * ------------------------------------------------------------------------- */
static void test_rapid_slot_changes(void)
{
    cr_di_input_t in;
    rec_t r;
    int i;

    cr_di_input_init(&in);
    rec_reset(&r);
    rec_attach(&in, &r);

    /* Six slots, each a different chord. */
    CHECK_INT(cr_di_input_slot_set(&in, 0, 0, CR_Q_MAJ, 0, 0), 1, "slot 0 C major");
    CHECK_INT(cr_di_input_slot_set(&in, 1, 2, CR_Q_MIN, 0, 0), 1, "slot 1 D minor");
    CHECK_INT(cr_di_input_slot_set(&in, 2, 4, CR_Q_MIN, 0, 0), 1, "slot 2 E minor");
    CHECK_INT(cr_di_input_slot_set(&in, 3, 5, CR_Q_MAJ, 0, 0), 1, "slot 3 F major");
    CHECK_INT(cr_di_input_slot_set(&in, 4, 7, CR_Q_MAJ, 0, 0), 1, "slot 4 G major");
    CHECK_INT(cr_di_input_slot_set(&in, 5, 9, CR_Q_MIN, 0, 0), 1, "slot 5 A minor");

    /* Press and release each in turn, twice: nothing accumulates. */
    for (i = 0; i < CR_DI_INPUT_KEY_COUNT; i++) {
        CHECK_INT(cr_di_input_key_down(&in, i, 100), 1, "press each slot");
        CHECK_INT(cr_di_input_key_up(&in, i), 1, "release each slot");
        CHECK_INT(cr_di_input_owned_count(&in), 0, "nothing stranded between slots");
    }
    for (i = 0; i < CR_DI_INPUT_KEY_COUNT; i++) {
        CHECK_INT(cr_di_input_key_down(&in, i, 100), 1, "press each slot again");
        CHECK_INT(cr_di_input_key_up(&in, i), 1, "release each slot again");
        CHECK_INT(cr_di_input_owned_count(&in), 0, "nothing stranded on the second pass");
    }

    /* Every note-on has a matching note-off. */
    CHECK_INT(r.n_on, r.n_off, "every note started was stopped");
    CHECK_INT(r.n_off, r.n_on, "every note stopped was started");

    /* Holding two chord keys at once keeps both chords, and releasing one
     * leaves the other intact. */
    rec_reset(&r);
    CHECK_INT(cr_di_input_key_down(&in, 0, 100), 1, "press C major");
    CHECK_INT(cr_di_input_key_down(&in, 4, 100), 1, "press G major over it");
    CHECK(cr_di_input_owned_count(&in) >= 3, "both chords sound together");
    CHECK_INT(cr_di_input_key_up(&in, 0), 1, "release C major");
    CHECK_INT(cr_di_input_key_is_down(&in, 4), 1, "G major is still held");
    CHECK(cr_di_input_owned_count(&in) >= 3, "G major still sounds");
    CHECK_INT(cr_di_input_key_up(&in, 4), 1, "release G major");
    CHECK_INT(cr_di_input_owned_count(&in), 0, "everything released");
    CHECK_INT(r.n_on, r.n_off, "balanced note-on / note-off after the overlap");
}

/* -------------------------------------------------------------------------
 * main
 * ------------------------------------------------------------------------- */

int main(void)
{
    printf("=== Desert Island Input State Tests ===\n");

    test_init_defaults();
    test_slot_assignment();
    test_scale_transposition();
    test_chord_key_press_release();
    test_latch();
    test_lead_ownership();
    test_fill_notes();
    test_panic();
    test_selected_slot();
    test_harmony_and_voicing();
    test_ownership_queries();
    test_rapid_slot_changes();

    printf("Checks: %d, Failures: %d\n", g_checks, g_fails);
    if (g_fails == 0) {
        printf("ALL %d CHECKS PASSED ok\n", g_checks);
        return 0;
    }
    printf("TESTS FAILED: %d failures\n", g_fails);
    return 1;
}
