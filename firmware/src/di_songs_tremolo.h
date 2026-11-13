/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef DI_SONGS_TREMOLO_H
#define DI_SONGS_TREMOLO_H
/* UI-lane bridge for the effects owner: raw send-4 tremolo depth, 0..127,
 * per layer (0 chord, 1 lead). Song restore updates these values together
 * with tones and sends. The audio effect can read them at block boundaries;
 * its control lane must use set when the depth changes. No DSP state saved. */
unsigned di_songs_tremolo_get(unsigned layer);
void di_songs_tremolo_set(unsigned layer, unsigned depth);
#endif
