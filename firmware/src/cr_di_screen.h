/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef CR_DI_SCREEN_H
#define CR_DI_SCREEN_H
#include "cr_di_settings.h"
#if CR_DESERT_ISLAND
typedef struct {
    cr_di_settings_t settings;
    uint8_t latch;                    /* current latch, separate from saved boot default */
    char sound_name[2][32];           /* resolved by caller, NUL terminated; chord, lead */
} cr_di_screen_t;
/* Include cr_di_screen.c after gfx.c in the firmware unity build.
 * Pure state -> draw calls; redraws all six 40-row strips, no cache or clock.
 * Uses existing AF_S / AF_M; no additional font or bitmap bytes. */
/* Playable key indices: 0..5 select a slot, 6 toggles the latch. */
int cr_di_screen_handle(cr_di_screen_t *s, unsigned key);
void cr_di_screen_draw(const cr_di_screen_t *s);
#endif
#endif
