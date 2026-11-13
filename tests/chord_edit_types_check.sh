#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
set -eu

cd "$(dirname "$0")/.."
mkdir -p build/host

TEST_C="build/host/chord_edit_types_check.c"
TEST_BIN="build/host/chord_edit_types_check"

cat > "$TEST_C" <<'EOF'
#include <stdio.h>
#include <string.h>
#include "chord_edit_types.h"
#include "cr_engine.h"

int main(void)
{
    static const char *const expected_names[] = {
        "Maj", "Min", "7", "M7", "m7", "add9", "sus4", "dim", "aug", "sus2"
    };
    static const uint8_t expected_q[] = {
        CR_Q_MAJ, CR_Q_MIN, CR_Q_MAJ, CR_Q_MAJ, CR_Q_MIN,
        CR_Q_MAJ, CR_Q_SUS, CR_Q_DIM, CR_Q_AUG, CR_Q_POW
    };
    static const uint8_t expected_ext[] = {
        0, 0, CR_EXT_M7, CR_EXT_MAJ7, CR_EXT_M7,
        CR_EXT_9, 0, 0, 0, CR_EXT_9
    };

    int n = chord_edit_type_count();
    int expected_n = (int)(sizeof(expected_names) / sizeof(expected_names[0]));
    int i;

    if (n != expected_n) {
        fprintf(stderr, "FAIL: count=%d, expected %d\n", n, expected_n);
        return 1;
    }

    for (i = 0; i < n; i++) {
        const char *name = chord_edit_type_name(i);
        if (!name || name[0] == '\0') {
            fprintf(stderr, "FAIL: index %d has empty name\n", i);
            return 1;
        }
        if (strcmp(name, expected_names[i]) != 0) {
            fprintf(stderr, "FAIL: index %d name='%s', expected '%s'\n",
                    i, name, expected_names[i]);
            return 1;
        }
        if (chord_edit_type_quality(i) != expected_q[i] ||
            chord_edit_type_ext(i) != expected_ext[i]) {
            fprintf(stderr, "FAIL: index %d (%s) q=%u ext=%u, expected q=%u ext=%u\n",
                    i, name, chord_edit_type_quality(i), chord_edit_type_ext(i),
                    expected_q[i], expected_ext[i]);
            return 1;
        }
        if (chord_edit_type_next(i) != (i + 1) % n) {
            fprintf(stderr, "FAIL: next(%d)=%d, expected %d\n",
                    i, chord_edit_type_next(i), (i + 1) % n);
            return 1;
        }
        if (chord_edit_type_prev(i) != (i + n - 1) % n) {
            fprintf(stderr, "FAIL: prev(%d)=%d, expected %d\n",
                    i, chord_edit_type_prev(i), (i + n - 1) % n);
            return 1;
        }
    }

    if (chord_edit_type_next(n - 1) != 0 || chord_edit_type_prev(0) != n - 1) {
        fprintf(stderr, "FAIL: wrap-around check failed\n");
        return 1;
    }
    if (chord_edit_type_name(-1)[0] != '\0' || chord_edit_type_name(n)[0] != '\0') {
        fprintf(stderr, "FAIL: out-of-range name check failed\n");
        return 1;
    }

    printf("chord_edit_types_check: %d types ok\n", n);
    return 0;
}
EOF

cc -std=c99 -Wall -Wextra -Werror -Ifirmware/src -o "$TEST_BIN" "$TEST_C" firmware/src/chord_edit_types.c
"$TEST_BIN"
