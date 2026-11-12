# 027 — FuMi-1 (cartesive/fumi-1)

Catalogue entry #27. Hub URL used: <https://thefirmwarehub.com/> (data from
<https://thefirmwarehub.com/catalog.json>, `updated: 2026-11-12 21:02 UTC`).
Repo: <https://github.com/cartesive/fumi-1>. Licence: **GPL-3.0** (hub `lic` field; sources carry
`SPDX-License-Identifier: GPL-3.0-only`).

**Already studied in depth — short entry, noting only what is new.**

## What it is

A shigin conductor after the Suiko ST-50: its two rows of keys, the key set in honsū, equal or its own
just tuning, a koto and twelve more sounds, a loop, and a trill. [VERIFIED — `README.md`]

## What is new since the earlier study

### 1. The tuning module is a clean, reusable pitch-offset primitive

`firmware/src/dsp/tuning.h` (43 lines) and `tuning.c` (81 lines) are "Pure functions over a
`tuning_t`; no state, no libm" (`tuning.c:2`). The design is worth noting because it separates three
concerns that are usually tangled:

- **Offsets in cents, floats, per pitch class**: `TN_TABLE[TN_N][TN_NPC]` (`tuning.c:16–28`) holds
  offsets from equal temperament for each of four tunings (equal, measured just intonation, pure
  fifths, user trim). "a frequency is made once, at the end (`tuning_hz`)" (`tuning.h:3`) — i.e. all
  pitch maths happens in cents and only the final conversion touches Hz.
- **A `depth` scalar** (`tuning_t.depth`, `tuning.h:26`) that scales the just-intonation offsets
  between 0 (equal) and 1 (as measured). That is a lovely, cheap way to let a player dial temperament
  in rather than forcing a choice.
- **Explicit honesty about unmeasured values**: `tuning.c:20–22` — "UNMEASURED, left at 0 until a clip
  has them held: fa# (2), sol (3), do# (9), re (10)", with each measured value annotated by its source
  ("fa −20.8, do −16.0 from two recordings in two keys, within a cent of each other; ti-flat −25 from
  31 frames of one recording (weak)").

That last point is the transferable practice: **a measured table that records which entries are
measured, which are derived, and which are still zero**, with the evidence and its strength inline.
Our sound bank's documented provenance would benefit from exactly this annotation style.

### 2. The `bend` module and the loop's flash object

- `firmware/src/dsp/bend.c` / `bend.h` — pitch bend as its own small module.
- Commit 2026-10-23: "1.1.0: the loop survives power-off (its image in an A/B flash object of its own
  at 0xD6000 / 0x...)" and "the loop image keeps slot 8 (a 16-bit slot word)". A/B flash objects for
  the loop, with an explicit address, is the same crash-safe two-copy pattern CORD documents
  (`191-cord.md`). Two independent projects converging on A/B flash objects is a strong signal that
  our settings storage should do the same.
- Commit 2026-10-23: "the flash save picks the ..." (review fix) — worth reading if we implement A/B.

### 3. A SoundFont shipped alongside the firmware

Commit 2026-10-22: "The 1.0.8 SoundFont: `FuMi-1.0.8.sf2` on the release, twenty-one instruments in
1.0.8's order". Shipping a `.sf2` that mirrors the firmware's instrument order is a neat way to make
the sound bank auditable outside the firmware — you can listen to the bank without flashing. Relevant
to our "small sound bank with documented provenance" if we want an offline reference rendering.

### 4. Recent activity

- Last push: **2026-10-23**; version 1.1.0. [VERIFIED — GraphQL `pushedAt`, commits]
- Stars: 21; hub installs: 312. [VERIFIED — hub catalogue]
- Not archived, not a fork. [VERIFIED — GraphQL]

## Verdict (unchanged)

Not a source of chord-engine code for us: FuMi-1 is a two-row shigin/koto instrument with fixed
scale layouts, not six assignable chords with a quantised lead row. Its value is the tuning module as
a pattern (cents-based offsets, depth scalar, measured-vs-unmeasured annotation) and the confirmation
that A/B flash objects are the scene's answer to crash-safe persistence.

## Concrete adoption candidates

| Idea | Source | Effort |
|---|---|---|
| Pitch offsets in cents with a final single Hz conversion | `firmware/src/dsp/tuning.h:3`, `tuning.c:16–28` | reference |
| `depth` scalar to dial temperament between equal and just | `firmware/src/dsp/tuning.h:26` | small |
| Annotate measured / derived / unmeasured table entries with evidence strength | `firmware/src/dsp/tuning.c:20–22` | trivial |
| A/B flash object for a persisted buffer, with explicit addresses | commit 2026-10-23 | medium |
