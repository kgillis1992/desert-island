#!/bin/sh
# Verify Desert Island shared sound list, 1-based numbering, bass removal, and non-blank sound editor.
set -eu
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/cr-di-final-sounds.XXXXXX")
trap 'rm -rf "$out"' EXIT

python3 - "$out/fixture.c" <<'PY_FIXTURE'
from pathlib import Path
import sys
Path(sys.argv[1]).write_text(Path('tests/cr_di_settings_test.c').read_text().replace(
    'int main(void)', 'int existing_settings_test_main(void)'))
PY_FIXTURE

cat > "$out/check.c" <<'C'
#include "fixture.c"

/* Count text pixels only: a filled panel or loading screen must not pass. */
static unsigned text_pixels(int x0, int y0, int w, int h, uint16_t background)
{
    unsigned fg = 0;
    uint16_t bg = swap16(background);
    for (int y = y0; y < y0 + h; y++)
        for (int x = x0; x < x0 + w; x++)
            if (emu_hal.lcd[y * 240 + x] != bg)
                fg++;
    return fg;
}

static void assert_editor_rows_drawn(uint32_t layer, const char *expect_name)
{
    cr_screen_t s;
    cu_di_last_layer = (uint8_t)layer;
    /* Exercise EDIT input after boot so neither splash nor idle loading wins. */
    fm1_ms = cu_boot_ms + CR_SPLASH_MS + 1u;
    cu_btn_press(BT_EDIT);
    cu_btn_release(BT_EDIT);
    assert(cu.page == PG_EDIT);
    assert(ce.part == (layer & 1u));
    assert(cu.last_input != cu_boot_ms);
    memset(&s, 0, sizeof s);
    cr_build_screen(&s, cu_now());
    assert(s.n_rows > 0u);
    assert(s.kind == CR_K_PARAMS || s.kind == CR_K_EDIT8 ||
           s.kind == CR_K_STACK || s.kind == CR_K_FREE);
    if (expect_name)
        assert(!strcmp(psnd[layer & 1u].name, expect_name));
    memset(emu_hal.lcd, 0, sizeof emu_hal.lcd);
    cr_ui_draw();
    assert(cu_scr.kind == s.kind);
    /* Each row must contain its label and value, excluding borders/gauges. */
    for (int c = 0; c < 4; c++) {
        int ry = 32 + c * 44;
        uint32_t r = s.active < s.n_rows ? s.active : 0u;
        uint16_t bg = s.hot_r == r + 1u && s.hot_c == (uint32_t)c ? CR_TH_WIN_SEL : CR_TH_WIN_BG;
        unsigned labels = text_pixels(22, ry + 4, 82, 20, bg);
        unsigned values = text_pixels(112, ry + 4, 114, 20, bg);
        if (labels <= 10u || values <= 5u)
            fprintf(stderr, "editor %s layer %u kind %u row %d: label=%u value=%u\n",
                    psnd[layer].name, (unsigned)layer, (unsigned)s.kind, c, labels, values);
        assert(labels > 10u);
        assert(values > 5u);
    }
    cu.page = PG_NONE;
}

int main(void)
{
    cr_di_screen_t hs;
    uint32_t nb, total, b, p, idx, l, organ_idx, wheel_idx;
    char lbl0[40], lbl1[40], cname0[32], cname1[32], expected_lbl[40];

    emu_flash_open();
    cr_bank_boot();
    power_on();
    cr_ui_init();

    /* 1. Start on preset 1 for each layer at boot. */
    cu_di_home_state(&hs);
    for (l = 0; l < 2u; l++) {
        assert(cr_di_sound_pos(l) == 1u);
        assert(cr_di_layer_get(&cr_di_layers, l, CR_DI_SOUND) == 1);
        assert(hs.sound_pos[l] == 1u);
        assert(hs.sound_total[l] == cr_di_sound_total());
        cu_di_sound_label(l, lbl0, sizeof lbl0);
        assert(!strncmp(lbl0, "1/", 2));
        assert(!cr_di_sound_is_bass(psnd[l].name));
        assert(strcmp(ENGINES[trk[l].eng_req]->name, "BASS") != 0);
    }

    /* 2. Walk the entire shared sound list on both Chord (EN_PRESET) and Lead (EN_ALGO)
     * and verify identical banks, identical preset order, 1..N numbering, and no bass tones. */
    nb = cr_di_sound_banks();
    assert(nb == 4u);
    total = cr_di_sound_total();
    assert(total == 47u + SMP_HAS_CELLO);   /* 47 without the sampled cello, 48 with it as Strings 1 */

    cr_di_sound_select(0, 0);
    cr_di_sound_select(1, 0);
    cu_di_apply(0);
    cu_di_apply(1);

    static const struct { const char *first, *last; unsigned count; } groups[] = {
        {"Organ 1", "Organ 10", 10}, {"Piano 1", "Piano 2", 2}, {"Vibe 1", "Vibe 2", 2},
        {"Pad 1", "Pad 6", 6}, {"Strings 1", SMP_HAS_CELLO ? "Strings 8" : "Strings 7", 7 + SMP_HAS_CELLO}, {"Brass 1", "Brass 5", 5},
        {"Lead 1", "Lead 4", 4}, {"Flute 1", "Flute 4", 4}, {"Choir 1", "Choir 4", 4},
        {"Synth 1", "Synth 3", 3},
    };
    unsigned boundary = 0;
    for (unsigned g = 0; g < NELEM(groups); g++) {
        cr_di_sound_catalog_name(boundary, cname0, sizeof cname0);
        assert(!strcmp(cname0, groups[g].first));
        boundary += groups[g].count;
        cr_di_sound_catalog_name(boundary - 1, cname0, sizeof cname0);
        assert(!strcmp(cname0, groups[g].last));
    }
    assert(boundary == total);

    idx = 0;
    organ_idx = total;
    wheel_idx = total;
    for (idx = 0; idx < total; idx++) {
        uint32_t at_b = 99u, at_p = 99u;
        assert(cr_di_sound_at(idx, &at_b, &at_p));
        b = at_b; p = at_p;
        uint32_t eng = cr_di_sound_engine(b);
        assert(eng < NENGINES && cr_di_sound_count(b) > 0u);
        assert(eng != ENGI_FM6 && eng != ENGI_QUAD);
        assert(strcmp(ENGINES[eng]->name, "BASS") != 0);
        assert(cr_di_sound_index_of(0) == idx);
        assert(cr_di_sound_index_of(1) == idx);
        assert(trk[0].eng_req == eng && trk[1].eng_req == eng);
        assert(trk[0].preset == trk[1].preset);
        assert(!strcmp(psnd[0].name, psnd[1].name));
        assert(!cr_di_sound_is_bass(psnd[0].name));
        assert(!strstr(psnd[0].name, "BASS") && !strstr(psnd[0].name, "Bass") && !strstr(psnd[0].name, "bass"));
        assert(strcmp(psnd[0].name, "DEEP SUB") != 0 && strcmp(psnd[0].name, "WOBBLE") != 0);
        for (l = 0; l < 2; l++) {
            assert(cr_di_sound_pos(l) == idx + 1u);
            assert(cr_di_layer_get(&cr_di_layers, l, CR_DI_SOUND) == (int32_t)(idx + 1u));
        }
        cu_di_sound_label(0, lbl0, sizeof lbl0);
        cu_di_sound_label(1, lbl1, sizeof lbl1);
        assert(!strcmp(lbl0, lbl1));
        snprintf(expected_lbl, sizeof expected_lbl, "%u/%u %s", (unsigned)(idx + 1u), (unsigned)total, psnd[0].name);
        assert(!strcmp(lbl0, expected_lbl));
        cu_di_home_state(&hs);
        assert(hs.sound_pos[0] == idx + 1u && hs.sound_pos[1] == idx + 1u);
        assert(hs.sound_total[0] == total && hs.sound_total[1] == total);
        cr_di_sound_name(b, p, cname0, sizeof cname0);
        cr_di_sound_name(b, p, cname1, sizeof cname1);
        assert(!strcmp(cname0, cname1) && !strcmp(cname0, psnd[0].name));
        if (!strcmp(psnd[0].name, "Organ 1")) organ_idx = idx;
        if (!strcmp(ENGINES[eng]->name, "WHEEL") && p == 0u) wheel_idx = idx;
        if (idx + 1u < total) {
            assert(cu_di_instrument_knob(EN_PRESET, 1));
            assert(cu_di_instrument_knob(EN_ALGO, 1));
        }
    }
    assert(idx == total);
    assert(organ_idx < total);
    assert(wheel_idx < total);

    /* 3. EDIT screen for Organ 1 and the first Wheel organ (and every bank) draws its parameter rows for both Chord and Lead. */
    for (l = 0; l < 2u; l++) {
        cr_di_sound_select(l, organ_idx);
        cu_di_apply(l);
        assert_editor_rows_drawn(l, "Organ 1");

        cr_di_sound_select(l, wheel_idx);
        cu_di_apply(l);
        assert_editor_rows_drawn(l, "Organ 6");

        for (b = 0; b < nb; b++) {
            cr_di_sound_load(l, b, 0);
            cu_di_apply(l);
            uint32_t first = 0, first_b;
            while (cr_di_sound_at(first, &first_b, NULL) && first_b != b) first++;
            assert(cr_di_sound_pos(l) == first + 1u);
            assert_editor_rows_drawn(l, NULL);
        }
    }

    printf("final_sounds_check: %u shared presets across %u banks verified; 1..N numbering, bass removal, and Organ 1 / Organ 6 editor rows passed\n",
           (unsigned)total, (unsigned)nb);
    return 0;
}
C

. tests/cr_di_profile.sh
${CC:-cc} $profile_flags -std=gnu11 -O1 -w -Ibuild/gen -Ifirmware/src -Itests -DCZ_FACTORY_RAW -o "$out/check" "$out/check.c" -lm
"$out/check" > "$out/result.log"
grep '^final_sounds_check:' "$out/result.log"
