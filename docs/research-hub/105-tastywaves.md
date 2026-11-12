# 105 — TastyWaves (marksweiss/tastywaves)

Catalogue entry #105. Hub URL used: <https://thefirmwarehub.com/> (data from
<https://thefirmwarehub.com/catalog.json>, `updated: 2026-11-12 21:02 UTC`).
Repo: <https://github.com/marksweiss/tastywaves>. Licence: **GPL-3.0** (hub `lic` field; sources and
docs carry `SPDX-License-Identifier: GPL-3.0-only`).

## What it is

A 12-voice wavetable synth: two oscillators a voice, a resonant filter, two envelopes, an LFO, four
effects, an arpeggiator and two step sequencers. [VERIFIED — hub `what` field]

## What is genuinely valuable for Desert Island

### 1. `docs/PATCH-STORAGE-DESIGN.md` — the best storage design note in the catalogue

199 lines, and it is a *decision document*, not a description: "Status: decisions A-F accepted as
recommended (2026-10-16). P0 (the log) and P1 (the panel) are written; see section 10 for the stages."

It starts from the goals, stated as testable properties (`PATCH-STORAGE-DESIGN.md:14–20`):

> 1. Keep many user patches, each with its own save, surviving power-off and firmware updates by our loader.
> 2. A power cut or a cable pull during a save never loses a patch that was already saved (the old version stays).
> 3. Parameters added later (effects, arp, sequencer) never invalidate saved patches.
> 4. The same store can later hold other record types (sequencer patterns, T27) without a format change.
> 5. Backup and naming from the computer (the web tool) in a later stage.

**Goal 3 is the one that matters most for a sound bank**, and the mechanism is a clean rule
(`PATCH-STORAGE-DESIGN.md:63–68`):

> "**Compatibility rule (goal 3):** the parameter enum is append-only; no parameter is ever reordered,
> removed or reinterpreted. Loading a record with N < P_COUNT fills the rest from `PDESC[].def`; N >
> P_COUNT (a newer firmware's patch) ignores the extra values. Every value is clamped with `pclamp` on
> load, so a damaged record cannot put the engine out of range (the engine clamps again anyway)."

That is the whole forward/backward compatibility story in four sentences: append-only enum, store the
count, fill missing from defaults, ignore extras, clamp everything. It is the same discipline as
ChoralRoot's `cr_settings_import()` but stated as a rule rather than implied by code.

### 2. An append-only log with a documented crash model

The record format (`PATCH-STORAGE-DESIGN.md:40–52`) is a ring log over 4 sectors: length (2 B, 0xFFFF =
erased = end of log), type, id, sequence number, format version, parameter count, name, then int16
parameters, then a CRC32 over everything before it.

The write discipline is the important part:

> "A record is written in two steps: everything from byte 2 on (including the CRC), then the 2 length
> bytes last. Until then the position still reads as erased (0xFFFF), so a power cut at any point leaves
> either nothing or a complete record, the 'header last' rule of the settings and the table slots."

Writing the *length* last is a neat variant on header-last: the record is invisible until its length is
valid, so a torn write is indistinguishable from empty space. That is simpler than a two-copy scheme and
avoids needing a spare sector for every save.

Section 5 then walks the crash model case by case — torn record, cut during compaction, cut during the
final erase, and the degenerate "no erased sector left" case — and states the user-visible guarantee:
"In every case the user sees the last patch version that was completely written."

Also documented: **wear** ("one sector erase per about 32 saves per sector, spread over 4 sectors; the
part is rated for about 100,000 erases per sector. Not a concern.") and **timing** ("an erase stops the
audio interrupt for about 17 ms; programming a record is 1-2 pages, about 2-4 ms"), with the rule that
all operations run in the main loop, never the ISR, and only when `quiet()`.

For Desert Island's settings storage and backup, this document is the reference to read before writing
any code.

### 3. A CPU bench harness that measures only what it claims to

`firmware/src/wtbench.h` is a BENCH-build oscillator cost measurement, and its header is a model of
scope discipline:

> "Throwaway but honest: it measures what the v1 engine's oscillators will cost, nothing else.
> Measured per active voice and block (app_audio, timed in engine.h): 2 oscillators... **NOT measured:**
> envelopes, LFO, filter, drive, delay, voice allocation in the ISR (estimate those separately)."

It also documents the interpolator options with their overflow bounds — "Catmull-Rom (4 taps, 13-bit
fraction: provably no int32 overflow for |sample| <= 29490 and adjacent steps <= 28940, true of the
factory tables)" — and an overload guard: "before each voice, if the block has used more than
`BENCH_SHED_TICKS` the remaining voices are skipped (counted in `bench_shed`): the main loop always keeps
time for `platform_poll()` and the watchdog."

That last idea is worth noting: a **time-based shed guard inside the render loop**, so that a CPU
overrun degrades by dropping voices rather than by starving the watchdog. Our `VBUDGET` is a
count-based budget; a tick-based backstop is a different and complementary safety net.

### 4. `FL_RANGE_OK` again

`PATCH-STORAGE-DESIGN.md:31–33`: "`FL_RANGE_OK` gains exactly this window. It is a flash-write path
change: user agreement, `rules-reviewer`, device test, same as the upload stages." The same allow-list
pattern as Dinghy (`022-dinghy.md`), and a reminder that changing it is treated as a reviewable event
rather than a routine edit.

### 5. Patch tests

`tests/patches_check.py`, `tests/patchlog_check.c`, `tests/run_patches.sh`, `tests/run_patchlog.sh`,
plus scripted input files (`tests/scripts/patches1.txt`, `patches2.txt`). The log format has its own
host checker, which is what a storage format deserves.

## Licence and compatibility

**GPL-3.0, compatible.** Sources and docs are `GPL-3.0-only`. Borrowing the design (and the document
structure) is fine with attribution to marksweiss.

## Maturity and activity

- Last push: **2026-10-26**. [VERIFIED — GraphQL `pushedAt`]
- Stars: 5; hub installs: not in the top sort. [VERIFIED — hub catalogue]
- Not archived, not a fork. [VERIFIED — GraphQL]
- The storage work is staged (P0/P1 written, later stages planned), so treat the *design* as settled and
  the *implementation* as partial.

## What is NOT worth taking

- **The wavetable engine** (`engine.h`, `wt_tables.h`, the interpolators). Different synth.
- **The arpeggiator and step sequencers.** Out of scope.
- **The wavetable upload/table-slot machinery.** Our sound bank is not user-uploadable wavetables.

## Concrete adoption candidates, with paths

| Idea | Source | Effort |
|---|---|---|
| Append-only parameter enum + store the count + fill defaults + ignore extras + clamp | `docs/PATCH-STORAGE-DESIGN.md:63–68` | small |
| Write the record's *length* last so a torn write reads as erased | `docs/PATCH-STORAGE-DESIGN.md:52–56` | small |
| Document the crash model case by case, ending in a user-visible guarantee | `docs/PATCH-STORAGE-DESIGN.md` §5 | trivial |
| State wear and timing budgets explicitly (erases, erase/ISR stall ms) | `docs/PATCH-STORAGE-DESIGN.md` §5 | trivial |
| Tick-based shed guard inside the render loop as a watchdog backstop | `firmware/src/wtbench.h` | small |
| Bench header that lists what is NOT measured | `firmware/src/wtbench.h` | trivial |
| A host checker for the storage format | `tests/patchlog_check.c`, `tests/run_patchlog.sh` | small |
