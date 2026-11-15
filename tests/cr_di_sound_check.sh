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
{12, 6, "FM ORGAN"}, /* old 6 */
{12, 14, "DRAWBARS"}, /* old 13 */
{13, 15, "ORGANISH"}, /* old 52 */
{14, 33, "JAZZ ORGAN 1"}, /* old 86 */
{14, 34, "JAZZ ORGAN 2"}, /* old 87 */
{14, 35, "PIPE ORGAN 1"}, /* old 88 */
{14, 36, "PIPE ORGAN 2"}, /* old 89 */
{12, 0, "TINE EP"}, /* old 1 */
{12, 8, "DX TINE"}, /* old 8 */
{12, 24, "PIANO"}, /* old 22 */
{14, 26, "PIANO 2"}, /* old 79 */
{14, 28, "ELEC.PIANO"}, /* old 81 */
{12, 4, "FM PAD"}, /* old 4 */
{12, 16, "GLASS PAD"}, /* old 15 */
{15, 5, "GLASS PAD"}, /* old 27 */
{15, 13, "DRONE"}, /* old 34 */
{13, 0, "LUSH PAD"}, /* old 37 */
{13, 1, "WARM PAD"}, /* old 38 */
{13, 2, "GLASS PAD"}, /* old 39 */
{13, 13, "SWEEP PAD"}, /* old 50 */
{13, 20, "MORPH PAD"}, /* old 53 */
{14, 61, "SWEEP 2"}, /* old 114 */
{12, 15, "STRINGS"}, /* old 14 */
{15, 11, "STRINGS"}, /* old 32 */
{13, 3, "SLOW STRINGS"}, /* old 40 */
{14, 4, "STRINGS 1"}, /* old 61 */
{14, 5, "STRINGS 2"}, /* old 62 */
{14, 6, "STRINGS 3"}, /* old 63 */
{14, 7, "STRINGS 4"}, /* old 64 */
{14, 19, "CELLO"}, /* old 72 */
{14, 50, "FAT ENSEMBLE"}, /* old 103 */
{12, 3, "BRASS"}, /* old 3 */
{12, 9, "BRASS SECT"}, /* old 9 */
{15, 4, "BRASS"}, /* old 26 */
{13, 6, "SOFT BRASS"}, /* old 43 */
{14, 1, "BRASS 1"}, /* old 58 */
{14, 2, "BRASS 2"}, /* old 59 */
{14, 3, "BRASS 3"}, /* old 60 */
{14, 17, "BRASS 4"}, /* old 70 */
{12, 17, "SYNC LEAD"}, /* old 16 */
{15, 7, "SQUARE LEAD"}, /* old 29 */
{13, 10, "SOFT LEAD"}, /* old 47 */
{14, 53, "SYNTH.LEAD 2"}, /* old 106 */
{14, 54, "SYNTH.LEAD 3"}, /* old 107 */
{14, 55, "SYNTH.LEAD 4"}, /* old 108 */
{12, 20, "FLUTE"}, /* old 19 */
{14, 20, "FLUTE"}, /* old 73 */
{14, 21, "WHISTLE"}, /* old 74 */
{14, 23, "RECORDER"}, /* old 76 */
{13, 14, "SOFT AAH"}, /* old 51 */
{14, 38, "VOICE 1"}, /* old 91 */
{14, 39, "VOICE 2"}, /* old 92 */
{14, 40, "VOICE 3"}, /* old 93 */
{15, 6, "HOLLOW"}, /* old 28 */
{13, 7, "POLY KEYS"}, /* old 44 */
{13, 8, "PWM KEYS"}, /* old 45 */
{13, 11, "HOLLOW"}, /* old 48 */
{16, 1, "ITS PROPHET5"}, /* old 118 */
{16, 2, "AFTER RINGER"}, /* old 119 */
{16, 3, "FOREVER KEYS"}, /* old 120 */
{16, 4, "STABBY BRASS"}, /* old 121 */
{16, 5, "NO WHINING"}, /* old 122 */
{16, 6, "FANTASTIC 5"}, /* old 123 */
{16, 7, "PDG ORGAN"}, /* old 124 */
{16, 8, "CLAVICLE"}, /* old 125 */
{16, 9, "BLOW BY BLOW"}, /* old 126 */
{16, 10, "TAARICHOIR"}, /* old 127 */
{16, 11, "REEDY STRPAD"}, /* old 128 */
{16, 12, "CANNED HAPPY"}, /* old 129 */
{16, 13, "SYNCHROTRILL"}, /* old 130 */
{16, 14, "BORN IN 80S"}, /* old 131 */
{16, 18, "WHINY OPENER"}, /* old 134 */
{16, 19, "SYNCTINK"}, /* old 135 */
{16, 20, "TREMBL ORGAN"}, /* old 136 */
{16, 23, "COCKTAIL HR"}, /* old 139 */
{16, 24, "NICE SMOOTH"}, /* old 140 */
{16, 26, "INTERNALIZED"}, /* old 141 */
{16, 28, "UWATER TRILL"}, /* old 143 */
{16, 29, "POLY MCFAT"}, /* old 144 */
{16, 30, "REED EP"}, /* old 145 */
{16, 31, "PIPE ORGANIS"}, /* old 146 */
{16, 33, "CHORAL VOICE"}, /* old 147 */
{16, 34, "HUM-ALONG"}, /* old 148 */
{16, 35, "AFTRBLW HORN"}, /* old 149 */
{16, 36, "MIDNIGHT PWM"}, /* old 150 */
{16, 37, "RIPPLES"}, /* old 151 */
{16, 39, "HARPSI-VIBE"}, /* old 153 */
{16, 40, "INSTABIL PAD"}, /* old 154 */
{16, 41, "VINTAGE WRLY"}, /* old 155 */
{16, 42, "PRESSURE PTS"}, /* old 156 */
{16, 44, "NURSERYCOMP"}, /* old 158 */
{16, 45, "HOUSE MOVER"}, /* old 159 */
{16, 46, "VOCAL PAD"}, /* old 160 */
{16, 47, "SQUARECLIFF"}, /* old 161 */
{16, 48, "UNDER ICE"}, /* old 162 */
{16, 50, "UNISAWYER"}, /* old 164 */
{16, 51, "RECORDER"}, /* old 165 */
{16, 52, "GHOSTLY GLOW"}, /* old 166 */
{16, 54, "RAVECAVE"}, /* old 167 */
{16, 55, "CELTIC MOON"}, /* old 168 */
{16, 57, "KYOTO"}, /* old 170 */
{16, 58, "ORGAN PERC"}, /* old 171 */
{16, 61, "VELO RES LD2"}, /* old 174 */
{16, 62, "REGAL MOVMNT"}, /* old 175 */
{16, 63, "LOOSE SQUARE"}, /* old 176 */
{16, 64, "RUBBR BUMPER"}, /* old 177 */
{16, 65, "GALV BUCKET"}, /* old 178 */
{16, 66, "SOFT SWELL"}, /* old 179 */
{16, 67, "REVERB STRGS"}, /* old 180 */
{16, 71, "RISER CHORD"}, /* old 183 */
{16, 77, "FAINT MEMORY"}, /* old 189 */
{16, 78, "FULL HEXAGON"}, /* old 190 */
{16, 79, "ICONIC BRASS"}, /* old 191 */
{16, 80, "SYNC SWELLPD"}, /* old 192 */
{16, 83, "CHORUSLAYER"}, /* old 194 */
{16, 84, "BETTER WAYS"}, /* old 195 */
{16, 86, "DENOUEMENT"}, /* old 196 */
{16, 87, "SYNCWAVE"}, /* old 197 */
{16, 88, "ORGANIZER"}, /* old 198 */
{16, 89, "BULL BY HORN"}, /* old 199 */
{16, 90, "NAIVE MELODY"}, /* old 200 */
{16, 91, "POLY MORGUE"}, /* old 201 */
{16, 92, "SWITCHBACK"}, /* old 202 */
{16, 94, "CYBERIAN WND"}, /* old 204 */
{16, 96, "LOW STRINGS"}, /* old 206 */
{16, 97, "PERC E PIANO"}, /* old 207 */
{16, 98, "FLUTES"}, /* old 208 */
{16, 99, "PERC ORGAN"}, /* old 209 */
{16, 100, "UNISON GLIDE"}, /* old 210 */
{16, 101, "ORGAN W RES"}, /* old 211 */
{16, 102, "TOY PIANO"}, /* old 212 */
{16, 103, "TRUMPT FLUTE"}, /* old 213 */
{16, 104, "ELEC PIANO I"}, /* old 214 */
{16, 105, "OCTAVE SAWS"}, /* old 215 */
{16, 106, "DELAYED HARM"}, /* old 216 */
{16, 107, "ECHO REPEAT"}, /* old 217 */
{16, 108, "PULSE W MOD"}, /* old 218 */
{16, 109, "4THS W RES"}, /* old 219 */
{16, 110, "SWEEP HARMS"}, /* old 220 */
{16, 111, "SLOW SYNC"}, /* old 221 */
{16, 114, "HOLLOW SOUND"}, /* old 224 */
{7, 0, "FULL ORGAN"}, /* old 226 */
{7, 1, "JAZZ PERC"}, /* old 227 */
{7, 2, "GOSPEL"}, /* old 228 */
{7, 3, "SOFT FLUTE"}, /* old 229 */
{7, 4, "ROCK DRIVE"}, /* old 230 */
{8, 0, "CLOUD PAD"}, /* old 231 */
{8, 1, "SHIMMER"}, /* old 232 */
{8, 2, "BREATH PAD"}, /* old 233 */
{8, 3, "FROZEN"}, /* old 234 */
{8, 5, "SWARM"}, /* old 236 */
    };
    static const unsigned counts[] = {7, 5, 10, 9, 8, 6, 4, 4, 4, 94};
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
                snprintf(want, sizeof want, "%u/151 %s", idx + 1, name);
                assert(!strcmp(label, want));
            }
        }
    }
    assert(!cr_di_sound_at(idx, NULL, NULL));
    for (l = 0; l < 2; l++) {
        cr_di_sound_step(l, 1);
        assert(cr_di_sound_index_of(l) == 150);
        cr_di_sound_step(l, -10000);
        assert(cr_di_sound_index_of(l) == 0);
        /* A session restores engine/preset, not a catalog position or name. */
        cu_load(&trk[l], ENGI_PROPHET, 1, (int)l);
        assert(cr_di_sound_index_of(l) == 57);
        assert(!strcmp(psnd[l].name, "Review 1"));
        cu_load(&trk[l], ENGI_FM6, 1, (int)l); /* removed FM BELL */
        assert(cr_di_sound_index_of(l) == 0);
        assert(!strcmp(psnd[l].name, "Organ 1"));
        assert(trk[l].eng_req == ENGI_FM6 && trk[l].preset == 6);
    }
    /* Saved sessions keep engine/preset identities and edited parameters. */
    cr_session_t saved;
    cr_di_sound_select(0, 57);
    cr_di_sound_select(1, 150);
    trk[0].p[P_ATK] = 17;
    css_capture(&saved);
    cr_di_sound_select(0, 0);
    cr_di_sound_select(1, 0);
    css_apply(&saved);
    int8_t saved_rc = css_last_rc;
    css_last_rc = 1;
    cr_di_sound_defaults();
    assert(cr_di_sound_index_of(0) == 57 && cr_di_sound_index_of(1) == 150);
    assert(trk[0].p[P_ATK] == 17);
    assert(!strcmp(psnd[0].name, "Review 1") && !strcmp(psnd[1].name, "Review 94"));
    css_last_rc = 0;
    cr_di_sound_defaults();
    assert(cr_di_sound_index_of(0) == 0 && cr_di_sound_index_of(1) == 0);
    css_last_rc = saved_rc;
    puts("cr_di_sound_check: 151 mapped catalog entries, saved identities, defaults, bass filtering and actual gated poly/mono voices passed");
    return 0;
}
C
${CC:-cc} -std=gnu11 -O1 -w -Ibuild/gen -Ifirmware/src -Itests -DCZ_FACTORY_RAW -o "$out/check" "$out/check.c" -lm
"$out/check" > "$out/result.log"
grep '^cr_di_sound_check:' "$out/result.log"
