#!/bin/sh
# Fictional chords only; native note generation and chord-key output, no hardware.
set -eu
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/cr-di-chord-silence.XXXXXX")
trap 'rm -rf "$out"' EXIT
cat > "$out/check.c" <<'C'
#include <assert.h>
#include <stdio.h>
#include "cr_di_input.h"

static unsigned starts, stops;
static void note_on(void *ud, uint8_t note, uint8_t vel)
{
    (void)ud;
    assert(note <= 127 && vel > 0);
    starts++;
}
static void note_off(void *ud, uint8_t note)
{
    (void)ud;
    assert(note <= 127);
    stops++;
}
static unsigned mask(const uint8_t *notes, int n)
{
    unsigned bits = 0;
    int i;
    assert(n > 0 && n <= CR_CHORD_MAX);
    for (i = 0; i < n; i++) {
        assert(notes[i] <= 127);
        assert(i == 0 || notes[i] > notes[i - 1]);
        bits |= 1u << (notes[i] % 12);
    }
    return bits;
}
int main(void)
{
    cr_di_input_t input;
    cr_t engine;
    uint8_t base[CR_CHORD_MAX], notes[CR_CHORD_MAX];
    unsigned combinations = 0, range_cases = 0;
    int root, quality, ext, inversion, slot, midi, n, count;
    cr_di_input_init(&input);
    cr_di_input_out_set(&input.out, NULL, note_on, note_off, NULL);
    cr_init(&engine, NULL);
    /* Include NONE (a single root), all 16 added-note masks, and the full
     * inversion domain, a superset of the screen's note-count-based wrap. */
    for (root = 0; root < 12; root++)
    for (quality = CR_Q_NONE; quality < CR_Q_COUNT; quality++)
    for (ext = 0; ext < 16; ext++)
    for (inversion = 0; inversion <= CR_DI_MAX_INVERSION; inversion++) {
        unsigned expected = 0;
        n = cr_chord_base(root, quality, ext, base);
        for (int i = 0; i < n; i++) expected |= 1u << (base[i] % 12);
        for (slot = 0; slot < CR_DI_INPUT_KEY_COUNT; slot++) {
            starts = stops = 0;
            assert(cr_di_input_slot_set(&input, slot, root, quality, ext, inversion));
            assert(cr_di_input_key_down(&input, slot, 100));
            count = input.chord_nnotes[slot];
            assert(mask(input.chord_notes[slot], count) == expected);
            assert(starts == (unsigned)count);
            assert(cr_di_input_key_up(&input, slot));
            assert(stops == starts && cr_di_input_owned_count(&input) == 0);
            if (slot < CR_DI_SLOT_COUNT) {
                assert(cr_di_slot_set(&engine, slot, root, quality, ext, inversion));
                count = cr_di_slot_notes(&engine, slot, 60 + root, notes);
                assert(mask(notes, count) == expected);
            }
            combinations++;
        }
        /* Every possible MIDI root, including octave controls' boundaries.
         * Identity must survive both clipping and inversion collisions. */
        for (midi = root; midi <= 127; midi += 12) {
            count = cr_di_notes_generate(midi, quality, ext, inversion, notes);
            assert(mask(notes, count) == expected);
            range_cases++;
        }
    }
    /* Owner's exact Power 5 / added 7 / second inversion. */
    n = cr_di_notes_generate(60, CR_Q_POW, CR_EXT_M7, 2, notes);
    assert(n == 3 && notes[0] == 70 && notes[1] == 72 && notes[2] == 79);
    assert(!cr_di_notes_generate(-1, CR_Q_MAJ, 0, 0, notes));
    assert(!cr_di_notes_generate(128, CR_Q_MAJ, 0, 0, notes));
    assert(!cr_di_notes_generate(60, CR_Q_COUNT, 0, 0, notes));
    assert(!cr_di_notes_generate(60, CR_Q_MAJ, 16, 0, notes));
    assert(!cr_di_notes_generate(60, CR_Q_MAJ, 0, CR_DI_MAX_INVERSION + 1, notes));
    assert(!cr_di_notes_generate(60, CR_Q_MAJ, 0, 0, NULL));
    printf("cr_di_chord_silence_check: %u slot combinations, %u MIDI-range cases, root/quality identity, note-on/off balance and owner regression passed\n", combinations, range_cases);
    return 0;
}
C
${CC:-cc} -std=c99 -O2 -Wall -Wextra -Werror -DCR_DESERT_ISLAND=1 -Ifirmware/src \
    "$out/check.c" firmware/src/cr_engine.c firmware/src/cr_di_input.c -o "$out/check"
"$out/check"
# Reach the owner's exact edit through physical controls, then assert audio
# and the actual chord-layer pitches (the lead layer has no held key).
cat > "$out/owner.txt" <<'SCRIPT'
wait 2100
btn GLO
wait 80
btn Q
wait 80
knob KNOB3 +3
wait 80
knob KNOB4 +2
wait 80
knob KNOB2 +2
wait 80
btn GLO
wait 80
btn Q down
wait 120
expect sound
dump
btn Q up
wait 80
quit
SCRIPT
build/host/emu --headless --no-flash --script "$out/owner.txt" > "$out/owner.log"
python3 - "$out/owner.log" <<'PY'
from pathlib import Path
import sys
log = Path(sys.argv[1]).read_text()
assert 'desert-island: slot 1 root 0 quality 6 ext 2 inversion 2' in log, log
assert 'desert-island: part 0 notes 70 72 79' in log, log
print('cr_di_chord_silence_check: owner Custom / Power 5 / added 7 / inversion 2 emits chord-layer audio passed')
PY
