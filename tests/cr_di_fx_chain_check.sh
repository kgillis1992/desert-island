#!/bin/sh
# Native DI audio/UI integration; fictional constant signals, RAM flash only.
set -eu
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/cr-di-fx-chain.XXXXXX")
trap 'rm -rf "$out"' EXIT
python3 - "$out/fixture.c" <<'PY'
from pathlib import Path
import sys
Path(sys.argv[1]).write_text(Path('tests/cr_di_settings_test.c').read_text().replace(
    'int main(void)', 'int existing_settings_test_main(void)'))
PY
cat > "$out/check.c" <<'C'
#include "fixture.c"
static void reset_fx(void)
{
    unsigned p;
    memset(&di_x, 0, sizeof di_x);
    memset(di_x_chorus, 0, sizeof di_x_chorus);
    memset(&xg, 0, sizeof xg);
    memset(&xb, 0, sizeof xb);
    memset(&xq, 0, sizeof xq);
    xf_defaults();
    fx_off = 0;
    cr_di_layer_defaults(&cr_di_layers);
    for (p = 0; p < 2; p++) {
        di_tremolo_init(&di_x.trem[p], FS);
        di_songs_tremolo_set(p, 0);
        trk[p].p[P_CHOR] = trk[p].p[P_DLY] = trk[p].p[P_REV] = 0;
    }
    di_x.ready = 1;
}
static void input(int32_t *l, int32_t *r, int32_t a, int32_t b)
{
    unsigned i;
    for (i = 0; i < CTL; i++) {
        di_x.part[0][0][i] = di_x.part[0][1][i] = a;
        di_x.part[1][0][i] = di_x.part[1][1][i] = b;
        l[i] = r[i] = a + b;
    }
}
int main(void)
{
    int32_t l[CTL], r[CTL], c[CTL], d[CTL], v[CTL], amt[3] = {0};
    unsigned i;
    di_song_t saved;
    emu_flash_open(); cr_bank_boot(); power_on(); cr_ui_init();
    reset_fx();
    assert(xfp[XP_RMODE] == 1 && xfp[XP_ORDER] == 0);
    assert(!strcmp(DI_X_NAME[0], "Chorus") && !strcmp(DI_X_NAME[1], "Tremolo"));
    assert(!strcmp(DI_X_NAME[2], "Delay") && !strcmp(DI_X_NAME[3], "Reverb"));
    assert(!strcmp(DI_X_NAME[4], "Filter"));
    /* Exact bypass and the actual mixer capture hooks, even with Filter Off. */
    xb_begin(CTL);
    memset(l, 0, sizeof l); memset(r, 0, sizeof r);
    assert(xb_want(0) && xb_want(1));
    xb_cap(0, l, r, CTL, -1);
    for (i = 0; i < CTL; i++) l[i] = r[i] = 1000;
    xb_cap(0, l, r, CTL, 1);
    xb_cap(1, l, r, CTL, -1);
    for (i = 0; i < CTL; i++) l[i] = r[i] = 3000;
    xb_cap(1, l, r, CTL, 1);
    xg_in(c, d, v, l, r, amt, CTL);
    for (i = 0; i < CTL; i++) assert(l[i] == 3000 && r[i] == 3000 && !d[i] && !v[i]);
    /* Sends use each layer's signal, even though the legacy chord amt is zero. */
    trk[0].p[P_DLY] = trk[1].p[P_REV] = 127;
    di_x.gain[0][1] = di_x.gain[1][2] = 127 * 258;
    input(l, r, 1000, 2000);
    xg_in(c, d, v, l, r, amt, CTL);
    for (i = 0; i < CTL; i++) assert(d[i] == 999 && v[i] == 1999);
    /* A chorus return is tremolo-modulated before reaching Delay/Reverb.
     * The other layer remains exact; the two oscillators run at different rates. */
    di_songs_tremolo_set(0, 127);
    di_x.trem[0].phase = 0xc0000000u;
    cr_di_layers.tremolo_rate[1] = 78; /* 10 Hz */
    di_x_chorus[0].live = CHO_LEN;
    for (i = 0; i < CHO_LEN; i++) di_x_chorus[0].buf[i] = 1000;
    input(l, r, 1000, 2000);
    xg_in(c, d, v, l, r, amt, CTL);
    for (i = 0; i < CTL; i++) {
        assert(l[i] >= 2000 && l[i] < 2010 && r[i] >= 2000 && r[i] < 2010);
        assert(d[i] < 10 && v[i] == 1999);
    }
    assert(di_x.trem[0].phase_inc != di_x.trem[1].phase_inc);
    assert(di_x.trem[1].depth == 0);
    /* Existing delay/reverb tails are after Tremolo, Filter remains last. */
    memset(l, 0, sizeof l); memset(r, 0, sizeof r);
    for (i = 0; i < CTL; i++) {
        xg.w[XFE_DELAY][0][i] = xg.w[XFE_DELAY][1][i] = 3000;
        xg.w[XFE_REVERB][0][i] = xg.w[XFE_REVERB][1][i] = 4000;
    }
    xg_join(l, r, CTL);
    for (i = 0; i < CTL; i++) assert(l[i] == 7000 && r[i] == 7000 && di_x.delay[i] == 3000);
    /* Both per-layer depths/rates survive the unchanged-size song wire. */
    di_songs_tremolo_set(0, 17); di_songs_tremolo_set(1, 91);
    cr_di_layers.tremolo_rate[0] = 6; cr_di_layers.tremolo_rate[1] = 126;
    cu_di_song_capture(&saved);
    cr_di_layers.tremolo_rate[0] = cr_di_layers.tremolo_rate[1] = 30;
    cu_di_song_apply(&saved);
    assert(di_songs_tremolo_get(0) == 17 && di_songs_tremolo_get(1) == 91);
    assert(cr_di_layers.tremolo_rate[0] == 6 && cr_di_layers.tremolo_rate[1] == 126);
    saved.reserved[0] = saved.reserved[1] = 0;
    cu_di_song_apply(&saved);
    assert(cr_di_layers.tremolo_rate[0] == 30 && cr_di_layers.tremolo_rate[1] == 30);
    /* FX off/on must retain both layers' own sends, including chord amounts
     * changed by its instrument page rather than the legacy global FX lane. */
    cu_send_set(0, P_CHOR, 11); cu_send_set(1, P_CHOR, 89);
    cu_send_set(0, P_DLY, 22); cu_send_set(1, P_DLY, 77);
    cu_send_set(0, P_REV, 33); cu_send_set(1, P_REV, 66);
    cu_send_set(0, P_DIST, 44); cu_send_set(1, P_DIST, 55);
    cs.fx_on = 0; cu_fx_apply(); assert(fx_off);
    cs.fx_on = 1; cu_fx_apply(); assert(!fx_off);
    assert(cu_send(0, P_CHOR) == 11 && cu_send(1, P_CHOR) == 89);
    assert(cu_send(0, P_DLY) == 22 && cu_send(1, P_DLY) == 77);
    assert(cu_send(0, P_REV) == 33 && cu_send(1, P_REV) == 66);
    assert(cu_send(0, P_DIST) == 44 && cu_send(1, P_DIST) == 55);
    /* Reach Routing with the physical SELECT dispatcher, which must not
     * fall through to DI chord root editing while the FX layer is open. */
    cu.lock = L_FX; cu.armed = NB; cs.fx_page = CU_FXPG_SENDS;
    cu_knob(EN_SELECT, 8);
    assert(cs.fx_page == CU_FXPG_ROUTE);
    cu_knob(EN_K1, 1); cu_knob(EN_K2, 2);
    cu_knob(EN_K3, 3); cu_knob(EN_K4, 4);
    assert(di_songs_tremolo_get(0) == 45 && di_songs_tremolo_get(1) == 58);
    assert(cr_di_layers.tremolo_rate[0] == 32 && cr_di_layers.tremolo_rate[1] == 34);
    cu_di_route_draw();
    cu_fx_route_trace();
    puts("cr_di_fx_chain_check: Chorus > Tremolo > Delay > Reverb > Filter, exact bypass, independent sends/depth/rate, post-tremolo tails, song restore and Routing draw passed");
    return 0;
}
C
. tests/cr_di_profile.sh
${CC:-cc} $profile_flags -std=gnu11 -O1 -w -Ibuild/gen -Ifirmware/src -Itests -DCZ_FACTORY_RAW -o "$out/check" "$out/check.c" -lm
"$out/check" > "$out/result.log"
tail -n 2 "$out/result.log"
