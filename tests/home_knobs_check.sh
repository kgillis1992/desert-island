#!/bin/sh
# Native firmware integration: fictional signals and RAM flash only.
set -eu
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/home-knobs.XXXXXX")
trap 'rm -rf "$out"' EXIT
python3 - "$out/fixture.c" <<'PY'
from pathlib import Path
import sys
Path(sys.argv[1]).write_text(Path('tests/cr_di_settings_test.c').read_text().replace(
    'int main(void)', 'int existing_settings_test_main(void)'))
PY
cat > "$out/check.c" <<'C'
#include "fixture.c"
static unsigned mix_failures;
static int value(unsigned k)
{
    return k & 1 ? cr_di_layers.fx_mix[k / 2]
                 : cr_di_layer_get(&cr_di_layers, k / 2, CR_DI_LEVEL);
}
static double level(unsigned part, unsigned volume)
{
    int32_t audio[2 * CTL];
    double energy = 0;
    cr_di_panic();
    cr_di_layer_set(&cr_di_layers, part, CR_DI_LEVEL, volume);
    cu_di_apply(part);
    cr_di_note_on(part, 60, 100);
    for (unsigned b = 0; b < 1000; b++) {
        mix_block(audio, CTL);
        if (b > 500) for (unsigned i = 0; i < 2 * CTL; i++)
            energy += (double)audio[i] * audio[i];
    }
    return sqrt(energy / (499 * 2 * CTL));
}
static double mix_level(unsigned part, unsigned mix)
{
    int32_t l[CTL], r[CTL], c[CTL], d[CTL], v[CTL], amt[3] = {0};
    double energy = 0;
    memset(&di_x, 0, sizeof di_x);
    memset(di_x_chorus, 0, sizeof di_x_chorus);
    memset(&xg, 0, sizeof xg); memset(&xq, 0, sizeof xq);
    memset(&di_lead_insert, 0, sizeof di_lead_insert);
    xf_defaults(); fx_off = 0;
    cr_di_layer_defaults(&cr_di_layers);
    cr_di_layers.fx_mix[part] = mix;
    /* Even an enabled final chain filter must leave mix=0 fully clean. */
    if (!mix) { xfp[XP_FON] = 1; xfp[XP_FHIGH] = 0; }
    for (unsigned p = 0; p < 2; p++) {
        di_songs_tremolo_set(p, p == part ? 127 : 0);
        trk[p].p[P_CHOR] = trk[p].p[P_DLY] = trk[p].p[P_REV] = 0;
        di_tremolo_init(&di_x.trem[p], FS);
    }
    di_x.ready = 1;
    for (unsigned b = 0; b < 1000; b++) {
        /* Exercise the actual before/after mixer capture, with an existing
         * contribution in the buffers: the capture must be the difference. */
        xb_begin(CTL);
        for (unsigned i = 0; i < CTL; i++) l[i] = r[i] = 3000;
        xb_cap(part, l, r, CTL, -1);
        for (unsigned i = 0; i < CTL; i++) l[i] = r[i] = 13000;
        xb_cap(part, l, r, CTL, 1);
        for (unsigned i = 0; i < CTL; i++) {
            assert(di_x.part[part][0][i] == 10000);
            assert(di_x.part[part][1][i] == 10000);
            l[i] = r[i] = 10000;
        }
        xg_in(c, d, v, l, r, amt, CTL);
        xg_join(l, r, CTL);
        for (unsigned i = 0; i < CTL; i++) {
            if (!mix && (l[i] != 10000 || r[i] != 10000)) mix_failures++;
            energy += (double)l[i] * l[i];
        }
    }
    return sqrt(energy / (1000 * CTL));
}
int main(void)
{
    setvbuf(stdout, NULL, _IONBF, 0);
    emu_flash_open(); cr_bank_boot(); power_on(); cr_ui_init();
    cu_close_all(); cu_di_env = -1; cu_di_info = cu_di_edit_mode = cu_di_song_mode = 0;
    for (unsigned k = 0; k < 4; k++) {
        int before[4];
        for (unsigned j = 0; j < 4; j++) before[j] = value(j);
        cu_knob(EN_K1 + k, -1);
        cr_di_screen_t screen;
        char expected[24];
        cu_di_home_state(&screen);
        assert(screen.settings.layer[k / 2].level == value(k & ~1u));
        snprintf(expected, sizeof expected, "FX MIX %d  ", value(k | 1u));
        assert(!strncmp(screen.sound_name[k / 2], expected, strlen(expected)));
        for (unsigned j = 0; j < 4; j++) assert(value(j) == before[j] - (j == k));
        cu_knob(EN_K1 + k, -1000); assert(value(k) == 0);
        cu_knob(EN_K1 + k, 1000); assert(value(k) == 127);
    }
    for (unsigned b = 0; b < 2; b++) {
        cr_di_layer_t before = cr_di_layers;
        cu_btn_press(b ? BT_BASS : BT_PERF);
        fm1_ms += HOLD_MS[settings_hold % 4u] + 1;
        for (unsigned k = 0; k < 4; k++) cu_knob(EN_K1 + k, -9);
        cu_knob(EN_SELECT, 1); cu_knob(EN_PRESET, 1); cu_knob(EN_ALGO, 1);
        cu_btn_release(b ? BT_BASS : BT_PERF);
        assert(!memcmp(&before, &cr_di_layers, sizeof before));
        if (b) { cu_btn_press(BT_BASS); cu_btn_release(BT_BASS); }
    }
    int root = cu_di_screen.settings.slots[0].root_pc;
    cu_di_edit = 0; cu_knob(EN_SELECT, 1);
    assert(cu_di_screen.settings.slots[0].root_pc == (root + 1) % 12);
    cu_di_home_draw();
    puts("home_knobs_check: four independent HOME values, 0..127 clamps, ARP/ENV holds ignored, SELECT root passed");
    for (unsigned p = 0; p < 2; p++) {
        double silent = level(p, 0), loud = level(p, 127);
        assert(loud > silent + 1);
        printf("home_knobs_check: %s volume RMS 0=%.1f 127=%.1f\n", p ? "lead" : "chord", silent, loud);
    }
    for (unsigned p = 0; p < 2; p++) {
        double clean = mix_level(p, 0), half = 0, wet = 0, previous = clean;
        assert(clean == 10000);
        for (unsigned mix = 1; mix <= 127; mix++) {
            double current = mix_level(p, mix);
            if (!(previous > current)) mix_failures++;
            if (mix == 64) half = current;
            if (mix == 127) wet = current;
            previous = current;
        }
        printf("home_knobs_check: %s dry/wet RMS 0=%.1f 64=%.1f 127=%.1f\n", p ? "lead" : "chord", clean, half, wet);
    }
    if (mix_failures) fprintf(stderr, "home_knobs_check: FAIL dry/wet balance or full clean level at mix=0\n");
    return mix_failures ? 1 : 0;
}
C
. tests/cr_di_profile.sh
${CC:-cc} $profile_flags -std=gnu11 -O1 -w -Ibuild/gen -Ifirmware/src -Itests -DCZ_FACTORY_RAW -o "$out/check" "$out/check.c" -lm
"$out/check" > "$out/result.log" || { tail -n 8 "$out/result.log"; exit 1; }
tail -n 5 "$out/result.log"
