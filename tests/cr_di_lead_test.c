/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 ChoralRoot FM-1 contributors
 *
 * Host test suite for Desert Island ordered lower-key lead mapping primitive
 * (firmware/src/cr_di_lead.h).
 */

#include <stdio.h>
#include <stdint.h>
#include <string.h>

#include "../firmware/src/cr_di_lead.h"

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
    int _a = (int)(actual); \
    int _e = (int)(expected); \
    if (_a != _e) { \
        g_fails++; \
        printf("FAIL [%s:%d]: %s (got %d, expected %d)\n", __FILE__, __LINE__, msg, _a, _e); \
    } \
} while (0)

/* Common 12-bit pitch-class scale masks (root on C) */
#define MASK_C_MAJOR       0x0AB5u /* C D E F G A B */
#define MASK_C_NAT_MINOR   0x05ADu /* C D Eb F G Ab Bb */
#define MASK_C_MAJ_PENT    0x0295u /* C D E G A */
#define MASK_C_WHOLE_TONE  0x0555u /* C D E F# G# A# */
#define MASK_CHROMATIC     0x0FFFu /* all 12 pitch classes */

/* -------------------------------------------------------------------------
 * Test Suite 1: Mask, Root MIDI Bounds, and Position Validation
 * ------------------------------------------------------------------------- */
static void test_validation(void)
{
    /* Mask validation */
    CHECK(cr_di_lead_mask_is_valid(MASK_C_MAJOR), "C Major mask is valid");
    CHECK(cr_di_lead_mask_is_valid(MASK_C_NAT_MINOR), "C Minor mask is valid");
    CHECK(cr_di_lead_mask_is_valid(MASK_C_MAJ_PENT), "C Pentatonic mask is valid");
    CHECK(cr_di_lead_mask_is_valid(MASK_CHROMATIC), "12-bit chromatic mask is valid");
    CHECK(cr_di_lead_mask_is_valid(0x0001u), "Single bit mask is valid");
    CHECK(!cr_di_lead_mask_is_valid(0x0000u), "Zero/empty mask is invalid");
    CHECK(!cr_di_lead_mask_is_valid(0x1000u), "Bit 12 set mask is invalid");
    CHECK(!cr_di_lead_mask_is_valid(0x1AB5u), "Mask with high bits is invalid");
    CHECK(!cr_di_lead_mask_is_valid(0xFFFFu), "Full 16-bit mask is invalid");

    /* Root MIDI note validation */
    CHECK(cr_di_lead_root_is_valid(0), "MIDI note 0 is valid");
    CHECK(cr_di_lead_root_is_valid(60), "MIDI note 60 (Middle C) is valid");
    CHECK(cr_di_lead_root_is_valid(127), "MIDI note 127 is valid");
    CHECK(!cr_di_lead_root_is_valid(-1), "Negative MIDI note is invalid");
    CHECK(!cr_di_lead_root_is_valid(-100), "Very negative MIDI note is invalid");
    CHECK(!cr_di_lead_root_is_valid(128), "MIDI note 128 is invalid");
    CHECK(!cr_di_lead_root_is_valid(255), "MIDI note 255 is invalid");

    /* Position validation (20 lower keys on FM-1) */
    CHECK(cr_di_lead_pos_is_valid(0), "Position 0 is valid");
    CHECK(cr_di_lead_pos_is_valid(1), "Position 1 is valid");
    CHECK(cr_di_lead_pos_is_valid(19), "Position 19 (20th key) is valid");
    CHECK(!cr_di_lead_pos_is_valid(-1), "Position -1 is invalid");
    CHECK(!cr_di_lead_pos_is_valid(20), "Position 20 (beyond 20 keys) is invalid");
    CHECK(!cr_di_lead_pos_is_valid(100), "Position 100 is invalid");

    /* Combined validation */
    CHECK(cr_di_lead_validate(MASK_C_MAJOR, 60, 0), "Valid combination succeeds");
    CHECK(!cr_di_lead_validate(0, 60, 0), "Invalid mask in combined check fails");
    CHECK(!cr_di_lead_validate(MASK_C_MAJOR, 128, 0), "Invalid root in combined check fails");
    CHECK(!cr_di_lead_validate(MASK_C_MAJOR, 60, 20), "Invalid pos in combined check fails");
}

/* -------------------------------------------------------------------------
 * Test Suite 2: Pitch Class Queries and Mask Rotation
 * ------------------------------------------------------------------------- */
static void test_queries_and_rotation(void)
{
    /* C Major: C(0), D(2), E(4), F(5), G(7), A(9), B(11) */
    CHECK(cr_di_lead_mask_contains_pc(MASK_C_MAJOR, 0), "C Major contains C");
    CHECK(!cr_di_lead_mask_contains_pc(MASK_C_MAJOR, 1), "C Major does not contain C#");
    CHECK(cr_di_lead_mask_contains_pc(MASK_C_MAJOR, 2), "C Major contains D");
    CHECK(!cr_di_lead_mask_contains_pc(MASK_C_MAJOR, 3), "C Major does not contain D#");
    CHECK(cr_di_lead_mask_contains_pc(MASK_C_MAJOR, 4), "C Major contains E");
    CHECK(cr_di_lead_mask_contains_pc(MASK_C_MAJOR, 5), "C Major contains F");
    CHECK(!cr_di_lead_mask_contains_pc(MASK_C_MAJOR, 6), "C Major does not contain F#");
    CHECK(cr_di_lead_mask_contains_pc(MASK_C_MAJOR, 7), "C Major contains G");
    CHECK(!cr_di_lead_mask_contains_pc(MASK_C_MAJOR, 8), "C Major does not contain G#");
    CHECK(cr_di_lead_mask_contains_pc(MASK_C_MAJOR, 9), "C Major contains A");
    CHECK(!cr_di_lead_mask_contains_pc(MASK_C_MAJOR, 10), "C Major does not contain A#");
    CHECK(cr_di_lead_mask_contains_pc(MASK_C_MAJOR, 11), "C Major contains B");
    CHECK(!cr_di_lead_mask_contains_pc(MASK_C_MAJOR, 12), "PC 12 out of range");

    /* Contains note */
    CHECK(cr_di_lead_mask_contains_note(MASK_C_MAJOR, 60), "Middle C (60) in C Major");
    CHECK(cr_di_lead_mask_contains_note(MASK_C_MAJOR, 72), "C5 (72) in C Major");
    CHECK(!cr_di_lead_mask_contains_note(MASK_C_MAJOR, 61), "C#4 (61) not in C Major");
    CHECK(!cr_di_lead_mask_contains_note(MASK_C_MAJOR, -1), "Note -1 out of range");
    CHECK(!cr_di_lead_mask_contains_note(MASK_C_MAJOR, 128), "Note 128 out of range");

    /* Rotate mask: C Major (0xAB5) rotated by 5 semitones -> F Major (0x6B5) */
    uint16_t f_mask = cr_di_lead_rotate_mask(MASK_C_MAJOR, 5);
    /* F(5), G(7), A(9), Bb(10), C(0), D(2), E(4) */
    CHECK(cr_di_lead_mask_contains_pc(f_mask, 5), "Rotated mask contains F");
    CHECK(cr_di_lead_mask_contains_pc(f_mask, 10), "Rotated mask contains Bb");
    CHECK(!cr_di_lead_mask_contains_pc(f_mask, 11), "Rotated mask does not contain B");
    CHECK_INT(f_mask, 0x06B5u, "F Major mask is 0x06B5");

    /* Rotation by 0 and 12 */
    CHECK_INT(cr_di_lead_rotate_mask(MASK_C_MAJOR, 0), MASK_C_MAJOR, "Rotate by 0 is no-op");
    CHECK_INT(cr_di_lead_rotate_mask(MASK_C_MAJOR, 12), MASK_C_MAJOR, "Rotate by 12 is no-op");
}

/* -------------------------------------------------------------------------
 * Test Suite 3: Position 0 is Chord Root
 * ------------------------------------------------------------------------- */
static void test_position_zero_chord_root(void)
{
    /* Position 0 must always return the chord root MIDI note */
    CHECK_INT(cr_di_lead_note(MASK_C_MAJOR, 60, 0), 60, "Position 0 is C4 (60)");
    CHECK_INT(cr_di_lead_note(MASK_C_MAJOR, 48, 0), 48, "Position 0 is C3 (48)");
    CHECK_INT(cr_di_lead_note(MASK_C_MAJOR, 65, 0), 65, "Position 0 is F4 (65)");
    CHECK_INT(cr_di_lead_note(MASK_C_MAJOR, 0, 0), 0, "Position 0 is note 0");
    CHECK_INT(cr_di_lead_note(MASK_C_MAJOR, 127, 0), 127, "Position 0 is note 127");

    /* Even if the chord root pitch class is not in the scale mask, position 0 is root */
    CHECK_INT(cr_di_lead_note(MASK_C_MAJOR, 61, 0), 61, "Position 0 is C#4 (61) despite non-scale PC");
    CHECK_INT(cr_di_lead_note(MASK_C_MAJOR, 61, 1), 62, "Position 1 ascends to next scale note D4 (62)");

    /* cr_di_lead_note_at alias behavior */
    CHECK_INT(cr_di_lead_note_at(MASK_C_MAJOR, 60, 0), 60, "cr_di_lead_note_at pos 0 is 60");
}

/* -------------------------------------------------------------------------
 * Test Suite 4: Ascending Scale Ordering Across 20 Lower Keys
 * ------------------------------------------------------------------------- */
static void test_ordered_ascending_notes(void)
{
    /* C Major from C4 (60) over all 20 lower keys */
    static const int expected_c_major[20] = {
        60, /* pos  0: C4 (root) */
        62, /* pos  1: D4 */
        64, /* pos  2: E4 */
        65, /* pos  3: F4 */
        67, /* pos  4: G4 */
        69, /* pos  5: A4 */
        71, /* pos  6: B4 */
        72, /* pos  7: C5 (octave 1) */
        74, /* pos  8: D5 */
        76, /* pos  9: E5 */
        77, /* pos 10: F5 */
        79, /* pos 11: G5 */
        81, /* pos 12: A5 */
        83, /* pos 13: B5 */
        84, /* pos 14: C6 (octave 2) */
        86, /* pos 15: D6 */
        88, /* pos 16: E6 */
        89, /* pos 17: F6 */
        91, /* pos 18: G6 */
        93  /* pos 19: A6 */
    };

    int i;
    for (i = 0; i < 20; i++) {
        int note = cr_di_lead_note(MASK_C_MAJOR, 60, i);
        CHECK_INT(note, expected_c_major[i], "C Major ascending note matches expected");
        if (i > 0) {
            int prev = cr_di_lead_note(MASK_C_MAJOR, 60, i - 1);
            CHECK(note > prev, "Strictly ascending progression");
            CHECK(cr_di_lead_mask_contains_note(MASK_C_MAJOR, note), "No out-of-scale notes");

            /* Verify no in-scale note was skipped between prev and note */
            int mid;
            for (mid = prev + 1; mid < note; mid++) {
                CHECK(!cr_di_lead_mask_contains_note(MASK_C_MAJOR, mid), "No intermediate scale notes skipped");
            }
        }
    }

    /* F Major chord root (F4 = 65), F Major scale (F G A Bb C D E = 0x6B5) */
    uint16_t mask_f_major = 0x06B5u;
    static const int expected_f_major[20] = {
        65, 67, 69, 70, 72, 74, 76, 77, 79, 81, 82, 84, 86, 88, 89, 91, 93, 94, 96, 98
    };
    for (i = 0; i < 20; i++) {
        int note = cr_di_lead_note(mask_f_major, 65, i);
        CHECK_INT(note, expected_f_major[i], "F Major ascending note matches expected");
    }

    /* C Major Pentatonic (C D E G A = 0x295) from C4 (60) */
    static const int expected_pentatonic[20] = {
        60, 62, 64, 67, 69, /* C4 D4 E4 G4 A4 (F and B skipped) */
        72, 74, 76, 79, 81, /* C5 D5 E5 G5 A5 */
        84, 86, 88, 91, 93, /* C6 D6 E6 G6 A6 */
        96, 98, 100, 103, 105 /* C7 D7 E7 G7 A7 */
    };
    for (i = 0; i < 20; i++) {
        int note = cr_di_lead_note(MASK_C_MAJ_PENT, 60, i);
        CHECK_INT(note, expected_pentatonic[i], "Pentatonic note matches expected");
        CHECK(cr_di_lead_mask_contains_note(MASK_C_MAJ_PENT, note), "Note belongs to pentatonic scale");
    }

    /* Chromatic scale (0x0FFF) from C4 (60): every position is consecutive semitone */
    for (i = 0; i < 20; i++) {
        CHECK_INT(cr_di_lead_note(MASK_CHROMATIC, 60, i), 60 + i, "Chromatic note is consecutive");
    }

    /* Whole tone scale (0x0555) from C4 (60): every position advances by 2 semitones */
    for (i = 0; i < 20; i++) {
        CHECK_INT(cr_di_lead_note(MASK_C_WHOLE_TONE, 60, i), 60 + 2 * i, "Whole tone note advances by 2");
    }
}

/* -------------------------------------------------------------------------
 * Test Suite 5: Safety Boundary at MIDI 127
 * ------------------------------------------------------------------------- */
static void test_midi_127_stop(void)
{
    /* C Major starting at root C9 (120):
     * pos 0: 120 (C9)
     * pos 1: 122 (D9)
     * pos 2: 124 (E9)
     * pos 3: 125 (F9)
     * pos 4: 127 (G9) - maximum MIDI note
     * pos 5..19: must safely stop and return -1 (CR_DI_LEAD_NOTE_NONE) */
    CHECK_INT(cr_di_lead_note(MASK_C_MAJOR, 120, 0), 120, "Root 120 pos 0 is 120");
    CHECK_INT(cr_di_lead_note(MASK_C_MAJOR, 120, 1), 122, "Root 120 pos 1 is 122");
    CHECK_INT(cr_di_lead_note(MASK_C_MAJOR, 120, 2), 124, "Root 120 pos 2 is 124");
    CHECK_INT(cr_di_lead_note(MASK_C_MAJOR, 120, 3), 125, "Root 120 pos 3 is 125");
    CHECK_INT(cr_di_lead_note(MASK_C_MAJOR, 120, 4), 127, "Root 120 pos 4 is 127");

    int pos;
    for (pos = 5; pos < 20; pos++) {
        CHECK_INT(cr_di_lead_note(MASK_C_MAJOR, 120, pos), CR_DI_LEAD_NOTE_NONE,
                  "Positions exceeding MIDI 127 safely return -1");
    }

    /* Starting exactly at MIDI 127: pos 0 is 127, any ascending pos is -1 */
    CHECK_INT(cr_di_lead_note(MASK_C_MAJOR, 127, 0), 127, "Root 127 pos 0 is 127");
    for (pos = 1; pos < 20; pos++) {
        CHECK_INT(cr_di_lead_note(MASK_C_MAJOR, 127, pos), CR_DI_LEAD_NOTE_NONE,
                  "Root 127 pos >= 1 safely returns -1");
    }

    /* Starting at 126 in Whole Tone (126 is F#9, next whole tone is 128 > 127) */
    CHECK_INT(cr_di_lead_note(MASK_C_WHOLE_TONE, 126, 0), 126, "Root 126 pos 0 is 126");
    CHECK_INT(cr_di_lead_note(MASK_C_WHOLE_TONE, 126, 1), CR_DI_LEAD_NOTE_NONE,
              "Root 126 whole tone pos 1 exceeds 127 and returns -1");
}

/* -------------------------------------------------------------------------
 * Test Suite 6: Input Error Handling and Invalid Position Rejection
 * ------------------------------------------------------------------------- */
static void test_invalid_inputs(void)
{
    /* Out of bounds positions */
    CHECK_INT(cr_di_lead_note(MASK_C_MAJOR, 60, -1), CR_DI_LEAD_NOTE_NONE, "pos -1 returns -1");
    CHECK_INT(cr_di_lead_note(MASK_C_MAJOR, 60, 20), CR_DI_LEAD_NOTE_NONE, "pos 20 returns -1");
    CHECK_INT(cr_di_lead_note(MASK_C_MAJOR, 60, 100), CR_DI_LEAD_NOTE_NONE, "pos 100 returns -1");

    /* Out of bounds root MIDI notes */
    CHECK_INT(cr_di_lead_note(MASK_C_MAJOR, -1, 0), CR_DI_LEAD_NOTE_NONE, "root -1 returns -1");
    CHECK_INT(cr_di_lead_note(MASK_C_MAJOR, 128, 0), CR_DI_LEAD_NOTE_NONE, "root 128 returns -1");
    CHECK_INT(cr_di_lead_note(MASK_C_MAJOR, 255, 0), CR_DI_LEAD_NOTE_NONE, "root 255 returns -1");

    /* Invalid mask */
    CHECK_INT(cr_di_lead_note(0, 60, 0), CR_DI_LEAD_NOTE_NONE, "zero mask returns -1");
    CHECK_INT(cr_di_lead_note(0x1000, 60, 0), CR_DI_LEAD_NOTE_NONE, "mask > 12 bits returns -1");
    CHECK_INT(cr_di_lead_note(0xFFFF, 60, 0), CR_DI_LEAD_NOTE_NONE, "0xFFFF mask returns -1");
}

/* -------------------------------------------------------------------------
 * Test Suite 7: Bulk Mapping API (cr_di_lead_fill_notes and cr_di_lead_map)
 * ------------------------------------------------------------------------- */
static void test_bulk_mapping(void)
{
    uint8_t buffer[CR_DI_LEAD_KEY_COUNT];
    cr_di_lead_map_t map;
    int count, ok, i;

    /* Fill 20 notes for C Major from 60 */
    count = cr_di_lead_fill_notes(MASK_C_MAJOR, 60, buffer);
    CHECK_INT(count, 20, "fill_notes returns 20 for C Major from 60");
    for (i = 0; i < 20; i++) {
        CHECK_INT(buffer[i], cr_di_lead_note(MASK_C_MAJOR, 60, i), "buffer[i] matches cr_di_lead_note");
    }

    /* Fill notes near boundary from 120 */
    count = cr_di_lead_fill_notes(MASK_C_MAJOR, 120, buffer);
    CHECK_INT(count, 5, "fill_notes returns 5 for root 120 before 127");
    CHECK_INT(buffer[0], 120, "buffer[0] is 120");
    CHECK_INT(buffer[1], 122, "buffer[1] is 122");
    CHECK_INT(buffer[2], 124, "buffer[2] is 124");
    CHECK_INT(buffer[3], 125, "buffer[3] is 125");
    CHECK_INT(buffer[4], 127, "buffer[4] is 127");
    for (i = 5; i < 20; i++) {
        CHECK_INT(buffer[i], CR_DI_LEAD_UNMAPPED_NOTE, "Unmapped positions set to 0xFF");
    }

    /* Error handling in fill_notes */
    CHECK_INT(cr_di_lead_fill_notes(MASK_C_MAJOR, 60, NULL), 0, "NULL buffer returns 0");
    CHECK_INT(cr_di_lead_fill_notes(0, 60, buffer), 0, "Invalid mask returns 0");
    CHECK_INT(buffer[0], CR_DI_LEAD_UNMAPPED_NOTE, "Invalid mask fills buffer with 0xFF");
    CHECK_INT(cr_di_lead_fill_notes(MASK_C_MAJOR, 128, buffer), 0, "Invalid root returns 0");

    /* Map struct: cr_di_lead_map and cr_di_lead_map_get */
    ok = cr_di_lead_map(MASK_C_MAJOR, 60, &map);
    CHECK(ok == 1, "cr_di_lead_map succeeds");
    CHECK_INT(map.count, 20, "map.count is 20");
    CHECK_INT(map.root_midi, 60, "map.root_midi is 60");
    CHECK_INT(map.scale_mask, MASK_C_MAJOR, "map.scale_mask is preserved");
    for (i = 0; i < 20; i++) {
        CHECK_INT(cr_di_lead_map_get(&map, i), cr_di_lead_note(MASK_C_MAJOR, 60, i),
                  "cr_di_lead_map_get matches cr_di_lead_note");
    }
    CHECK_INT(cr_di_lead_map_get(&map, -1), CR_DI_LEAD_NOTE_NONE, "map_get pos -1 returns -1");
    CHECK_INT(cr_di_lead_map_get(&map, 20), CR_DI_LEAD_NOTE_NONE, "map_get pos 20 returns -1");

    /* Map struct near boundary from 120 */
    ok = cr_di_lead_map(MASK_C_MAJOR, 120, &map);
    CHECK(ok == 1, "cr_di_lead_map succeeds for root 120");
    CHECK_INT(map.count, 5, "map.count is 5");
    CHECK_INT(cr_di_lead_map_get(&map, 4), 127, "map_get pos 4 is 127");
    CHECK_INT(cr_di_lead_map_get(&map, 5), CR_DI_LEAD_NOTE_NONE, "map_get pos 5 returns -1");

    /* Error handling in cr_di_lead_map */
    CHECK_INT(cr_di_lead_map(MASK_C_MAJOR, 60, NULL), 0, "NULL map returns 0");
    CHECK_INT(cr_di_lead_map(0, 60, &map), 0, "Invalid mask in map returns 0");
    CHECK_INT(cr_di_lead_map(MASK_C_MAJOR, -1, &map), 0, "Invalid root in map returns 0");
}

/* -------------------------------------------------------------------------
 * Test Suite 8: Unbounded Note Lookup Helper
 * ------------------------------------------------------------------------- */
static void test_unbounded_lookup(void)
{
    /* pos 0..19 match bounded cr_di_lead_note */
    int pos;
    for (pos = 0; pos < 20; pos++) {
        CHECK_INT(cr_di_lead_note_unbounded(MASK_C_MAJOR, 60, pos),
                  cr_di_lead_note(MASK_C_MAJOR, 60, pos),
                  "Unbounded matches bounded for pos < 20");
    }

    /* pos 20, 21 continue ascending */
    /* pos 19 was 93 (A6). pos 20 should be 95 (B6), pos 21 should be 96 (C7) */
    CHECK_INT(cr_di_lead_note_unbounded(MASK_C_MAJOR, 60, 20), 95, "pos 20 is 95 (B6)");
    CHECK_INT(cr_di_lead_note_unbounded(MASK_C_MAJOR, 60, 21), 96, "pos 21 is 96 (C7)");

    /* Stop at MIDI 127 */
    CHECK_INT(cr_di_lead_note_unbounded(MASK_C_MAJOR, 120, 4), 127, "pos 4 is 127");
    CHECK_INT(cr_di_lead_note_unbounded(MASK_C_MAJOR, 120, 5), CR_DI_LEAD_NOTE_NONE, "pos 5 stops at 127");

    /* Invalid input */
    CHECK_INT(cr_di_lead_note_unbounded(MASK_C_MAJOR, 60, -1), CR_DI_LEAD_NOTE_NONE, "pos -1 returns -1");
    CHECK_INT(cr_di_lead_note_unbounded(0, 60, 0), CR_DI_LEAD_NOTE_NONE, "zero mask returns -1");
    CHECK_INT(cr_di_lead_note_unbounded(MASK_C_MAJOR, 128, 0), CR_DI_LEAD_NOTE_NONE, "root 128 returns -1");
}

int main(void)
{
    printf("=== Desert Island Lower-Key Lead Mapping Tests ===\n");

    test_validation();
    test_queries_and_rotation();
    test_position_zero_chord_root();
    test_ordered_ascending_notes();
    test_midi_127_stop();
    test_invalid_inputs();
    test_bulk_mapping();
    test_unbounded_lookup();

    printf("Checks: %d, Failures: %d\n", g_checks, g_fails);
    if (g_fails == 0) {
        printf("ALL %d CHECKS PASSED ok\n", g_checks);
        return 0;
    } else {
        printf("TESTS FAILED: %d failures\n", g_fails);
        return 1;
    }
}
