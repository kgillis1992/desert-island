/* SPDX-License-Identifier: GPL-3.0-only */
/* Backup wire harness follows cr_backup_test.c; RAM NOR only. */
#ifdef CR_DI_SETTINGS_DEFAULT_CHECK
#define CR_DESERT_ISLAND 0
#include "../firmware/src/cr_settings.h"
#include <assert.h>
#include <stdio.h>
int main(void)
{
    assert(CRS_MAGIC == 0x31535243u);
    assert(CRS_VERSION == 15u);
    assert(sizeof(cr_settings_t) == 192u && CRS_SIZE == 192u);
    puts("Default settings identity: CRS1 version 15, 192 bytes unchanged");
    return 0;
}
#else
#ifndef CR_DESERT_ISLAND
#define CR_DESERT_ISLAND 1
#endif
#include <os/lock.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "../tools/emu/emu_hooks.h"

emu_hal_t emu_hal;
const int8_t emu_keymap[6][EMU_NCOL] = {
    {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
    { 5, 11,  4, 10,  3,  9,  2,  8, -1, -1, -1},
    {34, 35, 36, 37, 38, 40, 39, 13,  7,  6, 12},
    {23, 24, 25, 26, 27, 28, 29, 30, 31, 32, 33},
    { 0,  1, 15, 14, 17, 16, 19, 18, 20, 21, 22},
    {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
};

/* the replies */
static uint8_t rx[4096];
static uint32_t rx_n, rx_count;
#define CRB_SEND(p, n) (memcpy(rx, (p), (n)), rx_n = (n), rx_count++)
/* 77 STUB (cr_backup.c crb_stub): the boot stub's version as the mailbox would say it, and the restart's request */
static unsigned t_stub_ver, t_stub_went;
#define CRB_STUB_VER() t_stub_ver
#define CRB_STUB_GO(w) (t_stub_went = (w))
/* the update gesture (cr_backup.c cr_update_poll): the screen it leaves on, the ROM's USB boot when no stub ran */
static const char *t_upd_screen;
static unsigned t_uboot_went;
#define CRB_UPDATE_SCREEN(t) (t_upd_screen = (t))
#define CRB_UBOOT_GO() (t_uboot_went++)
#include "../tools/emu/emu_firmware.h"
#include "../firmware/stub/stub_core.h"            /* the request words the stub knows */

static int fails, checks;
#define CHECK(c, ...)                                                   \
    do {                                                                \
        checks++;                                                       \
        if (!(c)) {                                                     \
            fails++;                                                    \
            printf("  FAIL %s:%d: ", __FILE__, __LINE__);               \
            printf(__VA_ARGS__);                                        \
            printf("\n");                                               \
        }                                                               \
    } while (0)

/* ------------------------------------------------------------------- the wire --- */
static uint8_t tx[1024];
static uint32_t txn;
static void t_begin(uint32_t cmd) { tx[0] = 0x7D; tx[1] = 0x46; tx[2] = 0x4C; tx[3] = (uint8_t)cmd; txn = 4; }
static void t_b(uint32_t v) { tx[txn++] = (uint8_t)(v & 127u); }
static void t_u32(uint32_t v) { for (int i = 0; i < 5; i++) t_b(v >> (7 * i)); }
static void t_pack(const uint8_t *p, uint32_t n)
{
    while (n) {
        uint32_t k = n > 7u ? 7u : n, m = 0, i;
        for (i = 0; i < k; i++) m |= (uint32_t)(p[i] >> 7) << i;
        t_b(m);
        for (i = 0; i < k; i++) t_b(p[i]);
        p += k; n -= k;
    }
}
/* send; -> the reply's payload (after F0 7D 46 4C cmd), its length in *n; 0: no reply */
static const uint8_t *t_send(uint32_t *n)
{
    uint32_t before = rx_count;
    crb_handle(tx, txn);
    if (rx_count == before) { *n = 0; return 0; }
    if (rx_n < 6 || rx[0] != 0xF0 || rx[1] != 0x7D || rx[2] != 0x46 || rx[3] != 0x4C || rx[4] != tx[3] || rx[rx_n - 1] != 0xF7) {
        printf("  bad reply frame\n");
        *n = 0;
        return 0;
    }
    for (uint32_t i = 1; i + 1 < rx_n; i++)
        if (rx[i] > 127u) { printf("  8-bit byte in a reply\n"); fails++; }
    *n = rx_n - 6;
    return rx + 5;
}
static uint32_t r32(const uint8_t *p) { return p[0] | p[1] << 7 | p[2] << 14 | (uint32_t)p[3] << 21 | (uint32_t)p[4] << 28; }
static uint32_t unpack(const uint8_t *a, uint32_t na, uint8_t *out)
{
    uint32_t n = 0;
    while (na) {
        uint32_t m = *a++, k;
        na--;
        k = na > 7 ? 7 : na;
        for (uint32_t j = 0; j < k; j++, na--) out[n++] = (uint8_t)(*a++ | ((m >> j) & 1u) << 7);
    }
    return n;
}

/* ------------------------------------------------------------------ the objects --- */
typedef struct { uint8_t id; uint32_t size, crc; uint8_t *bytes; } obj_t;
static obj_t man[48];
static uint32_t nman;

static int t_list(void)                              /* -> rc; man[] filled */
{
    uint32_t n, i;
    const uint8_t *a;
    t_begin(65);
    a = t_send(&n);
    if (!a || n < 3 || a[0] != 1) return -1;
    if (a[1]) return a[1];
    nman = a[2];
    if (n != 3 + nman * 11) return -2;
    for (i = 0; i < nman; i++) {
        const uint8_t *p = a + 3 + i * 11;
        free(man[i].bytes);
        man[i].id = p[0];
        man[i].size = r32(p + 1);
        man[i].crc = r32(p + 6);
        man[i].bytes = 0;
    }
    return 0;
}
static int t_get(uint32_t id, uint32_t off, uint32_t count, uint8_t *out)   /* -> rc */
{
    uint32_t n;
    const uint8_t *a;
    t_begin(66); t_b(id); t_u32(off); t_b(count & 127); t_b(count >> 7);
    a = t_send(&n);
    if (!a || n < 9 || a[0] != id || r32(a + 2) != off) return -1;
    if (a[1]) return a[1];
    if ((a[7] | a[8] << 7) != (int)count || unpack(a + 9, n - 9, out) != count) return -2;
    return 0;
}
static int t_capture(void)                           /* LIST, then every object read and checked against its CRC */
{
    uint32_t i, off;
    if (t_list()) return -1;
    for (i = 0; i < nman; i++) {
        man[i].bytes = malloc(man[i].size + 1);
        for (off = 0; off < man[i].size; off += 256) {
            uint32_t k = man[i].size - off < 256 ? man[i].size - off : 256;
            if (t_get(man[i].id, off, k, man[i].bytes + off)) return -2;
        }
        if (st_crc32(man[i].bytes, man[i].size) != man[i].crc) return -3;
    }
    return 0;
}
static obj_t *find(obj_t *m, uint32_t n, uint32_t id)
{
    for (uint32_t i = 0; i < n; i++) if (m[i].id == id) return &m[i];
    return 0;
}

static int t_put_op(uint32_t op, uint32_t id)       /* -> rc of commit (2) / abort (3) */
{
    uint32_t n;
    const uint8_t *a;
    t_begin(67); t_b(op); t_b(id);
    a = t_send(&n);
    return a && n == 3 && a[0] == op && a[1] == id ? a[2] : -1;
}
static int t_put_begin(uint32_t id, uint32_t size, uint32_t crc)
{
    uint32_t n;
    const uint8_t *a;
    t_begin(67); t_b(0); t_b(id); t_u32(size); t_u32(crc);
    a = t_send(&n);
    return a && n == 3 && a[0] == 0 && a[1] == id ? a[2] : -1;
}
static int t_put_data(uint32_t id, uint32_t off, const uint8_t *p, uint32_t k)
{
    uint32_t n;
    const uint8_t *a;
    t_begin(67); t_b(1); t_b(id); t_u32(off); t_pack(p, k);
    a = t_send(&n);
    return a && n == 3 && a[0] == 1 && a[1] == id ? a[2] : -1;
}
static int t_put(uint32_t id, const uint8_t *p, uint32_t size)   /* begin, data, commit: the first nonzero rc */
{
    int rc = t_put_begin(id, size, st_crc32(p, size));
    for (uint32_t off = 0; !rc && off < size; off += 256)
        rc = t_put_data(id, off, p + off, size - off < 256 ? size - off : 256);
    return rc ? rc : t_put_op(2, id);
}
static int t_smp(uint32_t cmd, uint32_t slot)        /* SMP_BEGIN / SMP_ERASE: answered? (-1: no reply) */
{
    uint32_t n;
    const uint8_t *a;
    t_begin(cmd); t_b(slot);
    a = t_send(&n);
    return a ? (int)n : -1;
}

/* ------------------------------------------------------------------ the content --- */
static void power_on(void)                           /* persist_boot + the UI, on the flash as it is */
{
    up_boot();
    cr_settings_boot();
    cu_loop_scan();
}
static uint32_t make_loop(uint32_t k, uint32_t nev)   /* slot k: nev events; -> the record's length */
{
    static crl_data_t d;
    uint32_t i, n;
    memset(&d, 0, sizeof d);
    d.len = 4u * CRL_PPQN * 2u;
    d.nlayers = 1;
    d.nev = (uint16_t)nev;
    for (i = 0; i < nev; i++) {
        d.ev[i].t = (uint16_t)(i * 24u % d.len);
        d.ev[i].dur = 12;
        d.ev[i].root = (uint8_t)(48 + (i + k) % 24u);
        d.ev[i].vel = 100;
        d.ev[i].qx = 0;
    }
    n = cr_loop_pack(&d, cu_loop_buf, sizeof cu_loop_buf);
    crl_fl_save(k, cu_loop_buf, n);
    return n;
}

/* a pool bank as the device manager sends one (ids 50..62: SP_PER slots of SP_SLOT bytes): slot j = a record of engine
 * e named name (the rest of the slot zeros: no patch) .. */
static void t_rec(uint8_t *bank, uint32_t j, uint32_t e, const char *name, uint32_t mod)
{
    up_rec_t *r = (up_rec_t *)(bank + j * SP_SLOT);
    uint32_t i;
    memset(bank + j * SP_SLOT, 0, SP_SLOT);
    r->used = UP_USED; r->ver = UP_VER; r->engine = (uint8_t)e; r->np = P_COUNT;
    memcpy(r->name, name, strlen(name));
    for (i = 0; i < P_COUNT; i++) r->packed[i] = (uint8_t)(64 + (int)(i % mod));
}
/* .. and its patch (upool.c: the engine + 1 at UPP_HDR, the length after it, the bytes from UPP_DATA) */
static void t_patch(uint8_t *bank, uint32_t j, uint32_t e, const uint8_t *p, uint32_t n)
{
    uint8_t *s = bank + j * SP_SLOT;
    memset(s + UPP_HDR, 0, SP_SLOT - UPP_HDR);
    s[UPP_HDR] = (uint8_t)(e + 1u);
    s[UPP_HDR + 1u] = (uint8_t)n;
    memcpy(s + UPP_DATA, p, n);
}
/* 0.21's sound objects' sectors (storage.c "FREE", HISTORY 3y231): the user banks, the VA / FM6 / CZ-1 / FM TONE
 * stores. -> their CRC (in that order), or 1 when every byte is erased (blank: 1) */
static const uint32_t T_OLD[4][2] = {{0x97000u, 0x9F000u}, {0xA0000u, 0xA2000u}, {0xB2000u, 0xB4000u}, {0xDC000u, 0xE0000u}};
static uint32_t t_old_crc(void)
{
    uint32_t c = 0, i;
    for (i = 0; i < 4u; i++)
        c = st_crc_run(c, emu_flash + T_OLD[i][0], T_OLD[i][1] - T_OLD[i][0]);
    return c;
}
static int t_old_blank(void)
{
    uint32_t i, a;
    for (i = 0; i < 4u; i++)
        for (a = T_OLD[i][0]; a < T_OLD[i][1]; a++)
            if (emu_flash[a] != 0xFFu) return 0;
    return 1;
}
/* a commit record as 0.21 wrote it (storage.c st_save's: copy A of object obj at off, its payload behind) */
static void t_old_obj(uint32_t off, uint32_t obj, const void *p, uint32_t len)
{
    st_hdr_t h;
    memset(&h, 0, sizeof h);
    h.magic = ST_MAGIC; h.type = (uint16_t)obj; h.slot = 0; h.seq = 7; h.len = len; h.crc = st_crc32(p, len);
    h.hcrc = st_crc32(&h, sizeof h - 4u);
    memcpy(emu_flash + off, &h, sizeof h);
    memcpy(emu_flash + off + ST_PAYLOAD_OFF, p, len);
}

#include <assert.h>
static void reseal(uint8_t b[64])
{
    uint32_t h = di_check(b); unsigned i;
    for (i = 0; i < 4; i++) b[60+i] = h >> (8*i);
}
static void same(const cr_di_settings_t *a, const cr_di_settings_t *b)
{
    unsigned i;
    assert(a->selected==b->selected && a->latch==b->latch);
    for(i=0;i<11;i++) {
        const cr_di_slot_t *x=&a->slots[i], *y=&b->slots[i];
        assert(x->root_pc==y->root_pc && x->quality==y->quality && x->ext==y->ext && x->inversion==y->inversion && x->assigned==y->assigned);
    }
    for(i=0;i<2;i++) {
        const cr_di_settings_layer_t *x=&a->layer[i], *y=&b->layer[i];
        assert(x->sound==y->sound && x->level==y->level && x->mute==y->mute && x->glide_on==y->glide_on && x->glide_ms==y->glide_ms && x->fx[0]==y->fx[0] && x->fx[1]==y->fx[1]);
    }
}
int main(void)
{
    cr_di_settings_t s, t, def;
    uint8_t b[64], good[64]; unsigned i, j;
    persist_t backup, old;
    cr_t engine;
    /* A checksummed foreign block must never supply even one settings field. */
    {
        cr_settings_t current, foreign, loaded, defaults;
        cr_settings_defaults(&defaults);
        assert(CRS_MAGIC == CRS_DI_MAGIC && CRS_MAGIC != 0x31535243u);
        assert(CRS_VERSION == CRS_DI_VERSION && CRS_VERSION == 1u);
        current = defaults; current.bpm = 177; cr_settings_seal(&current);
        assert(cr_settings_import(&loaded, &current, sizeof current) == 1);
        assert(loaded.bpm == 177);
        foreign = current; foreign.magic = 0x31535243u; foreign.version = 15u;
        assert(cr_settings_import(&loaded, &foreign, sizeof foreign) == 0);
        assert(!memcmp(&loaded, &defaults, sizeof loaded));
        /* In-place import is the boot path; reject before reading a foreign payload. */
        assert(cr_settings_import(&foreign, &foreign, sizeof foreign) == 0);
        assert(!memcmp(&foreign, &defaults, sizeof foreign));
        foreign = current; foreign.magic ^= 1u;
        assert(cr_settings_import(&loaded, &foreign, sizeof foreign) == 0);
        assert(!memcmp(&loaded, &defaults, sizeof loaded));
        puts("Desert Island settings identity: CRS1 and wrong magic rejected to defaults");
    }
    cr_di_settings_defaults(&s); def = s;
    assert(s.selected == -1 && s.latch == 0);
    /* Version 2: all 11 top-row keys own a chord slot. */
    for (i = 0; i < 11; i++) {
        static const uint8_t roots[11] = {0,2,4,5,7,9,11,0,2,5,7};
        assert(s.slots[i].root_pc == roots[i] && s.slots[i].assigned == 1);
        assert(s.slots[i].quality == (i == 1 || i == 2 || i == 5 ? CR_Q_MIN : CR_Q_MAJ));
        assert(!s.slots[i].ext && !s.slots[i].inversion);
    }
    for (i = 0; i < 2; i++) assert(s.layer[i].sound == 65535 && s.layer[i].level == 100 && !s.layer[i].mute && !s.layer[i].glide_on && !s.layer[i].glide_ms && !s.layer[i].fx[0] && !s.layer[i].fx[1]);
    for (i = 0; i < 11; i++) s.slots[i] = (cr_di_slot_t){11-i, CR_Q_DIM+i, i+1, i % 4, 1};
    s.selected = 3; s.latch = 1;
    for (i = 0; i < 2; i++) s.layer[i] = (cr_di_settings_layer_t){1234+i, 42+i, i, 1, 1800+i, {31+i, 73+i}};
    cr_di_settings_pack(&s, good);
    /* Version 2 wire: three bytes per slot (root|quality<<4, ext|inversion<<4, assigned). */
    assert(good[0]=='D' && good[4]==CR_DI_SETTINGS_VERSION && good[5]==64 && good[6]==3 && good[7]==1);
    assert(good[8]==(11|CR_Q_DIM<<4) && good[9]==1 && good[10]==1);
    assert(good[41]==(1234&255) && good[42]==(1234>>8) && good[43]==42 && good[44]==0 && good[45]==1 && good[46]==(1800&255) && good[47]==(1800>>8) && good[48]==31 && good[49]==73);
    assert(cr_di_settings_import(&t, good, 64)); same(&s, &t);
    cr_init(&engine, 0); cr_di_settings_apply(&s, &engine);
    assert(engine.di_selected == 3 && engine.di_harmony.valid && engine.sticky);
    t = def; cr_di_settings_capture(&t, &engine);
    /* The engine mirrors the first CR_DI_SLOT_COUNT slots; the UI owns all 11. */
    assert(!memcmp(t.slots, s.slots, CR_DI_SLOT_COUNT * sizeof s.slots[0]) && t.selected == 3 && t.latch == 1);
    /* Forged but correctly checksummed records exercise each load clamp independently. */
    for (i = 0; i < 11; i++) for (j = 0; j < 3; j++) {
        memcpy(b, good, 64); b[8+3*i+j] = 255; reseal(b);
        assert(cr_di_settings_import(&t,b,64));
        { const cr_di_slot_t *p = &t.slots[i];
          if (j == 0) assert(p->root_pc == 11 && p->quality == CR_Q_COUNT-1);
          else if (j == 1) assert(p->ext == 15 && p->inversion == CR_DI_MAX_INVERSION);
          else assert(p->assigned == 1); }
    }
    memcpy(b,good,64); b[8] = 0; reseal(b); assert(cr_di_settings_import(&t,b,64) && t.slots[0].quality == CR_Q_DIM);
    for (i = 0; i < 2; i++) {
        unsigned k = 41+9*i;
        memcpy(b,good,64); memset(b+k,255,9); reseal(b);
        assert(cr_di_settings_import(&t,b,64));
        assert(t.layer[i].sound == 65535 && t.layer[i].level == 100 && t.layer[i].mute == 1 && t.layer[i].glide_on == 1 && t.layer[i].glide_ms == 2000 && t.layer[i].fx[0] == 100 && t.layer[i].fx[1] == 100);
        memcpy(b,good,64); memset(b+k,0,9); reseal(b);
        assert(cr_di_settings_import(&t,b,64));
        assert(!t.layer[i].sound && !t.layer[i].level && !t.layer[i].mute && !t.layer[i].glide_on && !t.layer[i].glide_ms && !t.layer[i].fx[0] && !t.layer[i].fx[1]);
    }
    for (i=0;i<2;i++) {
        unsigned k=41+9*i;
        memcpy(b,good,64); b[k]=0; b[k+1]=32; reseal(b);
        assert(cr_di_settings_import(&t,b,64) && t.layer[i].sound==CR_DI_SOUND_DEFAULT);
        b[k]=255; b[k+1]=31; reseal(b);
        assert(cr_di_settings_import(&t,b,64) && t.layer[i].sound==CR_DI_SOUND_MAX);
    }
    memcpy(b,good,64); b[6]=127; b[7]=255; reseal(b); assert(cr_di_settings_import(&t,b,64) && t.selected == 10 && t.latch == 1);
    b[6]=128; reseal(b); assert(cr_di_settings_import(&t,b,64) && t.selected == -1);
    b[6]=4; reseal(b); assert(cr_di_settings_import(&t,b,64) && t.selected == 4);
    for (i = 0; i < 64; i++) { memcpy(b,good,64); b[i]^=1; assert(!cr_di_settings_import(&t,b,64)); same(&t,&def); }
    memcpy(b,good,64); b[4]=CR_DI_SETTINGS_VERSION+1; reseal(b); assert(!cr_di_settings_import(&t,b,64)); same(&t,&def);
    memcpy(b,good,64); b[0]='X'; reseal(b); assert(!cr_di_settings_import(&t,b,64)); same(&t,&def);
    for (i=0;i<64;i++) { assert(!cr_di_settings_import(&t,good,i)); same(&t,&def); }
    assert(!cr_di_settings_import(&t,good,65));
    emu_flash_open(); cr_bank_boot(); power_on(); cr_ui_init(); usb.config=1;
    assert(cr_di_settings_save(&s) == 0);
    power_on(); cr_di_settings_load(&t); same(&s,&t);
    assert(t_list()==0);
    for (i=0;i<sizeof backup;i+=256) { unsigned n=sizeof backup-i; if(n>256)n=256; assert(t_get(1,i,n,(uint8_t *)&backup+i)==0); }
    /* Real DI journal boot rejects foreign embedded settings even with valid outer CRCs. */
    for (i=0;i<2;i++) {
        cr_settings_t defaults;
        cr_settings_defaults(&defaults);
        old=backup; old.cr.bpm=177; cr_settings_seal(&old.cr);
        old.cr.magic = i ? CRS_DI_MAGIC ^ 1u : 0x31535243u;
        old.cr.version = i ? CRS_DI_VERSION : 15u;
        assert(st_save(OBJ_SETTINGS, &old, sizeof old)==0);
        power_on();
        assert(crs_last_rc==0);
        assert(!memcmp(&crs_rec.cr, &defaults, sizeof defaults));
        cr_di_settings_load(&t); same(&s,&t);
    }
    t=def; assert(cr_di_settings_save(&t)==0);
    assert(t_put(1,(uint8_t *)&backup,sizeof backup)==0);
    power_on(); cr_di_settings_load(&t); same(&s,&t);
    /* A valid archive CRC cannot make corrupt DI content acceptable. */
    old=backup; old.di[8]^=1;
    assert(t_put(1,(uint8_t *)&old,sizeof old)==0);
    power_on(); cr_di_settings_load(&t); same(&def,&t);
    old=backup; old.di[4]=CR_DI_SETTINGS_VERSION+1; reseal(old.di);
    assert(t_put(1,(uint8_t *)&old,sizeof old)==0);
    power_on(); cr_di_settings_load(&t); same(&def,&t);
    assert(t_put(1,(uint8_t *)&backup,sizeof backup-1)!=0);
    old=backup; old.magic=0x50455235u;
    assert(t_put(1,(uint8_t *)&old,sizeof old-64)==0);
    power_on(); cr_di_settings_load(&t); same(&def,&t);
    /* All legacy PER1..4 sizes still restore through the actual backup protocol. */
    for (i=1;i<=4;i++) {
        unsigned n = sizeof old-64-sizeof old.cr;
        old=backup; old.magic=0x50455230u+i;
        if (i<4) n-=sizeof old.favorites;
        if (i<3) n-=sizeof old.bold;
        if (i==1) { n=8+sizeof(panel_t); memcpy((uint8_t *)&old+8,&PANEL_DEFAULT,sizeof(panel_t)); }
        assert(t_put(1,(uint8_t *)&old,n)==0);
        power_on(); cr_di_settings_load(&t); same(&def,&t);
    }
    /* Actual st_save program failures: failed saves keep the previous mirror and flash. */
    for (i=0;i<20;i++) {
        int rc;
        cr_restore_lock=0; emu_flash_fail_after(-1); assert(cr_di_settings_save(&def)==0);
        emu_flash_fail_after(i); rc=cr_di_settings_save(&s); emu_flash_fail_after(-1);
        power_on(); cr_di_settings_load(&t); same(rc ? &def : &s,&t);
        if (!rc) break;
    }
    assert(i>0 && i<20);
    /* Byte cuts in the payload then commit header, exactly the journal's write order. */
    {
        uint8_t before[8192], after[8192]; st_hdr_t h;
        uint32_t base=st_sector(OBJ_SETTINGS,0), target; int cur;
        assert(st_sector(OBJ_SETTINGS,1)==base+4096);
        assert(cr_di_settings_save(&def)==0); memcpy(before,emu_flash+base,8192);
        assert(cr_di_settings_save(&s)==0); memcpy(after,emu_flash+base,8192);
        cur=st_current(OBJ_SETTINGS,&h); assert(cur>=0); target=st_sector(OBJ_SETTINGS,cur)-base;
        for (i=0;i<sizeof(persist_t)+sizeof(st_hdr_t);i++) {
            unsigned payload=i<sizeof(persist_t)?i:sizeof(persist_t), header=i-payload;
            memcpy(emu_flash+base,before,8192); memset(emu_flash+base+target,255,4096);
            memcpy(emu_flash+base+target+ST_PAYLOAD_OFF,after+target+ST_PAYLOAD_OFF,payload);
            memcpy(emu_flash+base+target,after+target,header);
            power_on(); cr_di_settings_load(&t); same(&def,&t);
        }
        memcpy(emu_flash+base,after,8192); power_on(); cr_di_settings_load(&t); same(&s,&t);
    }
#if !FELUCCA_FM6 && !FELUCCA_QUAD
    /* Exercise the actual wire restore and the boot loader's stored
     * engine/pool references, including an omitted VA factory sound. */
    old = backup;
    old.cr.chord_sound = (ENGI_FM6 << 8) | 1;
    old.cr.bass_sound = (ENGI_QUAD << 8) | 1;
    cr_settings_seal(&old.cr);
    assert(t_put(1, (uint8_t *)&old, sizeof old) == 0);
    power_on(); cr_ui_init();
    for (i = 0; i < 2; i++) {
        assert(trk[i].eng_req == ENGI_VA && trk[i].preset == 15);
        assert(!strcmp(psnd[i].name, "Organ 1"));
    }
    cr_di_sound_select(0, 1);
    assert(crs_sound(0, (ENGI_VA << 8) | pool_pos_factory(ENGI_VA, 4)));
    assert(trk[0].eng_req == ENGI_VA && trk[0].preset == 15);
    assert(!strcmp(psnd[0].name, "Organ 1"));

    /* A pool object may contain retired engines and their opaque blobs.
     * Preserve the QUAD v3 record byte for byte, and fall back when selected. */
    {
        uint8_t bank[SP_PER * SP_SLOT] = {0};
        uint8_t legacy_quad[QUAD_BLOB_V3] = {0x51, 3};
        uint8_t slot[SP_SLOT];
        t_rec(bank, 0, ENGI_QUAD, "Old QUAD", 1);
        t_patch(bank, 0, ENGI_QUAD, legacy_quad, sizeof legacy_quad);
        t_rec(bank, 1, ENGI_FM6, "Old FM6", 1);
        t_rec(bank, 2, ENGI_VA, "My VA", 1);
        t_rec(bank, 3, ENGI_PROPHET, "Old P5", 1);
        assert(t_put(CRB_POOL, bank, sizeof bank) == 0);
        assert(sp_read(0, 0, slot, sizeof slot) == 0 && !memcmp(slot, bank, sizeof slot));
        assert(up_used(0) && up_used(1) && up_used(2));
        assert(pool_pos_slot(ENGI_VA, 0) == 0 && pool_pos_slot(ENGI_VA, 1) == 0);
        old.cr.chord_sound = (ENGI_VA << 8) | (1 + pool_nf(ENGI_VA));
        old.cr.bass_sound = CRS_SOUND_DEFAULT;
        cr_settings_seal(&old.cr);
        assert(t_put(1, (uint8_t *)&old, sizeof old) == 0);
        power_on();
        cr_di_sound_select(1, 1);
        assert(!css_have);
        cr_settings_load();
        assert(psnd[0].kind == PK_USER && psnd[0].slot == 2);
        assert(!strcmp(psnd[1].name, "Organ 1"));
        const uint8_t fm6[] = {0, ENGI_FM6, 1}, quad[] = {1, ENGI_QUAD, 1};
        cr_di_sound_select(1, 1);
        assert(crb_select(fm6, sizeof fm6) == 0 && crb_select(quad, sizeof quad) == 0);
        assert(!strcmp(psnd[0].name, "Organ 1") && !strcmp(psnd[1].name, "Organ 1"));
    }
    {
        uint8_t legacy[] = {2, 1, ENGI_QUAD, 1, 4};
        uint8_t packed[CRF_PACK_MAX], got[CRF_PACK_MAX];
        assert(t_put(CRB_FAVS, legacy, sizeof legacy) == 0 && crf_has(ENGI_QUAD, 2));
        for (unsigned part = 0; part < 2; part++) {
            cr_di_sound_select(part, cr_di_sound_find_factory(ENGI_SAMPLE, part));
            assert(!strcmp(psnd[part].name, part ? "Flute 1" : "Vibe 1"));
            assert(!cu_fav_part(part) && cu_fav_turn(part, 1) && cu_fav_part(part));
        }
        unsigned size = crf_pack(packed);
        assert(t_list() == 0 && crb.copy[crb_index(CRB_FAVS)] == CRB_COPY_RAM);
        assert(t_get(CRB_FAVS, 0, size, got) == 0 && !memcmp(packed, got, size));
        assert(crf_flush() == 0);
        crf_clear();
        assert(!cu_fav_part(0) && !cu_fav_part(1));
        cb_booted = 0;
        cr_bank_boot();
        power_on();
        for (unsigned part = 0; part < 2; part++) {
            cr_di_sound_select(part, cr_di_sound_find_factory(ENGI_SAMPLE, part));
            assert(cu_fav_part(part));
        }
        assert(crf_has(ENGI_SAMPLE, 0) && crf_has(ENGI_SAMPLE, 1) && crf_has(ENGI_QUAD, 2));
    }
#endif
    puts("Desert Island settings: defaults, clamps, journal cuts and backup passed"); return 0;
}
#endif
