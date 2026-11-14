/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 ChoralRoot FM-1 contributors (a fork of Felucca) */
/* Host test of Desert Island's separate chord and lead note output (firmware/src/cr_out.c: the layers beside the
 * engine's three streams), on the firmware as the emulator builds it: the sound side through tests/hostsim.c
 * (HOST_CR_OUT), the engine, cr_out.c and the input module as desert-island.c includes them; the layers driven directly
 * and through a cr_di_input_t wired to them.
 *   sh tests/run_cr_tests.sh
 *
 * What is checked, and why each one can fail:
 *  1. the default: the two outputs separate (chord keys on the chord part, lead keys on the second part), MIDI off,
 *     nothing sounding, and the streams' own routing table untouched. Desert Island's behaviour is what it was;
 *  2. separate outputs: the same pitch on both layers is two notes, on two parts, that end separately;
 *  3. ownership: a repeated note-on is no retrigger; two layers on one part and one note start the part's voice once
 *     and end it when the last of them lets go; a note-off for a note not held does nothing;
 *  4. a re-route while a note sounds: its note-off ends the part and channel its note-on used, and nothing is stranded;
 *  5. MIDI: a layer's note-on and note-off go out on its channel, the note-off on the channel its note-on used;
 *  6. panic, on all three paths that release a part: CRE_PANIC (cr_di_panic), a sound load's panic_req and a MIDI in
 *     queue that overflowed (cr_di_forget_part). The routing survives; a forgotten note's later note-off ends nothing
 *     and the next press starts the note again;
 *  7. the input module wired to a layer: a chord key and a lead key of the same pitch sound on their own parts, and a
 *     lead panic leaves the chord's notes alone;
 *  8. the limits: a layer routed to no part still holds and still sends MIDI; a layer index out of range is inert;
 *     a note above 127 is masked. */

#define CR_DESERT_ISLAND 1
#define HOST_CR_OUT 1                                /* as desert-island.c: cr_out.c's events_block (below) */
#define main hostsim_main
#include "hostsim.c"
#undef main
#define cr_param_t cr_eparam_t
#include "../firmware/src/cr_engine.h"
#include "../firmware/src/cr_engine.c"
#include "../firmware/src/cr_di_input.h"
#include "../firmware/src/cr_di_input.c"
#undef cr_param_t
#include "../firmware/src/cr_loop.h"
#include "../firmware/src/cr_loop.c"
static void fm1_irq_off(void) {}                 /* (the HAL's: no ISR on the host) */
static void fm1_irq_on(void) {}
#include "../firmware/src/cr_out.c"

static int fails, checks;
#define CHECK(c, ...)                                                   \
    do {                                                                \
        checks++;                                                       \
        if (!(c)) {                                                     \
            fails++;                                                    \
            printf("  FAIL %s:%d: ", __FILE__, __LINE__);               \
            printf(__VA_ARGS__);                                        \
            printf("\n");                                               \
        }                                                               \
    } while (0)

/* ------------------------------------------------------------- helpers --- */

static int gated(const track_t *t, uint32_t note)   /* a voice of the part holds note */
{
    uint32_t i;
    for (i = 0; i < NVOICE; i++)
        if (t->v[i].active && t->v[i].gate && t->v[i].note == note)
            return 1;
    return 0;
}
static uint32_t ngated(const track_t *t)
{
    uint32_t i, n = 0;
    for (i = 0; i < NVOICE; i++)
        n += t->v[i].active && t->v[i].gate;
    return n;
}

/* the MIDI out queue, drained: the note events it holds, in order */
typedef struct { uint32_t on, off, cc, ch, d1, d2; } mev_t;
static mev_t g_mev[64];
static int g_nmev;

static void midi_drain(void)                     /* the queue since the last drain, into g_mev */
{
    uint32_t i;
    g_nmev = 0;
    for (i = mo_r; i != mo_w && g_nmev < 64; i++) {
        uint32_t pkt = midi_out_q[i % MQ], st = (pkt >> 8) & 0xFFu, hi = pkt & 0x0Fu;
        g_mev[g_nmev].on = hi == 0x09u && ((pkt >> 24) & 0x7Fu) != 0u;
        g_mev[g_nmev].off = hi == 0x08u || (hi == 0x09u && ((pkt >> 24) & 0x7Fu) == 0u);
        g_mev[g_nmev].cc = hi == 0x0Bu;
        g_mev[g_nmev].ch = st & 0x0Fu;
        g_mev[g_nmev].d1 = (pkt >> 16) & 0x7Fu;
        g_mev[g_nmev].d2 = (pkt >> 24) & 0x7Fu;
        g_nmev++;
    }
    mo_r = mo_w;
}
static int midi_count(int on, int off, int cc)   /* the drained events of a kind */
{
    int i, n = 0;
    for (i = 0; i < g_nmev; i++)
        n += (on && g_mev[i].on) || (off && g_mev[i].off) || (cc && g_mev[i].cc);
    return n;
}
static int midi_find(int on, int off, int cc, uint32_t note, uint32_t *ch)
{
    int i;
    for (i = 0; i < g_nmev; i++)
        if (((on && g_mev[i].on) || (off && g_mev[i].off) || (cc && g_mev[i].cc)) && g_mev[i].d1 == note) {
            if (ch)
                *ch = g_mev[i].ch;
            return 1;
        }
    return 0;
}

/* the parts and the layers back to a known state between sections */
static void reset_all(void)
{
    uint32_t k, i;
    for (k = 0; k < NTRK; k++) {
        trk_all_off(&trk[k]);
        for (i = 0; i < NVOICE; i++) {
            trk[k].v[i].active = 0;
            trk[k].v[i].gate = 0;
        }
        trk[k].p[P_TRANS] = 0;
        trk[k].p[P_VOICE] = V_POLY;
    }
    cr_di_reset();
    cr_di_route_set(CR_DI_LAYER_CHORD, CR_PART_CHORD, 0, 0);
    cr_di_route_set(CR_DI_LAYER_LEAD, CR_PART_BASS, 0, 1);
    midi_drain();
}

static void t_tracks_init(void)                  /* the defaults, as felucca_init */
{
    uint32_t i, k;
    for (i = 0; i < G_COUNT; i++)
        song.g[i] = GP[i].def;
    for (k = 0; k < NTRK; k++)
        for (i = 0; i < P_E0; i++)
            trk[k].p[i] = TP[i].def;
    song.master_q12 = 4096;
}
static void t_preset(track_t *t, uint32_t e, uint32_t pi)   /* engine e's factory preset pi, switched at once */
{
    const preset_t *p = &ENGINES[e]->presets[pi];
    uint32_t i;
    t->eng_req = t->engine = (uint8_t)e;
    t->preset = (uint8_t)pi;
    for (i = 0; i < 8u; i++)
        t->p[P_E0 + i] = p->e[i];
    t->p[P_ATK] = p->env[0];
    t->p[P_DEC] = p->env[1];
    t->p[P_SUS] = p->env[2];
    t->p[P_REL] = p->env[3];
    t->p[P_ED_FLT] = p->fenv;
}

int main(void)
{
    track_t *c = &trk[CR_PART_CHORD], *b = &trk[CR_PART_BASS];

    t_tracks_init();
    usb.config = 1;                              /* (the MIDI out queue takes events) */
    t_preset(c, 7, 0);                           /* WHEEL FULL ORGAN */
    t_preset(b, 7, 0);

    /* ---- 1. the default: separate outputs, MIDI off, nothing sounding, the streams untouched ---- */
    /* (read before anything sets the routing: this is the initialiser's own value, the state the unit powers up in) */
    CHECK(cr_di_part(CR_DI_LAYER_CHORD) == CR_PART_CHORD, "default: the chord keys play the chord part (%u)",
          (unsigned)cr_di_part(CR_DI_LAYER_CHORD));
    CHECK(cr_di_part(CR_DI_LAYER_LEAD) == CR_PART_BASS, "default: the lead keys play a part of their own (%u)",
          (unsigned)cr_di_part(CR_DI_LAYER_LEAD));
    CHECK(cr_di_part(CR_DI_LAYER_CHORD) != cr_di_part(CR_DI_LAYER_LEAD), "default: the two outputs are separate");
    CHECK(!cr_di_midi_en(CR_DI_LAYER_CHORD) && !cr_di_midi_en(CR_DI_LAYER_LEAD), "default: no layer on MIDI");
    CHECK(cr_di_ch(CR_DI_LAYER_CHORD) == 0u && cr_di_ch(CR_DI_LAYER_LEAD) == 1u,
          "default: the layers' channels are their own (%u / %u)", (unsigned)cr_di_ch(CR_DI_LAYER_CHORD),
          (unsigned)cr_di_ch(CR_DI_LAYER_LEAD));
    CHECK(cr_di_notes_held(CR_DI_LAYER_CHORD) == 0u && cr_di_notes_held(CR_DI_LAYER_LEAD) == 0u,
          "default: nothing held");
    CHECK(cr_di_part_notes(0) == 0u && cr_di_part_notes(1) == 0u, "default: nothing sounding on either part");
    CHECK(cr_route.part[CR_STREAM_MAIN] == CR_PART_CHORD && cr_route.part[CR_STREAM_BASS] == CR_PART_BASS &&
          cr_route.part[CR_STREAM_RAW] == CR_NOPART, "default: the streams' routing is untouched");
    CHECK(cr_route.midi_en[CR_STREAM_MAIN] && cr_route.midi_en[CR_STREAM_BASS] && cr_route.midi_en[CR_STREAM_RAW],
          "default: the streams' MIDI is untouched");
    CHECK(cr_route.ch[CR_STREAM_MAIN] == 0u && cr_route.ch[CR_STREAM_BASS] == 1u && cr_route.ch[CR_STREAM_RAW] == 2u,
          "default: the streams' channels are untouched");
    reset_all();

    /* ---- 2. separate outputs: one pitch on both layers is two notes on two parts ---- */
    cr_di_note_on(CR_DI_LAYER_CHORD, 60, 100);
    CHECK(gated(c, 60) && !gated(b, 60), "separate: the chord layer's C4 sounds on the chord part alone");
    cr_di_note_on(CR_DI_LAYER_LEAD, 60, 100);
    CHECK(gated(c, 60) && gated(b, 60), "separate: the lead layer's C4 sounds on its own part as well");
    CHECK(ngated(c) == 1u && ngated(b) == 1u, "separate: one voice each (%u / %u)", (unsigned)ngated(c),
          (unsigned)ngated(b));
    cr_di_note_off(CR_DI_LAYER_CHORD, 60);
    CHECK(!gated(c, 60) && gated(b, 60), "separate: the chord's C4 ends, the lead's keeps sounding");
    cr_di_note_off(CR_DI_LAYER_LEAD, 60);
    CHECK(!gated(c, 60) && !gated(b, 60), "separate: the lead's C4 ends too");
    CHECK(cr_di_notes_held(CR_DI_LAYER_CHORD) == 0u && cr_di_notes_held(CR_DI_LAYER_LEAD) == 0u,
          "separate: nothing left held");

    /* ---- 3. ownership ---- */
    /* a repeated note-on is no retrigger: one voice, one hold, and the sounding voice is left as it was (a retrigger
     * would rewrite its velocity and its age: voice.c voice_start) */
    cr_di_note_on(CR_DI_LAYER_LEAD, 67, 100);
    {
        uint32_t i, vi = NVOICE, vel0 = 0, age0 = 0;
        for (i = 0; i < NVOICE; i++)
            if (b->v[i].active && b->v[i].gate && b->v[i].note == 67u) {
                vi = i;
                vel0 = b->v[i].vel;
                age0 = b->v[i].age;
            }
        CHECK(vi < NVOICE, "own: the lead note sounds before the repeat");
        cr_di_note_on(CR_DI_LAYER_LEAD, 67, 40);     /* (a second press of the same key: the first one stands) */
        CHECK(cr_di_notes_held(CR_DI_LAYER_LEAD) == 1u, "own: a repeated note-on holds the note once (%u)",
              (unsigned)cr_di_notes_held(CR_DI_LAYER_LEAD));
        CHECK(ngated(b) == 1u, "own: a repeated note-on starts no second voice (%u)", (unsigned)ngated(b));
        CHECK(vi < NVOICE && b->v[vi].vel == vel0 && b->v[vi].age == age0,
              "own: a repeated note-on does not restart the voice (vel %u -> %u, age %u -> %u)", (unsigned)vel0,
              vi < NVOICE ? (unsigned)b->v[vi].vel : 0u, (unsigned)age0, vi < NVOICE ? (unsigned)b->v[vi].age : 0u);
    }
    cr_di_note_off(CR_DI_LAYER_LEAD, 67);
    CHECK(!gated(b, 67), "own: one note-off ends it");

    /* two layers on one part and one note: the part's voice starts once, ends when the last holder lets go */
    cr_di_route_set(CR_DI_LAYER_LEAD, CR_PART_CHORD, 0, 1);   /* (both layers on the chord part) */
    cr_di_note_on(CR_DI_LAYER_CHORD, 72, 100);
    CHECK(gated(c, 72) && ngated(c) == 1u, "own: the chord layer starts C5 on the shared part");
    {
        uint32_t i, vi = NVOICE, age0 = 0;
        for (i = 0; i < NVOICE; i++)
            if (c->v[i].active && c->v[i].gate && c->v[i].note == 72u) {
                vi = i;
                age0 = c->v[i].age;
            }
        cr_di_note_on(CR_DI_LAYER_LEAD, 72, 100);
        CHECK(ngated(c) == 1u, "own: the second layer's same note starts no second voice (%u)", (unsigned)ngated(c));
        CHECK(vi < NVOICE && c->v[vi].age == age0,
              "own: the second layer's same note does not restart the part's voice (age %u -> %u)", (unsigned)age0,
              vi < NVOICE ? (unsigned)c->v[vi].age : 0u);
    }
    CHECK(cr_di_pnote[CR_PART_CHORD][72] == 2u, "own: the part counts both holders (%u)",
          (unsigned)cr_di_pnote[CR_PART_CHORD][72]);
    cr_di_note_off(CR_DI_LAYER_CHORD, 72);
    CHECK(gated(c, 72), "own: the first holder's note-off leaves the note sounding");
    cr_di_note_off(CR_DI_LAYER_LEAD, 72);
    CHECK(!gated(c, 72), "own: the last holder's note-off ends it");

    /* a note-off for a note not held does nothing: no voice ended, nothing sent */
    cr_di_note_on(CR_DI_LAYER_LEAD, 74, 100);
    midi_drain();
    cr_di_note_off(CR_DI_LAYER_LEAD, 76);        /* (never held) */
    cr_di_note_off(CR_DI_LAYER_LEAD, 74);
    cr_di_note_off(CR_DI_LAYER_LEAD, 74);        /* (already released: idempotent) */
    midi_drain();
    CHECK(!gated(c, 74) && midi_count(0, 1, 0) == 0, "own: a note-off for a note not held sends nothing");
    CHECK(cr_di_notes_held(CR_DI_LAYER_LEAD) == 0u, "own: nothing left held after the stray offs");

    /* ---- 4. a re-route while a note sounds ---- */
    reset_all();
    cr_di_note_on(CR_DI_LAYER_LEAD, 60, 100);    /* (on the bass part, the default) */
    CHECK(gated(b, 60) && !gated(c, 60), "reroute: the lead note starts on its part");
    cr_di_route_set(CR_DI_LAYER_LEAD, CR_PART_CHORD, 0, 1);   /* moved while it sounds */
    cr_di_note_off(CR_DI_LAYER_LEAD, 60);
    CHECK(!gated(b, 60), "reroute: the note-off ends the part its note-on used");
    CHECK(!gated(c, 60), "reroute: the part it would play now is left alone");
    CHECK(cr_di_part_notes(0) == 0u && cr_di_part_notes(1) == 0u, "reroute: no note stranded on either part");
    CHECK(cr_di_notes_held(CR_DI_LAYER_LEAD) == 0u, "reroute: nothing left held");

    /* ---- 5. MIDI ---- */
    reset_all();
    cr_di_route_set(CR_DI_LAYER_LEAD, CR_PART_BASS, 1, 3);
    cr_di_note_on(CR_DI_LAYER_LEAD, 60, 100);
    midi_drain();
    CHECK(midi_count(1, 0, 0) == 1, "midi: the lead layer's note-on goes out once (%d)", midi_count(1, 0, 0));
    {
        uint32_t ch = 99;
        CHECK(midi_find(1, 0, 0, 60, &ch) && ch == 3u, "midi: on the layer's channel (%u)", (unsigned)ch);
    }
    cr_di_route_set(CR_DI_LAYER_LEAD, CR_PART_BASS, 1, 5);   /* channel moved while it sounds */
    cr_di_note_off(CR_DI_LAYER_LEAD, 60);
    midi_drain();
    {
        uint32_t ch = 99;
        CHECK(midi_find(0, 1, 0, 60, &ch) && ch == 3u,
              "midi: the note-off goes on the channel its note-on used (%u)", (unsigned)ch);
    }
    /* a layer off MIDI sends nothing */
    reset_all();
    cr_di_note_on(CR_DI_LAYER_CHORD, 60, 100);
    cr_di_note_off(CR_DI_LAYER_CHORD, 60);
    midi_drain();
    CHECK(g_nmev == 0, "midi: a layer off MIDI sends nothing (%d)", g_nmev);

    /* ---- 6. panic, on all three paths ---- */
    /* 6a. CRE_PANIC: cr_di_panic */
    reset_all();
    cr_di_route_set(CR_DI_LAYER_CHORD, CR_PART_CHORD, 1, 0);
    cr_di_route_set(CR_DI_LAYER_LEAD, CR_PART_BASS, 1, 1);
    cr_di_note_on(CR_DI_LAYER_CHORD, 60, 100);
    cr_di_note_on(CR_DI_LAYER_CHORD, 64, 100);
    cr_di_note_on(CR_DI_LAYER_LEAD, 67, 100);
    midi_drain();
    cr_di_panic();
    CHECK(!ngated(c) && !ngated(b), "panic: every layer's notes released (%u / %u)", (unsigned)ngated(c),
          (unsigned)ngated(b));
    CHECK(cr_di_notes_held(CR_DI_LAYER_CHORD) == 0u && cr_di_notes_held(CR_DI_LAYER_LEAD) == 0u,
          "panic: nothing left held");
    CHECK(cr_di_part_notes(0) == 0u && cr_di_part_notes(1) == 0u, "panic: no ownership left on either part");
    midi_drain();
    CHECK(midi_count(0, 1, 0) == 3, "panic: a note-off for each sounding note (%d)", midi_count(0, 1, 0));
    CHECK(midi_count(0, 0, 1) == 2, "panic: CC 123 on each layer's channel (%d)", midi_count(0, 0, 1));
    CHECK(cr_di_part(CR_DI_LAYER_CHORD) == CR_PART_CHORD && cr_di_part(CR_DI_LAYER_LEAD) == CR_PART_BASS,
          "panic: the routing survives");
    CHECK(cr_di_midi_en(CR_DI_LAYER_LEAD) && cr_di_ch(CR_DI_LAYER_LEAD) == 1u,
          "panic: the layers' MIDI settings survive");
    /* and the layers play again */
    cr_di_note_on(CR_DI_LAYER_LEAD, 67, 100);
    CHECK(gated(b, 67), "panic: a note after it sounds again");
    cr_di_note_off(CR_DI_LAYER_LEAD, 67);

    /* 6a'. the same through the engine's own dispatch: a CRE_PANIC event (cr_apply), which is what the UI posts and
     * the audio ISR applies. cr_panic releases the streams; the layers have to be reached from there too */
    reset_all();
    cr_di_route_set(CR_DI_LAYER_CHORD, CR_PART_CHORD, 1, 0);
    cr_di_route_set(CR_DI_LAYER_LEAD, CR_PART_BASS, 1, 1);
    cr_di_note_on(CR_DI_LAYER_CHORD, 60, 100);
    cr_di_note_on(CR_DI_LAYER_LEAD, 67, 100);
    midi_drain();
    {
        cr_ev_in_t e = {CRE_PANIC, 0, 0, 0, 0};
        cr_apply(&e);
    }
    CHECK(!ngated(c) && !ngated(b), "panic via CRE_PANIC: every layer's notes released (%u / %u)",
          (unsigned)ngated(c), (unsigned)ngated(b));
    CHECK(cr_di_notes_held(CR_DI_LAYER_CHORD) == 0u && cr_di_notes_held(CR_DI_LAYER_LEAD) == 0u,
          "panic via CRE_PANIC: nothing left held");
    CHECK(cr_di_part_notes(0) == 0u && cr_di_part_notes(1) == 0u, "panic via CRE_PANIC: no ownership left");
    midi_drain();
    CHECK(midi_count(0, 1, 0) == 2, "panic via CRE_PANIC: a note-off for each sounding note (%d)",
          midi_count(0, 1, 0));
    CHECK(midi_count(0, 0, 1) == 2, "panic via CRE_PANIC: CC 123 on each layer's channel (%d)", midi_count(0, 0, 1));
    CHECK(cr_di_part(CR_DI_LAYER_LEAD) == CR_PART_BASS, "panic via CRE_PANIC: the routing survives");

    /* 6a''. one layer's panic leaves the other's note alone, even on the same part and the same note */
    reset_all();
    cr_di_route_set(CR_DI_LAYER_LEAD, CR_PART_CHORD, 0, 1);   /* (both layers on the chord part) */
    cr_di_note_on(CR_DI_LAYER_CHORD, 60, 100);
    cr_di_note_on(CR_DI_LAYER_LEAD, 60, 100);
    CHECK(cr_di_pnote[CR_PART_CHORD][60] == 2u, "layer panic: both layers hold C4 on the one part");
    cr_di_all_off(CR_DI_LAYER_LEAD);
    CHECK(gated(c, 60), "layer panic: the other layer's C4 keeps sounding");
    CHECK(cr_di_pnote[CR_PART_CHORD][60] == 1u, "layer panic: the part counts the one holder left (%u)",
          (unsigned)cr_di_pnote[CR_PART_CHORD][60]);
    CHECK(cr_di_notes_held(CR_DI_LAYER_LEAD) == 0u && cr_di_notes_held(CR_DI_LAYER_CHORD) == 1u,
          "layer panic: only the panicked layer's hold is gone");
    cr_di_note_off(CR_DI_LAYER_CHORD, 60);
    CHECK(!gated(c, 60) && cr_di_part_notes(CR_PART_CHORD) == 0u, "layer panic: the last holder's note-off ends it");

    /* 6b. a sound load's panic_req: the part released, the layers' notes on it forgotten */
    reset_all();
    cr_di_route_set(CR_DI_LAYER_LEAD, CR_PART_BASS, 1, 1);
    cr_di_note_on(CR_DI_LAYER_LEAD, 60, 100);
    midi_drain();
    panic_req = 1u << CR_PART_BASS;
    events_block(CTL);
    CHECK(!gated(b, 60), "panic_req: the part released");
    CHECK(cr_di_notes_held(CR_DI_LAYER_LEAD) == 0u, "panic_req: the layer's note on it forgotten (%u)",
          (unsigned)cr_di_notes_held(CR_DI_LAYER_LEAD));
    CHECK(cr_di_part_notes(CR_PART_BASS) == 0u, "panic_req: no ownership left on the part");
    midi_drain();
    cr_di_note_off(CR_DI_LAYER_LEAD, 60);        /* (the key let go after the load: ends nothing) */
    CHECK(midi_count(0, 1, 0) == 0 && !gated(b, 60), "panic_req: a forgotten note's note-off ends nothing");
    cr_di_note_on(CR_DI_LAYER_LEAD, 60, 100);
    CHECK(gated(b, 60), "panic_req: the next press starts the note again");
    cr_di_note_off(CR_DI_LAYER_LEAD, 60);

    /* 6c. a MIDI in queue that overflowed: the same recovery */
    reset_all();
    cr_di_route_set(CR_DI_LAYER_CHORD, CR_PART_CHORD, 0, 0);
    cr_di_note_on(CR_DI_LAYER_CHORD, 64, 100);
    midi_in_overflow = 1;
    events_block(CTL);
    CHECK(!gated(c, 64), "overflow: the part released");
    CHECK(cr_di_notes_held(CR_DI_LAYER_CHORD) == 0u, "overflow: the layer's note on it forgotten");
    cr_di_note_off(CR_DI_LAYER_CHORD, 64);
    CHECK(!gated(c, 64) && cr_di_part_notes(CR_PART_CHORD) == 0u, "overflow: a forgotten note's note-off ends nothing");
    cr_di_note_on(CR_DI_LAYER_CHORD, 64, 100);
    CHECK(gated(c, 64), "overflow: the next press starts the note again");
    cr_di_note_off(CR_DI_LAYER_CHORD, 64);

    /* ---- 7. the input module wired to a layer ---- */
    {
        cr_di_input_t chord_in, lead_in;
        cr_di_input_init(&chord_in);
        cr_di_input_init(&lead_in);
        cr_di_input_out_set(&chord_in.out, cr_di_layer_ud(CR_DI_LAYER_CHORD),
                            cr_di_cb_note_on, cr_di_cb_note_off, cr_di_cb_all_off);
        cr_di_input_out_set(&lead_in.out, cr_di_layer_ud(CR_DI_LAYER_LEAD),
                            cr_di_cb_note_on, cr_di_cb_note_off, cr_di_cb_all_off);
        reset_all();
        /* slot 0: C major at C4, so its notes are 60 64 67 and the lead keys ascend C major from 60 */
        CHECK(cr_di_input_slot_set(&chord_in, 0, 0, CR_Q_MAJ, 0, 0), "input: slot 0 is C major");
        CHECK(cr_di_input_slot_set(&lead_in, 0, 0, CR_Q_MAJ, 0, 0), "input: the lead module has the same slot");
        CHECK(cr_di_input_slot_select(&lead_in, 0), "input: the lead module selects it (the harmony, no chord)");
        CHECK(cr_di_input_lead_note(&lead_in, 2) == 64, "input: lead key 2 is E4, a chord tone of C major (%d)",
              cr_di_input_lead_note(&lead_in, 2));

        CHECK(cr_di_input_key_down(&chord_in, 0, 100), "input: the chord key goes down");
        CHECK(gated(c, 60) && gated(c, 64) && gated(c, 67), "input: the chord sounds on the chord part");
        CHECK(!gated(b, 60) && !gated(b, 64) && !gated(b, 67), "input: and not on the lead part");

        CHECK(cr_di_input_lead_down(&lead_in, 2, 100), "input: lead key 2 goes down");
        CHECK(gated(b, 64), "input: E4 sounds on the lead part");
        CHECK(gated(c, 64), "input: the chord's E4 keeps sounding on the chord part");
        CHECK(ngated(c) == 3u && ngated(b) == 1u, "input: the same pitch is two notes on two parts (%u / %u)",
              (unsigned)ngated(c), (unsigned)ngated(b));

        /* the chord key let go: its E4 ends, the lead's keeps sounding */
        CHECK(cr_di_input_key_up(&chord_in, 0), "input: the chord key comes up");
        CHECK(!gated(c, 64) && !gated(c, 60) && !gated(c, 67), "input: the chord's notes end");
        CHECK(gated(b, 64), "input: the lead's E4 is untouched by the chord's release");

        /* a lead panic leaves the chord layer alone */
        CHECK(cr_di_input_key_down(&chord_in, 0, 100), "input: the chord key goes down again");
        CHECK(cr_di_input_panic(&lead_in) == 1, "input: the lead module's panic stops its one note");
        CHECK(!gated(b, 64), "input: the lead's E4 ended");
        CHECK(gated(c, 60) && gated(c, 64) && gated(c, 67), "input: the chord layer's notes are left alone");
        CHECK(!cr_di_input_lead_is_down(&lead_in, 2), "input: the lead key is up after the panic");
        CHECK(cr_di_input_key_up(&chord_in, 0), "input: the chord key comes up");
        CHECK(!ngated(c) && !ngated(b), "input: everything released");
    }

    /* ---- 8. the limits ---- */
    reset_all();
    /* a layer routed to no part still holds its notes and still sends MIDI */
    cr_di_route_set(CR_DI_LAYER_LEAD, CR_NOPART, 1, 2);
    CHECK(cr_di_part(CR_DI_LAYER_LEAD) == CR_NOPART, "limits: a layer can play no part");
    cr_di_note_on(CR_DI_LAYER_LEAD, 60, 100);
    CHECK(cr_di_notes_held(CR_DI_LAYER_LEAD) == 1u, "limits: a partless layer still holds its note");
    CHECK(!ngated(c) && !ngated(b), "limits: a partless layer starts no voice");
    midi_drain();
    CHECK(midi_count(1, 0, 0) == 1, "limits: a partless layer still sends its MIDI");
    cr_di_note_off(CR_DI_LAYER_LEAD, 60);
    midi_drain();
    CHECK(midi_count(0, 1, 0) == 1 && cr_di_notes_held(CR_DI_LAYER_LEAD) == 0u, "limits: and its note-off");

    /* a part above the two that sound is no part */
    cr_di_route_set(CR_DI_LAYER_LEAD, 2, 0, 1);
    CHECK(cr_di_part(CR_DI_LAYER_LEAD) == CR_NOPART, "limits: a part above the two that sound is no part (%u)",
          (unsigned)cr_di_part(CR_DI_LAYER_LEAD));

    /* a layer index out of range is inert */
    cr_di_route_set(CR_DI_NLAYER, CR_PART_CHORD, 1, 0);
    cr_di_note_on(CR_DI_NLAYER, 60, 100);
    cr_di_note_off(CR_DI_NLAYER, 60);
    cr_di_all_off(CR_DI_NLAYER);
    CHECK(cr_di_part(CR_DI_NLAYER) == CR_NOPART && cr_di_notes_held(CR_DI_NLAYER) == 0u,
          "limits: a layer index out of range is inert");
    CHECK(!ngated(c) && !ngated(b), "limits: and starts nothing");

    /* a note above 127 is masked, not written out of the table */
    reset_all();
    cr_di_note_on(CR_DI_LAYER_CHORD, 128, 100);
    CHECK(cr_di_note_held(CR_DI_LAYER_CHORD, 0) && !cr_di_note_held(CR_DI_LAYER_CHORD, 128),
          "limits: note 128 is masked to 0");
    CHECK(gated(c, 0), "limits: and sounds as note 0");
    cr_di_note_off(CR_DI_LAYER_CHORD, 128);
    CHECK(!gated(c, 0) && cr_di_notes_held(CR_DI_LAYER_CHORD) == 0u, "limits: its note-off ends it the same way");

    /* the layer handle: a cr_di_input_t's ud names its layer, and no handle is no layer */
    CHECK(cr_di_layer_of(cr_di_layer_ud(CR_DI_LAYER_CHORD)) == CR_DI_LAYER_CHORD, "limits: the chord handle");
    CHECK(cr_di_layer_of(cr_di_layer_ud(CR_DI_LAYER_LEAD)) == CR_DI_LAYER_LEAD, "limits: the lead handle");
    CHECK(cr_di_layer_of(0) == CR_DI_NLAYER, "limits: no handle is no layer");
    cr_di_cb_note_on(0, 60, 100);                /* (a module wired with no handle: inert) */
    CHECK(!ngated(c) && !ngated(b), "limits: a callback with no handle starts nothing");

    /* ---- 9. power-on: cr_out_init leaves nothing held and the routing as it was ---- */
    reset_all();
    cr_di_route_set(CR_DI_LAYER_LEAD, CR_PART_BASS, 1, 4);
    cr_di_note_on(CR_DI_LAYER_CHORD, 60, 100);
    cr_di_note_on(CR_DI_LAYER_LEAD, 67, 100);
    CHECK(cr_di_notes_held(CR_DI_LAYER_CHORD) == 1u && cr_di_notes_held(CR_DI_LAYER_LEAD) == 1u,
          "power-on: notes held before it");
    cr_out_init();
    CHECK(cr_di_notes_held(CR_DI_LAYER_CHORD) == 0u && cr_di_notes_held(CR_DI_LAYER_LEAD) == 0u,
          "power-on: cr_out_init leaves nothing held (%u / %u)", (unsigned)cr_di_notes_held(CR_DI_LAYER_CHORD),
          (unsigned)cr_di_notes_held(CR_DI_LAYER_LEAD));
    CHECK(cr_di_part_notes(0) == 0u && cr_di_part_notes(1) == 0u, "power-on: no ownership left on either part");
    CHECK(cr_di_part(CR_DI_LAYER_LEAD) == CR_PART_BASS && cr_di_midi_en(CR_DI_LAYER_LEAD) &&
          cr_di_ch(CR_DI_LAYER_LEAD) == 4u, "power-on: the routing is left as it was");
    cr_di_note_on(CR_DI_LAYER_LEAD, 67, 100);
    CHECK(gated(b, 67), "power-on: a note after it sounds");
    cr_di_note_off(CR_DI_LAYER_LEAD, 67);

    printf("cr_di_layer_routing_test: %d checks, %d failed\n", checks, fails);
    return fails ? 1 : 0;
}
