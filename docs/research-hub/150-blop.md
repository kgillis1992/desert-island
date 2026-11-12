# 150 — Blop (OSR-Experiment/OSR-1)

Catalogue entry #150. Hub URL used: <https://thefirmwarehub.com/> (data from
<https://thefirmwarehub.com/catalog.json>, `updated: 2026-11-12 21:02 UTC`).
Repo: <https://github.com/OSR-Experiment/OSR-1>. Licence: **GPL-3.0** (hub `lic` field; sources carry
`SPDX-License-Identifier: GPL-3.0-only`, e.g. `data.h:1`).

## What it is

"Blop (by Obsimo)" — a one-finger chord-grid instrument: 38 chord grids, 16 chord rhythms, a kick with
sidechain, glide and reverb, plus a bass layer and a decorative "bestiole" (little creature) on screen.
The 27 keys are the grid's chords: white keys are the safe ones, black keys the spices; the same note
name always gives the same chord, and below C4 / above C5 it transposes an octave. [VERIFIED —
`README.md`]

It is built on `charlesvestal/fm1-base` and `hugelton/felucca-bsp`. [VERIFIED — `README.md`]

**Critical status line, stated by the author in the README:** "État : **prototype, jamais testé sur un
vrai FM-1.** Le code tourne dans le simulateur et dans le navigateur." — prototype, never tested on a
real FM-1; the code runs in the simulator and in the browser. [VERIFIED — `README.md`]

The README is in French; the firmware's own screen text is in English. [VERIFIED — `README.md`]

## What is genuinely valuable for Desert Island

### 1. The chord-grid notation — a compact, readable chord-set format

This is the one thing worth taking. `data.h:98–139` defines 38 named grids in a single table, and the
notation is dense enough to read at a glance:

```c
#define NGRID 38
/* chords: semitones above the tonic + quality (M maj, V dominant-major, m, D dom7,
 * d dim, s sus4, S sus2, a aug); 8 white keys then 5 black */
static const struct { const char *name; uint8_t rich; const char *white, *black; } GRID_DEF[NGRID] = {
    {"BRIGHT POP", 0, "0M 2m 4m 5M 7V 9m 7s 5S", "10M 5m 8M 4D 2D"},
    {"BALLAD",     1, "0M 9m 5M 7V 4m 2m 7s 0S", "10M 8M 4D 5m 3M"},
    {"FUNK",       1, "0D 5D 7D 10D 3D 2m 0s 9m", "1D 6D 8D 11D 4D"},
    ...
};
```

Each entry is `semitones-above-tonic` + `quality letter`. That is a complete chord set in about 50
bytes of source, human-auditable, and trivially translatable to a 12-bit root mask plus a quality
index. For our six freely assignable chord keys, this is a far better authoring format than a struct
literal per chord — and it makes a sound/chord bank reviewable in a diff.

Note the `rich` field (0–3): a per-grid voicing-density hint, separate from the chord content. Cheap
and useful.

### 2. The note-name→chord stability rule

"même nom de note, même accord (Do5 = 8e accord)" — the same note name gives the same chord, so C5 is
the 8th chord. [VERIFIED — `README.md`] That is a real usability decision: it means a player can
predict what a key does without reading the screen, and it makes the octave transposition rule
("below C4 an octave lower, above C5 an octave higher") consistent. Desert Island's six chord keys are
freely assignable rather than grid-driven, but the principle — a key's meaning should be predictable
from its position — is worth keeping in mind for the lead row.

### 3. Per-page knob labelling with a persistent bottom bar

"K1 / K2 / K3 / K4 — Les 4 réglages de la page en cours, toujours affichés en bas de l'écran" — the
four knob functions for the current page are always shown at the bottom of the screen. [VERIFIED —
`README.md`] Desert Island already does something similar with its ARP/ENV page prompts and the
message popup; this confirms the pattern is the scene norm and that a persistent bottom legend is the
expected affordance.

### 4. A generated-data provenance note in the source

`data.h:3–4`: "OSR-1 data: generated from the browser prototype (gen_data.mjs), then the names
translated to English and 2-STEP moved first in the rhythms, by hand (keep this if you regenerate)."
That single comment records the generator, the manual edits, and the instruction not to lose them on
regeneration. It is a small thing, but it is exactly the kind of provenance note our sound bank needs.

### 5. A browser prototype as the design tool

`prototype/osr1-prototype.html` and `prototype/glisse-dsp.js` are checked in alongside the firmware,
and `tools/gen_data.mjs` generates `data.h` from them. Designing the instrument in the browser first
and generating the firmware tables from it is a workflow worth considering for our sound bank.

## Licence and compatibility

**GPL-3.0, compatible.** Sources are `GPL-3.0-only` (`data.h:1`), root `LICENSE` is GPL-3.0. Borrowing
the grid table format or the data itself is fine with attribution to Obsimo / OSR Records.

One thing to check before taking any *data*: the repo has a `CREDITS.md` and the sounds are named
things like "WURLI", "MOON HARPSICHORD", "ACOUSTIC GUITAR". The chord grids themselves are just
interval data (not copyrightable as such in most jurisdictions, and in any case GPL here), but the
sound names and any sample content would need their own provenance check. I did not read `CREDITS.md`
in full, so treat the sound bank as [UNVERIFIED] for provenance purposes.

## Maturity and activity

- Last push: **2026-11-03**. [VERIFIED — GitHub GraphQL `pushedAt`]
- Stars: 2; hub installs: 139. [VERIFIED — hub catalogue]
- Not archived, not a fork. [VERIFIED — GraphQL]
- **Prototype, never run on hardware** — the author says so plainly. [VERIFIED — `README.md`]
- Small repo (26 files, ~1900 lines of C). Immature but honest about it.

## What is NOT worth taking

- **The drum/kick/sidechain machinery.** Out of scope by design.
- **The decorative "bestiole"** and its eight accessories, six eye shapes, eight backgrounds. Charming;
  not a clean settings UI.
- **The bass layer with 8 patterns.** Desert Island's lead layer is a quantised melodic row, not a
  bass-pattern generator.
- **The 32-sound bank.** Provenance unverified, and larger than our budget intends.
- **`app.c` (1694 lines).** It is a single-file application with the UI, chord logic, rhythm and
  decoration interleaved. Our `cr_di_*` split is cleaner; do not adopt this structure.
- **The chord rhythms / latch behaviour.** We have a latch key already, with defined semantics.

## Concrete adoption candidates, with paths

| Idea | Source | Effort |
|---|---|---|
| Chord-set notation `"0M 2m 4m 5M 7V 9m 7s 5S"` for authoring banks | `data.h:98–139` | small |
| Per-set voicing-density hint (`rich` 0–3) | `data.h:100` | trivial |
| Generator + manual-edit provenance comment | `data.h:3–4` | trivial |
| Persistent bottom bar naming the four knob functions | `README.md` (Commands table) | small |
| Browser prototype → generated firmware tables workflow | `prototype/`, `tools/gen_data.mjs` | medium |
