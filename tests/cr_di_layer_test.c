/* SPDX-License-Identifier: GPL-3.0-only */
#include <assert.h>
#include <stdio.h>
#include "cr_di_layer.h"
int main(void)
{
    cr_di_layer_t s;
    cr_di_layer_defaults(&s);
    for (unsigned l = 0; l < 2; l++) {
        assert(cr_di_layer_get(&s,l,CR_DI_LEVEL) == 100);
        assert(cr_di_layer_get(&s,l,CR_DI_GLIDE_TIME) == 40);
        assert(!cr_di_layer_get(&s,l,CR_DI_GLIDE_ON));
        assert(!cr_di_layer_get(&s,l,CR_DI_MUTE));
        for (unsigned f = 0; f < CR_DI_FIELD_COUNT; f++) {
            cr_di_layer_t old = s;
            cr_di_layer_set(&s,l,f,100000);
            int hi = f == CR_DI_SOUND ? 65535 : f == CR_DI_MUTE || f == CR_DI_GLIDE_ON ? 1 : 127;
            assert(cr_di_layer_get(&s,l,f) == hi);
            for (unsigned j = 0; j < CR_DI_FIELD_COUNT; j++)
                assert(s.value[1-l][j] == old.value[1-l][j]);
            cr_di_layer_set(&s,l,f,-100);
            assert(cr_di_layer_get(&s,l,f) == (f == CR_DI_GLIDE_TIME ? 1 : 0));
            s.value[l][f] = 100000;
            cr_di_layer_clamp(&s);
            assert(cr_di_layer_get(&s,l,f) == hi);
        }
    }
    cr_di_layer_t old = s;
    cr_di_layer_set(&s,2,CR_DI_LEVEL,0);
    cr_di_layer_set(&s,0,CR_DI_FIELD_COUNT,0);
    for (unsigned l = 0; l < 2; l++) for (unsigned f = 0; f < CR_DI_FIELD_COUNT; f++)
        assert(s.value[l][f] == old.value[l][f]);
    assert(cr_di_layer_get(&s,2,0) == 0);
    puts("cr_di_layer_test: defaults, all fields, clamp and isolation passed");
}
