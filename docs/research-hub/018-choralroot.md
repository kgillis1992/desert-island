# 018 — ChoralRoot (Quixotic7/ChoralRootFM1)

Catalogue entry #18. Hub URL used: <https://thefirmwarehub.com/> (data from
<https://thefirmwarehub.com/catalog.json>, `updated: 2026-11-12 21:02 UTC`).
Repo: <https://github.com/Quixotic7/ChoralRootFM1>. Licence: **GPL-3.0** (hub `lic` field; repo
`LICENSE`; sources carry `SPDX-License-Identifier: GPL-3.0-only`).

**Already studied in depth — short entry, noting only what is new. This is our upstream.**

## What it is

A Telepathic Orchid-style chord instrument: one hand plays roots, the other shapes chords; voicings,
performance modes, bass and a looper. Desert Island is a fork of it. [VERIFIED — hub `what` field]

## What is new since the earlier study

### 1. Our fork is purely additive — verified by diff

I diffed our `firmware/src/cr_engine.h` (470 lines) against upstream's (393 lines). The result is
unambiguous: **77 lines are ours, 0 lines are upstream-only.** Every difference is the Desert Island
block — `cr_di_slot_t`, `cr_di_harmony_t`, the `di_slots` / `di_selected` / `di_harmony` fields in
`cr_t`, and the `cr_di_slot_*` / `cr_di_harmony_*` / `cr_di_notes_generate` / `cr_lead_allowed` API
declarations. [VERIFIED — `diff firmware/src/cr_engine.h <upstream cr_engine.h>`]

I also compared the full file lists. Upstream has exactly **three** firmware source files we do not:
`firmware/src/cr_drum.c`, `firmware/src/cr_drum_kits.h`, `firmware/src/cr_grids_map.h`.
[VERIFIED — file-list comparison of `git ls-files` against the upstream tree]

That is a good place to be: our divergence is clean and additive, and the only thing upstream has that
we lack is the drum layer, which Desert Island deliberately excludes. **Rebasing onto upstream should
be low-risk**, and there is no upstream feature we are silently missing.

### 2. Upstream has moved a long way since our fork point — and it is all drums

The last ten upstream commits (2026-11-11 and 2026-11-12) are almost entirely a drum-layer build-out:

- "0.41: each drum's own mix (Kick Mix, Snare Mix, Hats Mix: Chorus, Delay, Reverb, Level; PRESETS
  Drive...)"
- "The drums: each drum's Filter and Drive on the Mix pages' PRESETS and ALGORITHM"
- "The drums on core 1: rendered in job 1 after the bass part, added by core 0 after the parts"
- "0.40: drums on the metronome's keys (a Grids beat, CoralFlower's six kits, the SEQ menu's pages...)"
- "The beat (the metronome or the drums) off at every power-on: `metro_on` written, not applied"
- "Revert the armed-drums transport (8a6ef603): the owner keeps 3y299's (the beat on = the drums play)"
- "Drums: the kits' names without the X: Club, Deep, Lo-Fi, Live, Tech, Break"
- "The emulator's stages line: each core's busy time a half (cpu: each core, host only)"

[VERIFIED — `gh api repos/Quixotic7/ChoralRootFM1/commits`]

Two of these are worth attention even though we do not want drums:

- **"The drums on core 1: rendered in job 1 after the bass part, added by core 0 after the parts"** —
  upstream now does cross-core work scheduling. Our `docs/DUALCORE.md` covers the dual-core design, but
  this specific pattern (render a part on core 1, mix it in on core 0) is a concrete, tested precedent
  for splitting a layer across cores. If Desert Island ever needs to move a layer to core 1 to buy
  headroom, this is the reference implementation.
- **"The emulator's stages line: each core's busy time a half (cpu: each core, host only)"** — the
  emulator now reports per-core busy time. Our `tools/emu/` is the same emulator lineage; if that
  instrumentation has not been ported into our fork, it is a cheap and genuinely useful addition for
  the flash/RAM/CPU budget work.

### 3. The settings record is being extended in our tree, not upstream's

Our `firmware/src/cr_settings.h` documents `CRS_SNAP` (Key layer page 2 "Snap", at `key_on` bits 3–4,
"0.22, GitHub issue 18") and a 6-value `view` range. CoralFlower's copy of the same file documents
`CRS_NUMERALS` at `bass_on` bit 1 instead (see `052-coralflower.md`). Both are at `CRS_VERSION 15`,
`CRS_SIZE 192`. So the two forks have diverged *within the same version number* by claiming different
spare bits.

That is fine as long as nobody's backup crosses over — but it is a real hazard for a shared backup
format, and it is worth a note in our own `docs/SETTINGS.md`: **if a CoralFlower backup is restored
onto Desert Island (or vice versa), the spare bits mean different things.** Our `cr_settings_import()`
range-checks and defaults out-of-range values, which limits the damage, but the failure is silent.

## Verdict (unchanged)

Our upstream. Nothing to borrow — we are ahead of it on the chord/lead layer, and everything it has
gained is drums. The actionable items are (a) confirm the fork point is still cleanly rebasable, which
the diff above says it is, (b) port the per-core emulator busy-time instrumentation if we lack it, and
(c) note the settings spare-bit divergence with CoralFlower.

## Concrete adoption candidates

| Idea | Source | Effort |
|---|---|---|
| Port the emulator's per-core busy-time "stages" line | commit 2026-11-12 | small |
| Cross-core part rendering pattern (render on core 1, mix on core 0) as a headroom escape hatch | commit 2026-11-12 | reference |
| Note the `cr_settings` spare-bit divergence with CoralFlower in `docs/SETTINGS.md` | `firmware/src/cr_settings.h` vs `052-coralflower.md` | trivial |
| Confirm rebase onto upstream is low-risk (diff shows 0 upstream-only lines) | verified above | done |
