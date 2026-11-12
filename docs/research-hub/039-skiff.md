# 039 — Skiff (illuminus5/skiff)

Catalogue entry #39. Hub URL used: <https://thefirmwarehub.com/> (data from
<https://thefirmwarehub.com/catalog.json>, `updated: 2026-11-12 21:02 UTC`).
Repo: <https://github.com/illuminus5/skiff>. Licence: **GPL-3.0** (hub `lic` field; sources carry
`SPDX-License-Identifier: GPL-3.0-only`).

## What it is

Six tracks of synths and drums with a groovebox workflow: fourteen engines, a 64-step sequencer with
chords, ratchets, trig conditions and locks. [VERIFIED — hub `what` field]

Its `firmware/src/voice.c` carries "Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton
Instruments" — the Felucca voice allocator, same lineage as ours. [VERIFIED — `voice.c:2`]

## What is genuinely valuable for Desert Island

### 1. Fuzz harnesses for store import — the gap in our test suite

This is the standout. `tests/fuzz_proj.c` (55 lines) fuzzes the project-store import path, and its
header states exactly what it covers:

> "Fuzz harness: mutated / random project stores (with and without a valid hash, FUN1..FUN8 magics, any
> length) through `proj_import` -> `project_restore_runtime` -> render... `run_tests.sh` runs it briefly
> under ASan / UBSan with a fixed seed."

The implementation is compact and thorough (`fuzz_proj.c:16–45`):

- **Two input classes**: fully random bytes, and a *valid* store that is then mutated. The second is the
  important one — pure random bytes mostly fail the magic check and never reach the parser.
- **Magic fuzzing**: `uint32_t m = 0x46554E30u + 1u + rnd() % 8u;` writes "FUN1".."FUN8" — i.e. it
  tests every plausible *wrong* magic, not just garbage.
- **Length fuzzing**: `n = rnd() % 8u == 0 ? rnd() % (PROJ_STORE_SIZE + 64u) : ...` — lengths shorter
  and longer than the real record, plus the legacy sizes.
- **A valid checksum with attacker-controlled content**: "if (rnd() % 2u) { /* a valid checksum:
  attacker-controlled flash */ ... }". This is the case people forget: a record whose CRC is correct
  but whose *contents* are hostile. A checksum only proves the bytes arrived intact, not that they are
  sane — so the parser must range-check every field regardless.
- **It renders after import**: `proj_import -> project_restore_runtime -> render`. Import is not
  considered tested until the restored state has been rendered, which catches state that parses but
  crashes the audio path.

`tests/fuzz_ed.c` (53 lines) does the same for the editor path.

Desert Island has a backup/restore requirement and a `cr_settings_import()` that range-checks fields.
What we do not have is a fuzzer proving that. Given that a restore path is the one place where
arbitrary bytes from outside reach our parser, this is the highest-value test addition available to us.

### 2. A voice budget that changes with core count, defined in one macro

`firmware/src/core.h:40–42`:

```c
#define VOICE_BUDGET (C1_ON() ? VOICES_2CORE : VOICES_1CORE)
#define VOICE_BUDGET VOICES_1CORE
```

The budget is 8 with one core and 16 with the second core running. Compare our `core.h:15`
(`#define VBUDGET 16`, fixed) and Tessera's runtime-scaled version (`092-tessera.md`). Three projects,
three approaches: ours is fixed, Skiff's is compile-time by core count, Tessera's is runtime by core
*and* clock. Tessera's is the most correct; Skiff's shows the minimum viable version.

### 3. "Quietest released voice" as the steal criterion

Skiff's `voice_victim()` (`voice.c:163`) is the same Felucca allocator as ours but with a different
first criterion: "the ((2.5) quietest) released voice" rather than the oldest. Stealing the quietest
released voice is less audible than stealing the oldest — a note that has decayed to near-silence is
the right one to take. Worth considering as an alternative to age ordering in our own allocator.

### 4. 67 host tests, one per behaviour

`tests/` has 67 C test files including `chord_test.c`, `backup_test.c`, `bank_test.c`, `dualcore_test.c`,
`drift_test.c`, `duck_test.c`, `follow_test.c`, `freetake_test.c`, and three fuzzers
(`fuzz_ed.c`, `fuzz_proj.c`, `fuzz_smp.c`). The naming convention — one file per subsystem, `_test.c`
suffix — is the same as ours (`cr_di_layer_test`), which is reassuring.

## Licence and compatibility

**GPL-3.0, compatible.** Sources and tests are `GPL-3.0-only`. `voice.c` is Felucca-derived, so as with
Tessera: **diff against our copy rather than replacing it**, or we lose our DI changes.

## Maturity and activity

- Last push: **2026-11-12** (today). [VERIFIED — GraphQL `pushedAt`]
- Stars: 155; hub installs: not in the top sort. [VERIFIED — hub catalogue]
- Not archived, not a fork. [VERIFIED — GraphQL]
- Popular (155 stars) and actively developed.

## What is NOT worth taking

- **The groovebox / sequencer / fourteen engines.** Out of scope.
- **The drum voice paths** (`drum_voice.c`, `drumx_voice.c`). No drums in Desert Island.
- **The project-store format itself** (`proj_import`, `PROJ_SKF3`/`SKF4`). Take the *fuzz harness
  structure*, not their format.

## Concrete adoption candidates, with paths

| Idea | Source | Effort |
|---|---|---|
| Fuzz the store-import path with mutated valid records | `tests/fuzz_proj.c:1–55` | medium |
| Fuzz with a valid checksum over hostile contents | `tests/fuzz_proj.c:43–45` | small |
| Fuzz wrong magics and out-of-range lengths | `tests/fuzz_proj.c:22–24, 46–48` | small |
| Render after import, not just parse | `tests/fuzz_proj.c` (`proj_import -> project_restore_runtime -> render`) | small |
| Run the fuzzers briefly under ASan/UBSan with a fixed seed in CI | `tests/fuzz_proj.c:4–5` | small |
| "Quietest released voice" as the steal criterion | `firmware/src/voice.c:163` | small |
| Budget as a function of core count in one macro | `firmware/src/core.h:40–42` | trivial |
