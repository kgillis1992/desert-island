# 103 — Matryoshka (glvno/matryoshka)

Catalogue entry #103. Hub URL used: <https://thefirmwarehub.com/> (data from
<https://thefirmwarehub.com/catalog.json>, `updated: 2026-11-12 21:02 UTC`).
Repo: <https://github.com/glvno/matryoshka>. Licence: **GPL-3.0** (hub `lic` field; sources carry
`SPDX-License-Identifier: GPL-3.0-only`).

## What it is

A modular synth for the FM-1: 30 factory patches built from nested modules, from classic polysynths to
drum machines, each played with four... [VERIFIED — hub `what` field]

## What is genuinely valuable for Desert Island

### 1. `firmware/src/presetmig.c` — migrating user presets when the engine's structure changes

126 lines, and it solves a problem we will hit: **what happens to a user's saved sound when the engine
gains or loses a parameter?**

The header is a precise specification (`presetmig.c:2–14`):

> "User presets move when a factory engine's structure changes (#627, docs/ledger/patches-and-presets.md
> D-865): at the first boot after an update (main.c, with `bank_upgrade`), each preset in the store
> (`presetstore.c`) whose structure is an earlier one of a factory engine is rewritten for today's
> structure under the same name. `presets.h` `PMIG_LIST` says which structures move and how
> (`web/src/preset-migrations.json`, as the editor does it: `web/src/preset-migrate.ts`): for each of
> today's rows an earlier row kept as it is, a table that reads one or two earlier rows as whole numbers
> (Selector positions), a line (an earlier row times a factor plus an offset, in Q16, picked by an
> earlier row read as a whole number), or the engine's Init value (`FPRESET_LIST`: a new row, or one a
> shorter preset lacks)."

Four migration kinds, each a small declarative case:

1. **Keep** an earlier row as-is.
2. **Table lookup** — read one or two earlier rows as whole numbers (selector positions).
3. **Linear** — `earlier * factor + offset`, in Q16, where the factor/offset are themselves picked by
   an earlier row read as a whole number.
4. **Init value** — for a new row, or one a shorter preset lacks.

That is a genuinely elegant way to express parameter migrations as *data* rather than code: a
`PMIG_LIST` table plus four operations covers most engine changes, and the same table is mirrored in
the web editor (`preset-migrations.json` / `preset-migrate.ts`) so the editor and the firmware migrate
identically. **Keeping the migration table in one place, consumed by both firmware and editor, is the
key idea** — otherwise the editor and device disagree about what an old preset means.

Two more details worth taking:

- **Power-cut safety, stated explicitly**: "the new record is written first (`ps_put` replaces one of
  today's structure and that name: an earlier, cut run's), then the earlier one is deleted. A cut in
  between leaves both; the settings record is written only after this pass, so the next boot runs it
  again and ends with the moved one only." That is a *resumable*, idempotent migration: write-new,
  then delete-old, and only mark the migration done once it has completed. If power is cut, the pass
  simply runs again.
- **Deterministic conflict resolution**: "Structures are taken oldest first (the table's order), so of
  two presets that land on one name, the newer structure's wins." And the escape hatches: "A preset
  whose name a factory preset of today's structure has, or with more values than the earlier structure
  has rows, stays as it is."

For Desert Island's "small sound bank with documented provenance", this is the missing piece: when we
add or remove a parameter from a sound, existing user sounds need a defined migration, and it must be
power-cut safe and idempotent. `presetmig.c` is a complete worked example at 126 lines.

### 2. A host test for the migration

`tools/preset_test.sh` is named in the header as the host test. Same pattern as our `cr_di_*` tests:
pure-ish logic, host test, no hardware.

### 3. `presetstore.c` (489 lines) — the store the migration operates on

Worth reading alongside `presetmig.c` to see how `ps_put` / `ps_name_eq` / `PS_NAME` are defined, since
the migration's correctness depends on the store's replace-by-structure-and-name semantics.

### 4. `device_identity.h` and `ovl_guard.h`

Two small headers worth a glance: a device identity header (relevant to the firmware-identity
collision theme running through this survey) and an overlay guard (`ovl_guard.h`, alongside
`lcd_ovl.h`), which suggests they do LCD overlay work with a guard against conflicting draws.

## Licence and compatibility

**GPL-3.0, compatible.** Sources are `GPL-3.0-only`. Borrowing the migration-table design is fine with
attribution to glvno.

## Maturity and activity

- Last push: **2026-11-11**. [VERIFIED — GraphQL `pushedAt`]
- Stars: 9; hub installs: not in the top sort. [VERIFIED — hub catalogue]
- Not archived, not a fork. [VERIFIED — GraphQL]
- Active, and unusually well-documented for its size (a `docs/ledger/` with numbered decisions).

## What is NOT worth taking

- **The modular synthesis engine** (`modular.c`, `engine.c`, `wt_tables.h`). Different instrument.
- **The 30 nested-module patches.** Not our sound model.
- **The web editor / TypeScript mirror.** We have our own editor; but see the *idea* above about
  sharing the migration table.

## Concrete adoption candidates, with paths

| Idea | Source | Effort |
|---|---|---|
| Declarative preset migration table with 4 operations (keep / table / linear / init) | `firmware/src/presetmig.c:2–14` | medium |
| One migration table consumed by both firmware and editor | `firmware/src/presetmig.c`, `web/src/preset-migrations.json` | medium |
| Write-new-then-delete-old, mark done last: resumable + idempotent | `firmware/src/presetmig.c:9–13` | small |
| Deterministic conflict rule (oldest structure first; newer wins) | `firmware/src/presetmig.c:13–14` | trivial |
| Leave presets alone when a factory preset owns the name, or they are longer than the old structure | `firmware/src/presetmig.c:14` | trivial |
| Host test for the migration pass | `tools/preset_test.sh` | small |
