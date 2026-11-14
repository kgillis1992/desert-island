/* SPDX-License-Identifier: GPL-3.0-only */
#include "di_tremolo.h"

/* 256-entry full-cycle Q15 sine table: round(32767 * sin(2 * pi * i / 256)). */
static const int16_t TREM_SINE[256] = {
         0,    804,   1608,   2410,   3212,   4011,   4808,   5602,
      6393,   7179,   7962,   8739,   9512,  10278,  11039,  11793,
     12539,  13279,  14010,  14732,  15446,  16151,  16846,  17530,
     18204,  18868,  19519,  20159,  20787,  21403,  22005,  22594,
     23170,  23731,  24279,  24811,  25329,  25832,  26319,  26790,
     27245,  27683,  28105,  28510,  28898,  29268,  29621,  29956,
     30273,  30571,  30852,  31113,  31356,  31580,  31785,  31971,
     32137,  32285,  32412,  32521,  32609,  32678,  32728,  32757,
     32767,  32757,  32728,  32678,  32609,  32521,  32412,  32285,
     32137,  31971,  31785,  31580,  31356,  31113,  30852,  30571,
     30273,  29956,  29621,  29268,  28898,  28510,  28105,  27683,
     27245,  26790,  26319,  25832,  25329,  24811,  24279,  23731,
     23170,  22594,  22005,  21403,  20787,  20159,  19519,  18868,
     18204,  17530,  16846,  16151,  15446,  14732,  14010,  13279,
     12539,  11793,  11039,  10278,   9512,   8739,   7962,   7179,
      6393,   5602,   4808,   4011,   3212,   2410,   1608,    804,
         0,   -804,  -1608,  -2410,  -3212,  -4011,  -4808,  -5602,
     -6393,  -7179,  -7962,  -8739,  -9512, -10278, -11039, -11793,
    -12539, -13279, -14010, -14732, -15446, -16151, -16846, -17530,
    -18204, -18868, -19519, -20159, -20787, -21403, -22005, -22594,
    -23170, -23731, -24279, -24811, -25329, -25832, -26319, -26790,
    -27245, -27683, -28105, -28510, -28898, -29268, -29621, -29956,
    -30273, -30571, -30852, -31113, -31356, -31580, -31785, -31971,
    -32137, -32285, -32412, -32521, -32609, -32678, -32728, -32757,
    -32767, -32757, -32728, -32678, -32609, -32521, -32412, -32285,
    -32137, -31971, -31785, -31580, -31356, -31113, -30852, -30571,
    -30273, -29956, -29621, -29268, -28898, -28510, -28105, -27683,
    -27245, -26790, -26319, -25832, -25329, -24811, -24279, -23731,
    -23170, -22594, -22005, -21403, -20787, -20159, -19519, -18868,
    -18204, -17530, -16846, -16151, -15446, -14732, -14010, -13279,
    -12539, -11793, -11039, -10278,  -9512,  -8739,  -7962,  -7179,
     -6393,  -5602,  -4808,  -4011,  -3212,  -2410,  -1608,   -804
};

static inline int32_t trem_sine_q15(uint32_t phase)
{
    uint32_t idx = phase >> 24;
    int32_t frac = (int32_t)((phase >> 9) & 0x7FFFu);
    int32_t a = TREM_SINE[idx];
    int32_t b = TREM_SINE[(idx + 1u) & 255u];
    return a + (((b - a) * frac) >> 15);
}

void di_tremolo_init(di_tremolo_t *state, uint32_t sample_rate)
{
    if (!state)
        return;
    state->sample_rate = sample_rate ? sample_rate : 44100u;
    state->phase = 0u;
    state->depth = 0u;
    state->depth_q15 = 0u;
    di_tremolo_set_rate(state, 32u);   /* 4 Hz */
}

/*
 * Mild-to-intense depth curve (depth 0..127 -> depth_q15 0..32768):
 *   x = depth / 127.0
 *   y = 0.35 * x + 0.65 * x^2
 *
 * A linear depth knob concentrates too much perceived change in the bottom half
 * and feels abrupt early on. Blending 35% linear with 65% quadratic gives:
 *   - depth   0 ->   0.0%  (exact bypass)
 *   - depth  16 ->   5.4%  (subtle shimmer)
 *   - depth  32 ->  12.9%  (mild, musical pulse)
 *   - depth  64 ->  34.1%  (clear, classic tremolo; more noticeable than chorus)
 *   - depth  96 ->  63.6%  (deep throb)
 *   - depth 127 -> 100.0%  (full-range chop, 32768 in Q15)
 *
 * Above depth 64, di_tremolo_process also progressively blends in a monotonic
 * cubic soft-square shaping of the sine LFO (3*s - s^3)/2 so intense settings
 * take on a punchier, slightly freaky optical-chopper character while keeping
 * the exact fundamental rate and zero clipping.
 */
void di_tremolo_set_depth(di_tremolo_t *state, int depth)
{
    uint32_t d, x_q15, x2_q15, y_q15;
    if (!state)
        return;
    if (depth <= 0) {
        state->depth = 0u;
        state->depth_q15 = 0u;
        return;
    }
    d = (depth >= 127) ? 127u : (uint32_t)depth;
    state->depth = (uint8_t)d;
    x_q15 = (d * 32768u + 63u) / 127u;
    x2_q15 = (x_q15 * x_q15) >> 15;
    y_q15 = (11469u * x_q15 + 21299u * x2_q15) >> 15;
    if (y_q15 > 32768u)
        y_q15 = 32768u;
    state->depth_q15 = (uint16_t)y_q15;
}

/* Rate in eighths of a Hz, integer only: the AC79 compiler library has no
 * int-to-float or double helpers (__floatunsisf, __floatunsidf), so the module
 * takes no float at all. phase_inc = rate_hz * 2^32 / sample_rate
 *                                  = rate_8ths * 2^29 / sample_rate. */
void di_tremolo_set_rate(di_tremolo_t *state, uint32_t rate_8ths)
{
    uint32_t sr, q, rem, step;
    if (!state)
        return;
    sr = state->sample_rate;
    if (rate_8ths > 1024u)          /* 128 Hz: far above any LFO setting (0..129) */
        rate_8ths = 1024u;
    state->rate_8ths = rate_8ths;
    q = (1u << 29) / sr;
    rem = (1u << 29) % sr;
    step = rate_8ths * q + (rate_8ths * rem + sr / 2u) / sr;
    state->phase_inc = step;
}

void di_tremolo_process(di_tremolo_t *state, int16_t *buf, uint32_t n)
{
    uint32_t i, phase, inc;
    int32_t depth_q15, drive;
    if (!state || !buf || n == 0u)
        return;
    phase = state->phase;
    inc = state->phase_inc;
    if (state->depth == 0u || state->depth_q15 == 0u) {
        /* Exact bypass: leave samples untouched while keeping LFO phase advancing. */
        state->phase = phase + inc * n;
        return;
    }
    depth_q15 = (int32_t)state->depth_q15;
    drive = (state->depth > 64u) ? ((int32_t)(state->depth - 64u) * 520) : 0;

    for (i = 0u; i < n; i++) {
        int32_t s = trem_sine_q15(phase);
        int32_t inv_u, gain, y;
        if (drive > 0) {
            int32_t s2 = (s * s) >> 15;
            int32_t s3 = (s * s2) >> 15;
            int32_t s_sat = (s * 3 - s3) >> 1;
            s += ((s_sat - s) * drive) >> 15;
        }
        /* inv_u = (1 - s) / 2 in [0, 32767]: 0 at peak (gain 1.0), 32767 at trough. */
        inv_u = (32767 - s) >> 1;
        gain = 32768 - ((depth_q15 * inv_u) >> 15);
        y = ((int32_t)buf[i] * gain) >> 15;
        if (y > 32767)
            y = 32767;
        else if (y < -32768)
            y = -32768;
        buf[i] = (int16_t)y;
        phase += inc;
    }
    state->phase = phase;
}
