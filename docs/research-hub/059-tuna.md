# 059 — Tuna (delirioux/tuna)

Catalogue entry #59. Hub URL used: <https://thefirmwarehub.com/> (data from
<https://thefirmwarehub.com/catalog.json>, `updated: 2026-11-12 21:02 UTC`).
Repo: <https://github.com/delirioux/tuna>. Licence: **GPL-3.0** (hub `lic` field; sources carry
`SPDX-License-Identifier: GPL-3.0-only`).

## What it is

Generative music for the FM-1: "it composes as it plays, melody, bass, accompaniment and percussion
shaped by music theory out of controlled randomness". [VERIFIED — hub `what` field]

## What is genuinely valuable for Desert Island

### 1. `tuna_theory.h` — a third independent theory module, and the tightest one

The catalogue now has three pure theory modules: fm1-chord's `harmony.c` (29 qualities, 5 interval
slots), CoralFlower/CORD's `cf_theory.c` (24-bit interval masks, 27 scales), and this one. Tuna's is the
smallest and has the clearest stated contract:

> "TUNA music theory core: scales, diatonic chords, chord progressions, held-key chords.
> Pure integer code, no allocation, no floats: runs unchanged on the AC79 and on the host."
> (`tuna_theory.h:2–3`)

Four design choices worth comparing against ours:

- **A hard 4-tone cap with an explicit rationale.** `#define TT_CHORD_MAX 4` (`tuna_theory.h:56`), and
  the comment on the quality enum: "added and extended chords: four tones at most, **the fifth left out
  where the colour needs room**" (`tuna_theory.h:45`). That is a real voicing decision, not an
  arbitrary limit: a 9th chord with a fifth is muddy, so drop the fifth. For Desert Island's six
  assignable chord keys, a 4-tone cap is probably the right budget too — it bounds voice usage per
  chord, which matters given our `VBUDGET 16` units.
- **Root stored as semitones above the tonic, not as a pitch class.** `typedef struct { int8_t root;
  /* semitones above the key's tonic, 0..11 */ ... }` (`tuna_theory.h:58–63`). Storing the offset rather
  than an absolute pitch class means transposing the whole instrument is a single scalar, and it makes
  "this chord is the bVII of the key" directly representable. Our `cr_di_slot_t` stores `root_pc`
  (absolute); the offset form is better for a key-relative instrument.
- **Tones may exceed 12, and that is deliberate.** `tone[i]` holds "semitones above the chord root,
  ascending, `tone[0] = 0`; ninths and above may exceed 12 (their pitch class is what counts)"
  (`tuna_theory.h:60–62`). Keeping the extension's register in the data is what stops a 9th collapsing
  into a 2nd.
- **`tt_chord_note(c, base_note, k)` takes any k and wraps by octaves** (`tuna_theory.h:73–75`). So the
  caller asks for "the 5th tone of this chord" without knowing how many tones it has, and gets the
  right octave. That is a small API that removes a whole class of off-by-an-octave bugs.

### 2. Temperaments as a first-class concept

`tuna_theory.h:88–104` implements five twelve-note temperaments (equal, meantone, Werckmeister,
Pythagorean, just) plus a user table, as "cents away from equal temperament per pitch class above the
tuning root". Two details are genuinely thoughtful:

- **The temperament is laid on the key, not on the instrument**: "the piece's home tonic: the
  temperament is laid on the key, as a player retunes for a piece" (`tuna_theory.h:89–90`).
- **The wolf is placed where the key does not go**: `tt_tuning_cents10_key(tuning, pc_rel, minor)` —
  "in a minor key the meantone and Pythagorean chains move a fifth flatwards (A-flat, the minor sixth,
  instead of G-sharp), so the wolf falls where the key does not go" (`tuna_theory.h:99–101`). That is
  real historical-tuning knowledge encoded as a two-branch function.

Compare FuMi-1's tuning module (`027-fumi.md`), which does cents-offsets with a `depth` scalar but no
key-awareness. Tuna's key-aware wolf placement is the more sophisticated version.

### 3. Progressions with a diatonic/fixed distinction

`tt_prog_chord(c, prog, step, scale, tones)` (`tuna_theory.h:82–84`): "Steps marked diatonic follow the
current scale, so a modal vamp changes colour with the mode; fixed steps keep their quality in any
scale." Encoding "this step is diatonic, that step is a fixed quality" in the progression data is what
lets one progression table serve every mode. Desert Island does not generate progressions, but the
principle — mark which parts of a pattern follow the key and which are absolute — is the same problem
we have with chord slots.

### 4. `tt_held_set()` — held keys to a chord, with the bass identified

`uint16_t tt_held_set(const uint8_t *notes, int n, int *bass_pc)` (`tuna_theory.h:110–113`): "Pitch-class
set of the held MIDI notes (bit pc). The lowest held note is reported as the bass pitch class through
`*bass_pc` (or -1 when nothing is held). One key = root, more keys = chord." That is a compact
"what is the player holding" primitive, and the lowest-note-as-bass rule is the same convention
fm1-chord uses for slash chords.

## Licence and compatibility

**GPL-3.0, compatible.** Sources are `GPL-3.0-only`. Borrowing `tuna_theory.h`/`.c` is fine with
attribution to delirioux.

## Maturity and activity

- Last push: **2026-11-12** (today). [VERIFIED — GraphQL `pushedAt`]
- Stars: 4; hub installs: not in the top sort. [VERIFIED — hub catalogue]
- Not archived, not a fork. [VERIFIED — GraphQL]
- Active; a Felucca-derived tree with a substantial original layer (`tuna_*.c`).

## What is NOT worth taking

- **The generative composition engine** (`tuna_gen.c`, `tuna_style.c`, `tuna_marbles.c`). Desert Island
  is played, not self-composing.
- **The Felucca platform layer** (`eng_*.c`, `ui_*.c`, `fx.c`, `seq.c`). We have this lineage.
- **The progression tables.** We assign six chords by hand.

## Concrete adoption candidates, with paths

| Idea | Source | Effort |
|---|---|---|
| Hard 4-tone chord cap, dropping the fifth for extensions | `firmware/src/tuna_theory.h:45, 56` | trivial |
| Store chord root as semitones above the tonic, not absolute pc | `firmware/src/tuna_theory.h:58–63` | small |
| Keep extension register in the data (9ths may exceed 12) | `firmware/src/tuna_theory.h:60–62` | small |
| `tt_chord_note(c, base, k)` with octave wrap for any k | `firmware/src/tuna_theory.h:73–75` | small |
| Temperament laid on the key, wolf placed away from the key | `firmware/src/tuna_theory.h:88–104` | medium |
| Mark progression steps diatonic vs fixed | `firmware/src/tuna_theory.h:82–84` | reference |
| `tt_held_set()`: held notes to pitch-class set + bass pc | `firmware/src/tuna_theory.h:110–113` | small |
