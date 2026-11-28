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

int main(void)
{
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
        t.p[P_E0] = (int16_t)si;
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
    t.p[P_E0] = 2;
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
