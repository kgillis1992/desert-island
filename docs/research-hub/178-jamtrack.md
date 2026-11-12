# 178 — JAMTRACK (Philip-Bos/jamtrack-fm1)

Catalogue entry #178. Hub URL used: <https://thefirmwarehub.com/> (data from
<https://thefirmwarehub.com/catalog.json>, `updated: 2026-11-12 21:02 UTC`).
Repo: <https://github.com/Philip-Bos/jamtrack-fm1>. Licence: **MIT** (hub `lic` field; sources carry
`SPDX-License-Identifier: MIT`, e.g. `app/dsp/theory.h:1`).

## What it is

A backing band for the FM-1: drums, bass, chords and a synth line that follow a chord progression in any
key and time signature, in time with a loop pedal. [VERIFIED — `README.md`]

## What is genuinely valuable for Desert Island

### 1. `app/dsp/theory.h` — a fourth voicing engine, and it measures motion differently

The catalogue now has four independent chord-voicing implementations, and they disagree in instructive
ways. JAMTRACK's is 492 lines, MIT-licensed, and its header states the design in one line: "Scales,
Nashville numbers into chords, chord qualities, **voicings that move as little as they can from one
chord to the next**, and progressions in text." (`theory.h:2–3`)

**The key difference: how "moves as little as it can" is measured.**

`vdist()` (`theory.h:244–259`) computes the distance between two voicings as, for each note of the first,
the distance to the *nearest* note of the second, summed:

```c
for (i = 0; i < na; i++) {
    int k, best = 99;
    for (k = 0; k < nb; k++) {
        int e = a[i] - b[k];
        e = e < 0 ? -e : e;
        if (e < best) best = e;
    }
    d += best;
}
```

Compare the other three:

| Implementation | Motion metric |
|---|---|
| fm1-chord `harmony.c:275–317` (`hs_lead`) | sum of \|distance\| between **sorted** notes pairwise, plus a +6 penalty if the bass moves more than a fifth |
| CoralFlower/CORD `cf_theory.c:645` (`cf_auto_inversion`) | "least total motion" over inversions |
| JAMTRACK `theory.h:244` (`vdist`) | for each note, distance to the **nearest** note of the other chord, summed |
| CORD `cf_theory.c:583` (`cf_match`) | DP monotone alignment allowing one-to-many |

JAMTRACK's nearest-note metric is the most forgiving: it rewards "this note stayed put or moved a
semitone" without requiring the two chords to have the same note count or a monotone pairing. For a
chord instrument where the chord *quality* changes (triad to seventh to ninth), that is arguably the
right metric, because sorted-pairwise distance is dominated by the count mismatch.

**Worth testing both metrics on our six chord keys.** If a chord change from a triad to a 9th sounds
lumpy with sorted-pairwise cost, nearest-note cost is the fix.

### 2. Three named voicing styles with stated intent

`theory.h:217–219` defines an enum with a comment that is a design brief:

> "CLOSE: keys, four notes at most inside an octave and a bit, the inversion nearest the last chord's.
> SPREAD: a guitar's shape: the root low, the fifth, then the rest above the octave, five or six strings.
> OPEN: a pad's: root, fifth, tenth, the colours on top."

Each style is a distinct, musically-motivated algorithm rather than a parameter on one algorithm:

- **CLOSE** (`theory.h:337–339`): "every inversion of the chord's tones at every octave near the centre;
  the one nearest the last voicing".
- **SPREAD** (`theory.h:280–300`): searches the root in a fixed register — "the root between E2 and D#3,
  nearest the last one's" — then puts the fifth above it and the rest above the octave.
- **OPEN**: root, fifth, tenth, colours on top.

For Desert Island, the chord layer currently plays a chord and the lead layer plays a scale. A
**per-layer voicing style** (chord layer CLOSE, lead layer OPEN, say) would be a natural extension of the
independent-layers design, and this is a ready-made three-way taxonomy.

### 3. Dropping tones to fit a voice budget, in priority order

`voice_tones()` (`theory.h:262–275`) is four lines and solves a real problem:

```c
/* the chord's tones to voice, at most `max`: with more, the fifth goes, then the root (the bass has it) */
static int voice_tones(const chord_t *c, int max, int *t)
{
    int n = 0, k, drop5 = c->n > max, droproot = c->n - (drop5 ? 1 : 0) > max;
    ...
        if (drop5 && iv == 7 && c->n > 3) continue;
        if (droproot && iv == 0) continue;
```

**The priority is explicit and musically correct**: drop the fifth first, then the root (because the bass
has it), never the third or the colour tones. That is exactly the decision Desert Island's chord layer
needs to make when the voice budget is tight — and it is the same reasoning Tuna states as "the fifth
left out where the colour needs room" (`059-tuna.md`). Two projects, same rule, independently.

### 4. A compact quality table with labels

`QUAL[JQ_N]` (`theory.h:22–40`) pairs each quality with its written label and its intervals:
`{"m7b5", 4, {0, 3, 6, 10}}`, `{"add9", 4, {0, 4, 7, 14}}`, `{"7sus4", 4, {0, 5, 7, 10}}`. The label
lives *with* the intervals, so naming and voicing can never drift apart. Note `add9` uses 14, not 2 —
same register-preservation insight as Tuna's "ninths and above may exceed 12".

### 5. Nashville numbers as the progression notation

The header says "Nashville numbers into chords" and "progressions in text". Storing progressions as
Nashville numerals (`1`, `4`, `5`, `6m`, `2m7`) rather than absolute chords is what lets one progression
table serve every key — the same idea as Tuna's diatonic-vs-fixed step marking, in a more compact form.

## Licence and compatibility

**MIT — fully compatible, and the easiest case.** MIT code can be included in a GPL-3.0 work; keep the
MIT notice and copyright. Nothing to negotiate.

Note the repo also has a companion app and a browser emulator; check the licence of any non-`app/`
subtree before copying from it, but `app/dsp/theory.h` is explicitly `SPDX-License-Identifier: MIT`.

## Maturity and activity

- Last push: **2026-11-11**. [VERIFIED — GraphQL `pushedAt`]
- Stars: 6; hub installs: not in the top sort. [VERIFIED — hub catalogue]
- Not archived, not a fork. [VERIFIED — GraphQL]
- Has `app/tests/dsp_test.c`, so the DSP layer is host-tested.

## What is NOT worth taking

- **The backing-band sequencer** (`app/dsp/seq.h`, `styles.h`, `drums.h`, `kits_data.h`). Desert Island
  has no drums or sequencer.
- **The drum sample data** (`kits_data.h`, `adpcm.h`). Out of scope.
- **The companion app.** Not needed.

## Concrete adoption candidates, with paths

| Idea | Source | Effort |
|---|---|---|
| Nearest-note voicing distance metric (vs sorted-pairwise) | `app/dsp/theory.h:244–259` | small |
| Three named voicing styles: CLOSE / SPREAD / OPEN | `app/dsp/theory.h:217–219, 278–339` | medium |
| Drop the fifth, then the root, never the third or colour tones | `app/dsp/theory.h:262–275` | small |
| Quality table with the written label stored beside the intervals | `app/dsp/theory.h:22–40` | trivial |
| Extensions keep their register (`add9` = 14, not 2) | `app/dsp/theory.h:33` | trivial |
| Nashville-number progression notation | `app/dsp/theory.h:2` | reference |
