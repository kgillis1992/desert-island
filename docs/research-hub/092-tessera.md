# 092 — Tessera (Rastapopolix/tessera)

Catalogue entry #92. Hub URL used: <https://thefirmwarehub.com/> (data from
<https://thefirmwarehub.com/catalog.json>, `updated: 2026-11-12 21:02 UTC`).
Repo: <https://github.com/Rastapopolix/tessera>. Licence: **GPL-3.0** (hub `lic` field; sources carry
`SPDX-License-Identifier: GPL-3.0-only`).

## What it is

"Composing through systems on the FM-1. Thirteen generators, or your own steps, make parts that follow,
answer and share one harmony. Sections..." [VERIFIED — hub `what` field]. A large, actively developed
groovebox (3313 files). [VERIFIED — repo tree]

Its `firmware/src/voice.c` carries the header "Copyright (C) 2026 Leo Kuroshita (@kurogedelic),
Hügelton Instruments" — i.e. it is the Felucca voice allocator, evolved. [VERIFIED —
`firmware/src/voice.c:2`]

## What is genuinely valuable for Desert Island

**This is the most directly useful file in the catalogue for our flash/RAM/CPU budget problem.** Our
build has a hard budget (flash 573 KB, RAM 98 KB, pool 344 KB) and two independent layers that each
need voices. Tessera solved the same problem and wrote down the reasoning.

### 1. A weighted voice budget, not a voice count

The file header states the design (`voice.c:6–16`):

> "Each synth part has its own NVOICE voices (so MONO / LEGATO / UNISON keep using `v[0..]`; POLY uses
> the engine's cap, NPOLY or FM6's 16), but the parts' sounding voices share a weighted budget
> (`voice_budget`: normally 16, resident audio with CPU1 online 18 at 360 MHz, scaled with the clock
> running; FM6 takes one unit, ordinary engines two, serial Prophet three)."

Three ideas in one sentence, all applicable to us:

- **A global budget across parts, not per-part caps.** Desert Island has a chord layer and a lead
  layer. If each gets a fixed cap, one starves while the other idles. A shared budget lets the lead
  row borrow when the chord layer is holding three notes and vice versa.
- **Weighted units, because engines cost different amounts.** FM6 costs 1 unit, ordinary engines 2,
  serial Prophet 3 (`voice.c:8–10`). Our sound bank spans FM6, VA, CZ, Prophet and more — a flat voice
  count would let a player pick a cheap engine and get more polyphony than the CPU can actually
  sustain, or pick an expensive one and drop notes unnecessarily. Weighting by engine is the honest
  model.
- **The budget itself is dynamic.** `voice_budget()` (`voice.c:145–160`) returns
  `selected * vbudget_cpu1 / VBUDGET` when the audio worker is online, and clamps to 16 when it is not:
  "CPU1 retirement removes the extra headroom. New notes then use the original budget; overload
  shedding still handles already-active work." The budget also scales with the CPU clock
  (`vbudget_cpu1 = VBUDGET * 320u / 360u` in the test, set by `main.c clock_boot`).

That last point is a genuinely subtle platform fact: **the FM-1 can run at different CPU clocks, and a
soft reset can leave it at 320 MHz instead of 360 MHz.** A firmware that assumes 360 MHz will
over-commit voices after a soft reset. Tessera scales the budget by the actual clock. If our build does
not account for this, that is a latent note-dropping bug on the second boot.

### 2. A protected bass note in the stealing policy

`voice_victim()` (`voice.c:191–222`) ranks steal candidates into categories and takes the lowest:

```c
if (!v->gate)                          c = 1;   /* released */
else if (mode != V_POLY && i > 0)      c = 2;   /* extra UNISON, or a voice left by a mode / cap change */
else if (!soft && mode == V_POLY && i != low) c = 3;   /* held, not the bass */
else                                   continue; /* never steal the lowest held note */
```

with `lowest_held()` (`voice.c:175–182`) finding the lowest gated note, and ties broken by age
(`v->age < (*pp)->v[best].age`). So the bass note is the last thing to go. For Desert Island, the
analogous protection is the chord layer's root: stealing the root out of a held chord is far more
audible than stealing the fifth. Ranking candidates by *musical role* rather than pure age is the
insight.

### 3. Kill by fade, and count kills per part

`voice_kill()` (`voice.c:225–232`) sets `gate = 0; stage = 4` so the envelope fades over one block
rather than cutting, and increments both a global `voice_kills` and a per-part
`voice_kills_part[NPART]` — "identify the audible victim, not only total load" (`voice.c:220`). A
per-part steal counter is exactly what you need to answer "is the lead layer dropping notes because
the chord layer is hogging the budget?" without a debugger.

### 4. A budget test that asserts the exact numbers

`tests/ram_voice_budget_test.c` (51 lines) is a compact, assertive test of the whole policy:

```c
fresh();assert(voice_budget()==18u);
for(unsigned p=0;p<NPART;p++)for(unsigned n=0;n<2u;n++)trk_note_on(&trk[p],48u+4u*n,100);
trk_note_on(&trk[3],60,100);
assert(voices_busy()==18u && !voice_kills);
trk_note_on(&trk[3],67,100);
assert(voice_kills && voices_busy()<=18u);
for(unsigned p=0;p<NPART;p++)assert(trk[p].v[lowest_held(&trk[p])].note==48u);
```

It asserts: the budget is exactly 18; filling it produces no kills; one more note produces a kill and
stays within budget; **and every part's lowest held note survives** — the protected-bass policy is
tested, not just the counter. Then it retires CPU1 and asserts the budget falls to 16 and the same
holds. That is the shape our `cr_di_layer_test` should have for the voice budget: exact numbers,
policy assertions, and a degraded-mode case.

### 5. A `voice_units()` abstraction

`voices_busy()` (`voice.c:164–173`) sums `n * voice_units(&trk[p])` — so the cost model lives in one
function per part, and changing an engine's weight is a one-line change that every caller respects.

## Licence and compatibility

**GPL-3.0, compatible.** Sources are `GPL-3.0-only`. Note `voice.c` is Felucca-derived
("Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments"), so it is the same lineage
our own `firmware/src/voice.c` comes from — we may already have an older copy of this file. **Check
before copying**: if our tree already has `voice.c` from Felucca, the right move is a targeted diff and
port of the budget logic, not a wholesale replacement (which would lose our DI changes).

## Maturity and activity

- Last push: **2026-11-12** (today). [VERIFIED — GraphQL `pushedAt`]
- Stars: 30; hub installs: not listed in the top-level sort. [VERIFIED — hub catalogue]
- Not archived, not a fork. [VERIFIED — GraphQL]
- Very large and active (3313 files, pushed today).

## What is NOT worth taking

- **The 13 generators / sections / systems composition model.** Desert Island has no sequencer.
- **The 3313-file tree.** Much of it is assets, samples and docs; the firmware value is concentrated in
  `voice.c`, the budget test, and the audio contract header.
- **`audio_voice_contract.h` (1301 lines).** A large contract header for their multi-part architecture;
  our `cr_di_layer_t` is deliberately much smaller. Read it for ideas on documenting invariants, but do
  not adopt the structure.

## Concrete adoption candidates, with paths

| Idea | Source | Effort |
|---|---|---|
| Weighted voice budget shared across layers (units per engine) | `firmware/src/voice.c:6–16, 145–173` | medium |
| Scale the budget by the actual CPU clock (320 vs 360 MHz) | `firmware/src/voice.c:142–155` | small |
| Protect the lowest held note from stealing | `firmware/src/voice.c:175–182, 191–222` | small |
| Per-part steal counters to attribute note drops | `firmware/src/voice.c:220–232` | trivial |
| Fade-out kill over one block, not a hard cut | `firmware/src/voice.c:225–232` | small |
| Budget test asserting exact numbers, policy, and degraded mode | `tests/ram_voice_budget_test.c:1–51` | small |
| `voice_units()` as the single place engine cost is defined | `firmware/src/voice.c:164–173` | small |
