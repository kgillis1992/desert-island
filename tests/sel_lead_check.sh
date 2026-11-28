#!/bin/sh
# Native firmware integration with fictional sine signals and RAM flash only.
set -eu
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/sel-lead.XXXXXX")
trap 'rm -rf "$out"' EXIT
python3 - "$out/fixture.c" <<'PY'
from pathlib import Path
import sys
Path(sys.argv[1]).write_text(Path('tests/cr_di_settings_test.c').read_text().replace(
    'int main(void)', 'int existing_settings_test_main(void)'))
PY
cat > "$out/check.c" <<'C'
#include "fixture.c"
static unsigned gates(unsigned p)
{
    unsigned n = 0;
    for (unsigned i = 0; i < NVOICE; i++) n += trk[p].v[i].active && trk[p].v[i].gate;
    return n;
}
/* Measure the actual insert via the fixed FX chain, at an integer-period
 * 1 kHz sine. Projection separates its fundamental from added harmonics. */
static double measure_signal(unsigned tone, unsigned drive, unsigned chord, double *harm)
{
    int32_t l[CTL], r[CTL], c[CTL], d[CTL], v[CTL];
    double energy = 0, co[6] = {0}, si[6] = {0};
    unsigned samples = 0;
    memset(&di_lead_insert, 0, sizeof di_lead_insert);
    memset(&di_x, 0, sizeof di_x);
    memset(di_x_chorus, 0, sizeof di_x_chorus);
    cr_di_layer_defaults(&cr_di_layers);
    cr_di_layers.lead[CR_DI_TONE] = tone;
    cr_di_layers.lead[CR_DI_DRIVE] = drive;
    for (unsigned p = 0; p < 2; p++) {
        trk[p].p[P_CHOR] = trk[p].p[P_DLY] = trk[p].p[P_REV] = 0;
        di_songs_tremolo_set(p, 0);
    }
    for (unsigned block = 0; block < 800; block++) {
        for (unsigned i = 0; i < CTL; i++) {
            unsigned t = block * CTL + i;
            int32_t x = (int32_t)(12000 * sin(2 * M_PI * (t % 44) / 44.0));
            l[i] = r[i] = x;
            di_x.part[chord ? 0 : 1][0][i] = di_x.part[chord ? 0 : 1][1][i] = x;
            di_x.part[chord ? 1 : 0][0][i] = di_x.part[chord ? 1 : 0][1][i] = 0;
        }
        di_x_in(c, d, v, l, r, CTL);
        for (unsigned i = 0; i < CTL; i++) {
            assert(l[i] == r[i]);
            if (chord) {
                int32_t x = (int32_t)(12000 * sin(2 * M_PI * ((block * CTL + i) % 44) / 44.0));
                assert(l[i] == x); /* bit-exact chord dry signal */
            }
            unsigned t = block * CTL + i;
            if (block >= 400 && samples < 44 * 1000) {
                double phase = 2 * M_PI * (t % 44) / 44.0;
                energy += (double)l[i] * l[i];
                for (unsigned h = 1; h < 6; h++) {
                    co[h] += l[i] * cos(h * phase); si[h] += l[i] * sin(h * phase);
                }
                samples++;
            }
        }
    }
    *harm = 0;
    for (unsigned h = 2; h < 6; h++) *harm += co[h]*co[h] + si[h]*si[h];
    *harm /= co[1]*co[1] + si[1]*si[1];
    return sqrt(energy / samples);
}
int main(void)
{
    setvbuf(stdout, NULL, _IONBF, 0);
    emu_flash_open(); cr_bank_boot(); power_on(); cr_ui_init();
    assert(cr_di_layers.lead[0] == 1 && cr_di_layers.lead[1] == 0 &&
           cr_di_layers.lead[2] == 127 && cr_di_layers.lead[3] == 0);
    int16_t chord_params[sizeof trk[0].p / sizeof trk[0].p[0]];
    memcpy(chord_params, trk[0].p, sizeof chord_params);
    cu_btn_press(BT_KEY); cu_btn_release(BT_KEY);
    assert(cu_di_info && cu_di_env == -1 && !cu_di_edit_mode);
    for (unsigned f = 0; f < 4; f++) {
        uint8_t before[4]; memcpy(before, cr_di_layers.lead, 4);
        cu_knob(EN_K1 + f, (f == 0 || f == 2) ? -1 : 1);
        for (unsigned j = 0; j < 4; j++) assert((before[j] != cr_di_layers.lead[j]) == (j == f));
    }
    cu_di_editor_draw();
    cu_btn_press(BT_KEY); cu_btn_release(BT_KEY); assert(!cu_di_info);
    assert(!memcmp(chord_params, trk[0].p, sizeof chord_params));
    cr_di_input_slot_set(&cu_di_in, 0, 0, CR_Q_MAJ, 0, 0);
    cr_di_input_slot_select(&cu_di_in, 0);
    cr_di_layers.lead[1] = CR_DI_SCALE; assert(cr_di_input_lead_note(&cu_di_in, 1) == 62);
    cr_di_layers.lead[1] = CR_DI_ARPEGGIO; assert(cr_di_input_lead_note(&cu_di_in, 1) == 64);
    cr_di_layers.lead[1] = CR_DI_PENTATONIC; assert(cr_di_input_lead_note(&cu_di_in, 3) == 67);
    cr_di_layers.lead[1] = CR_DI_SCALE; assert(cr_di_input_lead_note(&cu_di_in, 3) == 65);
    /* Actual attack path reapplies mode. Use the boot lead engine, which
     * must support polyphony; count sounding gated synth voices. */
    cr_di_panic();
    cr_di_layers.lead[0] = 1;
    trk[1].engine = trk[1].eng_req;   /* complete the engine fade: this harness has no audio clock */
    assert(cr_di_sound_voice_mode(&trk[1]) == V_POLY);
    cr_di_note_on(1, 60, 100); cr_di_note_on(1, 64, 100); cr_di_note_on(1, 67, 100);
    assert(gates(1) == 3);
    cr_di_panic(); cr_di_layers.lead[0] = 0;
    cr_di_note_on(1, 60, 100); cr_di_note_on(1, 64, 100); cr_di_note_on(1, 67, 100);
    assert(trk[1].p[P_VOICE] == V_MONO && gates(1) == 1);
    assert(trk[0].p[P_DIST] == 0 && trk[1].p[P_DIST] == 0);
    /* Factory sound loads retain the SEL session values and never engage
     * the ordinary part distortion. */
    uint8_t controls[4]; memcpy(controls, cr_di_layers.lead, 4);
    int32_t switch_audio[2 * CTL];
    cr_di_panic();
    for (unsigned bank = 0; bank < cr_di_sound_banks(); bank++) {
        cr_di_sound_load(1, bank, 0);
        for (unsigned b = 0; b < 64; b++) mix_block(switch_audio, CTL);
        assert(!memcmp(controls, cr_di_layers.lead, 4));
        cr_di_layers.lead[0] = 1;
        int16_t saved = trk[1].p[P_VOICE];
        trk[1].p[P_VOICE] = V_POLY;
        unsigned cap = trk_nvoice(&trk[1]);
        trk[1].p[P_VOICE] = saved;
        assert(cr_di_sound_voice_mode(&trk[1]) == (cap > 1 ? V_POLY : V_MONO));
        cr_di_layers.lead[0] = controls[0];
        assert(trk[1].p[P_DIST] == 0 && trk[0].p[P_DIST] == 0);
    }
    double h0, ht, hd, hc;
    double clean = measure_signal(127, 0, 0, &h0), dark = measure_signal(0, 0, 0, &ht);
    measure_signal(127, 127, 0, &hd); measure_signal(0, 127, 1, &hc);
    assert(dark < clean / 4 && hd > h0 * 10 && hd > .005);
    printf("sel_lead_check: independent knobs, SEL toggle, poly voices 3/1, Scale/Arpeggio/Pentatonic passed\n");
    printf("sel_lead_check: lead RMS open %.1f dark %.1f; harmonic power clean %.6f drive %.6f; chord bit-exact\n", clean, dark, h0, hd);
    /* The sampler at its voice cap, plus a chord and
     * maximum sends on BOTH layers. The host runs core 1 inline. */
    cr_di_panic(); cr_c1_off = 0; cr_c1_boot();
    cr_di_layers.lead[0] = 1;
    cr_di_sound_select(1, cr_di_sound_find_factory(ENGI_SAMPLE, 1));   /* A FLUTE, wherever the catalog lists it */
    int32_t audio[HALF_FRAMES * 2];
    for (unsigned i = 0; i < 100; i++) mix_block(audio, CTL);
    assert(trk[1].engine == ENGI_SAMPLE && trk_nvoice(&trk[1]) == NPOLY);
    for (unsigned i = 0; i < NPOLY; i++) cr_di_note_on(1, 60 + i, 100);
    cr_di_note_on(0, 48, 100); cr_di_note_on(0, 52, 100); cr_di_note_on(0, 55, 100);
    assert(gates(1) == NPOLY);
    cr_di_layers.lead[2] = 126; cr_di_layers.lead[3] = 127;
    fx_off = 0;
    for (unsigned p = 0; p < 2; p++) {
        trk[p].p[P_CHOR] = trk[p].p[P_DLY] = trk[p].p[P_REV] = 127;
        di_songs_tremolo_set(p, 127);
    }
    for (unsigned i = 0; i < 200; i++) mix_block(audio, CTL);
    struct rusage_info_v4 usage;
    assert(proc_pid_rusage(getpid(), RUSAGE_INFO_V4, (rusage_info_t *)&usage) == 0);
    /* The flute holds these notes beyond all 1200 control blocks. */
    assert(NPOLY == 8 && gates(1) == 8);
    uint64_t start_instr = usage.ri_instructions;
    for (unsigned i = 0; i < 1000; i++) {
        mix_block(audio, CTL);
        assert(gates(1) == 8);
    }
    assert(proc_pid_rusage(getpid(), RUSAGE_INFO_V4, (rusage_info_t *)&usage) == 0);
    double instructions = (double)(usage.ri_instructions - start_instr) / 1000 * HALF_FRAMES / CTL;
    printf("sel_lead_check: CPU SAMPLE max %u voices + chord, both layers FX=127, Tone=126 Drive=127: %.0f host instructions/block, inline estimate %.0f us of %.0f us (both cores summed)\n",
           NPOLY, instructions, instructions / 259, HALF_FRAMES * 1e6 / FS);
    return 0;
}
C
. tests/cr_di_profile.sh
${CC:-cc} $profile_flags -std=gnu11 -O2 -w -Ibuild/gen -Ifirmware/src -Itests -DCZ_FACTORY_RAW -o "$out/check" "$out/check.c" -lm
"$out/check" > "$out/result.log" || { cat "$out/result.log"; exit 1; }
tail -n 3 "$out/result.log"
# Saturate the allocator with all physical lead keys while a chord sounds.
# Host instruction estimates count both cores inline; stage estimates expose
# their separate costs. This is an emulator CPU check, not a hardware timing.
mkdir -p build/host
python3 - <<'PY'
from pathlib import Path
s = ['wait 1200', 'btn SEL', 'knob KNOB3 -1', 'knob KNOB4 +127', 'btn SEL', 'btn FX']
s += [f'knob KNOB{i} +127' for i in range(1, 5)]
s += ['btn FX', 'btn Q down', 'btn FX']
s += [f'knob KNOB{i} +127' for i in range(1, 5)]
s += ['btn FX']
for key in ['A','S','D','F','G','H','J','K','L',';',"'",']','2','3','4','5']:
    s += [f'btn {key} down', 'wait 30']
s += ['wait 5000', 'btn Q up', 'wait 50', 'quit']
Path('build/host/sel_lead_cpu.txt').write_text('\n'.join(s) + '\n')
PY
EMU_STAGES=1 build/host/emu --headless --no-flash --script build/host/sel_lead_cpu.txt > build/host/sel_lead_cpu.log
python3 - <<'PY'
from pathlib import Path
import re
log = Path('build/host/sel_lead_cpu.log').read_text()
assert 'lead poly 1 scale 0 tone 126 drive 127' in log
for name in ['Chorus', 'Tremolo', 'Delay', 'Reverb']:
    assert f'{name} send 127' in log
counts = [len(row.split()) for row in re.findall(r'^desert-island: part 1 notes(.*)$', log, re.M)]
assert max(counts) >= 8, counts
print(f'sel_lead_check: CPU stress reached {max(counts)} lead voices, chord held, all four FX=127, Tone=126, Drive=127')
for row in log.splitlines():
    if row.startswith(('audio:', 'cpu: host instructions per 128', 'cpu: stages', 'firmware: voices')):
        print(row)
PY
