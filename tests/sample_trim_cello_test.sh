#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Host test for trimmed flute and C CELLO sample variants (tools/gen_samples.py + eng_sample.c).
set -eu
cd "$(dirname "$0")/.."

if [ -z "${FMEL_TAPES:-}" ]; then
    for cand in \
        ../fmel-1/firmware/gen/mel_tapes.h \
        ../fmel-1/firmware/gen/mel_tapes.h
    do
        if [ -f "$cand" ]; then
            export FMEL_TAPES="$cand"
            break
        fi
    done
fi

if [ ! -f build/gen/felucca_tables.h ]; then
    python3 -c 'import sys; sys.path.insert(0, "tools"); import build; build.configure_profile(True); build.generate()' >/dev/null
fi

out=$(mktemp -d "${TMPDIR:-/tmp}/sample-trim-cello.XXXXXX")
trap 'rm -rf "$out"' EXIT
mkdir -p "$out/gen"

python3 - "$out/fixture.c" <<'PY'
import os
import sys
from pathlib import Path
from unittest.mock import patch

sys.path.insert(0, "tools")
import gen_samples

# 1. Invalid environment variable values are rejected.
for bad_env in ({"DI_FLUTE_TRIM": "2"}, {"DI_CELLO_KEYS": "3"}, {"DI_CELLO_KEYS": "9"}, {"DI_CELLO_TRIM": "yes"}):
    with patch.dict(os.environ, bad_env, clear=False):
        try:
            gen_samples.main("/tmp/unused_bad_env.h")
        except ValueError:
            continue
        raise AssertionError(f"accepted invalid env {bad_env}")

# 2. Default behavior matches baseline (2 sets, 11 zones, 79232 B ADPCM).
default_h = Path(sys.argv[1]).parent / "gen/default_samples.h"
with patch.dict(os.environ, {"DI_FLUTE_TRIM": "0", "DI_CELLO_KEYS": "0"}, clear=False):
    gen_samples.main(default_h)
text = default_h.read_text()
assert "SMP_DATA[79232]" in text, "default ADPCM size changed"
assert "#define SMP_NSETS 2" in text, "default set count changed"

# 3. Fixture C source without duplicate main().
Path(sys.argv[1]).write_text(
    Path("tests/cr_di_settings_test.c").read_text().replace("int main(void)", "int existing_settings_test_main(void)")
)
PY

cat > "$out/check.c" <<'C'
#include "fixture.c"
#include <math.h>

/* PCM hashes captured from the unmodified c66e94ae renderer. */
static void check_dry(void)
{
    for (unsigned set = 0; set < SMP_NSETS; set++) {
        track_t t = {0};
        t.p[P_E5] = set;
        t.block_frames = CTL;
        t.p[P_E4] = 127;
        voice_t v = {.note = 60};
        sample_note_on(&t, &v);
        vmod_t m = {.pitch16 = 60 * 16, .amp0 = 32767, .amp1 = 32767};
        uint32_t hash = 2166136261u;
        for (unsigned block = 0; block < 1024; block++) {
            int32_t audio[CTL] = {0};
            ENG_SAMPLE.block(&t);
            sample_render(&t, &v, audio, CTL, &m);
            ENG_SAMPLE.post(&t, audio, CTL, 1);
            for (unsigned i = 0; i < CTL; i++)
                hash = (hash ^ (uint32_t)audio[i]) * 16777619u;
        }
        const uint32_t golden[] = {4053465939u, 1875963613u,
                                   EXPECTED_CELLO_KEYS == 5 ? 3607239575u : 3297548103u};
        assert(hash == golden[set]);
    }
}

/* A freshly primed decoder exposes its exact unsigned Q16 step after one frame. */
static unsigned rendered_step(track_t *t, unsigned note, int pitch16, int fine)
{
    voice_t v = {.note = note};
    vmod_t m = {.pitch16 = pitch16, .fine = fine};
    int32_t out = 0;
    sample_note_on(t, &v);
    sample_render(t, &v, &out, 1, &m);
    return (v.ph[0] - 1u) * 65536u + v.ph[1];
}

static void check_wow(void)
{
    for (int knob = 64; knob <= 127; knob += 63) {
        track_t solo = {0}, chord = {0};
        solo.p[P_E0] = chord.p[P_E0] = knob;
        solo.p[P_E5] = chord.p[P_E5] = 1;
        unsigned dry = rendered_step(&solo, 62, 62 * 16, 0);
        double low = 0, high = 0;
        for (unsigned frames = 0; frames < 15 * FS; frames += solo.block_frames) {
            solo.block_frames = chord.block_frames = frames % 3 ? CTL : CTL / 2;
            ENG_SAMPLE.block(&solo);
            ENG_SAMPLE.block(&chord);
            unsigned step = rendered_step(&solo, 62, 62 * 16, 0);
            /* All three flute zone roots share the same native rate. */
            for (unsigned note = 56; note <= 68; note += 6)
                assert(rendered_step(&chord, note, note * 16, 0) == step);
            double cents = 1200 * log2((double)step / dry);
            low = fmin(low, cents);
            high = fmax(high, cents);
        }
        double min_peak = knob == 64 ? 10 : 44, max_peak = knob == 64 ? 13 : 50;
        printf("WOW %d: %.2f to %+.2f cents\n", knob, low, high);
        assert(-low >= min_peak && -low <= max_peak && high >= min_peak && high <= max_peak);
    }

    track_t t = {0};
    unsigned base = rendered_step(&t, 60, 60 * 16, 0);
    t.p[P_E2] = 50;
    assert(rendered_step(&t, 60, 60 * 16, 0) > base);
    t.p[P_E2] = -50;
    assert(rendered_step(&t, 60, 60 * 16, 0) < base);
    t.p[P_E2] = 0;
    t.p[P_E3] = 63;
    assert(rendered_step(&t, 60, 60 * 16, 0) == base);
    t.p[P_E1] = 24;
    t.p[P_E2] = 50;
    for (unsigned set = 0; set < SMP_NSETS; set++) {
        t.p[P_E5] = set;
        for (unsigned note = 0; note <= 127; note++) {
            for (int bend = -32; bend <= 32; bend++) {
                int pitch = note * 16 + bend;
                t.p[P_E0] = 0;
                unsigned dry = rendered_step(&t, note, pitch, 0);
                t.p[P_E0] = 127;
                t.motor.wave = 32767;
                unsigned up = rendered_step(&t, note, pitch, 0);
                t.motor.wave = -32767;
                unsigned down = rendered_step(&t, note, pitch, 0);
                assert(up <= 65536 && down <= dry && up >= dry && up - dry == dry - down);
            }
        }
    }
}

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

/* Exercise the actual part post hook with coherent tones and the maximum
 * possible 16-voice sum. Measure after transients have settled. */
static double filter_gain(int pos, double hz)
{
    track_t t = {0};
    t.p[P_E3] = pos;
    double dry = 0, wet = 0;
    for (unsigned frame = 0; frame < 32768; frame += CTL) {
        int32_t buf[CTL];
        for (unsigned i = 0; i < CTL; i++) {
            buf[i] = lround(32000 * sin(2 * M_PI * hz * (frame + i) / FS));
            if (frame >= 16384)
                dry += (double)buf[i] * buf[i];
        }
        ENG_SAMPLE.post(&t, buf, CTL, 1);
        if (frame >= 16384)
            for (unsigned i = 0; i < CTL; i++)
                wet += (double)buf[i] * buf[i];
    }
    return sqrt(wet / dry);
}

static void check_filter(void)
{
    assert(filter_gain(-64, 50) > .98 && filter_gain(-64, 8000) < .002);
    assert(filter_gain(63, 50) < .002 && filter_gain(63, 8000) > .97);
    track_t t = {0};
    int32_t prev = 0, dry_prev = 0, jump = 0, dry_jump = 0;
    unsigned frame = 0;
    for (int pos = -64; pos <= 63; pos++) {
        t.p[P_E3] = pos;
        for (unsigned block = 0; block < (pos == -64 ? 128u : 2u); block++) {
            int32_t buf[CTL];
            for (unsigned i = 0; i < CTL; i++, frame++) {
                /* Rearticulated two-harmonic tone, with a 256-frame decay. */
                double envelope = 1.0 - (frame % 256) / 512.0;
                buf[i] = lround(envelope * (20000 * sin(2 * M_PI * (frame + .5) / 32)
                                + 5000 * sin(2 * M_PI * (frame + .5) / 8)));
                int d = abs(buf[i] - dry_prev);
                if (d > dry_jump) dry_jump = d;
                dry_prev = buf[i];
            }
            ENG_SAMPLE.post(&t, buf, CTL, 1);
            for (unsigned i = 0; i < CTL; i++) {
                int d = abs(buf[i] - prev);
                if (d > jump) jump = d;
                prev = buf[i];
            }
        }
    }
    printf("FILT sweep peak step %d (dry %d)\n", jump, dry_jump);
    assert(jump <= dry_jump);
    const int full = 2 * NVOICE * VOICE_FS;
    uint32_t rng = 1;
    for (int pos = -64; pos <= 63; pos++) {
        t.p[P_E3] = pos;
        for (unsigned block = 0; block < 2048; block++) {
            int32_t buf[CTL];
            for (unsigned i = 0; i < CTL; i++) {
                rng = rng * 1664525u + 1013904223u;
                buf[i] = block < 512 ? ((rng >> 31) ? full : -full) : block < 1024 ? full : 0;
            }
            ENG_SAMPLE.post(&t, buf, CTL, NVOICE);
            for (unsigned i = 0; i < CTL; i++) {
                assert(buf[i] > -3 * full && buf[i] < 3 * full);
                if (block == 2047)
                    assert(abs(buf[i]) <= 1);
            }
        }
    }
}

static int32_t release_step(int filt, unsigned note, unsigned hold)
{
    track_t *t = &trk[0];
    int32_t audio[CTL + 1] = {0}, peak = 0;
    const unsigned rest = hold + 3;  /* REL=0 renders three release blocks. */
    const unsigned limit = rest + SAMPLE_FILTER_TAIL_BLOCKS;
    memset(t, 0, sizeof *t);
    t->engine = t->eng_req = ENGI_SAMPLE;
    t->p[P_SUS] = t->p[P_E4] = 127;
    t->p[P_REL] = 0;
    t->p[P_E3] = filt;
    trk_note_on(t, note, 100);
    unsigned block;
    for (block = 0; block < limit; block++) {
        if (block == hold)
            trk_note_off(t, note);
        audio[0] = audio[CTL];
        unsigned mixed = track_render(t, audio + 1, CTL);
        int32_t step = max_movement(audio, 1, NELEM(audio));
        if (block >= hold && step > peak)
            peak = step;
        if (!mixed)
            break;
    }
    assert(block < limit && peak > 0);
    assert(filt ? block > rest : block == rest);
    assert(t->dj.position == filt && !t->dj.x1 && !t->dj.x2 &&
           !t->dj.y1 && !t->dj.y2 && !t->dj.error);
    return peak;
}

static void check_filter_release(void)
{
    const int filt[] = {-64, 9};
    const unsigned note[] = {50, 36};
    /* Release at phases with enough stored energy to expose an abrupt cut. */
    const unsigned hold[] = {100, 174};
    for (unsigned i = 0; i < NELEM(filt); i++) {
        int32_t dry = release_step(0, note[i], hold[i]);
        int32_t wet = release_step(filt[i], note[i], hold[i]);
        printf("FILT %d peak release step %d (dry %d)\n", filt[i], wet, dry);
        assert(wet <= dry);
    }
}

static void check_filter_load(void)
{
    track_t *t = &trk[0];
    di_song_t sample, va;
    const unsigned vibe = cr_di_sound_find_factory(ENGI_SAMPLE, 0);
    const unsigned organ = cr_di_sound_find_factory(ENGI_VA, 15);
    const __typeof__(t->dj) clean = {0};
    const __typeof__(t->dj) charged = {.position = -64, .x1 = 500, .x2 = 250,
                                     .y1 = 600, .y2 = 700, .error = 8, .tail_blocks = 2};

    emu_flash_open();
    cr_bank_boot();
    power_on();
    cr_ui_init();
    cr_di_sound_select(0, vibe);
    engine_block(t);
    cu_di_song_capture(&sample);
    cr_di_sound_select(0, organ);
    engine_block(t);
    cu_di_song_capture(&va);

    cu_di_song_apply(&sample);
    assert(t->engine == ENGI_SAMPLE);
    t->dj = charged;
    cu_di_song_apply(&va);
    assert(t->engine == ENGI_VA && !memcmp(&t->dj, &clean, sizeof clean));
    cu_di_song_apply(&sample);
    assert(t->engine == ENGI_SAMPLE && !memcmp(&t->dj, &clean, sizeof clean));

    t->dj = charged;
    t->eng_req = ENGI_VA;
    engine_block(t);
    assert(t->engine == ENGI_VA && !memcmp(&t->dj, &clean, sizeof clean));
    t->dj = charged;
    t->eng_req = ENGI_SAMPLE;
    engine_block(t);
    assert(t->engine == ENGI_SAMPLE && !memcmp(&t->dj, &clean, sizeof clean));
}

int main(void)
{
    check_filter();
    check_filter_release();
    check_dry();
    check_wow();
    check_filter_load();
    assert(SMP_NSETS == 3);
    assert(!strcmp(SMP_SETS[0].name, "D VIBES"));
    assert(!strcmp(SMP_SETS[1].name, "A FLUTE"));
    assert(!strcmp(SMP_SETS[2].name, "C CELLO"));
    assert(SMP_SETS[2].nz == EXPECTED_CELLO_KEYS);

    track_t t = {0};
    t.p[P_E4] = 127;

    /* Verify every set's zone coverage and >3 loop holds on every zone. */
    for (unsigned si = 0; si < SMP_NSETS; si++) {
        const smp_set_t *set = &SMP_SETS[si];
        unsigned next_key = 0;
        t.p[P_E5] = (int16_t)si;
        for (unsigned zi = 0; zi < set->nz; zi++) {
            unsigned k = set->z0 + zi;
            const smp_zone_t *z = &SMP_ZONES[k];
            int root = z->root16 / 16;
            assert(z->lo == next_key && z->lo <= root && root <= z->hi && z->hi <= 127);
            next_key = (unsigned)z->hi + 1u;
            assert(z->ls > 0 && z->ls < z->n);
            if ((si == 1 && EXPECTED_FLUTE_TRIM) || (si == 2 && EXPECTED_CELLO_TRIM))
                assert(z->n - z->ls >= 3308u); /* >= 0.3 s at 11025 Hz */

            voice_t v = {.active = 1, .gate = 1, .note = (uint8_t)root};
            vmod_t m = {.pitch16 = (int16_t)(root * 16), .amp0 = 32767, .amp1 = 32767};
            unsigned frames = 4u * z->n * 3u + 4096u;
            unsigned wraps = 0, wrap_at[64];
            int32_t loop_sample = 0;
            int32_t *held = calloc(frames, sizeof(*held));
            assert(held);

            sample_note_on(&t, &v);
            assert(!v.s[6] && (unsigned)v.s[4] == k);
            for (unsigned i = 0; i < frames; i++) {
                unsigned pos = v.ph[0];
                sample_render(&t, &v, held + i, 1, &m);
                if (!wraps && v.ph[0] == z->ls + 1u)
                    loop_sample = v.s[3];
                if (v.ph[0] < pos) {
                    assert(v.ph[0] == z->ls + 1u && v.s[3] == loop_sample);
                    assert(wraps < NELEM(wrap_at));
                    wrap_at[wraps++] = i;
                }
            }
            assert(v.active && v.gate && wraps >= 3u);
            for (unsigned w = 0; w < wraps; w++) {
                unsigned at = wrap_at[w];
                assert(at >= 64u && at + 69u < frames);
                int32_t seam = max_movement(held, at + 1u, at + 5u);
                int32_t before = max_movement(held, at - 64u, at + 1u);
                int32_t after = max_movement(held, at + 5u, at + 69u);
                assert(seam <= (before > after ? before : after));
            }
            assert(max_movement(held, frames - 1024u, frames) > 0);
            free(held);
        }
        assert(next_key == 128u);
    }

    /* Verify every MIDI key 0..127 maps cleanly on C CELLO and stays non-silent. */
    t.p[P_E5] = 2;
    for (int note = 0; note <= 127; note++) {
        voice_t v = {.active = 1, .gate = 1, .note = (uint8_t)note};
        vmod_t m = {.pitch16 = (int16_t)(note * 16), .amp0 = 32767, .amp1 = 32767};
        int32_t buf[2048] = {0};
        sample_note_on(&t, &v);
        assert(!v.s[6]);
        const smp_zone_t *z = &SMP_ZONES[v.s[4]];
        assert(note >= z->lo && note <= z->hi);
        for (unsigned i = 0; i < NELEM(buf); i += CTL)
            sample_render(&t, &v, buf + i, CTL, &m);
        assert(max_movement(buf, 1u, NELEM(buf)) > 0);
    }

    printf("sample_trim_cello_test: flute_trim=%d cello_keys=%d cello_trim=%d passed (%u zones, %u B ADPCM)\n",
           EXPECTED_FLUTE_TRIM, EXPECTED_CELLO_KEYS, EXPECTED_CELLO_TRIM,
           (unsigned)NELEM(SMP_ZONES), (unsigned)sizeof(SMP_DATA));
    return 0;
}
C

profile_flags=$(DESERT_ISLAND=1 python3 -c 'import sys; sys.path.insert(0, "tools"); import build; print(build.host_profile_flags())')

for cfg in "1 4 1" "1 5 1" "1 6 1" "0 5 0"; do
    set -- $cfg
    ft=$1 ck=$2 ct=$3
    DI_FLUTE_TRIM=$ft DI_CELLO_KEYS=$ck DI_CELLO_TRIM=$ct \
        python3 tools/gen_samples.py "$out/gen/felucca_samples.h" >/dev/null
    ${CC:-cc} $profile_flags -std=gnu11 -O1 -w \
        -DEXPECTED_FLUTE_TRIM=$ft -DEXPECTED_CELLO_KEYS=$ck -DEXPECTED_CELLO_TRIM=$ct \
        -I"$out/gen" -Ibuild/gen -Ifirmware/src -Itests -DCZ_FACTORY_RAW \
        -o "$out/check_${ft}_${ck}_${ct}" "$out/check.c" -lm
    "$out/check_${ft}_${ck}_${ct}"
done
