#!/bin/sh
# Native firmware harness; RAM flash and fictional MIDI notes only.
set -eu
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/cr-di-sound.XXXXXX")
trap 'rm -rf "$out"' EXIT
python3 - "$out/fixture.c" <<'PY'
from pathlib import Path
import sys
Path(sys.argv[1]).write_text(Path('tests/cr_di_settings_test.c').read_text().replace(
    'int main(void)', 'int existing_settings_test_main(void)'))
PY
cat > "$out/check.c" <<'C'
#include "fixture.c"
int main(void)
{
    uint32_t b, l, k, n, gated;
    emu_flash_open(); cr_bank_boot(); power_on(); cr_ui_init();
    assert(cr_di_sound_index_of(0) == 0u && cr_di_sound_index_of(1) == 0u);
    assert(!strcmp(psnd[0].name, "Organ 1"));
    assert(!strcmp(psnd[0].name, psnd[1].name));
    for (b = 0; b < cr_di_sound_banks(); b++) {
        uint32_t e = cr_di_sound_engine(b);
        char name[32];
        n = cr_di_sound_count(b);
        assert(n);
        cr_di_sound_name(b, 0, name, sizeof name);
        assert(strchr(name, ' '));
        printf("cr_di_sound_check: bank %u %s (%u presets), first %s\n",
               b + 1u, ENGINES[e]->name, n, name);
        for (k = 0; k < n; k++) {
            uint32_t pos = cr_di_sound_pool_pos(b, k);
            pool_ent_t ent = pool_entry(e, pos);
            assert(pos && ent.kind == PK_FACTORY);
            assert(!cr_di_sound_is_bass(ENGINES[e]->presets[ent.fk].name));
            for (uint32_t j = 0; j < k; j++)
                assert(pos != cr_di_sound_pool_pos(b, j));
        }
        assert(!cr_di_sound_pool_pos(b, n));
        for (l = 0; l < 2; l++) {
            cr_di_panic();
            cr_di_sound_load(l, b, 0);
            trk[l].engine = trk[l].eng_req; /* Complete the switch without an audio thread. */
            trk[l].p[P_VOICE] = V_MONO; /* Reproduce the legacy bass loader. */
            cr_di_note_on(l, 60, 100);
            cr_di_note_on(l, 64, 100);
            cr_di_note_on(l, 67, 100);
            gated = 0;
            for (k = 0; k < NVOICE; k++)
                gated += trk[l].v[k].active && trk[l].v[k].gate;
            assert(trk[l].p[P_VOICE] == (trk_nvoice(&trk[l]) > 1 ? V_POLY : V_MONO));
            assert(gated == (trk_nvoice(&trk[l]) > 1 ? 3 : 1));
            printf("cr_di_sound_check: %s layer %u cap %u gated %u\n",
                   ENGINES[e]->name, l, trk_nvoice(&trk[l]), gated);
        }
    }
    static const struct { uint8_t engine, preset; const char *name; } expected[] = {
{ENGI_FM6, 6, "FM ORGAN"}, /* old 6 */
{ENGI_FM6, 14, "DRAWBARS"}, /* old 13 */
{ENGI_VA, 15, "ORGANISH"}, /* old 52 */
{ENGI_CZ, 33, "JAZZ ORGAN 1"}, /* old 86 */
{ENGI_CZ, 34, "JAZZ ORGAN 2"}, /* old 87 */
{ENGI_CZ, 35, "PIPE ORGAN 1"}, /* old 88 */
{ENGI_CZ, 36, "PIPE ORGAN 2"}, /* old 89 */
{ENGI_FM6, 0, "TINE EP"}, /* old 1 */
{ENGI_FM6, 8, "DX TINE"}, /* old 8 */
{ENGI_FM6, 24, "PIANO"}, /* old 22 */
{ENGI_CZ, 26, "PIANO 2"}, /* old 79 */
{ENGI_CZ, 28, "ELEC.PIANO"}, /* old 81 */
{ENGI_FM6, 4, "FM PAD"}, /* old 4 */
{ENGI_FM6, 16, "GLASS PAD"}, /* old 15 */
{ENGI_QUAD, 5, "GLASS PAD"}, /* old 27 */
{ENGI_QUAD, 13, "DRONE"}, /* old 34 */
{ENGI_VA, 0, "LUSH PAD"}, /* old 37 */
{ENGI_VA, 1, "WARM PAD"}, /* old 38 */
{ENGI_VA, 2, "GLASS PAD"}, /* old 39 */
{ENGI_VA, 13, "SWEEP PAD"}, /* old 50 */
{ENGI_VA, 20, "MORPH PAD"}, /* old 53 */
{ENGI_CZ, 61, "SWEEP 2"}, /* old 114 */
{ENGI_FM6, 15, "STRINGS"}, /* old 14 */
{ENGI_QUAD, 11, "STRINGS"}, /* old 32 */
{ENGI_VA, 3, "SLOW STRINGS"}, /* old 40 */
{ENGI_CZ, 4, "STRINGS 1"}, /* old 61 */
{ENGI_CZ, 5, "STRINGS 2"}, /* old 62 */
{ENGI_CZ, 6, "STRINGS 3"}, /* old 63 */
{ENGI_CZ, 7, "STRINGS 4"}, /* old 64 */
{ENGI_CZ, 19, "CELLO"}, /* old 72 */
{ENGI_CZ, 50, "FAT ENSEMBLE"}, /* old 103 */
{ENGI_FM6, 3, "BRASS"}, /* old 3 */
{ENGI_FM6, 9, "BRASS SECT"}, /* old 9 */
{ENGI_QUAD, 4, "BRASS"}, /* old 26 */
{ENGI_VA, 6, "SOFT BRASS"}, /* old 43 */
{ENGI_CZ, 1, "BRASS 1"}, /* old 58 */
{ENGI_CZ, 2, "BRASS 2"}, /* old 59 */
{ENGI_CZ, 3, "BRASS 3"}, /* old 60 */
{ENGI_CZ, 17, "BRASS 4"}, /* old 70 */
{ENGI_FM6, 17, "SYNC LEAD"}, /* old 16 */
{ENGI_QUAD, 7, "SQUARE LEAD"}, /* old 29 */
{ENGI_VA, 10, "SOFT LEAD"}, /* old 47 */
{ENGI_CZ, 53, "SYNTH.LEAD 2"}, /* old 106 */
{ENGI_CZ, 54, "SYNTH.LEAD 3"}, /* old 107 */
{ENGI_CZ, 55, "SYNTH.LEAD 4"}, /* old 108 */
{ENGI_FM6, 20, "FLUTE"}, /* old 19 */
{ENGI_CZ, 20, "FLUTE"}, /* old 73 */
{ENGI_CZ, 21, "WHISTLE"}, /* old 74 */
{ENGI_CZ, 23, "RECORDER"}, /* old 76 */
{ENGI_VA, 14, "SOFT AAH"}, /* old 51 */
{ENGI_CZ, 38, "VOICE 1"}, /* old 91 */
{ENGI_CZ, 39, "VOICE 2"}, /* old 92 */
{ENGI_CZ, 40, "VOICE 3"}, /* old 93 */
{ENGI_QUAD, 6, "HOLLOW"}, /* old 28 */
{ENGI_VA, 7, "POLY KEYS"}, /* old 44 */
{ENGI_VA, 8, "PWM KEYS"}, /* old 45 */
{ENGI_VA, 11, "HOLLOW"}, /* old 48 */
#if FELUCCA_PROPHET
{ENGI_PROPHET, 1, "ITS PROPHET5"}, /* old 118 */
{ENGI_PROPHET, 2, "AFTER RINGER"}, /* old 119 */
{ENGI_PROPHET, 3, "FOREVER KEYS"}, /* old 120 */
{ENGI_PROPHET, 4, "STABBY BRASS"}, /* old 121 */
{ENGI_PROPHET, 5, "NO WHINING"}, /* old 122 */
{ENGI_PROPHET, 6, "FANTASTIC 5"}, /* old 123 */
{ENGI_PROPHET, 7, "PDG ORGAN"}, /* old 124 */
{ENGI_PROPHET, 8, "CLAVICLE"}, /* old 125 */
{ENGI_PROPHET, 9, "BLOW BY BLOW"}, /* old 126 */
{ENGI_PROPHET, 10, "TAARICHOIR"}, /* old 127 */
{ENGI_PROPHET, 11, "REEDY STRPAD"}, /* old 128 */
{ENGI_PROPHET, 12, "CANNED HAPPY"}, /* old 129 */
{ENGI_PROPHET, 13, "SYNCHROTRILL"}, /* old 130 */
{ENGI_PROPHET, 14, "BORN IN 80S"}, /* old 131 */
{ENGI_PROPHET, 18, "WHINY OPENER"}, /* old 134 */
{ENGI_PROPHET, 19, "SYNCTINK"}, /* old 135 */
{ENGI_PROPHET, 20, "TREMBL ORGAN"}, /* old 136 */
{ENGI_PROPHET, 23, "COCKTAIL HR"}, /* old 139 */
{ENGI_PROPHET, 24, "NICE SMOOTH"}, /* old 140 */
{ENGI_PROPHET, 26, "INTERNALIZED"}, /* old 141 */
{ENGI_PROPHET, 28, "UWATER TRILL"}, /* old 143 */
{ENGI_PROPHET, 29, "POLY MCFAT"}, /* old 144 */
{ENGI_PROPHET, 30, "REED EP"}, /* old 145 */
{ENGI_PROPHET, 31, "PIPE ORGANIS"}, /* old 146 */
{ENGI_PROPHET, 33, "CHORAL VOICE"}, /* old 147 */
{ENGI_PROPHET, 34, "HUM-ALONG"}, /* old 148 */
{ENGI_PROPHET, 35, "AFTRBLW HORN"}, /* old 149 */
{ENGI_PROPHET, 36, "MIDNIGHT PWM"}, /* old 150 */
{ENGI_PROPHET, 37, "RIPPLES"}, /* old 151 */
{ENGI_PROPHET, 39, "HARPSI-VIBE"}, /* old 153 */
{ENGI_PROPHET, 40, "INSTABIL PAD"}, /* old 154 */
{ENGI_PROPHET, 41, "VINTAGE WRLY"}, /* old 155 */
{ENGI_PROPHET, 42, "PRESSURE PTS"}, /* old 156 */
{ENGI_PROPHET, 44, "NURSERYCOMP"}, /* old 158 */
{ENGI_PROPHET, 45, "HOUSE MOVER"}, /* old 159 */
{ENGI_PROPHET, 46, "VOCAL PAD"}, /* old 160 */
{ENGI_PROPHET, 47, "SQUARECLIFF"}, /* old 161 */
{ENGI_PROPHET, 48, "UNDER ICE"}, /* old 162 */
{ENGI_PROPHET, 50, "UNISAWYER"}, /* old 164 */
{ENGI_PROPHET, 51, "RECORDER"}, /* old 165 */
{ENGI_PROPHET, 52, "GHOSTLY GLOW"}, /* old 166 */
{ENGI_PROPHET, 54, "RAVECAVE"}, /* old 167 */
{ENGI_PROPHET, 55, "CELTIC MOON"}, /* old 168 */
{ENGI_PROPHET, 57, "KYOTO"}, /* old 170 */
{ENGI_PROPHET, 58, "ORGAN PERC"}, /* old 171 */
{ENGI_PROPHET, 61, "VELO RES LD2"}, /* old 174 */
{ENGI_PROPHET, 62, "REGAL MOVMNT"}, /* old 175 */
{ENGI_PROPHET, 63, "LOOSE SQUARE"}, /* old 176 */
{ENGI_PROPHET, 64, "RUBBR BUMPER"}, /* old 177 */
{ENGI_PROPHET, 65, "GALV BUCKET"}, /* old 178 */
{ENGI_PROPHET, 66, "SOFT SWELL"}, /* old 179 */
{ENGI_PROPHET, 67, "REVERB STRGS"}, /* old 180 */
{ENGI_PROPHET, 71, "RISER CHORD"}, /* old 183 */
{ENGI_PROPHET, 77, "FAINT MEMORY"}, /* old 189 */
{ENGI_PROPHET, 78, "FULL HEXAGON"}, /* old 190 */
{ENGI_PROPHET, 79, "ICONIC BRASS"}, /* old 191 */
{ENGI_PROPHET, 80, "SYNC SWELLPD"}, /* old 192 */
{ENGI_PROPHET, 83, "CHORUSLAYER"}, /* old 194 */
{ENGI_PROPHET, 84, "BETTER WAYS"}, /* old 195 */
{ENGI_PROPHET, 86, "DENOUEMENT"}, /* old 196 */
{ENGI_PROPHET, 87, "SYNCWAVE"}, /* old 197 */
{ENGI_PROPHET, 88, "ORGANIZER"}, /* old 198 */
{ENGI_PROPHET, 89, "BULL BY HORN"}, /* old 199 */
{ENGI_PROPHET, 90, "NAIVE MELODY"}, /* old 200 */
{ENGI_PROPHET, 91, "POLY MORGUE"}, /* old 201 */
{ENGI_PROPHET, 92, "SWITCHBACK"}, /* old 202 */
{ENGI_PROPHET, 94, "CYBERIAN WND"}, /* old 204 */
{ENGI_PROPHET, 96, "LOW STRINGS"}, /* old 206 */
{ENGI_PROPHET, 97, "PERC E PIANO"}, /* old 207 */
{ENGI_PROPHET, 98, "FLUTES"}, /* old 208 */
{ENGI_PROPHET, 99, "PERC ORGAN"}, /* old 209 */
{ENGI_PROPHET, 100, "UNISON GLIDE"}, /* old 210 */
{ENGI_PROPHET, 101, "ORGAN W RES"}, /* old 211 */
{ENGI_PROPHET, 102, "TOY PIANO"}, /* old 212 */
{ENGI_PROPHET, 103, "TRUMPT FLUTE"}, /* old 213 */
{ENGI_PROPHET, 104, "ELEC PIANO I"}, /* old 214 */
{ENGI_PROPHET, 105, "OCTAVE SAWS"}, /* old 215 */
{ENGI_PROPHET, 106, "DELAYED HARM"}, /* old 216 */
{ENGI_PROPHET, 107, "ECHO REPEAT"}, /* old 217 */
{ENGI_PROPHET, 108, "PULSE W MOD"}, /* old 218 */
{ENGI_PROPHET, 109, "4THS W RES"}, /* old 219 */
{ENGI_PROPHET, 110, "SWEEP HARMS"}, /* old 220 */
{ENGI_PROPHET, 111, "SLOW SYNC"}, /* old 221 */
{ENGI_PROPHET, 114, "HOLLOW SOUND"}, /* old 224 */
#endif
#if FELUCCA_WHEEL
{ENGI_WHEEL, 0, "FULL ORGAN"}, /* old 226 */
{ENGI_WHEEL, 1, "JAZZ PERC"}, /* old 227 */
{ENGI_WHEEL, 2, "GOSPEL"}, /* old 228 */
{ENGI_WHEEL, 3, "SOFT FLUTE"}, /* old 229 */
{ENGI_WHEEL, 4, "ROCK DRIVE"}, /* old 230 */
#endif
#if FELUCCA_GRAIN
{ENGI_GRAIN, 0, "CLOUD PAD"}, /* old 231 */
{ENGI_GRAIN, 1, "SHIMMER"}, /* old 232 */
{ENGI_GRAIN, 2, "BREATH PAD"}, /* old 233 */
{ENGI_GRAIN, 3, "FROZEN"}, /* old 234 */
{ENGI_GRAIN, 5, "SWARM"}, /* old 236 */
#endif
    };
    static const unsigned counts[] = {ENGI_WHEEL, 5, 10, 9, 8, 6, 4, 4, 4, 84 * FELUCCA_PROPHET + 5 * FELUCCA_WHEEL + 5 * FELUCCA_GRAIN};
    static const char *const groups[] = {"Organ", "Piano", "Pad", "Strings", "Brass", "Lead", "Flute", "Choir", "Synth", "Review"};
    unsigned idx = 0;
    assert(cr_di_sound_total() == NELEM(expected));
    for (unsigned g = 0; g < NELEM(counts); g++) {
        for (unsigned n = 1; n <= counts[g]; n++, idx++) {
            uint32_t bank, preset;
            char name[32], label[48];
            assert(cr_di_sound_at(idx, &bank, &preset));
            assert(cr_di_sound_engine(bank) == expected[idx].engine);
            pool_ent_t ent = pool_entry(expected[idx].engine, cr_di_sound_pool_pos(bank, preset));
            assert(ent.kind == PK_FACTORY && ent.fk == expected[idx].preset);
            assert(!strcmp(ENGINES[expected[idx].engine]->presets[ent.fk].name, expected[idx].name));
            snprintf(name, sizeof name, "%s %u", groups[g], n);
            for (l = 0; l < 2; l++) {
                if (!idx) cr_di_sound_select(l, 0);
                else cr_di_sound_step(l, 1);
                assert(cr_di_sound_index_of(l) == idx);
                assert(trk[l].eng_req == expected[idx].engine && trk[l].preset == expected[idx].preset);
                assert(!strcmp(psnd[l].name, name));
                cu_di_sound_label(l, label, sizeof label);
                char want[48];
                snprintf(want, sizeof want, "%u/%u %s", idx + 1, (unsigned)NELEM(expected), name);
                assert(!strcmp(label, want));
            }
        }
    }
    assert(!cr_di_sound_at(idx, NULL, NULL));
    for (l = 0; l < 2; l++) {
        cr_di_sound_step(l, 1);
        assert(cr_di_sound_index_of(l) == NELEM(expected) - 1);
        cr_di_sound_step(l, -10000);
        assert(cr_di_sound_index_of(l) == 0);
        /* A session restores engine/preset, not a catalog position or name. */
        cu_load(&trk[l], ENGI_WHEEL, 0, (int)l);
        assert(cr_di_sound_index_of(l) == 57u + 84u * FELUCCA_PROPHET);
        assert(!strcmp(psnd[l].name, FELUCCA_PROPHET ? "Review 85" : "Review 1"));
        cu_load(&trk[l], ENGI_FM6, 1, (int)l); /* removed FM BELL */
        trk[l].p[P_ATK] = 23;
        trk[l].trim = 11;
        trk[l].user = 1; /* Also exercise an edited/user patch outside the list. */
        char restored_name[sizeof psnd[l].name];
        memcpy(restored_name, psnd[l].name, sizeof restored_name);
        cr_session_t before, after;
        css_capture(&before);
        for (unsigned query = 0; query < 3; query++) {
            assert(cr_di_sound_index_of(l) == 0);
            assert(cr_di_sound_pos(l) == 1);
        }
        css_capture(&after);
        assert(!memcmp(&before, &after, sizeof before));
        assert(!memcmp(psnd[l].name, restored_name, sizeof restored_name));
        assert(trk[l].eng_req == ENGI_FM6 && trk[l].preset == 1);
        int8_t restore_rc = css_last_rc;
        css_last_rc = 1;
        cr_di_sound_defaults();
        css_capture(&after);
        assert(!memcmp(&before, &after, sizeof before));
        css_last_rc = restore_rc;
    }
    /* The old 117 stall came from deriving the next position from the loaded
     * identity. Model a refused/pending load by retaining the previous identity:
     * the picker must advance anyway, including across position 117 when built. */
    for (l = 0; l < 2; l++) {
        unsigned start = NELEM(expected) > 118 ? 115 : 55;
        cr_di_sound_select(l, start);
        uint8_t old_engine = trk[l].eng_req, old_preset = trk[l].preset;
        for (unsigned next = start + 1; next < start + 4; next++) {
            trk[l].eng_req = old_engine;
            trk[l].preset = old_preset;
            cr_di_sound_step(l, 1);
            assert(cr_di_sound_selected[l] == next);
            assert(cr_di_sound_index_of(l) == next);
        }
    }
    /* Saved sessions keep engine/preset identities and edited parameters. */
    cr_session_t saved;
    cr_di_sound_select(0, 57);
    cr_di_sound_select(1, NELEM(expected) - 1);
    trk[0].p[P_ATK] = 17;
    css_capture(&saved);
    cr_di_sound_select(0, 0);
    cr_di_sound_select(1, 0);
    css_apply(&saved);
    int8_t saved_rc = css_last_rc;
    css_last_rc = 1;
    cr_di_sound_defaults();
    assert(cr_di_sound_index_of(0) == 57 && cr_di_sound_index_of(1) == NELEM(expected) - 1);
    assert(trk[0].p[P_ATK] == 17);
    assert(!strcmp(psnd[0].name, "Review 1") && !strcmp(psnd[1].name, FELUCCA_PROPHET ? "Review 94" : "Review 5"));
    css_last_rc = 0;
    cr_di_sound_defaults();
    assert(cr_di_sound_index_of(0) == 0 && cr_di_sound_index_of(1) == 0);
    css_last_rc = saved_rc;
    printf("cr_di_sound_check: %u mapped entries, saved patches, pending/refused-load navigation, defaults, bass filtering and gated voices passed\n", (unsigned)NELEM(expected));
    return 0;
}
C
for profile in full device; do
profile_flags=""
if [ "$profile" = device ]; then
    profile_flags="-DFELUCCA_PROPHET=0 -DFELUCCA_P5_FACTORY=0 -DFELUCCA_GRAIN=0 -DFELUCCA_SLICER=0 -DP5_RAM=0 -DCR_RAM_VA=0"
fi
${CC:-cc} $profile_flags -std=gnu11 -O1 -w -Ibuild/gen -Ifirmware/src -Itests -DCZ_FACTORY_RAW -o "$out/check" "$out/check.c" -lm
"$out/check" > "$out/result.log"
grep '^cr_di_sound_check:' "$out/result.log"
done
