/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef CR_DI_SCREEN_H
#define CR_DI_SCREEN_H

#include "cr_di_settings.h"
#include "cr_theme.h"

typedef struct {
    cr_di_settings_t settings;
    char sound_name[2][32]; /* [0]=chord, [1]=lead */
    int8_t active_slot;     /* -1 = none, 0..10 = highlighted chord slot */
    uint8_t latch;          /* 0 = off, non-zero = latch active */
    uint8_t batt;           /* 0..3 = battery level, 4 = USB power */
    int8_t octave[2];       /* [0]=chord octave, [1]=lead octave */
    uint8_t fx_mix[2];      /* [0]=chord FX/clean mix, [1]=lead FX mix */
    uint8_t sound_pos[2];   /* 1-based position in sound list (0 = derive from settings/name) */
    uint8_t sound_total[2]; /* total sounds in list (0 = default 24) */
} cr_di_screen_t;

void cr_di_screen_draw(const cr_di_screen_t *s);
void cr_di_loading_draw(const char *status);
void cr_di_idle_draw(const char *build);

#endif /* CR_DI_SCREEN_H */
