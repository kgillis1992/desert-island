/* SPDX-License-Identifier: GPL-3.0-only
 * Physical key scanner -> real UI -> DI input -> output layers -> part voices.
 * No event hook substitutes for the sound engine. */
#include <os/lock.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "../tools/emu/emu_hooks.h"

emu_hal_t emu_hal;
const int8_t emu_keymap[6][EMU_NCOL] = {
    {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
    { 5, 11,  4, 10,  3,  9,  2,  8, -1, -1, -1},
    {34, 35, 36, 37, 38, 40, 39, 13,  7,  6, 12},
    {23, 24, 25, 26, 27, 28, 29, 30, 31, 32, 33},
    { 0,  1, 15, 14, 17, 16, 19, 18, 20, 21, 22},
    {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
};
#define CR_DESERT_ISLAND 1
#include "../tools/emu/emu_firmware.h"


static int fails, checks;
#define CHECK(c) do { checks++; if (!(c)) { fails++; printf("FAIL line %d: %s\n", __LINE__, #c); } } while (0)
static uint32_t keys;
static void pump(void) { cr_audio_block(32); events_block(32); }
static void key(int k, int down)
{
    if (down) keys |= 1u << k; else keys &= ~(1u << k);
    fm1_ms += 20;
    cu_scan_keys(down ? 1u << k : 0, keys);
    pump();
}
static void tap(int k) { key(k, 1); key(k, 0); }
static int gated(int part, int note)
{
    int n = 0;
    for (int i = 0; i < NVOICE; i++)
        n += trk[part].v[i].active && trk[part].v[i].gate && trk[part].v[i].note == note;
    return n;
}
static int count(int part)
{
    int n = 0;
    for (int i = 0; i < NVOICE; i++) n += trk[part].v[i].active && trk[part].v[i].gate;
    return n;
}
static void button(int b, int down)
{
    if (down) cu_btn_press(b); else cu_btn_release(b);
    pump();
}
static void toggle(void)
{
    button(BT_KEY, 1); tap(6); button(BT_KEY, 0);
}
/* Assign through panel gestures, not the slot setters under test. */
static void assign(int slot, int root, int quality, int ext, int inv)
{
    cr_di_slot_t old = cr.di_slots[slot];
    button(BT_KEY, 1); tap(slot);
    cu_knob(EN_K1, root - old.root_pc);
    cu_knob(EN_K2, quality - old.quality);
    cu_knob(EN_K3, ext - old.ext);
    cu_knob(EN_K4, inv - old.inversion);
    button(BT_KEY, 0);
    CHECK(cr.di_slots[slot].root_pc == root);
    CHECK(cr.di_slots[slot].quality == quality);
    CHECK(cr.di_slots[slot].ext == ext);
    CHECK(cr.di_slots[slot].inversion == inv);
}
int main(void)
{
    const int roots[6] = {0, 9, 7, 2, 5, 4};
    const int quals[6] = {CR_Q_MAJ, CR_Q_MIN, CR_Q_MAJ, CR_Q_MIN, CR_Q_MAJ, CR_Q_MIN};
    const int triads[6][3] = {{60,64,67},{69,72,76},{67,71,74},{62,65,69},{65,69,72},{64,67,71}};
    const int scale[20] = {60,62,64,65,67,69,71,72,74,76,77,79,81,83,84,86,88,89,91,93};
    emu_flash_open(); memset(emu_flash, 0xFF, sizeof emu_flash);
    cr_bank_boot(); cr_settings_boot(); cr_ui_init(); pump();
    cs.touch = 0;
    CHECK(cu_di_enabled && !cu_di_in.latch.on);
    CHECK(!count(0) && !count(1));
    CHECK(!cu_di_in.harmony.valid);
    tap(7); CHECK(!count(0) && !count(1));
    for (int k = 0; k < 6; k++) assign(k, roots[k], quals[k], 0, 0);
    for (int k = 0; k < 6; k++) {
        key(k, 1);
        CHECK(count(0) == 3 && count(1) == 0);
        for (int j = 0; j < 3; j++) CHECK(gated(0, triads[k][j]) == 1);
        CHECK(cr_voices(&cr) == 0); /* no engine root voices / stacked chords */
        key(k, 0); CHECK(count(0) == 0);
        key(7, 1); CHECK(gated(1, 60 + roots[k]) == 1 && count(1) == 1);
        key(7, 0); CHECK(count(1) == 0);
    }
    tap(0);
    for (int p = 0; p < 20; p++) {
        key(p + 7, 1);
        CHECK(count(1) == 1 && gated(1, scale[p]) == 1 && count(0) == 0);
        key(p + 7, 0); CHECK(count(1) == 0);
    }
    /* Real held buttons and encoder events edit each part without restarting
     * voices. Positive and negative changes exercise both knob pages. */
    tap(0); key(0, 1); key(7, 1);
    for (int block = 0; block < 100; block++) { int32_t audio[2 * CTL]; mix_block(audio, CTL); }
    for (int l = 0; l < 2; l++) {
        int b = l ? BT_BASS : BT_PERF;
        voice_t before[NVOICE], other[NVOICE];
        memcpy(before, trk[l].v, sizeof before);
        memcpy(other, trk[1-l].v, sizeof other);
        int16_t old_timbre[8]; memcpy(old_timbre, &trk[l].p[P_E0], sizeof old_timbre);
        int old_sound = cu_part_pos(l);
        button(b, 1);
        cu_knob(EN_SELECT, -1);
        cu_knob(EN_K1, 1); pump();
        CHECK(cu_part_pos(l) == old_sound + 1);
        CHECK(cr_di_layer_get(&cr_di_layers, l, CR_DI_SOUND) == cu_part_pos(l));
        CHECK(memcmp(old_timbre, &trk[l].p[P_E0], sizeof old_timbre) != 0);
        const engine_t *engine = ENGINES[trk[l].engine];
        pool_ent_t sound = pool_entry(trk[l].engine, cu_part_pos(l));
        for (int i = 0; i < 8; i++) {
            int expected = sound.kind == PK_INIT ? engine->edit[i].def
                : engine->presets[cu_preset_orig(engine, sound.fk)].e[i];
            CHECK(trk[l].p[P_E0 + i] == expected);
        }
        cu_knob(EN_K2, l ? -37 : -23);
        CHECK(trk[l].p[P_LEVEL] == (l ? 63 : 77));
        CHECK(trk[1-l].p[P_LEVEL] == (l ? 77 : 100));
        cu_knob(EN_K3, 1); CHECK(trk[l].p[P_LEVEL] == 0);
        CHECK(count(l) == (l ? 1 : 3));
        cu_knob(EN_K3, -1); CHECK(trk[l].p[P_LEVEL] == (l ? 63 : 77));
        cu_knob(EN_K4, 1); CHECK(trk[l].p[P_GLIDE] == 40);
        CHECK(trk[1-l].p[P_GLIDE] == 0);
        cu_knob(EN_SELECT, 1);
        cu_knob(EN_K1, l ? 22 : 41);
        cu_knob(EN_K2, l ? 31 : 17);
        cu_knob(EN_K3, l ? 53 : 29);
        CHECK(trk[l].p[P_GLIDE] == (l ? 62 : 81));
        CHECK(trk[l].p[P_DLY] == (l ? 31 : 17));
        CHECK(trk[l].p[P_REV] == (l ? 53 : 29));
        CHECK(trk[1-l].p[P_DLY] == (l ? 17 : 0));
        CHECK(trk[1-l].p[P_REV] == (l ? 29 : 0));
        button(b, 0);
        /* Render the edit: FM6 has a second, renderer-side program panic.
         * Inspecting only gates before this block would miss it. */
        for (int block = 0; block < 10; block++) { int32_t audio[2 * CTL]; mix_block(audio, CTL); }
        CHECK(count(l) == (l ? 1 : 3));
        for (int i = 0; i < NVOICE; i++) {
            CHECK(trk[l].v[i].age == before[i].age && trk[l].v[i].gate == before[i].gate);
            CHECK(trk[1-l].v[i].age == other[i].age && trk[1-l].v[i].gate == other[i].gate);
        }
        button(b, 1); cu_knob(EN_SELECT, -1); cu_knob(EN_K4, -1); button(b, 0);
        CHECK(trk[l].p[P_GLIDE] == 0);
    }
    key(0, 0); key(7, 0); CHECK(!count(0) && !count(1));
    /* Restore gains and sends through the same panel path. */
    for (int l = 0; l < 2; l++) {
        button(l ? BT_BASS : BT_PERF, 1);
        cu_knob(EN_K2, l ? 37 : 23);
        cu_knob(EN_SELECT, 1); cu_knob(EN_K2, -127); cu_knob(EN_K3, -127);
        cu_knob(EN_SELECT, -1);
        button(l ? BT_BASS : BT_PERF, 0);
    }
    /* Equal pitches are two independently gated voices. */
    key(0, 1); key(7, 1);
    CHECK(gated(0, 60) == 1 && gated(1, 60) == 1);
    key(0, 0); CHECK(!count(0) && gated(1, 60) == 1);
    key(7, 0); CHECK(!count(1));
    /* Held lead release remembers its old pitch across harmony changes. */
    key(7, 1); tap(1); CHECK(gated(1, 60) == 1);
    key(7, 0); CHECK(!count(1));
    key(7, 1); CHECK(gated(1, 69) == 1); key(7, 0);
    /* Each layer's mute leaves the other part and its settings alone. */
    tap(0); key(0, 1); key(7, 1);
    button(BT_PERF, 1); button(BT_PERF, 0);
    CHECK(count(0) == 3 && trk[0].p[P_LEVEL] == 0 && gated(1, 60) && trk[1].p[P_LEVEL] == 100);
    button(BT_PERF, 1); button(BT_PERF, 0);
    CHECK(count(0) == 3 && gated(1, 60));
    button(BT_BASS, 1); button(BT_BASS, 0);
    CHECK(count(0) == 3 && count(1) == 1 && trk[1].p[P_LEVEL] == 0 && trk[0].p[P_LEVEL] == 100);
    button(BT_BASS, 1); button(BT_BASS, 0);
    CHECK(count(0) == 3 && gated(1, 60));
    key(0, 0); key(7, 0);
    /* Actual voice glide: a new lead pitch slides while the held chord
     * remains at its target; then chord glide leaves the lead untouched. */
    tap(0); key(0, 1); key(7, 1);
    button(BT_BASS, 1); cu_knob(EN_K4, 1); button(BT_BASS, 0);
    key(8, 1);
    int sliding = 0;
    for (int i = 0; i < NVOICE; i++) {
        if (trk[1].v[i].active && trk[1].v[i].gate)
            sliding += trk[1].v[i].pitch_cur != trk[1].v[i].pitch16 && trk[1].v[i].gstep > 0;
        if (trk[0].v[i].active && trk[0].v[i].gate)
            CHECK(trk[0].v[i].pitch_cur == trk[0].v[i].pitch16);
    }
    CHECK(sliding > 0);
    for (int block = 0; block < 100; block++) { int32_t audio[2 * CTL]; mix_block(audio, CTL); }
    key(8, 0); key(0, 0);
    button(BT_PERF, 1); cu_knob(EN_K4, 1); button(BT_PERF, 0);
    voice_t lead_before[NVOICE]; memcpy(lead_before, trk[1].v, sizeof lead_before);
    key(1, 1);
    sliding = 0;
    for (int i = 0; i < NVOICE; i++) {
        if (trk[0].v[i].active && trk[0].v[i].gate)
            sliding += trk[0].v[i].pitch_cur != trk[0].v[i].pitch16 && trk[0].v[i].gstep > 0;
        CHECK(trk[1].v[i].pitch_cur == lead_before[i].pitch_cur);
    }
    CHECK(sliding > 0);
    key(1, 0); key(7, 0);
    for (int l = 0; l < 2; l++) {
        button(l ? BT_BASS : BT_PERF, 1); cu_knob(EN_K4, -1); button(l ? BT_BASS : BT_PERF, 0);
    }
    /* A release during mute is still a release; unmute cannot revive it. */
    tap(0); key(7, 1); button(BT_BASS, 1); button(BT_BASS, 0);
    CHECK(trk[1].p[P_LEVEL] == 0 && gated(1, 60));
    key(7, 0); CHECK(!count(1));
    button(BT_BASS, 1); button(BT_BASS, 0);
    CHECK(trk[1].p[P_LEVEL] == 100 && !count(1));
    /* Latch default off; replacement and unlatch use real upper key. */
    tap(6); CHECK(cu_di_in.latch.on);
    tap(0); CHECK(count(0) == 3 && gated(0, 60));
    tap(1); CHECK(count(0) == 3 && gated(0, 69) && !gated(0, 60));
    tap(6); CHECK(!cu_di_in.latch.on && !count(0));
    key(7, 1); CHECK(gated(1, 69)); key(7, 0);
    /* Runtime scale/key changes: use the same UI setter/event as KEY controls. */
    tap(0); cu.kpage = 0;
    cu_layer_knob(L_KEY, 0, -(int)cs.tonic);
    cu_layer_knob(L_KEY, 1, CR_SCALE_MINOR - (int)cs.scale); pump();
    key(9, 1); CHECK(gated(1, 63) && !gated(1, 64)); key(9, 0);
    cu_layer_knob(L_KEY, 0, 1); pump();
    key(8, 1); CHECK(gated(1, 61) && !gated(1, 62)); key(8, 0);
    button(BT_KEY, 1); button(BT_KEY, 0);
    key(9, 1); CHECK(gated(1, 64)); key(9, 0);
    /* All four assignment fields affect the real voicing. */
    assign(2, 1, CR_Q_MIN, CR_EXT_M7, 1);
    key(2, 1);
    CHECK(count(0) == 4 && gated(0, 64) && gated(0, 68) && gated(0, 71) && gated(0, 73));
    key(2, 0); CHECK(!count(0));
    /* Panic by the physical octave-button combo. */
    tap(6); tap(0); key(7, 1);
    button(B_OCTDN, 1); button(B_OCTUP, 1);
    CHECK(!count(0) && !count(1) && !cu_di_in.latch.on);
    CHECK(cu_di_in.harmony.valid && cu_di_in.selected == 0);
    button(B_OCTUP, 0); button(B_OCTDN, 0); key(7, 0);
    CHECK(!count(0) && !count(1));
    /* Disable while notes are held; releases cannot strand notes. */
    key(0, 1); key(7, 1); toggle();
    CHECK(!cu_di_enabled && !count(0) && !count(1));
    key(0, 0); key(7, 0);
    tap(6); CHECK(!cu_di_in.latch.on);
    key(9, 1); CHECK(cr_voices(&cr) > 0 && count(0) > 0 && !count(1));
    key(9, 0); CHECK(cr_voices(&cr) == 0 && !count(0));
    CHECK(cr_di_notes_held(0) == 0 && cr_di_notes_held(1) == 0);
    toggle(); CHECK(cu_di_enabled && !cu_di_in.latch.on);
    tap(0); key(7, 1); CHECK(gated(1, 60)); key(7, 0);
    CHECK(!count(0) && !count(1));
    printf("cr_di_wiring_test: %d checks, %d failures\n", checks, fails);
    return fails != 0;
}
