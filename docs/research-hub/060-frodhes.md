# 060 — Frodhes (leonardoMirabal/frodhes)

Catalogue entry #60. Hub URL used: <https://thefirmwarehub.com/> (data from
<https://thefirmwarehub.com/catalog.json>, `updated: 2026-11-12 21:02 UTC`).
Repo: <https://github.com/leonardoMirabal/frodhes>. Licence: **GPL-3.0** (hub `lic` field; sources and
tests carry `SPDX-License-Identifier: GPL-3.0-only`).

## What it is

An electric piano, vibraphone and marimba, physically modelled with no samples, with drive, tremolo or
wah, phaser, chorus, delay and reverb (hall, plate, ...). [VERIFIED — hub `what` field]

The firmware itself is not our instrument. **The test infrastructure is the best in the catalogue** and
is directly applicable to our budget and persistence problems.

## What is genuinely valuable for Desert Island

### 1. A measured CPU budget model that gates releases

This is the single most valuable artefact I found for our flash/RAM/CPU budget work.

- `tools/cpu_costs.json` (52 lines) is one table of the FM-1's **measured** audio-ISR costs in
  microseconds, with a `_doc` field explaining the convention: "Update it after every device CPU run
  (`tools/hil_cpu.py --worst`, 3 runs: the `[min, max]` of the runs; CC 116's whole-ISR counters):
  replace a row's values and its `src`. `[M]` measured on the FM-1, `[E]` estimated (how in `src`)."
  Every row carries its provenance string — e.g. `"[M] hil_cpu --worst --usb 48000 x3 at RH_VOICES 10,
  build/batch1 (FM-1 batch 1, 2026-10-24 22:17-22:22, build sonic-d3df27f ...)"`.
- It defines the three thresholds that matter: `block_us: 5805` (the block period), `target_us: 4500`
  (the release gate), `shed_us: 4800` (where load shedding starts).
- `tools/cpu_budget.py` (169 lines) predicts the whole ISR from that table, and is explicit that it is
  an **upper bound, not an estimate**: "The worst block and the worst tail need not land in the same
  block, so the sum over-predicts (Rhodes 10 + every effect, 48 kHz: 3768 against CC 116's 3516-3640
  whole-ISR maximum...): a gate, not an estimate."
- `tests/py/test_cpu_budget.py` (98 lines) turns it into CI: "fails when a release scenario's
  prediction exceeds the 4500 us target, so a change that adds voices, effects or ISR work shows up in
  CI before any device time."

Three details in that test are worth copying verbatim as *policy*:

- **`test_the_model_covers_every_device_measurement`** asserts the model is never *under* any real
  device measurement (`assert p["whole"] >= max(m["us"])`). A budget model that under-predicts is worse
  than none.
- **`test_the_model_is_monotonic`** asserts more voices cost more, 48 kHz costs more than closed, and
  bending costs more than not. Sanity properties of the model itself, not just its outputs.
- **`KNOWN_OVER` with `test_known_over_is_current`**: known-over-budget scenarios are listed with the
  fix that will remove them, and a test *fails* if an entry becomes stale ("remove it with the fix, so
  it can never hide a later regression"). That is how you keep an allowlist from becoming permanent.

For Desert Island this maps directly: we have `VBUDGET 16` units and a 573 KB flash / 98 KB RAM budget,
but I found no equivalent measured-cost table or CI gate. **Adopting this pattern would let us answer
"does adding this feature blow the budget?" in CI instead of on the device.**

### 2. A flash-image migration test harness

`tests/py/test_store_migration.py` (274 lines) tests a real storage migration end to end, and its
docstring is a specification of the migration:

> "0.9.5 kept its data where the stock firmware keeps its own (the FM-1: presets 0x97000 / 0x98000 and
> the pattern 0x99000 / 0x9A000 in V15's VM...). 0.9.6 keeps the settings and the user presets as one
> record in two copies (FM-1 0xFC000 / 0xFD000, SMK 0xEB000 / 0xEC000) and the pattern at 0xFE000...
> The first boot reads 0.9.5's data once and writes it to the new places (the pattern first, the record
> last: the commit); nothing old is ever written."

And then it enumerates exactly what it covers: "a full 0.9.5 bank (every user slot, in v3, v2 and v1
format) migrates with every field; the settings and the pattern come along; 0.9.5's sectors stay byte
for byte; no 0.9.5 data: nothing written at boot; a corrupt bank; a cut migration (the pattern's save
fails; the record's header never written) migrates again at the next boot... back to 0.9.5 and up
again."

That last case — **downgrade then upgrade again, and only what the old version saved meanwhile comes
over** — is a test almost nobody writes, and it is exactly the scenario a fork with a shared backup
format will hit. The commit ordering ("the pattern first, the record last: the commit") is the same
header-last discipline CORD documents (`191-cord.md`).

### 3. A scriptable host runner that reads back everything

`tests/py/hostrun.py` (227 lines) runs the host build with a text script and reads back "the sound
(L, R), the state dumps ("T dump": every page's cards, the parameters, the LEDs ...), the expects, MIDI
out, the flash writes." Scripts look like:

```python
lines = ["30 btn 1", cc(200, 63, 127)]
for i, n in enumerate(notes):
    lines += [f"{300 + 100 * i} midi 0x90 {n} 100", f"{340 + 100 * i} midi 0x80 {n} 0"]
lines += [cc(700, 63, 0), "800 midi 0xC0 17 0"]
run(os.path.basename(path) + "-make", lines, 4500, flash=path)
```

Timestamped input events, a duration, and a flash image in and out. That is a *deterministic,
replayable* instrument test: you can assert on audio, on screen state, and on what got written to
flash, all from one script. Our `cr_di_emu_check.sh` does something similar with a headless physical
key script; this is the more general version, and the `flash=path` parameter (run against a
pre-populated flash image) is the piece we would need for backup/restore testing.

It also handles a real-world annoyance worth noting: `once()` builds the host binary under a file lock
with an atomic rename, because "a Docker bind mount on macOS gave 'Exec format error', 2026-10-19". We
are on macOS; if our test scripts ever run in parallel or in a container, that is a known failure mode.

### 4. ~290 focused Python tests, each named for one behaviour

The `tests/py/` directory has roughly 290 test files, and the names are a map of what can go wrong:
`test_steal_race.py`, `test_store_migration.py`, `test_cpu_budget.py`, `test_cpu_gate.py`,
`test_delay_send_ramp.py`, `test_mix_levels.py`, `test_vel_layers.py`, `test_persistence.py`,
`test_set_ab.py`, `test_hil_save_glitch.py`, `test_race_fuzz.py`, `test_overflows.py`,
`test_float_check.py`, `test_doc_links.py`, `test_docs_vs_code.py`, `test_manual_claims.py`.

Two of those are worth calling out as *categories* we lack:

- **`test_docs_vs_code.py` and `test_manual_claims.py`** — tests that the documentation matches the
  code and that the manual's claims are true. For a project whose `docs/` is as large as ours, a test
  that fails when the docs drift is genuinely valuable.
- **`test_steal_race.py`** — a test specifically for the voice-stealing race. Our two-layer design with
  independent glide makes stealing interactions more likely, not less.

## Licence and compatibility

**GPL-3.0, compatible.** Sources and tests are `GPL-3.0-only`. Borrowing the CPU-budget model, the
migration test structure, or the host runner is fine with attribution to leonardoMirabal.

One caveat: `tools/cpu_costs.json` contains *measured costs for the FM-1 hardware*, which are facts
about the device, not creative expression — but the table's structure and provenance strings are the
author's work. Take the pattern and re-measure for our own engines rather than importing their numbers,
which are for rhodes/vibes/marimba and would not describe our FM6/VA/CZ/Prophet pool anyway.

## Maturity and activity

- Last push: **2026-11-12** (today). [VERIFIED — GraphQL `pushedAt`]
- Stars: 13; hub installs: not in the top sort. [VERIFIED — hub catalogue]
- Not archived, not a fork. [VERIFIED — GraphQL]
- Very active, with an unusually mature test culture for a hobby firmware.

## What is NOT worth taking

- **The physical-modelling engine** (`rhodes.c`, `bars.h`, the marimba/vibes models). Different
  instrument, and it is the bulk of the DSP.
- **The 290 tests themselves.** They test *their* firmware's behaviours. Take the categories and the
  harness, not the assertions.
- **`tools/cpu_costs.json`'s numbers.** Re-measure for our engines.
- **The SMK-37 dual-target build.** We target the FM-1.

## Concrete adoption candidates, with paths

| Idea | Source | Effort |
|---|---|---|
| Measured-cost table with per-row `[M]`/`[E]` provenance and `src` | `tools/cpu_costs.json:1–52` | medium |
| Upper-bound CPU model that gates CI at a target threshold | `tools/cpu_budget.py:1–60`, `tests/py/test_cpu_budget.py` | medium |
| Assert the model never under-predicts a real measurement | `tests/py/test_cpu_budget.py` (`test_the_model_covers_every_device_measurement`) | small |
| Monotonicity sanity tests on the budget model | `tests/py/test_cpu_budget.py` (`test_the_model_is_monotonic`) | small |
| `KNOWN_OVER` allowlist that fails when an entry goes stale | `tests/py/test_cpu_budget.py` (`test_known_over_is_current`) | small |
| Flash-image migration test incl. downgrade-then-upgrade | `tests/py/test_store_migration.py:1–55` | medium |
| Scriptable host runner with `flash=` image in/out | `tests/py/hostrun.py:1–60` | medium |
| Tests that docs and manual claims match the code | `tests/py/test_docs_vs_code.py`, `test_manual_claims.py` | medium |
| Atomic host-binary build under a file lock (macOS bind-mount fix) | `tests/py/hostrun.py` (`once()`) | small |
