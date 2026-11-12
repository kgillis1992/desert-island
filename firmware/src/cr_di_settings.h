/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef CR_DI_SETTINGS_H
#define CR_DI_SETTINGS_H
#include "cr_engine.h"
#if CR_DESERT_ISLAND
#define CR_DI_SETTINGS_VERSION 1u
#define CR_DI_SETTINGS_SIZE 64u
#define CR_DI_SOUND_MAX 8191u
#define CR_DI_SOUND_DEFAULT 65535u
/* Wire format is explicitly little endian, never a C struct dump. */
typedef struct {
    uint16_t sound;                 /* 0..8191: (engine tag << 8) | pool position; 65535: UI default */
    uint8_t level, mute;            /* 0..100 (100); 0..1 (0) */
    uint8_t glide_on;
    uint16_t glide_ms;              /* 0..2000 (0) */
    uint8_t fx[2];                  /* each 0..100 (0), send 1 and send 2 */
} cr_di_settings_layer_t;
typedef struct {
    cr_di_slot_t slots[CR_DI_SLOT_COUNT];
    int8_t selected;                /* -1..5 (-1); unassigned selection becomes -1 */
    uint8_t latch;                  /* 0..1 (0): saved boot default */
    cr_di_settings_layer_t layer[2]; /* chord, lead */
} cr_di_settings_t;
void cr_di_settings_defaults(cr_di_settings_t *s);
void cr_di_settings_clamp(cr_di_settings_t *s);
void cr_di_settings_pack(const cr_di_settings_t *s, uint8_t out[CR_DI_SETTINGS_SIZE]);
int cr_di_settings_import(cr_di_settings_t *s, const void *data, unsigned n);
/* Firmware journal bridge; returns 0 on success, -1 if blocked/unavailable/error.
 * Load after cr_settings_boot; apply the returned layer values in the UI lane.
 * Save a complete snapshot after a change, at the UI's quiet-save point. */
void cr_di_settings_load(cr_di_settings_t *s);
int cr_di_settings_save(const cr_di_settings_t *s);
void cr_di_settings_apply(const cr_di_settings_t *s, cr_t *engine);
void cr_di_settings_capture(cr_di_settings_t *s, const cr_t *engine);
#endif
#endif
