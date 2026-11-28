/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments */
/* Factory tapes from FMEL-1: D VIBES and A FLUTE (tools/gen_samples.py). */
/* IMA ADPCM sample sets (tools/gen_samples.py), native rates, zones across
 * the keyboard, loops with the ADPCM state stored at the loop start.
 * SET is P_E0 (EDIT 1, KNOB 1). */
typedef struct {
    uint32_t off, n, ls;         /* byte offset, samples, loop start (exclusive end is n) */
    uint32_t rate;               /* source rate / 44100, Q16 */
    int16_t root16;              /* root pitch in 1/16 semitone */
    int16_t pred;                /* ADPCM state at the loop start */
    uint16_t decay, peak;        /* decay per source sample (Q24), starting at peak */
    uint8_t idx, lo, hi;
} smp_zone_t;
typedef struct {
    const char *name;
    uint16_t z0, nz;
} smp_set_t;
#include "felucca_samples.h"

static const int16_t IMA_STEP[89] = {
    7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66, 73, 80, 88, 97,
    107, 118, 130, 143, 157, 173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449, 494, 544, 598, 658, 724, 796,
    876, 963, 1060, 1166, 1282, 1411, 1552, 1707, 1878, 2066, 2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428,
    4871, 5358, 5894, 6484, 7132, 7845, 8630, 9493, 10442, 11487, 12635, 13899, 15289, 16818, 18500, 20350,
    22385, 24623, 27086, 29794, 32767};
static const int8_t IMA_IDX[8] = {-1, -1, -1, -1, 2, 4, 6, 8};
/* 2^(i/192), Q16: pitch ratios in 1/16 semitones, d16 >= -3072 (16 octaves down) */
static uint32_t sample_pow2_q16(int32_t d16)
{
    uint32_t u = (uint32_t)(d16 + 192 * 16), oct = u / 192u;     /* no loop for negative d16 */
    uint32_t r = pitch_inc(1600 + u % 192u) / (pitch_inc(1600) >> 16);   /* 2^(d/192) via the pitch table */
    return oct >= 16u ? r << (oct - 16u) : r >> (16u - oct);
}

static inline const smp_zone_t *smp_zone(uint32_t zi) { return &SMP_ZONES[zi]; }

/* voice: ph[0] position (samples), ph[1] fraction Q16, ph[2] samples until decay,
 * s[0] predictor, s[1] step index, s[2] previous sample, s[3] current sample,
 * s[4] zone, s[5] decay gain Q24, s[6] invalid zone, s[7] low-pass state */
static inline int32_t sample_next(const smp_zone_t *z, voice_t *v)
{
    uint32_t pos = v->ph[0], b = SMP_DATA[z->off + (pos >> 1)];
    uint32_t code = (pos & 1u) ? (b >> 4) : (b & 15u);
    int32_t step = IMA_STEP[(uint32_t)v->s[1] <= 88u ? v->s[1] : 88], vd = step >> 3;
    if (code & 4u)
        vd += step;
    if (code & 2u)
        vd += step >> 1;
    if (code & 1u)
        vd += step >> 2;
    v->s[0] = clamp(v->s[0] + ((code & 8u) ? -vd : vd), -32768, 32767);
    v->s[1] = clamp(v->s[1] + IMA_IDX[code & 7u], 0, 88);
    v->ph[0] = pos + 1;
    return v->s[0];
}

static void sample_note_on(track_t *t, voice_t *v)
{
    uint32_t si = (uint32_t)t->p[P_E0] % SMP_NSETS, i, zi = 0xFFFFu, width = 128u;
    if (si < SMP_NSETS) {
        const smp_set_t *set = &SMP_SETS[si];
        for (i = 0; i < set->nz; i++) {
            const smp_zone_t *z = &SMP_ZONES[set->z0 + i];
            if (v->note >= z->lo && v->note <= z->hi && z->hi - z->lo <= width) {
                zi = set->z0 + i;
                width = z->hi - z->lo;
            }
        }
        v->s[4] = (int32_t)(zi == 0xFFFFu ? set->z0 : zi);
    }
    v->ph[0] = 0;
    v->ph[1] = 0;
    v->ph[2] = smp_zone((uint32_t)v->s[4])->peak;
    v->s[0] = 0;
    v->s[1] = 0;
    v->s[2] = v->s[3] = 0;
    v->s[5] = 1 << 24;
    v->s[6] = zi == 0xFFFFu;     /* no zone covers the note */
    v->s[7] = 0;                 /* lo-pass state */
}

static int32_t sample_amp(track_t *t, voice_t *v, int32_t env)
{
    (void)t;
    return mulq15(env, v->s[5] >> 9);
}

static void sample_render(track_t *t, voice_t *v, int32_t *out, uint32_t n, const vmod_t *m)
{
    const int16_t *p = t->p;
    const smp_zone_t *z = smp_zone((uint32_t)v->s[4]);
    uint32_t i, frac = v->ph[1];
    int32_t d16 = m->pitch16 + p[P_E1] * 16 - z->root16;   /* MIDI pitch plus up to two octaves of TUNE */
    uint32_t r = sample_pow2_q16(d16);
    /* The 11025 Hz tapes have rate 16384. Apply Q12 fine tune to the
     * rate first, then do one wide multiply and round once per block. */
    uint32_t rate = z->rate * (4096 + m->fine);
    uint32_t stepq = (uint32_t)(((uint64_t)r * rate + (1u << 27)) >> 28);
    int32_t bits = p[P_E2], lp = 4000 + ((clamp((p[P_E4] << 8) + m->cutoff, 0, 127 << 8) * 28767) >> 15);
    int32_t drv = p[P_E6], sh = bits / 10;
    if (v->s[6] || !z->n) {
        v->active = 0;
        return;
    }
    if (z->decay) {
        uint32_t ran = (frac + stepq * n) >> 16, until_peak = v->ph[2];
        if (ran > until_peak) {
            uint32_t loss = (ran - until_peak) * z->decay;
            v->s[5] -= (int32_t)(((uint64_t)v->s[5] * loss) >> 24);
            v->ph[2] = 0;
        } else
            v->ph[2] = until_peak - ran;
    }
    if (v->ph[0] == 0)
        v->s[3] = sample_next(z, v);                 /* prime the interpolator */
    for (i = 0; i < n; i++) {
        int32_t s;
        frac += stepq;
        while (frac >= 65536u) {
            frac -= 65536u;
            v->s[2] = v->s[3];
            if (v->ph[0] >= z->n) {                  /* keep looping through the envelope's release */
                v->ph[0] = z->ls;
                v->s[0] = z->pred;
                v->s[1] = z->idx;
            }
            v->s[3] = sample_next(z, v);
        }
        s = v->s[2] + (((v->s[3] - v->s[2]) * (int32_t)(frac >> 1)) >> 15);
        if (sh)                                       /* BITS: 0 = clean, up to 12 bits removed */
            s = (s >> sh) << sh;
        if (drv)
            s = softclip(s + (((s >> 2) * (drv * 150)) >> 11));   /* = s * drv * 600 / 32768, no overflow */
        v->s[7] += mulq15(s - v->s[7], lp);           /* gentle tone control (CUT) */
        out[i] += voice_amp(v->s[7], m, i) << 1;
    }
    v->ph[1] = frac;
}

static const engine_t ENG_SAMPLE = {
    .name = "SAMPLE",
    .page_title = {"SET", "TONE"},
    .edit = {
        {"SET", F_ENUM, 0, SMP_NSETS - 1, 0, SMP_SET_NAMES, 0},
        {"TUNE", F_SEMI, -24, 24, 0, 0, 0},
        {"BITS", F_INT, 0, 127, 0, 0, 0},
        {"-", F_INT, 0, 0, 0, 0, 0},
        {"CUT", F_INT, 0, 127, 127, 0, 0},
        {"-", F_INT, 0, 0, 0, 0, 0},
        {"DRV", F_PCT, 0, 127, 0, 0, 0},
        {"-", F_INT, 0, 0, 0, 0, 0},
    },
    .presets = SMP_PRESET_TABLE,
    .npresets = NELEM(SMP_PRESET_TABLE),
    .note_on = sample_note_on,
    .amp = sample_amp,
    .render = sample_render,
    .knob = {P_E0, P_E4, P_ATK, P_REL},
    .sampled = 1,
};
