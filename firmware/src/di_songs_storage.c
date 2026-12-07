/* SPDX-License-Identifier: GPL-3.0-only */
/* Included in the UI translation unit, after storage.c. Uses its NOR hooks,
 * CRC and commit-record format. The song bank is streamed: only the current
 * song and a boot default are resident, plus the storage layer's scratch.
 * FM-1 free sectors (storage.c): B2000/B3000 and DC000..DFFFF. Never RES
 * (app.ld: through 9EFFF), app, pool, loops, BLE, OTA or calibration. */
#include "di_songs_storage.h"
#define DI_SONG_OBJ 0x5347u
static const uint32_t di_song_sectors[2][3] = {
    {DI_SONG_RUN0, DI_SONG_RUN1, DI_SONG_RUN1 + 0x1000u},
    {DI_SONG_RUN0 + 0x1000u, DI_SONG_RUN1 + 0x2000u, DI_SONG_RUN1 + 0x3000u}
};
static di_song_t di_song_default;
static uint8_t di_song_tremolo_depth[2];
unsigned di_songs_tremolo_get(unsigned layer)
{
    return layer < 2u ? di_song_tremolo_depth[layer] : 0u;
}
void di_songs_tremolo_set(unsigned layer, unsigned depth)
{
    if (layer < 2u) di_song_tremolo_depth[layer] = depth > 127u ? 127u : depth;
}
static int di_song_copy = -1;
static uint32_t di_song_seq;
static unsigned di_song_active;

static int di_song_read(unsigned copy, unsigned off, void *dst, unsigned n)
{
    uint8_t *p = dst;
    while (n) {
        unsigned sector = off / ST_PAYLOAD_MAX, pos = off % ST_PAYLOAD_MAX;
        unsigned len = ST_PAYLOAD_MAX - pos;
        if (sector >= 3u) return -1;
        if (len > n) len = n;
        if (st_read(di_song_sectors[copy][sector] + ST_PAYLOAD_OFF + pos, p, len)) return -1;
        p += len; off += len; n -= len;
    }
    return 0;
}
static int di_song_valid(unsigned copy, st_hdr_t *h)
{
    unsigned off; uint32_t crc = 0;
    if (st_read(di_song_sectors[copy][0], h, sizeof *h) || h->magic != ST_MAGIC ||
        h->type != DI_SONG_OBJ || h->slot != copy || h->len != DI_SONG_BANK_BYTES ||
        h->hcrc != st_crc32(h, sizeof *h - 4u)) return 0;
    for (off = 0; off < h->len; off += 256u) {
        unsigned n = h->len - off;
        if (n > 256u) n = 256u;
        if (di_song_read(copy, off, st_buf, n)) return 0;
        crc = st_crc_run(crc, st_buf, n);
    }
    if (crc != h->crc || di_song_read(copy, 0, st_buf, 16)) return 0;
    return !memcmp(st_buf, "DISONG01", 8) && st_buf[8] == DI_SONG_COUNT && st_buf[9] < DI_SONG_COUNT;
}
static void di_song_boot(void)
{
    st_hdr_t a, b;
    int va, vb;
    di_song_copy = -1; di_song_seq = 0; di_song_active = 0;
    if (!flash_ok || ST_BLOCKED() || BOARD_SMK37) return;
    va = di_song_valid(0, &a); vb = di_song_valid(1, &b);
    if (vb && (!va || (b.seq != a.seq && b.seq - a.seq < 0x80000000u))) di_song_copy = 1;
    else if (va) di_song_copy = 0;
    if (di_song_copy >= 0) {
        di_song_seq = di_song_copy ? b.seq : a.seq;
        if (!di_song_read(di_song_copy, 0, st_buf, 16)) di_song_active = st_buf[9];
    }
}
static int di_song_load(unsigned song, di_song_t *dst)
{
    if (song >= DI_SONG_COUNT) return -1;
    if (di_song_copy < 0) { *dst = di_song_default; return 0; }
    return di_song_read(di_song_copy, 16u + song * DI_SONG_BYTES, dst, sizeof *dst);
}
static int di_song_save(unsigned song, const di_song_t *src, unsigned selected)
{
    st_hdr_t h, check;
    unsigned target = di_song_copy == 0 ? 1u : 0u, i, off;
    uint32_t crc = 0;
    if (!flash_ok || ST_BLOCKED() || BOARD_SMK37 || cr_restore_lock || CR_SETTINGS_BUSY() || song >= DI_SONG_COUNT) return -1;
    /* Nothing new to keep: the stored copy already holds this song and this active song, so no erase. */
    if (di_song_copy >= 0 && !di_song_read(di_song_copy, 9u, st_buf, 1) && st_buf[0] == selected) {
        unsigned same = 1;
        for (off = 0; same && off < sizeof *src; off += 64u) {
            unsigned n = sizeof *src - off;
            if (n > 64u) n = 64u;
            if (di_song_read(di_song_copy, 16u + song * DI_SONG_BYTES + off, st_buf, n) ||
                memcmp(st_buf, (const uint8_t *)src + off, n)) same = 0;
        }
        if (same) return 0;
    }
    for (i = 0; i < 3; i++) {
        fm1_wdt_feed();                 /* a sector erase may take ~2 s: three here, 8 s watchdog (cu_flash_erase's pattern) */
        st_note(DI_SONG_OBJ, ST_WHY_AUTO_OPT);
        if (st_erase(di_song_sectors[target][i])) return -1;
    }
    for (off = 0; off < DI_SONG_BANK_BYTES; off += 256u) {
        unsigned n = DI_SONG_BANK_BYTES - off, j;
        if (n > 256u) n = 256u;
        /* Build this page without a bank-sized RAM buffer. */
        for (j = 0; j < n;) {
            unsigned pos = off + j, take;
            if (pos < 16u) {
                static const uint8_t header[16] = {'D','I','S','O','N','G','0','1',11};
                st_buf[j] = pos == 9u ? selected : header[pos]; j++; continue;
            }
            pos -= 16u;
            i = pos / DI_SONG_BYTES; pos %= DI_SONG_BYTES;
            take = DI_SONG_BYTES - pos;
            if (take > n - j) take = n - j;
            if (i == song || di_song_copy < 0)
                memcpy(st_buf + j, (const uint8_t *)(i == song ? src : &di_song_default) + pos, take);
            else if (di_song_read(di_song_copy, 16u + i * DI_SONG_BYTES + pos, st_buf + j, take)) return -1;
            j += take;
        }
        crc = st_crc_run(crc, st_buf, n);
        fm1_wdt_feed();
        if (st_prog(di_song_sectors[target][off / ST_PAYLOAD_MAX] + ST_PAYLOAD_OFF + off % ST_PAYLOAD_MAX, st_buf, n)) return -1;
    }
    h = (st_hdr_t){ST_MAGIC, DI_SONG_OBJ, target, di_song_seq + 1u, DI_SONG_BANK_BYTES, crc, {0xffffffffu, 0xffffffffu}, 0};
    h.hcrc = st_crc32(&h, sizeof h - 4u);
    fm1_wdt_feed();
    if (st_prog(di_song_sectors[target][0], &h, sizeof h) || !di_song_valid(target, &check)) return -1;
    di_song_copy = target; di_song_seq = h.seq;
    fm1_wdt_feed();                     /* a full window for the settings erase that follows (cr_ui_frame) */
    return 0;
}
