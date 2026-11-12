# 011 Bubba Machine — `Erbubar23/bubba-machine`

**What it is.** A six-machine groovebox written from scratch in C99 (not a Felucca fork): drums, a
pad sampler, bass, FM, wavetable and polyphonic machines, computed live at 44.1 kHz / 24-bit. Its
own `core/`, `hal/`, `lang/` and `third_party/` layout, with a Spanish-language project.

**Idea worth taking — a flash store behind an injected ops struct.** Our storage code talks to the
flash directly, which makes it hard to test. Bubba Machine inverts it in 25 lines:
- `core/bm_store.h` declares `bm_flash_ops { read, erase, program }` — three function pointers,
  with the constraints written on them (`erase` takes a 4 KiB sector, `program` takes ≤ 256 B and
  must not cross a page). The store itself never touches hardware.
- The store is a **circular log with commit at the end** (`bm_store.h` header comment, SPEC_V3
  §4.5): a slot is `BM_SLOT_SIZE` with a 16-byte header, `BM_SLOT_BODY` of payload; the live object
  is found by the highest `seq`, and `live[]`/`live_seq[]`/`live_len[]` are the mount-time index.
  That is the same torn-write-safe shape as `105-tastywaves.md`, but with the object table made
  explicit.
- Objects are named by a small enum (`BM_OBJ_PATTERN0..15`, `BM_OBJ_SONG`, `BM_OBJ_COUNT`), and
  *"los de después se ignoran al montar"* — objects beyond the known count are ignored at mount, so
  a newer firmware's file is readable by an older one rather than corrupting it.
- `bm_store_format()` exists as a first-class operation, with the reason recorded: a 0.2→0.3 format
  change that the new version cannot read. A format break made explicit and callable beats a silent
  misparse.
- `bm_store.writes` counts sectors erased since boot — cheap telemetry for wear and for tests.

**Also worth reading.** `hal/bm_hal_sim.c` — the whole HAL has a simulator implementation, so the
core builds and runs on the host with no device. `assets/presets/bsnap/*.bsnap` plus
`tests/test_bsnap.mjs` show a compact binary preset format with its own test.

**Licence.** GPL-3.0-or-later (SPDX on `bm_store.h`). Compatible with our GPL-3.0: copy with
attribution.

**Last activity.** 2026-10-25 (push). Status is 0.10.0-beta and the README warns an upgrade may
erase saved work — a reason to read the design, not to trust the format.

**Labels.** VERIFIED — read `core/bm_store.h` in full. INFERRED for the circular-log commit
semantics: the header names SPEC_V3 §4.5 and the "commit at the end" rule, but I did not read
`bm_store.c`.
