#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
set -eu

ROOT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
TMP_DIR=$(mktemp -d "${TMPDIR:-/tmp}/di_tremolo_check.XXXXXX")
trap 'rm -rf "$TMP_DIR"' EXIT

cat << 'EOF' > "$TMP_DIR/di_tremolo_test.c"
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include "di_tremolo.h"

#define SR 44100u

static int check_bypass(void)
{
    di_tremolo_t st;
    int16_t orig[512];
    int16_t buf[512];
    uint32_t i;

    di_tremolo_init(&st, SR);
    di_tremolo_set_rate(&st, 52u);
    di_tremolo_set_depth(&st, 0);

    for (i = 0; i < 512u; i++) {
        int32_t v = (int32_t)(i * 131u) - 32768;
        if (i == 0u) v = -32768;
        if (i == 1u) v = 32767;
        if (i == 2u) v = 0;
        orig[i] = (int16_t)v;
        buf[i] = orig[i];
    }

    di_tremolo_process(&st, buf, 512u);
    for (i = 0; i < 512u; i++) {
        if (buf[i] != orig[i]) {
            fprintf(stderr, "FAIL bypass at %u: got %d expected %d\n",
                    i, (int)buf[i], (int)orig[i]);
            return 1;
        }
    }
    printf("PASS bypass (depth 0 exact)\n");
    return 0;
}

static int check_full_range_and_curve(void)
{
    static const int depths[] = {16, 32, 64, 96, 127};
    int16_t prev_min = 32767;
    size_t d_idx;

    for (d_idx = 0; d_idx < sizeof(depths) / sizeof(depths[0]); d_idx++) {
        di_tremolo_t st;
        int16_t buf[SR];
        int16_t min_v = 32767, max_v = -32768;
        uint32_t i;

        di_tremolo_init(&st, SR);
        di_tremolo_set_rate(&st, 40u);
        di_tremolo_set_depth(&st, depths[d_idx]);

        for (i = 0; i < SR; i++)
            buf[i] = 32767;

        di_tremolo_process(&st, buf, SR);
        for (i = 0; i < SR; i++) {
            if (buf[i] < 0) {
                fprintf(stderr, "FAIL sign/wrap at depth %d idx %u: %d\n",
                        depths[d_idx], i, (int)buf[i]);
                return 1;
            }
            if (buf[i] < min_v) min_v = buf[i];
            if (buf[i] > max_v) max_v = buf[i];
        }
        printf("  depth=%3d -> min=%5d max=%5d\n", depths[d_idx], (int)min_v, (int)max_v);
        if (min_v >= prev_min) {
            fprintf(stderr, "FAIL curve not monotonically deeper at depth %d (%d >= %d)\n",
                    depths[d_idx], (int)min_v, (int)prev_min);
            return 1;
        }
        prev_min = min_v;

        if (depths[d_idx] == 127) {
            if (max_v < 32700 || min_v > 10) {
                fprintf(stderr, "FAIL depth 127 range: min=%d max=%d\n",
                        (int)min_v, (int)max_v);
                return 1;
            }
        }
    }
    printf("PASS depth 127 full range & monotonic curve\n");
    return 0;
}

static int check_rate_accuracy(float rate_hz)
{
    di_tremolo_t st;
    int16_t buf[SR];
    uint32_t i;
    int crossings = 0;
    uint32_t first_cross = 0, last_cross = 0;
    const int16_t thresh = 24000;
    double measured_hz, rel_err;

    di_tremolo_init(&st, SR);
    di_tremolo_set_rate(&st, (uint32_t)(rate_hz * 8.0f + 0.5f));
    di_tremolo_set_depth(&st, 127);

    for (i = 0; i < SR; i++)
        buf[i] = 32767;

    di_tremolo_process(&st, buf, SR);

    for (i = 1; i < SR; i++) {
        if (buf[i - 1] < thresh && buf[i] >= thresh) {
            if (crossings == 0)
                first_cross = i;
            last_cross = i;
            crossings++;
        }
    }
    if (crossings < 2) {
        fprintf(stderr, "FAIL rate %.2f Hz: too few crossings (%d)\n",
                (double)rate_hz, crossings);
        return 1;
    }
    measured_hz = (double)(crossings - 1) * (double)SR / (double)(last_cross - first_cross);
    rel_err = (measured_hz - (double)rate_hz) / (double)rate_hz;
    if (rel_err < 0.0)
        rel_err = -rel_err;

    printf("  rate=%.2f Hz -> crossings=%d measured=%.4f Hz (err=%.4f%%)\n",
           (double)rate_hz, crossings, measured_hz, rel_err * 100.0);
    if (rel_err > 0.01) {
        fprintf(stderr, "FAIL rate %.2f Hz: error %.4f%% > 1%%\n",
                (double)rate_hz, rel_err * 100.0);
        return 1;
    }
    return 0;
}

static int check_no_clipping(void)
{
    static const int depths[] = {0, 1, 32, 64, 96, 127};
    size_t d_idx;
    int16_t buf[2048];
    uint32_t i;

    for (d_idx = 0; d_idx < sizeof(depths) / sizeof(depths[0]); d_idx++) {
        di_tremolo_t st;
        di_tremolo_init(&st, SR);
        di_tremolo_set_rate(&st, 90u);
        di_tremolo_set_depth(&st, depths[d_idx]);

        for (i = 0; i < 2048u; i++)
            buf[i] = (i & 1u) ? -32768 : 32767;

        di_tremolo_process(&st, buf, 2048u);
        for (i = 0; i < 2048u; i++) {
            if (i & 1u) {
                if (buf[i] > 0) {
                    fprintf(stderr, "FAIL negative clip/wrap at depth %d idx %u: %d\n",
                            depths[d_idx], i, (int)buf[i]);
                    return 1;
                }
            } else {
                if (buf[i] < 0) {
                    fprintf(stderr, "FAIL positive clip/wrap at depth %d idx %u: %d\n",
                            depths[d_idx], i, (int)buf[i]);
                    return 1;
                }
            }
        }
    }
    printf("PASS no output clipping beyond sample range\n");
    return 0;
}

int main(void)
{
    if (check_bypass() != 0)
        return 1;
    if (check_full_range_and_curve() != 0)
        return 1;
    if (check_rate_accuracy(2.0f) != 0)
        return 1;
    if (check_rate_accuracy(5.0f) != 0)
        return 1;
    if (check_rate_accuracy(12.0f) != 0)
        return 1;
    printf("PASS rate accuracy within 1%% at 44100 Hz\n");
    if (check_no_clipping() != 0)
        return 1;
    return 0;
}
EOF

cc -Wall -Werror -O2 -I"$ROOT_DIR/firmware/src" \
    -o "$TMP_DIR/di_tremolo_test" \
    "$TMP_DIR/di_tremolo_test.c" \
    "$ROOT_DIR/firmware/src/di_tremolo.c"

"$TMP_DIR/di_tremolo_test"
