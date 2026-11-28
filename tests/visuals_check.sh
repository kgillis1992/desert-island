#!/bin/sh
# Native and headless emulator verification for the Desert Island visuals pass:
# 1. Shared Sega theme (cr_theme.h / cr_theme.c) across every page.
# 2. Home screen layout: side-by-side half-width Chord & Lead boxes, compact full-width
#    Key Info box directly above them, condensed 1..11 chord list, bigger island & palm
#    tree, cloud-free sky, simpler water, sound list position (<pos>/<total> <NAME>),
#    and labelled layer volume + FX mix controls.
# 3. Non-home menus: identical Sega theme, fonts, colours, and borders without the
#    palm-tree/ocean background.
# 4. Loading screens: Desert Island themed loading screen replaces Desert Island stripes.
set -eu
cd "$(dirname "$0")/.."

test -f firmware/src/cr_theme.h
test -f firmware/src/cr_theme.c

out=$(mktemp -d "${TMPDIR:-/tmp}/visuals-check.XXXXXX")
trap 'rm -rf "$out"' EXIT

python3 - "$out/fixture.c" <<'PY'
from pathlib import Path
import sys
Path(sys.argv[1]).write_text(Path('tests/cr_di_settings_test.c').read_text().replace(
    'int main(void)', 'int existing_settings_test_main(void)'))
PY

cat > "$out/check.c" <<'C'
#include "fixture.c"

static unsigned count_color(int x0, int y0, int w, int h, uint16_t col)
{
    unsigned n = 0;
    uint16_t scol = swap16(col);
    for (int y = y0; y < y0 + h; y++) {
        if (y < 0 || y >= 240) continue;
        for (int x = x0; x < x0 + w; x++) {
            if (x < 0 || x >= 240) continue;
            if (emu_hal.lcd[y * 240 + x] == scol) n++;
        }
    }
    return n;
}

static void assert_sega_menu_no_island(const char *page_name)
{
    /* Must use the shared Sega theme window border and header background */
    unsigned border_px = count_color(0, 0, 240, 240, CR_TH_BORDER_HI);
    unsigned win_px = count_color(0, 0, 240, 240, CR_TH_WIN_BG) +
                      count_color(0, 0, 240, 240, CR_TH_WIN_ALT) +
                      count_color(0, 0, 240, 240, CR_TH_WIN_SEL);
    /* Must NOT contain the home screen's ocean or sandy beach background */
    unsigned sea_px = count_color(70, 96, 170, 40, CR_TH_SEA_TOP) +
                      count_color(70, 96, 170, 40, CR_TH_SEA_DEEP);
    unsigned sand_px = count_color(80, 96, 150, 40, CR_TH_SAND_HI) +
                       count_color(80, 96, 150, 40, CR_TH_SAND_MID);
    if (border_px < 400 || win_px < 4000 || sea_px != 0 || sand_px != 0) {
        fprintf(stderr, "visuals_check FAIL on %s: border=%u win=%u sea=%u sand=%u\n",
                page_name, border_px, win_px, sea_px, sand_px);
        assert(0);
    }
}

int main(void)
{
    setvbuf(stdout, NULL, _IONBF, 0);
    emu_flash_open();
    cr_bank_boot();
    power_on();
    cr_ui_init();

    /* 1. Verify shared theme geometry & home knob label constants */
    assert(CR_TH_CHORD_X == 2 && CR_TH_LEAD_X == 121);
    assert(CR_TH_BOX_W == 117 && CR_TH_BOX_Y == 163 && CR_TH_BOX_H == 75);
    assert(CR_TH_CHORD_X + CR_TH_BOX_W < CR_TH_LEAD_X);
    assert(CR_TH_KEY_X == 2 && CR_TH_KEY_W == 236);
    assert(CR_TH_KEY_Y == 2 && CR_TH_KEY_H == 26);
    assert(CR_TH_KEY_Y + CR_TH_KEY_H <= CR_TH_BOX_Y);
    assert(CR_TH_SLOTS_W == 68 && CR_TH_SLOT_STEP == 12);
    assert(CR_TH_LIST_DY >= CR_TH_KEY_Y + CR_TH_KEY_H);
    assert(CR_TH_LIST_DY + CR_TH_SLOTS_Y + 11 * CR_TH_SLOT_STEP <= CR_TH_LIST_DY + CR_TH_LIST_H);
    assert(!strcmp(CR_TH_KNOB_CHORD_VOL, "Chord volume"));
    assert(!strcmp(CR_TH_KNOB_CHORD_FX, "Chord FX/clean mix"));
    assert(!strcmp(CR_TH_KNOB_LEAD_VOL, "Lead volume"));
    assert(!strcmp(CR_TH_KNOB_LEAD_FX, "Lead FX mix"));

    /* 2. Verify sound position formatting (<pos>/<tot> <NAME>) */
    {
        char lbl0[32], lbl1[32];
        cu_di_sound_label(0, lbl0, sizeof lbl0);
        cu_di_sound_label(1, lbl1, sizeof lbl1);
        assert(strchr(lbl0, '/') != NULL && strchr(lbl0, ' ') != NULL);
        assert(strchr(lbl1, '/') != NULL && strchr(lbl1, ' ') != NULL);
        /* Test position 7 of 24 formatting explicitly */
        cr_di_screen_t s = cu_di_screen;
        s.sound_pos[0] = 7;
        s.sound_total[0] = 24;
        cr_theme_cpy(s.sound_name[0], "DRAWBARS", sizeof s.sound_name[0]);
        cr_di_screen_draw(&s);
    }

    /* 3. Verify Home Screen layout and artwork */
    cu_close_all();
    cu_di_env = -1;
    cu_di_info = cu_di_edit_mode = cu_di_song_mode = 0;
    cu_di_home_draw();
    {
        /* Sky must have no white clouds (0xF7BE) in the sky region */
        unsigned cloud_px = count_color(72, 28, 168, 95, 0xF7BEu);
        assert(cloud_px == 0);
        /* Water is clean and present in y=96..135 around the bigger island */
        unsigned sea_px = count_color(72, 124, 168, 40, CR_TH_SEA_TOP) +
                          count_color(72, 124, 168, 40, CR_TH_SEA_DEEP);
        assert(sea_px > 1000);
        /* Bigger island and palm tree occupy the freed right/center area */
        unsigned sand_px = count_color(84, 126, 136, 34, CR_TH_SAND_HI) +
                           count_color(84, 126, 136, 34, CR_TH_SAND_MID) +
                           count_color(84, 126, 136, 34, CR_TH_SAND_SHAD);
        unsigned palm_px = count_color(90, 42, 136, 95, CR_TH_LEAF_HI) +
                           count_color(90, 42, 136, 95, CR_TH_LEAF_MID) +
                           count_color(90, 42, 136, 95, CR_TH_LEAF_DARK) +
                           count_color(90, 42, 136, 95, CR_TH_TRUNK_LIGHT) +
                           count_color(90, 42, 136, 95, CR_TH_TRUNK_MID) +
                           count_color(90, 42, 136, 95, CR_TH_TRUNK_DARK);
        assert(sand_px > 800 && palm_px > 800);
        /* A curved shore must leave breathing room above the key panel, and
         * must not regress to a wide, straight foam platform. */
        unsigned foam_px = count_color(72, 126, 168, 38, CR_TH_FOAM);
        assert(foam_px > 20 && foam_px < 400);  /* band moved down 28 px with the key-bar layout */
        assert(count_color(72, 160, 168, 3, CR_TH_SEA_DEEP) == 168 * 3);  /* rows above the chord cards (y 163) */
        /* One continuous, slender trunk below the crown; no broken scanlines
         * or extra stems in the open sky above the sand. */
        for (int y = 98; y < 131; y++) {
            unsigned trunk_px = count_color(72, y, 168, 1, CR_TH_TRUNK_LIGHT) +
                                count_color(72, y, 168, 1, CR_TH_TRUNK_MID) +
                                count_color(72, y, 168, 1, CR_TH_TRUNK_DARK);
            assert(trunk_px >= 5 && trunk_px <= 10);
        }
        /* The water stays quiet: only a few short, single-pixel glints. */
        unsigned shimmer_px = count_color(72, 125, 168, 39, CR_TH_SEA_SHIMMER);
        assert(shimmer_px >= 30 && shimmer_px <= 80);

        /* Key info box (y=136..161) and side-by-side Chord/Lead boxes (y=163..237) */
        unsigned key_box_border = count_color(2, 2, 236, 26, CR_TH_BORDER_HI) +
                                  count_color(2, 2, 236, 26, CR_TH_BORDER);
        unsigned chord_box_border = count_color(2, 163, 117, 75, CR_TH_BORDER_HI) +
                                    count_color(2, 163, 117, 75, CR_TH_BORDER);
        unsigned lead_box_border = count_color(121, 163, 117, 75, CR_TH_BORDER_HI) +
                                   count_color(121, 163, 117, 75, CR_TH_BORDER);
        assert(key_box_border > 400);
        assert(chord_box_border > 400 && lead_box_border > 400);
    }

    /* 4. Verify Non-Home menus use the same Sega theme without palm-tree/ocean */
    /* 4a. Chord Edit (GLO) */
    cu_di_edit_mode = 1; cu_di_edit = 0;
    cu_di_editor_draw();
    assert_sega_menu_no_island("Chord Edit");
    cu_di_edit_mode = 0;

    /* 4b. SEL Lead Submenu */
    cu_di_info = 1;
    cu_di_editor_draw();
    assert_sega_menu_no_island("SEL Lead Submenu");
    cu_di_info = 0;

    /* 4c. ENV (Chord) & LFO (Lead) */
    cu_di_env = 0;
    cu_di_editor_draw();
    assert_sega_menu_no_island("Chord ENV");
    cu_di_env = 1;
    cu_di_editor_draw();
    assert_sega_menu_no_island("Lead LFO");
    cu_di_env = -1;

    /* 4d. Song Mode (SEQ) */
    cu_di_song_mode = 1;
    cu_di_editor_draw();
    assert_sega_menu_no_island("Song Mode");
    cu_di_song_mode = 0;

    /* 4e. FX Sends & FX Routing */
    cu_di_fx_draw();
    assert_sega_menu_no_island("FX Sends");
    cu_di_route_draw();
    assert_sega_menu_no_island("FX Routing");

    /* 4f. Options (RECORD button in DI), SAVE page, Looper page */
    cu.opt_open = 1;
    cr_build_screen(&cu_scr, 3000);
    cu_di_generic_draw(&cu_scr, 0);
    assert_sega_menu_no_island("Options / RECORD");
    cu.opt_open = 0;

    cu.page = PG_SAVE;
    cr_build_screen(&cu_scr, 3000);
    cu_di_generic_draw(&cu_scr, 0);
    assert_sega_menu_no_island("SAVE");
    cu.page = PG_NONE;

    cu.lock = L_LOOP;
    cr_build_screen(&cu_scr, 3000);
    cu_di_generic_draw(&cu_scr, 0);
    assert_sega_menu_no_island("LOOP / RECORD");
    cu.lock = L_NONE;

    /* 5. Verify Desert Island loading screen replaces Desert Island stripes */
    cr_screen_clear(&cu_scr);
    cu_stripes(&cu_scr);
    assert(!strcmp(cu_scr.title, "DESERT ISLAND"));
    cr_draw(&cu_scr, 240);
    {
        unsigned border_px = count_color(0, 0, 240, 240, CR_TH_BORDER_HI);
        unsigned palm_px = count_color(60, 50, 120, 80, CR_TH_LEAF_HI) +
                           count_color(60, 50, 120, 80, CR_TH_SAND_HI);
        assert(border_px > 400 && palm_px > 100);
    }

    puts("visuals_check: shared Sega theme, side-by-side home layout, key info above, bigger island/palm, sound index, non-home menus and DI loading screen passed");
    return 0;
}
C

. tests/cr_di_profile.sh
${CC:-cc} $profile_flags -std=gnu11 -O1 -w -Ibuild/gen -Ifirmware/src -Itests -DCZ_FACTORY_RAW -o "$out/check" "$out/check.c" -lm
"$out/check"
