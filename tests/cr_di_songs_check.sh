#!/bin/sh
# RAM NOR + native firmware harness only. No hardware access.
set -eu
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/cr-di-songs.XXXXXX")
trap 'rm -rf "$out"' EXIT
python3 - "$out/fixture.c" <<'PY_FIXTURE'
from pathlib import Path
import sys
Path(sys.argv[1]).write_text(Path('tests/cr_di_settings_test.c').read_text().replace(
    'int main(void)', 'int existing_settings_test_main(void)'))
PY_FIXTURE
cat > "$out/check.c" <<'C'
#include <setjmp.h>
static jmp_buf t_reboot;
#define CR_REBOOT() longjmp(t_reboot, 1)           /* Options > Flash Data's reboot: back to the test */
#include "fixture.c"
int main(void)
{
    di_song_t saved[DI_SONG_COUNT], loaded, changed;
    uint8_t before[sizeof emu_flash];
    unsigned i, j, old_active; int old_copy, rc;
    emu_flash_open(); cr_bank_boot(); power_on(); cr_ui_init();
    assert(sizeof(di_song_t) == 1024 && DI_SONG_BANK_BYTES == 11280);
    assert(sizeof(cu_di_song) + sizeof(di_song_default) == 2048);
    memcpy(before, emu_flash, sizeof before);
    /* Each song owns every chord, complete tones, sends, amp modulation,
     * optional global FX tags, layer controls and octave. Fictional patches. */
    for (i = 0; i < DI_SONG_COUNT; i++) {
        for (j = 0; j < 11; j++) cu_di_screen.settings.slots[j].root_pc = (i + j) % 12;
        cu_di_screen.settings.selected = cu_di_in.selected = 10;
        cu_di_in.latch.on = i & 1;
        cu_di_instrument_knob(EN_PRESET, i & 1 ? -1 : 1);
        cu_di_instrument_knob(EN_ALGO, i & 1 ? 1 : -1);
        for (j = 0; j < 2; j++) {
            cr_di_layer_set(&cr_di_layers, j, CR_DI_LEVEL, 30 + i + j);
            cr_di_layer_set(&cr_di_layers, j, CR_DI_DELAY, i + j);
            cr_di_layer_set(&cr_di_layers, j, CR_DI_REVERB, i * 2 + j);
            trk[j].p[P_LD_AMP] = i * 3 + j;
            di_songs_tremolo_set(j, i * 5 + j);
            trk[j].p[P_CHOR] = i * 4 + j;
            cu_di_apply(j);
        }
        cs.fx_amt[1] = trk[0].p[P_CHOR];
        xfp[XP_FLOW] = XFP[XP_FLOW].min + i;
        cu_di_song_capture(&saved[i]);
        assert(!di_song_save(i, &saved[i], i));
    }
    /* All eleven survive a boot scan, not only the last song written. */
    power_on(); cr_ui_init();
    assert(di_song_active == 10);
    assert(cu_di_song_baseline == st_crc32(&cu_di_song, sizeof cu_di_song));
    for (i = 0; i < DI_SONG_COUNT; i++) {
        assert(!di_song_load(i, &loaded));
        assert(!memcmp(&saved[i], &loaded, sizeof loaded));
        cu_di_song_apply(&loaded);
        assert(cu_di_screen.settings.slots[10].root_pc == (i + 10) % 12);
        for (j = 0; j < 2; j++) {
            assert(trk[j].p[P_LEVEL] == 30 + i + j);
            assert(trk[j].p[P_DLY] == i + j);
            assert(trk[j].p[P_REV] == i * 2 + j);
            assert(trk[j].p[P_CHOR] == i * 4 + j);
            assert(trk[j].p[P_LD_AMP] == i * 3 + j);
            assert(di_songs_tremolo_get(j) == i * 5 + j);
            assert(trk[j].eng_req == saved[i].part[j].eng);
            assert(!memcmp(cu_di_song.part[j].blob, saved[i].part[j].blob, CSS_BLOB));
        }
        assert(xfp[XP_FLOW] == XFP[XP_FLOW].min + i);
    }
    for (i = 0; i < sizeof emu_flash; i++) {
        unsigned sector = i & ~4095u;
        if (sector != 0xB2000 && sector != 0xB3000 && sector < 0xDC000)
            assert(before[i] == emu_flash[i]);
        if (sector >= 0xE0000) assert(before[i] == emu_flash[i]);
    }
    /* Actual physical UI path: SEQUENCE toggles; top row selects song 4,
     * remains in song mode, and consumes the key without sounding a chord. */
    cu_di_song_mode = 0;
    cu_di_press(1);
    assert(cu_di_in.chord_nnotes[0]);
    cu_btn_press(BT_METRO); cu_btn_release(BT_METRO);
    assert(cu_di_song_mode);
    assert(!cu_di_in.chord_nnotes[0]); cu_di_release(1);
    cu_di_press(8); assert(di_song_active == 3 && cu_di_song_mode);
    assert(!cu_di_in.chord_nnotes[3]); cu_di_release(8);
    cu_btn_press(BT_METRO); cu_btn_release(BT_METRO);
    assert(!cu_di_song_mode);
    /* Cut each erase/program operation, reboot and recover the prior commit.
     * A save that returns success must instead recover the complete new one. */
    memcpy(before, emu_flash, sizeof before);
    old_copy = di_song_copy; old_active = di_song_active;
    changed = saved[3]; changed.part[0].p[P_LD_AMP] = 99;
    for (i = 0; i < 64; i++) {
        memcpy(emu_flash, before, sizeof before); di_song_boot();
        emu_flash_fail_after(i);
        rc = di_song_save(3, &changed, 3);
        emu_flash_fail_after(-1); di_song_boot();
        assert(!di_song_load(3, &loaded));
        if (rc) {
            assert(di_song_copy == old_copy && di_song_active == old_active);
            assert(!memcmp(&loaded, &saved[3], sizeof loaded));
        } else {
            assert(!memcmp(&loaded, &changed, sizeof loaded)); break;
        }
    }
    assert(i > 3 && i < 64);
    {
        uint8_t header[sizeof(st_hdr_t)];
        uint32_t base = di_song_sectors[di_song_copy][0];
        memcpy(header, emu_flash + base, sizeof header);
        for (j = 0; j < sizeof header; j++) {
            memset(emu_flash + base, 255, sizeof header);
            memcpy(emu_flash + base, header, j);
            di_song_boot();
            assert(di_song_copy == old_copy);
            assert(!di_song_load(3, &loaded));
            assert(!memcmp(&loaded, &saved[3], sizeof loaded));
        }
        memcpy(emu_flash + base, header, sizeof header);
        di_song_boot(); assert(di_song_copy != old_copy);
    }
    /* Bad winner payload must fall back to the intact older bank. */
    emu_flash[di_song_sectors[di_song_copy][1] + ST_PAYLOAD_OFF + 17] ^= 1;
    di_song_boot(); assert(di_song_copy == old_copy);
    assert(!di_song_load(3, &loaded));
    assert(!memcmp(&loaded, &saved[3], sizeof loaded));
    /* An old song has complete snapshots for both removed engines, including
     * an 80-byte QUAD v3 patch. Both layers start from other sounds. */
    changed = loaded;
    changed.part[0].eng = ENGI_FM6;
    changed.part[1].eng = ENGI_QUAD;
    changed.part[1].nblob = QUAD_BLOB_V3;
    memset(changed.part[1].blob, 0, CSS_BLOB);
    changed.part[1].blob[0] = 0x51;
    changed.part[1].blob[1] = 3;
    assert(!di_song_save(3, &changed, 3));
    assert(!di_song_load(3, &loaded));
    cr_di_sound_select(0, 1);
    cr_di_sound_select(1, 2);
    cu_di_song_apply(&loaded);
    for (i = 0; i < 2; i++) {
        assert(trk[i].eng_req == ENGI_VA && trk[i].preset == 15);
        assert(!strcmp(psnd[i].name, "Organ 1"));
        assert(cr_di_layer_get(&cr_di_layers, i, CR_DI_SOUND) == 1);
        assert(trk[i].p[P_LEVEL] == changed.layer[i][CR_DI_LEVEL]);
    }
    /* A: a song save erases three sectors and programs the bank: the 8 s watchdog is fed before each erase and each
     * program step (3 erases + one per 256 B page + the header), and once more at the end. */
    {
        uint32_t f0 = emu_wdt_feeds;
        unsigned pages = (DI_SONG_BANK_BYTES + 255u) / 256u;
        assert(!di_song_save(5, &saved[5], 5));
        assert(emu_wdt_feeds - f0 >= 3u + pages + 1u);
        printf("cr_di_songs_check: song save fed the watchdog %u times (3 erases, %u pages)\n",
               (unsigned)(emu_wdt_feeds - f0), pages);
    }
    /* B: SAFE MODE Options > Flash Data erases the song bank's six sectors too, feeding the watchdog between sectors. */
    {
        uint32_t f0, s;
        st_hdr_t hdr;
        assert(di_song_copy >= 0 && di_song_valid((unsigned)di_song_copy, &hdr));
        assert(!di_song_load(5, &loaded) && !memcmp(&loaded, &saved[5], sizeof loaded));
        cr_safe = 1;
        f0 = emu_wdt_feeds;
        if (!setjmp(t_reboot)) cu_flash_erase();
        cr_safe = 0;
        assert(emu_wdt_feeds - f0 >= 6u + 1u);
        for (s = 0; s < 6u; s++) {
            uint32_t base = di_song_sectors[s / 3u][s % 3u], k;
            for (k = 0; k < ST_SECTOR; k++) assert(emu_flash[base + k] == 0xFF);
        }
        di_song_boot();
        assert(di_song_copy < 0);                 /* no valid bank: the songs are gone, the boot default answers */
        assert(!di_song_load(5, &loaded) && !memcmp(&loaded, &di_song_default, sizeof loaded));
        assert(memcmp(&loaded, &saved[5], sizeof loaded));
        puts("cr_di_songs_check: Flash Data erased all six song sectors (songs gone), watchdog fed between sectors");
    }
    puts("cr_di_songs_check: 1024 bytes/song, 11280-byte bank, 24576-byte A/B allocation; 2048-byte song RAM");
    puts("cr_di_songs_check: all 11 full patches, independent tones/FX, song-mode key routing, reboot, failed writes and CRC fallback passed");
    return 0;
}
C
. tests/cr_di_profile.sh
${CC:-cc} $profile_flags -std=gnu11 -O1 -w -Ibuild/gen -Ifirmware/src -Itests -DCZ_FACTORY_RAW -o "$out/check" "$out/check.c" -lm
"$out/check" > "$out/result.log"
tail -n 4 "$out/result.log"
