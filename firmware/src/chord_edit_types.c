/* SPDX-License-Identifier: GPL-3.0-only */
#include "chord_edit_types.h"
#include "cr_engine.h"

/* Basic common chord types for Knob 1 of the chord-edit screen, in chart order.
 * Semitone intervals are relative to the root (0), matching cr_engine.c's
 * CR_QUALITY and CR_EXT_IV tables. */
static const chord_edit_type_t CHORD_EDIT_TYPES[] = {
    { "Maj",  CR_Q_MAJ, 0           }, /* 0, 4, 7 */
    { "Min",  CR_Q_MIN, 0           }, /* 0, 3, 7 */
    { "7",    CR_Q_MAJ, CR_EXT_M7   }, /* 0, 4, 7, 10 */
    { "M7",   CR_Q_MAJ, CR_EXT_MAJ7 }, /* 0, 4, 7, 11 */
    { "m7",   CR_Q_MIN, CR_EXT_M7   }, /* 0, 3, 7, 10 */
    { "add9", CR_Q_MAJ, CR_EXT_9    }, /* 0, 4, 7, 14 */
    { "sus4", CR_Q_SUS, 0           }, /* 0, 5, 7 */
    { "dim",  CR_Q_DIM, 0           }, /* 0, 3, 6 */
    { "aug",  CR_Q_AUG, 0           }, /* 0, 4, 8 */
    { "sus2", CR_Q_POW, CR_EXT_9    }, /* 0, 7, 12, 14 */
};

#define CHORD_EDIT_TYPE_COUNT ((int)(sizeof(CHORD_EDIT_TYPES) / sizeof(CHORD_EDIT_TYPES[0])))

int chord_edit_type_count(void)
{
    return CHORD_EDIT_TYPE_COUNT;
}

const char *chord_edit_type_name(int index)
{
    if (index < 0 || index >= CHORD_EDIT_TYPE_COUNT)
        return "";
    return CHORD_EDIT_TYPES[index].name;
}

uint8_t chord_edit_type_quality(int index)
{
    if (index < 0 || index >= CHORD_EDIT_TYPE_COUNT)
        return CR_Q_NONE;
    return CHORD_EDIT_TYPES[index].quality;
}

uint8_t chord_edit_type_ext(int index)
{
    if (index < 0 || index >= CHORD_EDIT_TYPE_COUNT)
        return 0;
    return CHORD_EDIT_TYPES[index].ext;
}

int chord_edit_type_next(int index)
{
    if (index < 0 || index + 1 >= CHORD_EDIT_TYPE_COUNT)
        return 0;
    return index + 1;
}

int chord_edit_type_prev(int index)
{
    if (index <= 0 || index >= CHORD_EDIT_TYPE_COUNT)
        return CHORD_EDIT_TYPE_COUNT - 1;
    return index - 1;
}
