/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef CHORD_EDIT_TYPES_H
#define CHORD_EDIT_TYPES_H

#include <stdint.h>

typedef struct {
    const char *name;
    uint8_t quality; /* CR_Q_* from cr_engine.h */
    uint8_t ext;     /* CR_EXT_* mask from cr_engine.h */
} chord_edit_type_t;

int chord_edit_type_count(void);
const char *chord_edit_type_name(int index);
uint8_t chord_edit_type_quality(int index);
uint8_t chord_edit_type_ext(int index);
int chord_edit_type_next(int index);
int chord_edit_type_prev(int index);

#endif
