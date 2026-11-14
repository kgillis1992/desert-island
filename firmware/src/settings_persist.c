/* SPDX-License-Identifier: GPL-3.0-only */
#if CR_DESERT_ISLAND
#include "cr_di_settings.h"
#endif
#include "cr_settings.h"   /* PER5: the Desert Island block's layout (a build without cr_settings.c keeps it as saved) */
/* Shared PER5 layout: each feature updates only its own fields, preserving
 * the other feature's saved preferences when either is built independently.
 * PER1/PER2 are upstream; PER3 added bold; PER4 added favorites; PER5 added Desert Island's block (cr_settings.h,
 * versioned on its own: a PER1..PER4 record gets a zeroed block, which cr_settings_import() reads as defaults).
 * palette: UI_PAL_TAG + index; an old id (below 20, earlier firmware) is migrated on import.
 * bold: no longer used (one font weight); kept as it was saved, unless it holds the HOLD setting (panel.c).
 * zoom: no longer used (the large readout); kept as it was saved, unless it holds the LEDS setting (panel.c). */
typedef struct {
    uint32_t magic, palette, lowcut, zoom;
    panel_t panel;
    uint32_t bold;
    struct { uint8_t factory[16][32]; uint32_t user, filter; } favorites;
    cr_settings_t cr;
#if CR_DESERT_ISLAND
    uint8_t di[CR_DI_SETTINGS_SIZE];
#endif
} persist_t;
#if CR_DESERT_ISLAND
#define PERSIST_MAGIC 0x50455236u
#define PERSIST_DI_SIZE CR_DI_SETTINGS_SIZE
#else
#define PERSIST_MAGIC 0x50455235u
#define PERSIST_DI_SIZE 0u
#endif

/* Normalize in place; 1 = current, 2 = migrated, 0 = invalid. */
static int settings_import(persist_t *p, int n)
{
    int current = n == (int)sizeof *p && p->magic == PERSIST_MAGIC;
    int old5 = n == (int)(sizeof *p - PERSIST_DI_SIZE) && p->magic == 0x50455235u;
    int old4 = n == (int)(sizeof *p - PERSIST_DI_SIZE - sizeof p->cr) && p->magic == 0x50455234u;
    int old3 = n == (int)(sizeof *p - PERSIST_DI_SIZE - sizeof p->cr - sizeof p->favorites) && p->magic == 0x50455233u;
    int old2 = n == (int)(sizeof *p - PERSIST_DI_SIZE - sizeof p->cr - sizeof p->favorites - sizeof p->bold) && p->magic == 0x50455232u;
    int old1 = n == (int)(8u + sizeof(panel_t)) && p->magic == 0x50455231u;
    if (!(current || old5 || old4 || old3 || old2 || old1)) return 0;
    if (old1) {
        panel_t old;
        memcpy(&old, (uint8_t *)p + 8, sizeof old);
        p->panel = old;
        p->lowcut = p->zoom = 0;
    }
    if (old1 || old2) p->bold = 0;
    if (!current && !old5 && !old4) memset(&p->favorites, 0, sizeof p->favorites);
    if (!current && !old5) memset(&p->cr, 0, sizeof p->cr);
#if CR_DESERT_ISLAND
    {
        cr_di_settings_t di;
        cr_di_settings_import(&di, current ? p->di : 0, current ? sizeof p->di : 0);
        cr_di_settings_pack(&di, p->di);
    }
#endif
    p->magic = PERSIST_MAGIC;
    p->palette = palette_to_stored(palette_from_stored(p->palette));
    settings.magic = SETTINGS_MAGIC;
    settings.palette = palette_from_stored(p->palette);
    settings.lowcut = p->lowcut;
    settings.zoom = p->zoom;
    settings_hold = (uint8_t)hold_from_stored(p->bold);
    settings_leds = (uint8_t)leds_from_stored(p->zoom);
    if (p->panel.magic == PANEL_MAGIC) panel = p->panel;
    return current ? 1 : 2;
}

/* Start with the last imported/saved object, including fields owned by a
 * feature absent from this build. No save-on-boot or extra flash writes. */
static void settings_export(persist_t *p)
{
    p->magic = PERSIST_MAGIC;
    p->palette = palette_to_stored(settings.palette);
    p->lowcut = settings.lowcut;
    p->zoom = settings.zoom = leds_to_stored(settings.zoom, settings_leds);
    p->panel = panel;
    p->bold = hold_to_stored(p->bold, settings_hold);
}
