/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef CR_DI_LAYER_H
#define CR_DI_LAYER_H
#include <stdint.h>
enum { CR_DI_SOUND, CR_DI_LEVEL, CR_DI_MUTE, CR_DI_GLIDE_ON,
       CR_DI_GLIDE_TIME, CR_DI_DELAY, CR_DI_REVERB, CR_DI_FIELD_COUNT };
/* Plain session data; no storage, pointers, engine objects or UI state. Sound
 * is a zero-based position in the layer part's existing engine sound pool. */
typedef struct {
    int32_t value[2][CR_DI_FIELD_COUNT];
    uint8_t tremolo_rate[2]; /* 0..127: (value + 2) / 8 Hz; default 30 = 4 Hz */
} cr_di_layer_t;
/* Shared session object: a settings lane can copy/restore this plain data. */
extern cr_di_layer_t cr_di_layers;
void cr_di_layer_defaults(cr_di_layer_t *s);
int32_t cr_di_layer_get(const cr_di_layer_t *s, unsigned layer, unsigned field);
void cr_di_layer_set(cr_di_layer_t *s, unsigned layer, unsigned field, int32_t value);
void cr_di_layer_clamp(cr_di_layer_t *s);
#endif
