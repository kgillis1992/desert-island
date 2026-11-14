/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef DI_TREMOLO_H
#define DI_TREMOLO_H

#include <stdint.h>

/* Pure, allocation-free amplitude tremolo for Desert Island send 4.
 * Fixed-point Q15 LFO with 32-bit integer phase accumulator; no libm. */
typedef struct {
    uint32_t sample_rate;
    uint32_t phase;      /* 32-bit LFO phase accumulator [0, 2^32) */
    uint32_t phase_inc;  /* phase step per sample */
    uint16_t depth_q15;  /* mapped modulation depth in Q15 (0..32768) */
    uint8_t  depth;      /* raw depth parameter (0..127) */
    uint32_t rate_8ths;  /* current LFO rate in eighths of a Hz (integer only) */
} di_tremolo_t;

void di_tremolo_init(di_tremolo_t *state, uint32_t sample_rate);
void di_tremolo_set_depth(di_tremolo_t *state, int depth);
void di_tremolo_set_rate(di_tremolo_t *state, uint32_t rate_8ths);
void di_tremolo_process(di_tremolo_t *state, int16_t *buf, uint32_t n);

#endif /* DI_TREMOLO_H */
