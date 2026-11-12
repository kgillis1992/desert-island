# 191 — CORD (chasedeanda/cord-fm1)

Catalogue entry #191. Hub URL used: <https://thefirmwarehub.com/> (data from
<https://thefirmwarehub.com/catalog.json>, `updated: 2026-11-12 21:02 UTC`).
Repo: <https://github.com/chasedeanda/cord-fm1>. Licence: **GPL-3.0** (hub `lic` field; root `LICENSE`
is the GPL v3 text; sources carry `SPDX-License-Identifier: GPL-3.0-only`).

## What it is

A chord instrument, groovebox and songwriting companion. Pick one of 130 progression ideas, choose a
sound, press PLAY: it plays chords, bass and drums, with 13 arpeggiator modes, 13 FX presets, a
"Chord Lab" that shows notes/degrees/intervals, six saveable song slots, and USB stereo recording.
[VERIFIED — `README.md`]

**Lineage matters here.** CORD builds on CoralFlower, which builds on ChoralRoot FM-1, which builds on
Felucca. `README.md` states it directly: "CORD builds on [CoralFlower], [ChoralRoot FM-1] by Quixotic7,
and [Felucca]". `firmware/src/cf_backup.c:2` carries the header "Copyright (C) 2026 ChoralRoot FM-1
contributors (a fork of Felucca); CoralFlower contributors". [VERIFIED]

That makes CORD our closest relative in the whole catalogue — Desert Island is a ChoralRoot fork, CORD
is a CoralFlower fork, and CoralFlower is itself ChoralRoot-derived. Much of its code is code we
already have, which changes what "borrowing" means: the useful parts are the *divergences*.

## What is genuinely valuable for Desert Island

### 1. `cf_theory.c` — the best standalone music-theory module in the catalogue

677 lines, and the header states the contract precisely: "Pure functions and const tables: no firmware
state, no libc beyond `<stdint.h>`. Used by the chord engine (audio side) and the screens (UI side);
host-tested by `tests/cf_theory_test.c`." (`cf_theory.h:4–5`). That is the same architectural shape as
our `cr_di_lead.h`, so it would drop in cleanly.

Four ideas worth taking:

- **Chords as a 24-bit interval mask, not a note list.** `cf_theory.h:9–10`: "A chord is a root plus an
  interval mask: bit i = a tone i semitones above the root, i = 0..23 (two octaves, so 9ths, 11ths and
  13ths keep their register)." A `uint32_t` describes any chord, including extensions that would
  otherwise collapse into the wrong octave. Compare fm1-chord's fixed 5-slot `int8_t` array — the mask
  is more compact *and* more expressive, and it makes `cf_mask_snap()` (snap every tone into a scale)
  a trivial loop. For six assignable chord keys this is the better representation.
- **27 named scales with a `uint16_t` pitch-class mask each** (`cf_theory.h:19–32`), including the
  exotic ones (Hirajoshi, In-Sen, Iwato, Kumoi, Hungarian, double harmonic, altered, both diminished
  modes, chromatic). Our lead row quantises to a harmony scale; this table is a ready-made source of
  scale masks, and `cf_scale_step()` / `cf_scale_index()` are exactly the two primitives a quantised
  lead needs.
- **`cf_snap()` with an explicit tie-break policy** (`cf_theory.c:92–108`). It walks outward from the
  note, preferring the nearest scale tone, and when up and down are equidistant it obeys an
  `up_on_tie` flag rather than hardcoding a direction. That flag is the sort of thing that looks
  trivial until you play it and the lead row feels wrong in one direction.
- **`cf_match()` — a dynamic-programming voice matcher** (`cf_theory.c:583–643`). This is the standout.
  It aligns two sorted note sets along the cheapest monotone path with a 12×12 cost matrix, allowing
  one note to feed two (so a chord that grows or shrinks still glides sensibly), and returns the index
  pairs. The header calls it "the glide's voice matching" (`cf_theory.h:118`). Desert Island has
  per-layer glide; this is how you make a glide between two *different chord voicings* sound
  intentional instead of like a pile of portamentos. Nothing else in the catalogue does this.

### 2. Chord naming and Roman numerals done properly

- `cf_chord_name()` produces lead-sheet names including slash chords and the awkward ones — the header
  lists `"Cmaj9"`, `"F#m7b5"`, `"Bbsus4"`, `"C6/9"`, `"Cadd9"`, `"Am/E"` (`cf_theory.h:110–112`).
- `cf_numeral()` (`cf_theory.c:177`) emits Roman numerals with the *case of the chord built on that
  degree* and a diminished ring `\xB0`, prefixing non-diatonic roots with b or #. That is real
  functional-harmony labelling, not string concatenation.
- **`cf_spell_t`** (`cf_theory.h:45–49`) carries a letter 0..6 plus an accidental −2..+2 per pitch
  class, so the same pitch class can be spelled C# or Db depending on the key, and `cf_key_prefers_flats()`
  decides which. If Desert Island's display ever shows a chord name, this is the correct way to spell it.

### 3. The backup protocol is literally ChoralRoot's — and it documents the object model

`cf_backup.c` (685 lines) is a SysEx backup/restore implementation whose header comment is the most
useful 30 lines in the repo. It documents the whole protocol:

```
1 INFO      "CoralFlower <version>", no editor (0 engines), tags 42 01 03, 43 01 02
65 LIST     1, rc, count, per object: id, size u32, crc u32 (CRC-32 zlib of the bytes GET returns)
66 GET      id, offset u32, count (<= 256) -> id, rc, offset u32, count, pack7 data
67 PUT      0 begin (id, size u32, crc u32) / 1 data / 2 commit (id) / 3 abort (id)
72 RESTART  -> rc; the device restarts once the host has the reply
```

and then the object table, which is the part worth reading: "Those CoralFlower shares with ChoralRoot
keep ChoralRoot's ids and formats (the sounds: a ChoralRoot backup's sounds restore here, and back): 6,
7 the user sound banks..., 8 the FM6 patch bank..., 9 the VA patch store..., 10, 11 the FM6 patch
store". CoralFlower's own objects get their own ids "so a ChoralRoot record never lands in them", and
ChoralRoot's ids 1 and 40..49 are explicitly **refused** with `rc 1`.

That id-namespacing discipline is exactly what a fork needs. Desert Island is a ChoralRoot fork with a
backup requirement; if we add objects we should take fresh ids and refuse the ones we cannot honour,
rather than reusing an id with different semantics.

Two safety details in the same file are worth stealing outright:

- **Torn-write protection**: "A PUT is staged in `cfb_raw` and checked whole before one commit through
  storage.c's protocol (`st_save`: the other copy, the header last): a torn write leaves the previous
  copy." Header-last commit ordering is the cheap way to make a two-slot flash store crash-safe.
- **Restore locks settings**: "A restored settings record locks the settings (`cfs_restore_lock`: no
  save until the restart, so the state in RAM cannot overwrite it)." Without this, a restore can be
  silently undone by the next autosave. That is a real bug class we would hit.

### 4. Honest, specific version/compatibility notes

`README.md` line 492 is a model of release hygiene: it records that "CORD 1.0.2 used `FM-1_936`
(inside sloopDX's reserved range); earlier releases used CoralFlower's `FM-1_930`", and that 1.0.3+
uses `FM-1_26730001` "checked against the Hub's live reserved-range checker". A firmware identity
string that collides with another firmware's reserved range is a genuinely nasty failure mode (the
installer cannot tell them apart). Worth checking our own `RemoteFM1Metadata.json` identity against the
hub's reserved ranges.

### 5. A host test for the theory module

`tests/cf_theory_test.c` is referenced in the header as the host test for the pure module. Same pattern
as our `cr_di_layer_test`: pure module, host test, no hardware. Confirms the architecture is a scene
convention and we are already aligned with it.

## Licence and compatibility

**GPL-3.0, fully compatible — and unusually clean for us.** Root licence is GPL-3.0 (`LICENSE`), sources
are `GPL-3.0-only`. Because CORD is a CoralFlower/ChoralRoot descendant, much of its code is *already*
under the same lineage we forked from, so taking a file like `cf_theory.c` is not even a cross-project
borrow in the usual sense — but it still needs attribution to the CoralFlower/CORD contributors, since
`cf_theory.h` credits "CoralFlower: music theory".

Note the multi-origin header on `cf_backup.c:2`: "ChoralRoot FM-1 contributors (a fork of Felucca);
CoralFlower contributors". If we take backup code, keep both credits.

## Maturity and activity

- Last push: **2026-11-12** (today). [VERIFIED — GitHub GraphQL `pushedAt`]
- Stars: 0; hub installs: 12. [VERIFIED — hub catalogue]
- Not archived, not a fork (in the GitHub sense — it is a source-level fork). [VERIFIED — GraphQL]
- Version 1.0.3, with release notes in `docs/releases/`. [VERIFIED — `README.md`]
- Very low adoption (12 installs) but the code quality is high and the documentation is exceptional.
  Treat it as a well-built reference, not a proven-on-many-units firmware.

## What is NOT worth taking

- **The groovebox surface**: 130 progressions, drums, 13 arp modes, songs, recordings, Chord Lab,
  Variations. Desert Island has no drums, sequencer, looper or auto-arp by design.
- **The mascots and nine-page HOME UI.** Charming, wrong for a clean settings UI.
- **`cf_chord.c` / `cf_progression.c` / `cf_style.c`** — the progression engine. We assign six chords
  by hand; we do not generate progressions.
- **The CoralFlower/ChoralRoot engine stack** (`cr_*.c`, `eng_*.c`, `flora/`). We already have this
  lineage; taking it would duplicate and diverge.
- **The 8 ambient/lo-fi sound banks.** Our sound bank is deliberately small with documented
  provenance; importing a bank with its own attribution chain is the opposite of that goal.

## Concrete adoption candidates, with paths

| Idea | Source | Effort |
|---|---|---|
| Chords as a 24-bit interval mask (two octaves) | `firmware/src/cf_theory.h:9–10`, `cf_form_mask()` at `cf_theory.c:246` | small |
| 27-scale table as `uint16_t` pitch-class masks | `firmware/src/cf_theory.h:19–32` | small |
| `cf_snap()` with explicit `up_on_tie` direction policy | `firmware/src/cf_theory.c:92–108` | small |
| DP voice matching for glide between voicings | `firmware/src/cf_theory.c:583–643` | medium |
| Enharmonic spelling struct (letter + accidental) | `firmware/src/cf_theory.h:45–49` | small |
| Roman numerals with diatonic case | `firmware/src/cf_theory.c:177` | small |
| Backup object id namespacing + refuse unknown ids | `firmware/src/cf_backup.c:1–40` | medium |
| Header-last commit for torn-write safety | `firmware/src/cf_backup.c` (header comment) | medium |
| Lock settings after restore until restart | `firmware/src/cf_backup.c` (`cfs_restore_lock`) | small |
| Check our firmware identity against hub reserved ranges | `README.md:492` | trivial |
