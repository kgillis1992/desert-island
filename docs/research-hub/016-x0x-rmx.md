# 016 — X0X-RMX (Mr-Roboto/fm1-x0x-rmx)

Catalogue entry #16. Hub URL used: <https://thefirmwarehub.com/> (data from
<https://thefirmwarehub.com/catalog.json>, `updated: 2026-11-12 21:02 UTC`).
Repo: <https://github.com/Mr-Roboto/fm1-x0x-rmx>. Licence: **GPL-3.0** (hub `lic` field; sources carry
`SPDX-License-Identifier: GPL-3.0-only`, e.g. `firmware/src/dsp/fxbus.h:1`).

## What it is

X0X remixed after The Orb: banks and patterns reordered live per voice, Grids MAP and EUCLID drum
generation, an extended TB-3PO with 22 scales. [VERIFIED — hub `what` field]

The reason to read it is `firmware/src/dsp/fxbus.{h,c}` — a complete, documented **send-FX bus with a
master stage**, which is exactly the "independent chord and lead layers each with their own FX sends"
problem Desert Island has.

## What is genuinely valuable for Desert Island

### 1. `fxbus.h` — a send-FX bus with the signal chain written down

78 lines of header, 491 of implementation, and the header states the whole chain in one line
(`fxbus.h:5`):

```
out = volume * glue( dist( dry + reverb(rev) + delay(dly) ) )
```

That is the architecture: two **parallel sends** (reverb and delay) summed with the dry signal, then a
master distortion, then a one-knob glue compressor, then volume. For Desert Island, whose two layers
each have a delay send and a reverb send, this is the reference for how to structure the sum.

Four details worth taking:

- **Every effect has its own send level, and the send is pre-FX.** `FX_RV_LEVEL` and `FX_DL_LEVEL` are
  separate parameters (`fxbus.h:33–34`), and both effects have an `HPF on the send` (`fxbus.h:9, 13`).
  A high-pass on the send is the standard trick to stop low end muddying a reverb, and it is one biquad.
- **Idle effects cost nothing.** `fxbus.h:20–22`: "Both effects go idle (no per-sample work) once their
  input and their lines are silent." The implementation is careful about it (`fxbus.c:285–300`): when
  the input block is all zeros it still advances the write pointer ("time moves on") but skips the
  reads, and it detects the slew stalling so "an idle line costs nothing". For a build with a tight CPU
  budget and two layers with independent sends, an idle-send fast path is free headroom.
- **Delay time changes slew instead of clicking.** `fxbus.h:12–13`: "a note division of the tempo,
  slewed so time changes warp instead of clicking". That is the correct behaviour for a tempo-synced
  delay and it is a small amount of code.
- **A tape mode that saturates rather than clipping.** `fxbus.h:14–18`: "TYPE = TAPE ... reads the same
  line with wow and flutter, saturates inside the loop, darkens the loop further and lets feedback run
  slightly past unity into self-oscillation that the saturation holds; WEAR scales all of it." Letting
  feedback exceed unity *because* the loop saturates is a genuinely good design: it gives musical
  self-oscillation without the runaway.

### 2. Honest provenance for a ported DSP

`fxbus.h:2–3`: "A port of 9W9's (GPL-3.0) send reverb, tempo-synced delay and master stage", and
`fxbus.c:2–3`: "a port of 9W9's `er99_verb_tick`, `er99_dly_tick`, master distortion and
`master_glue` (GPL-3.0). See `fxbus.h`."

Naming the exact upstream functions that were ported is the single most useful provenance statement a
DSP port can make. It lets a reader diff against the original. Compare the vaguer "after the classic
American polys" style of description used elsewhere in the catalogue.

The header also documents *deliberate divergences*: "TYPE = DIGI is 9W9's delay exactly. TYPE = TAPE
(an X0X addition, for the 303)". Marking which parts are the original and which are yours is the
discipline that makes a port reviewable.

### 3. Bit-depth choices documented with their justification

`fxbus.h:19–21`: "The delay line is int16 (9W9 writes it at 12 bits, so nothing is lost; values past
±16 full scale saturate) and is passed in by the caller (`.pool`). The reverb lines are int16 combs
(also 12-bit in 9W9) and float allpasses, inside the struct."

Two things here: the buffer is **passed in by the caller** rather than statically allocated (so the
caller controls where the RAM comes from — relevant to our pool budget), and the int16-vs-12-bit
reasoning is stated so nobody "optimises" it later.

### 4. The reverb's comb lengths are named constants

`fxbus.h:26–28`: `FX_RV_COMB_TOTAL (1116 + 1188 + 1277 + 1356)`, `FX_RV_AP_TOTAL (556 + 441)`,
`FX_RV_APR_TOTAL (579 + 457)`. Four combs plus two allpasses per side, with the totals as compile-time
constants so the RAM cost is visible in the header. That is how you make a reverb's memory footprint
auditable at a glance.

## Licence and compatibility

**GPL-3.0, compatible.** Sources are `GPL-3.0-only`. The ported upstream (9W9) is also GPL-3.0, so the
provenance chain is clean. Borrowing is fine with attribution to both Mr-Roboto and 9W9.

## Maturity and activity

- Last push: **2026-11-09**. [VERIFIED — GraphQL `pushedAt`]
- Stars: 3; hub installs: not in the top sort. [VERIFIED — hub catalogue]
- Not archived, not a fork. [VERIFIED — GraphQL]
- Has `docs/REMIX_DESIGN.md`, so the design is documented.

## What is NOT worth taking

- **The drum machines** (`drum909_dsp.h`, `drum808`, the Grids/EUCLID generators). Desert Island has no
  drums.
- **The TB-3PO acid line and its 22 scales.** Different feature.
- **The pattern/bank reordering.** Sequencer territory.

## Concrete adoption candidates, with paths

| Idea | Source | Effort |
|---|---|---|
| Parallel reverb+delay sends summed with dry, then master dist → glue → volume | `firmware/src/dsp/fxbus.h:5` | reference |
| Separate send level per effect, with an HPF on each send | `firmware/src/dsp/fxbus.h:9, 13, 33–34` | small |
| Idle-effect fast path: advance the pointer, skip the reads | `firmware/src/dsp/fxbus.c:285–300` | small |
| Slew delay-time changes instead of jumping | `firmware/src/dsp/fxbus.h:12–13` | small |
| Tape mode: feedback past unity, held by in-loop saturation | `firmware/src/dsp/fxbus.h:14–18` | medium |
| Caller-supplied FX buffers (`.pool`) instead of static allocation | `firmware/src/dsp/fxbus.h:19–20` | small |
| Name the exact upstream functions a DSP port came from | `firmware/src/dsp/fxbus.c:2–3` | trivial |
| Comb/allpass lengths as named compile-time totals | `firmware/src/dsp/fxbus.h:26–28` | trivial |
