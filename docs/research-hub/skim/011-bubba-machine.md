# 011 Bubba Machine — `Erbubar23/bubba-machine`

**What it is.** Six-machine groovebox written from scratch in C99 (not a Felucca fork): drums, pad
sampler, bass, FM, wavetable, polyphonic, live at 44.1 kHz/24-bit.
**Idea worth taking — a flash store behind an injected ops struct. Our storage talks to flash
directly, which is why it is hard to test; Bubba inverts it in 25 lines.**
`core/bm_store.h` declares `bm_flash_ops { read, erase, program }` — three function pointers with
  their constraints written on them (`erase` takes a 4 KiB sector, `program` ≤ 256 B, no page
  crossing). The store never touches hardware.
The store is a **circular log with commit at the end** (header comment, SPEC_V3 §4.5): a slot is
  `BM_SLOT_SIZE` with a 16-byte header and `BM_SLOT_BODY` payload; the live object is the highest
  `seq`, with `live[]`/`live_seq[]`/`live_len[]` as the mount-time index.
Objects are a small enum (`BM_OBJ_PATTERN0..15`, `BM_OBJ_SONG`, `BM_OBJ_COUNT`) and *"los de
  después se ignoran al montar"* — objects beyond the known count are ignored at mount, so a newer
  firmware's file is readable by an older one instead of corrupting it.
`bm_store_format()` is a first-class operation with its reason recorded (a 0.2→0.3 format change
  the new version cannot read). `bm_store.writes` counts sectors erased since boot.
**Licence.** GPL-3.0-or-later (SPDX) — compatible, copy with attribution. Activity 2026-10-25;
0.10.0-beta, and the README warns an upgrade may erase saved work. Also `hal/bm_hal_sim.c` gives
the whole HAL a simulator so the core builds and runs on the host, and
`assets/presets/bsnap/*.bsnap` with `tests/test_bsnap.mjs` is a compact binary preset format with
its own test.
**Labels.** VERIFIED — read `core/bm_store.h` in full. INFERRED for the log's commit semantics:
the header names SPEC_V3 §4.5, but I did not read `bm_store.c`.
