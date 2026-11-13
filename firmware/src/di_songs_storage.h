/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef DI_SONGS_STORAGE_H
#define DI_SONGS_STORAGE_H
#include "cr_settings.h"
#include "di_songs_tremolo.h"
#define DI_SONG_COUNT 11u
#define DI_SONG_BYTES 1024u
#define DI_SONG_BANK_BYTES (16u + DI_SONG_COUNT * DI_SONG_BYTES)
/* The established session wire records include all parameters and deep patches.
 * No pointers, voices, delay lines or other live engine state are stored. */
typedef struct {
    uint8_t di[64];
    css_part_t part[2];
    css_fx_t fx;
    int32_t layer[2][7];
    int8_t octave[2];
    uint8_t fx_on, tremolo_depth[2], reserved[3];
} di_song_t;
_Static_assert(sizeof(di_song_t) == DI_SONG_BYTES, "song wire size");
_Static_assert(DI_SONG_BANK_BYTES <= 3u * 3840u, "song bank fits journal copy");
#endif
