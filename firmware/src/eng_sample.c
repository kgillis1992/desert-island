/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments */
/* Factory tapes from FMEL-1: D VIBES and A FLUTE (tools/gen_samples.py). */
/* IMA ADPCM sample sets (tools/gen_samples.py), native rates, zones across
 * the keyboard, loops with the ADPCM state stored at the loop start.
 * SET is P_E5: each catalog sound fixes it (Vibe, Flute, Strings); the editor hides it. */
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
static __attribute__((noinline)) int32_t sample_next(const smp_zone_t *z, voice_t *v)
{
    uint32_t pos = v->ph[0], b, code;
    int32_t pred = v->s[0], idx = v->s[1], step, vd;
    if (pos >= z->n) {                           /* keep looping through the envelope's release */
        pos = z->ls;
        pred = z->pred;
        idx = z->idx;
    }
    b = SMP_DATA[z->off + (pos >> 1)];
    code = (b >> ((pos & 1u) << 2)) & 15u;
    step = IMA_STEP[(uint32_t)idx <= 88u ? idx : 88];
    vd = step >> 3;
    if (code & 4u)
        vd += step;
    if (code & 2u)
        vd += step >> 1;
    if (code & 1u)
        vd += step >> 2;
    pred = clamp(pred + ((code & 8u) ? -vd : vd), -32768, 32767);
    v->s[0] = pred;
    v->s[1] = clamp(idx + IMA_IDX[code & 7u], 0, 88);
    v->ph[0] = pos + 1u;
    return pred;
}

static void sample_note_on(track_t *t, voice_t *v)
{
    uint32_t si = (uint32_t)t->p[P_E5] % SMP_NSETS, i, zi = 0xFFFFu, width = 128u;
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

/* Interpolate a new motor speed over each slow revolution. The two oscillations
 * share that speed variation, with flutter contributing 1/8 of the excursion. */
static void sample_block(track_t *t)
{
    int32_t speed = t->motor.from + (((t->motor.to - t->motor.from) *
                                      (int32_t)(t->motor.slow >> 16)) >> 16);
    uint32_t previous = t->motor.slow;
    /* Q32 phase increments per frame at 44100 Hz: 0.45..0.85 and 5..8 Hz. */
    t->motor.slow += t->block_frames * (43826u + 152u * speed);
    t->motor.fast += t->block_frames * (486958u + 1145u * speed);
    if (t->motor.slow < previous) {
        t->motor.rng = t->motor.rng * 1664525u + 1013904223u;
        t->motor.from = t->motor.to;
        t->motor.to = (int32_t)(t->motor.rng >> 24);
    }
    t->motor.wave = (7 * osc_sine(t->motor.slow) + osc_sine(t->motor.fast)) >> 3;
}

static void sample_render(track_t *t, voice_t *v, int32_t *out, uint32_t n, const vmod_t *m)
{
    const int16_t *p = t->p;
    const smp_zone_t *z = smp_zone((uint32_t)v->s[4]);
    uint32_t frac, r, rate, stepq;
    int32_t d16, fine, lp, drv, dg, s2, s3, lps, da, aq;
    int32_t *end;
    if (v->s[6] || !z->n) {
        v->active = 0;
        return;
    }
    if (!n)
        return;
    frac = v->ph[1];
    d16 = m->pitch16 + p[P_E1] * 16 - z->root16;   /* MIDI pitch plus up to two octaves of TUNE */
    r = sample_pow2_q16(d16);
    /* The 11025 Hz tapes have rate 16384. Apply Q12 fine tune (plus FINE in
     * cents: 1 ct = 2.366 / 4096) first, then one wide multiply per block. */
    fine = m->fine + ((p[P_E2] * 2423) >> 10);
    rate = z->rate * (uint32_t)(4096 + fine);
    stepq = (uint32_t)(((uint64_t)r * rate + (1u << 27)) >> 28);
    if (p[P_E0] && stepq < 65536u) {
        /* A Q16 depth of 1842 is about 48 cents (knob 127). Square the knob: about 12
         * cents at halfway, 3 at a quarter. Limit both directions by the upward
         * headroom before applying phase. */
        uint32_t depth = (1871u * p[P_E0] * p[P_E0] + 8192u) >> 14;
        int32_t span = (int32_t)((stepq * depth + 32768u) >> 16);
        if ((uint32_t)span > 65536u - stepq)
            span = (int32_t)(65536u - stepq);
        stepq += (span * t->motor.wave + 16384) >> 15;
    }
    /* Audio-deadline bound: at most one source sample per output sample, so
     * sample_next runs at most once per output frame for every voice. Pitch
     * stops rising beyond two octaves above the zone root (TUNE included). */
    if (stepq > 65536u)
        stepq = 65536u;
    lp = 4000 + ((clamp((p[P_E4] << 8) + m->cutoff, 0, 127 << 8) * 28767) >> 15);
    drv = p[P_E6];
    dg = drv * 150;
    if (z->decay) {
        uint32_t ran = (frac + stepq * n) >> 16, until_peak = v->ph[2];
        if (ran > until_peak) {
            uint32_t loss = (ran - until_peak) * z->decay;
            v->s[5] -= (int32_t)(((uint64_t)v->s[5] * loss) >> 24);
            v->ph[2] = 0;
        } else
            v->ph[2] = until_peak - ran;
    }
    s2 = v->s[2];
    s3 = v->ph[0] == 0 ? sample_next(z, v) : v->s[3];   /* prime the interpolator */
    lps = v->s[7];
    da = m->amp1 - m->amp0;
    aq = m->amp0 * CTL + (da < 0 ? CTL - 1 : 0);
    for (end = out + n; out != end; out++) {
        int32_t s, amp;
        frac += stepq;
        if (frac >= 65536u) {                    /* stepq <= 65536: never more than one */
            frac -= 65536u;
            s2 = s3;
            s3 = sample_next(z, v);
        }
        s = s2 + (((s3 - s2) * (int32_t)(frac >> 1)) >> 15);
        if (dg)
            s = softclip(s + (((s >> 2) * dg) >> 11));   /* = s * drv * 600 / 32768, no overflow */
        lps += mulq15(s - lps, lp);               /* gentle tone control (CUT) */
        amp = aq >> CTL_LOG2;
        aq += da;
        *out += mulq15(mulq15(lps, amp), VOICE_FS) * 2;
    }
    v->ph[1] = frac;
    v->s[2] = s2;
    v->s[3] = s3;
    v->s[7] = lps;
}

#define SAMPLE_FILTER_REST 16
#define SAMPLE_FILTER_TAIL_BLOCKS 256u  /* about 186 ms at the device's block size */

/* Butterworth biquad on the summed part. Slew at most one detent per
 * control block and interpolate its coefficients within the block. The
 * innermost eight detents fade to dry before changing filter topology. */
static void sample_filter(track_t *t, int32_t *out, uint32_t n, uint32_t nr)
{
    int old = t->dj.position, target = clamp(t->p[P_E3], -64, 63);
    if (!n)
        return;
    if (!old && !target) {
        if (t->dj.tail_blocks)
            t->dj.tail_blocks = 0;
        return;
    }
    int pos = old + clamp(target - old, -1, 1);
    if (nr) {
        t->dj.tail_blocks = 0;
    } else if (!old || t->dj.tail_blocks >= SAMPLE_FILTER_TAIL_BLOCKS ||
               (t->dj.y1 >= -SAMPLE_FILTER_REST && t->dj.y1 <= SAMPLE_FILTER_REST &&
                t->dj.y2 >= -SAMPLE_FILTER_REST && t->dj.y2 <= SAMPLE_FILTER_REST)) {
        t->dj.position = target;
        t->dj.x1 = t->dj.x2 = t->dj.y1 = t->dj.y2 = t->dj.error = 0;
        t->dj.tail_blocks = 0;
        return;
    } else {
        /* The mixer must take every block rendered on silence, including the last one. */
        t->dj.tail_blocks++;
    }
    int hp = (old ? old : pos) > 0;
    /* Each side has its own open endpoint at zero. */
    int index = hp ? 65 : 64;
    const int32_t *a = SMP_BIQUAD[index + old], *b = SMP_BIQUAD[index + pos];
    int32_t gain = a[0], pole = a[1], wet = clamp(hp ? old : -old, 0, 8) * 4096;
    int32_t dg = 0, dp = 0, dw = 0;
    if (pos != old) {
        dg = (b[0] - gain) / (int32_t)n;
        dp = (b[1] - pole) / (int32_t)n;
        dw = (clamp(hp ? pos : -pos, 0, 8) * 4096 - wet) / (int32_t)n;
    }
    if (!old) {
        t->dj.x1 = t->dj.x2 = hp ? 0 : out[0];
        t->dj.y1 = t->dj.y2 = hp ? 0 : out[0];
        t->dj.error = 0;
    }
    for (uint32_t i = 0; i < n; i++) {
        int32_t x = out[i], y1 = t->dj.y1;
        gain += dg;
        pole += dp;
        wet += dw;
        /* H(z) numerator is gain*(1 +/- z^-1)^2. Unity passband
         * gain fixes the first feedback coefficient from gain and pole. */
        int32_t ref = hp ? -y1 : y1;
        int32_t feed = x + t->dj.x2 + (hp ? -2 : 2) * t->dj.x1 - 4 * ref;
        int64_t sum = (int64_t)gain * feed + (int64_t)pole * (ref - t->dj.y2) + t->dj.error;
        int32_t delta = (int32_t)(sum >> 24);
        int32_t y = ref + delta;
        t->dj.error = (uint32_t)sum & 0xffffff;  /* retain sub-LSB feedback at low cutoffs */
        t->dj.x2 = t->dj.x1;
        t->dj.x1 = x;
        t->dj.y2 = y1;
        t->dj.y1 = y;
        out[i] = x + (int32_t)(((int64_t)(y - x) * wet) >> 15);
    }
    t->dj.position = pos;
    if (!pos)
        t->dj.x1 = t->dj.x2 = t->dj.y1 = t->dj.y2 = t->dj.error = 0;
}

static uint32_t sample_tail(track_t *t)
{
    return t->dj.tail_blocks != 0;
}

static const engine_t ENG_SAMPLE = {
    .name = "SAMPLE",
    .page_title = {"TUNE", "TONE"},
    .edit = {
        {"WOW", F_INT, 0, 127, 0, 0, 0},
        {"TUNE", F_SEMI, -24, 24, 0, 0, 0},
        {"FINE", F_INT, -50, 50, 0, 0, "ct"},
        {"FILT", F_INT, -64, 63, 0, 0, 0},
        {"CUT", F_INT, 0, 127, 127, 0, 0},
        {"-", F_ENUM, 0, SMP_NSETS - 1, 0, SMP_SET_NAMES, 0},   /* SET: fixed by the catalog entry, not editable */
        {"DRV", F_PCT, 0, 127, 0, 0, 0},
        {"-", F_INT, 0, 0, 0, 0, 0},
    },
    .presets = SMP_PRESET_TABLE,
    .npresets = NELEM(SMP_PRESET_TABLE),
    .block = sample_block,
    .post = sample_filter,
    .tail = sample_tail,
    .note_on = sample_note_on,
    .amp = sample_amp,
    .render = sample_render,
    .knob = {P_E0, P_E4, P_ATK, P_REL},
    .sampled = 1,
};
