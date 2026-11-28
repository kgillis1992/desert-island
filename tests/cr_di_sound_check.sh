#!/bin/sh
# Native firmware harness; RAM flash and fictional MIDI notes only.
set -eu
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/cr-di-sound.XXXXXX")
trap 'rm -rf "$out"' EXIT
python3 - "$out/fixture.c" <<'PY'
from pathlib import Path
import sys
sys.path.insert(0, "tools")
from gen_samples import validate_vibe_ranges

for ranges in ([(1, 127)], [(0, 126)], [(0, 40), (42, 127)],
               [(0, 40), (40, 127)], [(0, 40), (41, 39), (40, 127)]):
    try:
        validate_vibe_ranges(ranges)
    except ValueError:
        continue
    raise AssertionError(f"accepted invalid vibe zones {ranges}")
validate_vibe_ranges([(0, 40), (41, 127)])
Path(sys.argv[1]).write_text(Path('tests/cr_di_settings_test.c').read_text().replace(
    'int main(void)', 'int existing_settings_test_main(void)'))
PY
cat > "$out/check.c" <<'C'
#include "fixture.c"
#include <math.h>

static int32_t max_movement(const int32_t *audio, unsigned from, unsigned to)
{
    int32_t peak = 0;
    for (unsigned i = from; i < to; i++) {
        int32_t movement = abs(audio[i] - audio[i - 1]);
        if (movement > peak)
            peak = movement;
    }
    return peak;
}

static void check_samples(void)
{
    static const int roots[] = {47,55,63,71,77,44,50,56,62,68,74};
    static const unsigned starts[] = {4096,4096,4096,4096,4096,6400,6656,7168,6400,7168,6912};
    track_t t = {0};
    t.p[P_E4] = 127;
    /* D VIBES and A FLUTE are the first 11 zones; a cello set (DI_CELLO_KEYS) adds more after them. */
    assert(NELEM(SMP_ZONES) >= NELEM(roots) && SMP_NSETS == 2 + SMP_HAS_CELLO);
    for (unsigned k = 0; k < NELEM(roots); k++) {
        voice_t v = {.active = 1, .gate = 1, .note = roots[k]};
        vmod_t m = {.pitch16 = roots[k] * 16, .amp0 = 32767, .amp1 = 32767};
        int32_t audio[8192] = {0};
        t.p[P_E5] = k >= 5;
        sample_note_on(&t, &v);
        assert(v.s[4] == k && SMP_ZONES[k].root16 == m.pitch16);
        for (unsigned i = 0; i < NELEM(audio); i += CTL)
            sample_render(&t, &v, audio + i, CTL, &m);

        /* Estimate the period after the attack. Normalization handles decay. */
        double period = FS / (440.0 * exp2((roots[k] - 69) / 12.0));
        double best = -1;
        unsigned lag_best = 0;
        for (unsigned lag = (unsigned)(period * .75); lag <= period * 1.33; lag++) {
            double xx = 0, yy = 0, xy = 0;
            for (unsigned i = 2048; i < 7168; i++) {
                double x = audio[i], y = audio[i + lag];
                xx += x*x; yy += y*y; xy += x*y;
            }
            assert(xx > 0 && yy > 0);
            double corr = xy / sqrt(xx * yy);
            if (corr > best) { best = corr; lag_best = lag; }
        }
        printf("cr_di_sound_check: zone %u MIDI %d measured %.1f Hz (correlation %.2f)\n",
               k, roots[k], (double)FS / lag_best, best);
        assert(best > .65 && fabs(lag_best / period - 1) < .03);

        const smp_zone_t *z = &SMP_ZONES[k];
        if (!(T_FLUTE_TRIM && k >= 5))               /* DI_FLUTE_TRIM moves the flute's loop starts */
            assert(z->ls == starts[k]);
        /* The root plays at one source sample per four output frames. */
        unsigned frames = 4 * z->n * 3 + 1024, first_wrap = 0, wraps = 0;
        int32_t *held = calloc(frames, sizeof(*held));
        assert(held);
        int32_t loop_sample = 0;
        sample_note_on(&t, &v);
        for (unsigned i = 0; i < frames; i++) {
            unsigned pos = v.ph[0];
            sample_render(&t, &v, held + i, 1, &m);
            if (!wraps && v.ph[0] == z->ls + 1)
                loop_sample = v.s[3];
            if (v.ph[0] < pos) {
                assert(v.ph[0] == z->ls + 1 && v.s[3] == loop_sample);
                if (!wraps)
                    first_wrap = i;
                wraps++;
            }
        }
        assert(v.active && v.gate && wraps >= 3);
        /* At a wrap, interpolating from the last sample to the first
         * takes four frames. Compare their largest jump with both sides. */
        int32_t seam = max_movement(held, first_wrap + 1, first_wrap + 5);
        int32_t before = max_movement(held, first_wrap - 64, first_wrap + 1);
        int32_t after = max_movement(held, first_wrap + 5, first_wrap + 69);
        assert(seam <= (before > after ? before : after));
        assert(max_movement(held, frames - 1024, frames) > 0);
        int32_t gain = sample_amp(&t, &v, 32767);
        if (k < 5) {
            double expected_gain = exp(-(double)z->decay * (frames / 4 - z->peak) / (1 << 24));
            assert(z->decay && fabs(gain / 32767.0 - expected_gain) < .002);
        } else
            assert(gain == 32767);
        printf("cr_di_sound_check: MIDI %d held %u frames, %u wraps, seam step %d (nearby %d/%d)\n",
               roots[k], frames, wraps, seam, before, after);
        free(held);
    }

    /* Recover the actual Q16 increment from a single rendered frame. */
    for (int pitch = 0; pitch <= 127; pitch += 127)
        for (int fine = -9; fine <= 9; fine += 9) {
            voice_t v = {.active = 1, .note = 74};
            vmod_t m = {.pitch16 = pitch * 16 + 1, .fine = fine};
            int32_t out = 0;
            t.p[P_E1] = pitch ? 24 : -24;
            sample_note_on(&t, &v);
            sample_render(&t, &v, &out, 1, &m);
            double step = 16384 * exp2((m.pitch16 / 16.0 + t.p[P_E1] - 74) / 12)
                                * (1 + fine / 4096.0);
            step = fmin(step, 65536.0);
            assert(fabs((v.ph[0] - 1) * 65536.0 + v.ph[1] - step) <= 1 + step * .00025);
        }
}

static void check_flute_release(void)
{
    const unsigned note = 62;
    track_t *t = &trk[0];
    int32_t audio[CTL];
    cr_di_sound_select(0, cr_di_sound_find_factory(ENGI_SAMPLE, 1));   /* Flute 1: A FLUTE is sample set 1 */
    assert(t->eng_req == ENGI_SAMPLE && t->preset == 1);
    assert(!strcmp(psnd[0].name, "Flute 1"));
    t->engine = t->eng_req;
    cr_di_note_on(0, note, 100);
    voice_t *v = &t->v[0];
    assert(v->active && v->gate && v->note == note);
    const smp_zone_t *z = &SMP_ZONES[v->s[4]];
    /* Release one block before the seam and let the real envelope run. */
    for (unsigned i = CTL; i < 4 * z->n; i += CTL)
        track_render(t, audio, CTL);
    assert(v->ph[0] < z->n && v->ph[0] + CTL / 4 >= z->n);
    cr_di_note_off(0, note);
    assert(!v->gate && v->active && v->stage == 3);
    track_render(t, audio, CTL);
    assert(v->active && v->ph[0] >= z->ls + 1 && v->ph[0] <= z->ls + CTL / 4);
    assert(max_movement(audio, 1, CTL) > 0);
    for (unsigned i = 0; i < FS && v->active; i += CTL)
        track_render(t, audio, CTL);
    assert(!v->active);
    assert(track_render(t, audio, CTL) == 0);
    for (unsigned i = 0; i < CTL; i++)
        assert(audio[i] == 0);
    printf("cr_di_sound_check: Flute 1 releases across a loop seam and reaches silence\n");
}

int main(void)
{
    uint32_t b, l, k, n, gated;
    check_samples();
    emu_flash_open(); cr_bank_boot(); power_on(); cr_ui_init();
    assert(cr_di_sound_index_of(0) == 0u && cr_di_sound_index_of(1) == 0u);
    assert(!strcmp(psnd[0].name, "Organ 1"));
    assert(!strcmp(psnd[0].name, psnd[1].name));
    check_flute_release();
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
        {ENGI_VA, 15, "ORGANISH"},
        {ENGI_CZ, 33, "JAZZ ORGAN 1"},
        {ENGI_CZ, 34, "JAZZ ORGAN 2"},
        {ENGI_CZ, 35, "PIPE ORGAN 1"},
        {ENGI_CZ, 36, "PIPE ORGAN 2"},
        {ENGI_WHEEL, 0, "FULL ORGAN"},
        {ENGI_WHEEL, 1, "JAZZ PERC"},
        {ENGI_WHEEL, 2, "GOSPEL"},
        {ENGI_WHEEL, 3, "SOFT FLUTE"},
        {ENGI_WHEEL, 4, "ROCK DRIVE"},
        {ENGI_CZ, 26, "PIANO 2"},
        {ENGI_CZ, 28, "ELEC.PIANO"},
        {ENGI_SAMPLE, 0, "D VIBES"},
        {ENGI_CZ, 42, "VIBRAPHONE"},
        {ENGI_VA, 0, "LUSH PAD"},
        {ENGI_VA, 1, "WARM PAD"},
        {ENGI_VA, 2, "GLASS PAD"},
        {ENGI_VA, 13, "SWEEP PAD"},
        {ENGI_VA, 20, "MORPH PAD"},
        {ENGI_CZ, 61, "SWEEP 2"},
#if SMP_HAS_CELLO
        {ENGI_SAMPLE, SMP_CELLO_SET, "C CELLO"},
#endif
        {ENGI_VA, 3, "SLOW STRINGS"},
        {ENGI_CZ, 4, "STRINGS 1"},
        {ENGI_CZ, 5, "STRINGS 2"},
        {ENGI_CZ, 6, "STRINGS 3"},
        {ENGI_CZ, 7, "STRINGS 4"},
        {ENGI_CZ, 19, "CELLO"},
        {ENGI_CZ, 50, "FAT ENSEMBLE"},
        {ENGI_VA, 6, "SOFT BRASS"},
        {ENGI_CZ, 1, "BRASS 1"},
        {ENGI_CZ, 2, "BRASS 2"},
        {ENGI_CZ, 3, "BRASS 3"},
        {ENGI_CZ, 17, "BRASS 4"},
        {ENGI_VA, 10, "SOFT LEAD"},
        {ENGI_CZ, 53, "SYNTH.LEAD 2"},
        {ENGI_CZ, 54, "SYNTH.LEAD 3"},
        {ENGI_CZ, 55, "SYNTH.LEAD 4"},
        {ENGI_SAMPLE, 1, "A FLUTE"},
        {ENGI_CZ, 20, "FLUTE"},
        {ENGI_CZ, 21, "WHISTLE"},
        {ENGI_CZ, 23, "RECORDER"},
        {ENGI_VA, 14, "SOFT AAH"},
        {ENGI_CZ, 38, "VOICE 1"},
        {ENGI_CZ, 39, "VOICE 2"},
        {ENGI_CZ, 40, "VOICE 3"},
        {ENGI_VA, 7, "POLY KEYS"},
        {ENGI_VA, 8, "PWM KEYS"},
        {ENGI_VA, 11, "HOLLOW"},
    };
    static const unsigned counts[] = {10, 2, 2, 6, 7 + SMP_HAS_CELLO, 5, 4, 4, 4, 3};
    static const char *const groups[] = {"Organ", "Piano", "Vibe", "Pad", "Strings",
                                         "Brass", "Lead", "Flute", "Choir", "Synth"};
    unsigned idx = 0;
    assert(cr_di_sound_total() == 47u + SMP_HAS_CELLO && cr_di_sound_total() == NELEM(expected));
    assert(NELEM(cr_di_sound_groups) == NELEM(groups));
    assert(cr_di_sound_banks() == 4u && NENG_SHOWN == 4u);
    assert(ENGI_SAMPLE == 4u && ENGI_FM6 == 12u && ENGI_QUAD == 15u);
    assert(!eng_ok(ENGI_FM6) && !eng_ok(ENGI_QUAD) && !eng_ok(ENGI_PROPHET) && !eng_ok(ENGI_GRAIN));
    for (unsigned g = 0; g < NELEM(counts); g++) {
        for (unsigned n = 1; n <= counts[g]; n++, idx++) {
            uint32_t bank, preset;
            char name[32], label[48];
            assert(cr_di_sound_at(idx, &bank, &preset));
            assert(cr_di_sound_engine(bank) == expected[idx].engine);
            assert(expected[idx].engine != ENGI_FM6 && expected[idx].engine != ENGI_QUAD);
            pool_ent_t ent = pool_entry(expected[idx].engine, cr_di_sound_pool_pos(bank, preset));
            assert(ent.kind == PK_FACTORY && ent.fk == expected[idx].preset);
            assert(!strcmp(ENGINES[expected[idx].engine]->presets[ent.fk].name, expected[idx].name));
            snprintf(name, sizeof name, "%s %u", groups[g], n);
            for (l = 0; l < 2; l++) {
                if (!idx) cr_di_sound_select(l, 0);
                else cr_di_sound_step(l, 1);
                assert(cr_di_sound_index_of(l) == idx);
                assert(trk[l].eng_req == expected[idx].engine && trk[l].preset == expected[idx].preset);
                if (trk[l].eng_req == ENGI_SAMPLE) {
                    voice_t v = {.note = 60};
                    sample_note_on(&trk[l], &v);
                    const smp_set_t *set = &SMP_SETS[expected[idx].preset];
                    assert(trk[l].p[P_E0] == 0 && trk[l].p[P_E5] == expected[idx].preset);
                    assert(v.s[4] >= set->z0 && v.s[4] < set->z0 + set->nz);
                }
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
        assert(cr_di_sound_index_of(l) == 5u);
        assert(!strcmp(psnd[l].name, "Organ 6"));
    }
    /* Navigation still advances when querying the currently loaded identity
     * would report a stale preset. */
    for (l = 0; l < 2; l++) {
        unsigned start = NELEM(expected) - 4;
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
    cr_di_sound_select(0, NELEM(expected) - 4);               /* Choir 4 */
    cr_di_sound_select(1, NELEM(expected) - 1);
    trk[0].p[P_ATK] = 17;
    css_capture(&saved);
    cr_di_sound_select(0, 0);
    cr_di_sound_select(1, 0);
    css_apply(&saved);
    assert(cr_di_sound_index_of(0) == NELEM(expected) - 4 && cr_di_sound_index_of(1) == NELEM(expected) - 1);
    assert(trk[0].p[P_ATK] == 17);
    assert(!strcmp(psnd[0].name, "Choir 4") && !strcmp(psnd[1].name, "Synth 3"));
    printf("cr_di_sound_check: %u mapped entries, saved patches, pending/refused-load navigation, defaults, bass filtering and gated voices passed\n", (unsigned)NELEM(expected));
    return 0;
}
C
. tests/cr_di_profile.sh
${CC:-cc} $profile_flags -DT_FLUTE_TRIM="${DI_FLUTE_TRIM:-1}" -std=gnu11 -O1 -w -Ibuild/gen -Ifirmware/src -Itests -DCZ_FACTORY_RAW -o "$out/check" "$out/check.c" -lm
"$out/check" > "$out/result.log"
grep '^cr_di_sound_check:' "$out/result.log"
