/* SPDX-License-Identifier: GPL-3.0-only */
#include "cr_di_layer.h"
cr_di_layer_t cr_di_layers;
int32_t cr_di_layer_get(const cr_di_layer_t *s, unsigned l, unsigned f)
{ return s && l < 2 && f < CR_DI_FIELD_COUNT ? s->value[l][f] : 0; }
void cr_di_layer_set(cr_di_layer_t *s, unsigned l, unsigned f, int32_t v)
{
    int32_t hi;
    if (!s || l >= 2 || f >= CR_DI_FIELD_COUNT) return;
    hi = f == CR_DI_SOUND ? 65535 : f == CR_DI_MUTE || f == CR_DI_GLIDE_ON ? 1 : 127;
    if (f == CR_DI_GLIDE_TIME && v < 1) v = 1;
    s->value[l][f] = v < 0 ? 0 : v > hi ? hi : v;
}
void cr_di_lead_set(cr_di_layer_t *s, unsigned f, int v)
{
    int hi = f == CR_DI_POLYPHONY ? 1 : f == CR_DI_SCALE_MODE ? 2 : 127;
    if (s && f < CR_DI_LEAD_PARAM_COUNT) s->lead[f] = v < 0 ? 0 : v > hi ? hi : v;
}
void cr_di_layer_clamp(cr_di_layer_t *s)
{
    unsigned l, f;
    for (l = 0; l < 2; l++) for (f = 0; f < CR_DI_FIELD_COUNT; f++)
        cr_di_layer_set(s, l, f, cr_di_layer_get(s, l, f));
    for (f = 0; f < CR_DI_LEAD_PARAM_COUNT; f++) cr_di_lead_set(s, f, s->lead[f]);
    for (l = 0; l < 2; l++) if (s->fx_mix[l] > 127) s->fx_mix[l] = 127;
}
void cr_di_layer_defaults(cr_di_layer_t *s)
{
    unsigned l, f;
#ifdef CR_DI_NLAYER
    /* The firmware initializes its shared layers after the boot engine picks.
     * Local/plain-data layer objects have no audio side effects. */
    if (s == &cr_di_layers) cr_di_sound_defaults();
#endif
    s->lead[CR_DI_POLYPHONY] = 1;
    s->lead[CR_DI_SCALE_MODE] = CR_DI_SCALE;
    s->lead[CR_DI_TONE] = 127;
    s->lead[CR_DI_DRIVE] = 0;
    s->fx_mix[0] = s->fx_mix[1] = 127; /* retain the existing chain on fresh sessions */
    s->tremolo_rate[0] = s->tremolo_rate[1] = 30; /* 4 Hz; (value + 2) / 8 Hz */
    for (l = 0; l < 2; l++) for (f = 0; f < CR_DI_FIELD_COUNT; f++)
        cr_di_layer_set(s, l, f, f == CR_DI_LEVEL ? 100 : f == CR_DI_GLIDE_TIME ? 40 : 0);
}

int32_t cr_di_layer_fx_gain(const cr_di_layer_t *s, unsigned l)
{
    unsigned mix = s && l < 2 ? s->fx_mix[l] : 0;
    return (int32_t)((mix > 127 ? 127 : mix) * 32768u / 127u);
}
