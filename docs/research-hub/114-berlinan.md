# 114 — Berlinan (jiripisa/fm1-berlinan)

Catalogue entry #114. Hub URL used: <https://thefirmwarehub.com/> (data from
<https://thefirmwarehub.com/catalog.json>, `updated: 2026-11-12 21:02 UTC`).
Repo: <https://github.com/jiripisa/fm1-berlinan>. Licence: **GPL-2.0-or-later** (hub `lic` field; repo
`LICENSE` is the GNU GPL v2 text with the "either version 2 of the License, or (at your option) any
later version" clause).

## What it is

A generative Berlin School MIDI sequencer for the FM-1: "a small ensemble of voices that repeat, phase
against each other on loops of unequal length, and earn their mutations over time." The FM-1 makes no
sound — it is a MIDI sequencer that sends each voice out on its own MIDI channel. [VERIFIED —
`README.md`]

It is a **port of a macOS app** ("Berlinan for macOS"), and that is what makes it interesting.

## What is genuinely valuable for Desert Island

### 1. The port-equivalence test harness — the most rigorous test design in the catalogue

This is the standout idea. Berlinan exists twice: as a Swift engine on macOS and as C on the FM-1. The
port is required to be *bit-exact*, and the harness proves it.

`tests/equiv/README.md:3–6`:

> "The port must render what Berlinan's engine renders: the same template, seed and actions at the same
> ticks, in the same windows, give the same `RenderedNote`s and `RenderedCC`s, field for field, in the
> same order. This directory holds the scripts (`*.script`) and what the unchanged Swift engine renders
> for them (`*.ref`), committed so that the tests never need Swift. `tests/host/equiv_test.c` plays each
> script on the C engine, prints the same lines and compares them with the `.ref` line by line."

Four design decisions make this work, and all four are transferable:

- **Golden references are committed, so CI needs no Swift.** "committed so that the tests never need
  Swift" — the reference implementation is only run when regenerating. That removes an entire toolchain
  from CI while keeping the guarantee.
- **The reference is pinned to an exact commit and an exact compiler.** "Berlinan commit
  `0e4a7195...` (v1.2.9), extracted by `tools/reference/fetch.sh` with `git archive` (nothing is written
  into the Berlinan checkout) and compiled unchanged", and "Apple Swift 6.3.3 ... The standard library's
  random algorithms are part of the reference, so `make_refs.sh` refuses any other Swift version."
  That last clause is the crucial insight: **if your reference uses a library RNG, the library version is
  part of the specification.** Refusing a different compiler version is the only way to keep the
  references valid.
- **A human-readable script language for scenarios.** `*.script` files are "UTF-8 text, one statement per
  line", with `#` comments, and a documented table of directives (`template`, `seed`, `arranger`,
  `density`, `ratchet`, `window`, `bars`, plus actions). 30+ scripts × 3 windows × several templates.
  The script format is documented precisely enough that the semantics of each directive are spelled out
  in terms of the reference API — e.g. "`density K` | `density = max(0, min(1, Double(K) / 100))`, K in
  0–100. Without it, none (1.0)."
- **A self-test for the reference tool itself.** "`make_refs.sh` ... fetches, builds, runs `RefTool
  selftest`, then rewrites every `.ref`." You validate the oracle before you trust it.

For Desert Island, the direct application is our **emulator vs. device** and **host vs. emulator**
equivalence: if we commit golden outputs from a known-good build and compare against them, we get the
same regression guarantee without needing the reference to be runnable in CI. And the "pin the compiler
version because the RNG is part of the spec" lesson applies to any of our DSP that uses a random source.

### 2. Soft-float in software, with tests

`app/engine/softfloat/` (`f64_add.c`, `f64_div.c`, `f64_eq.c`, `f64_le.c`, `f64_lt.c`, `f64_mul.c`, ...)
plus `app/engine/f64.c` / `f64.h` — a software double-precision implementation, presumably because the
AC79 has no FPU and the Swift reference uses `Double`. That is the honest way to make a port bit-exact:
reimplement the arithmetic rather than hope float rounding matches.

`tests/host/libc_test.c` tests the libc replacement layer. Worth noting that they test their own
softfloat and libc, not just the app.

### 3. A `.bln` scenario format for panel tests

`tests/scenarios/` has 15 `.bln` files (`boot`, `buttons`, `encoders`, `keys`, `pages`, `persist`,
`play_midi`, `ratchet`, `tempo`, `ext_clock`, ...). A scenario file per panel behaviour, driven through
the host build — the same shape as our `cr_di_emu_check.sh` key scripts, but more systematic.

### 4. A `state_same.h` helper

`tests/host/state_same.h` — a single header for comparing whole-state snapshots. Small, but it is the
kind of thing that makes "did anything change?" assertions cheap across many tests.

### 5. Honest scope statement

`README.md`: "Status: complete for its first version: the engine, the panel and the seven pages, MIDI out
over USB, the clock (INT and EXT), SAVE and the six slots. What it leaves out (harmony modes, melody, the
MIDI echo, Link, capture) is listed in the manual." A precise done/not-done list.

## Licence and compatibility

**GPL-2.0-or-later — compatible with our GPL-3.0 project.** GPL-2.0-or-later explicitly permits use
under GPL-3.0 ("any later version"), so code can be taken into a GPL-3.0 work. This is the clean case;
note that plain GPL-2.0-**only** would *not* be compatible with GPL-3.0, so the `-or-later` matters.

One caveat: the reference implementation is a separate Swift project (Berlinan for macOS) at a different
repository. The `.ref` files are outputs of that program. Outputs of a program are generally not
themselves the program's copyrightable work, but if we were to copy the `.ref` corpus wholesale I would
treat it as derived from the Swift project and check its licence separately. [UNVERIFIED — I did not
read the macOS Berlinan repository's licence]

## Maturity and activity

- Last push: **2026-10-27**. [VERIFIED — GraphQL `pushedAt`]
- Stars: 5; hub installs: not in the top sort. [VERIFIED — hub catalogue]
- Not archived, not a fork. [VERIFIED — GraphQL]
- Self-described as complete for a first version. The test infrastructure is far more mature than the
  star count suggests.

## What is NOT worth taking

- **The generative sequencer engine** (`gen.c`, `arrange.c`, `live.c`, `pattern.c`, `harmony.c`). Desert
  Island has no sequencer.
- **The MIDI-out architecture.** Different product.
- **The softfloat implementation** unless we ever need bit-exact float parity with a host reference —
  our DSP is fixed-point/integer by design.

## Concrete adoption candidates, with paths

| Idea | Source | Effort |
|---|---|---|
| Committed golden references so CI needs no reference toolchain | `tests/equiv/README.md:3–6` | medium |
| Pin the reference's exact commit **and compiler version** when its RNG is part of the spec | `tests/equiv/README.md:8–16` | small |
| A documented, human-readable scenario script language with a directive table | `tests/equiv/README.md:20–45` | medium |
| Self-test the reference tool before regenerating references | `tests/equiv/README.md` (`RefTool selftest`) | small |
| One scenario file per panel behaviour | `tests/scenarios/*.bln` | small |
| A whole-state comparison helper header | `tests/host/state_same.h` | trivial |
| Test the libc/softfloat replacement layer itself | `tests/host/libc_test.c` | small |
