# 052 — CoralFlower (FicusFicusov/CoralFlower)

Catalogue entry #52. Hub URL used: <https://thefirmwarehub.com/> (data from
<https://thefirmwarehub.com/catalog.json>, `updated: 2026-11-12 21:02 UTC`).
Repo: <https://github.com/FicusFicusov/CoralFlower>. Licence: **GPL-3.0** (hub `lic` field; sources carry
`SPDX-License-Identifier: GPL-3.0-only`).

**Already studied in depth — short entry, noting only what is new.**

## What it is

Chords after the Orchid, with controls made for the FM-1: one key plays a chord with a bass note, plus
27 scales, an arpeggiator, a sequencer with drums, and a looper. [VERIFIED — hub `what` field;
`README.md`]

## Lineage note (important for reading the rest)

CoralFlower is a ChoralRoot descendant. Its `firmware/src/cr_settings.h` carries the header
"Copyright (C) 2026 ChoralRoot FM-1 contributors (a fork of Felucca)" — i.e. it is ChoralRoot's file,
inherited. [VERIFIED — `firmware/src/cr_settings.h:2`]

I diffed CoralFlower's `cr_settings.h` against the copy in **our own tree** at
`firmware/src/cr_settings.h`. They share the same magic (`CRS_MAGIC 0x31535243u` "CRS1"), the same
`CRS_VERSION 15u` and the same `CRS_SIZE 192u`, and diverge in the per-field comments: our copy
documents a later `view` range (0..5, with "5 Geek Out 2 since 0.22") and a `CRS_SNAP` field at
`key_on` bits 3–4, while CoralFlower's documents `CRS_NUMERALS` at `bass_on` bit 1 and a clock enum.
[VERIFIED — local `firmware/src/cr_settings.h` vs
`/tmp/hub/src/FicusFicusov__CoralFlower/firmware/src/cr_settings.h`, first 60 lines]

So the two projects have been spending the same byte budget in *different places*. That is the single
most useful thing in this entry: it is a live demonstration of the append-only-record discipline under
pressure, and a warning about what happens when two forks both need "just one more bit".

## What is new since the earlier study

### 1. The settings record is at its limit — and the comments say so

`cr_settings.h` is explicit that the design has run out of room and had to start packing bits into
existing bytes:

- "No reserve was left: the lock rides in the view's byte (an older firmware reads a locked record's
  view as out of range: Chord)" (`cr_settings.h:27–30`).
- "Still no reserve: it rides in the view's byte as the lock does, set = On, so a fresh, erased or
  zeroed record reads Off" (`cr_settings.h:35–37`).
- "Still no reserve and `loop_rec` is full: the two ride in Key Mode's own byte, 0 = the defaults"
  (`cr_settings.h:41–43`).

And crucially, each of those comments also records **what an older firmware does when it reads the new
bit** — usually "reads it as out of range and takes its default", which silently resets an unrelated
setting. That forward/backward-compatibility analysis, written next to the field, is the practice worth
copying. Our own copy of this file already inherits the habit; the CoralFlower version shows it under
more pressure.

The v15 escape hatch is the real lesson: "since v15 what needs room goes into the session record,
which has its own size and reserve" (`cr_settings.h:17–18`). When a fixed-size record fills up, add a
*second* record with its own version and reserve rather than stealing bits.

### 1b. The record is not distinguishable from ours at all

This is worse than a spare-bit collision. Both trees use the same magic (`CRS_MAGIC 0x31535243u`
"CRS1"), the same `CRS_VERSION 15u`, the same `CRS_SIZE 192u`, and the same integrity field —
`uint32_t check; /* FNV-1a over bytes [12, size) */` at the same offset in the 12-byte header (our
`cr_settings.h:199–202` vs CoralFlower `cr_settings.h:113–116`). [VERIFIED — both files]

So a CoralFlower settings record passes our magic check *and* our checksum, and is then interpreted
under our field semantics. Our range checks catch values that happen to be out of range; they do not
catch a bit that is legal in both records but means "Snap on" to us and "Numerals on" to them. That is
a silent settings-corruption path between two forks that share a backup format.

This is exactly what Dinghy warns about (`022-dinghy.md`): "give your fork its own STORE_MAGIC". We
have not. **Recommendation: give Desert Island its own settings magic** and treat a `CRS1` record as a
foreign record to be rejected or explicitly migrated, not parsed. Small change, clear safety win, and
the single most actionable item in this survey.

### 2. `cr_theory`-style separation is now the scene norm

CoralFlower carries `cf_theory.c` / `cf_theory.h` — the same pure theory module CORD uses (see
`191-cord.md`). Since CORD is a CoralFlower fork, that module originated here. If we adopt any of it,
CoralFlower is the upstream to credit.

### 3. Recent activity

- Last push: **2026-11-12** (today); version 0.7.1. [VERIFIED — GraphQL `pushedAt`, commits]
- Recent commits: "Support both known FM-1 flash chips" (2026-11-10), "Fix rhythm copy undo and refresh
  held SEL clear cue", "Offer CoralFlower 0.7 in the installer".
- Stars: 25; hub installs: 1469. [VERIFIED — hub catalogue]
- Not archived, not a fork. [VERIFIED — GraphQL]

The flash-chip commit is the second independent sighting of the two-flash-part issue (FoMni had the
same in `017-fomni.md`). That is now a confirmed platform concern, not a one-off: **our settings and
backup code must handle both known FM-1 flash chips.**

## Verdict (unchanged)

Not a source of chord-engine code for us — we already sit on this lineage and our `cr_di_*` layer is
the newer work. Its value is (a) `cf_theory.c` as the upstream of the theory module, (b) the
settings-record-at-its-limit case study, and (c) confirming the two-flash-chip requirement.

## Concrete adoption candidates

| Idea | Source | Effort |
|---|---|---|
| Record, next to each packed bit, what an older firmware reads it as | `firmware/src/cr_settings.h:27–43` | trivial |
| When a fixed record fills up, add a second record with its own reserve | `firmware/src/cr_settings.h:17–18` | reference |
| Handle both known FM-1 flash chips in settings/backup | commit 2026-11-10 (also FoMni 2026-11-05) | medium |
| Credit CoralFlower as the upstream of `cf_theory.c` if we adopt it | `firmware/src/cf_theory.h` | trivial |
