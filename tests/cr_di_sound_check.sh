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
    assert(!strcmp(psnd[0].name, psnd[1].name));
    for (b = 0; b < cr_di_sound_banks(); b++) {
        uint32_t e = cr_di_sound_engine(b);
        char name[32];
        n = cr_di_sound_count(b);
        assert(n);
        cr_di_sound_name(b, 0, name, sizeof name);
        assert(!strncmp(name, "01 ", 3));
        printf("cr_di_sound_check: bank %u %s (%u presets), first %s\n",
               b + 1u, ENGINES[e]->name, n, name);
        for (k = 0; k < n; k++) {
            uint32_t pos = cr_di_sound_pool_pos(b, k);
            pool_ent_t ent = pool_entry(e, pos);
            assert(pos && ent.kind == PK_FACTORY);
            assert(!cr_di_sound_is_bass(ENGINES[e]->presets[ent.fk].name));
            if (k) assert(pos > cr_di_sound_pool_pos(b, k - 1));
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
    puts("cr_di_sound_check: defaults, shared bank order, bass filtering and actual gated poly/mono voices passed");
    return 0;
}
C
${CC:-cc} -std=gnu11 -O1 -w -Ibuild/gen -Ifirmware/src -Itests -DCZ_FACTORY_RAW -o "$out/check" "$out/check.c" -lm
"$out/check" > "$out/result.log"
grep '^cr_di_sound_check:' "$out/result.log"
