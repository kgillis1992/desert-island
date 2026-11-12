# 026 — fm1-chord (math0ne/fm1-chord)

Catalogue entry #26 on The Firmware Hub. Hub URL used: <https://thefirmwarehub.com/> (catalogue data
from <https://thefirmwarehub.com/catalog.json>, `updated: 2026-11-12 21:02 UTC`).
Repo: <https://github.com/math0ne/fm1-chord>. Licence: **GPL-3.0** (hub `lic` field and the repo's
`LICENSE`, which is the GNU GPL v3 text).

## What it is

A chord-machine style instrument built on Felucca. White keys on the left are the seven scale degrees
of the current key/scale (I through vii); the nine white keys to their right are an Omnichord-style
strumplate that plays notes of the last chord, rising key to key. In LEAD mode every white key is a
scale note ascending from the tonic. The eight black keys are the chord machine's joystick directions
(7ths, 9ths, sus, dim, aug, borrowed chords across four modifier tables); F#3 cycles inversion, G#3
locks a change to a key, A#3 holds. With BASS on SLASH the first key held is the bass and the next the
chord (Em/C). Also ships a 16-step chord sequencer, drum pads, 56 drum loops, a 4-layer looper, 37
sounds, 7 envelope presets, and a full FX set (reverb, delay, chorus, flanger, tremolo, vibrato, glide,
drive, tape, stereo, filter wheel). [VERIFIED — `README.md` lines 1–40, and the source files below]

Headline features, from the README: "Everything else a chord machine does: Play, Strum, Lead, Drone,
Arp, Repeat, a 16-step chord sequencer, drum pads, 56 drum loops, a 4-layer looper, a mixer, Chord Hiro
and the Ear Trainer". [VERIFIED — `README.md`]

## What is genuinely valuable for Desert Island

### 1. `harmony.c` is the single best chord-voicing reference in the scene

`firmware/src/harmony.c` (333 lines) is a self-contained, pure-function chord engine: no state, no
hardware, no allocation. Its header comment says so explicitly — "Pure functions over small tables: no
state, no hardware" (`harmony.c:5–6`). That is exactly the shape we want, because our own
`cr_di_lead.h` is the same kind of primitive and the two would sit side by side cleanly.

Four things in it are worth taking:

- **A 29-entry quality table with a stable persisted index.** `HQ_IV[HQ_COUNT][HQ_NIV]`
  (`harmony.c:16–45`) holds five interval slots per quality — ROOT, THIRD, FIFTH, EXT1, EXT2 — with
  `-1` meaning "slot empty". The enum above it (`harmony.c:10–13`) is explicitly append-only because
  the index is what gets persisted in locks and presets: "the persisted index (locks, presets): append,
  never reorder". If we ever add chord qualities to Desert Island's six assignable keys, this is the
  format to copy — a fixed-width interval array plus an append-only enum is the cheapest possible
  serialisation.
- **Six named voice slots, not a note list.** `enum { HS_ROOT, HS_THIRD, HS_FIFTH, HS_BASS, HS_EXT1,
  HS_EXT2, HS_N }` (`harmony.c:189`). Naming the slots means the voicing function can reason about
  *which* chord tone it is moving, which is what makes inversions and bass/slash chords tractable.
  Our layer code works on flat note arrays; a slot-indexed struct would make slash chords and
  inversions much less fiddly.
- **Voice leading as a scored search, not a heuristic.** `hs_lead()` (`harmony.c:275–317`) tries
  inversions 0–2 crossed with octave shifts −12/0/+12, scores each candidate by the sum of absolute
  distances between sorted notes against the previous chord, adds a +6 penalty when the lowest note
  moves more than a fifth, and multiplies the cost by 4 before adding the inversion index so ties
  break toward root position and no octave shift. That is ~40 lines and it produces smooth chord
  changes. Desert Island changes chords on every upper-key press, so this directly addresses a real
  quality gap.
- **Chord naming with correct enharmonic spelling.** `hs_name()` (`harmony.c:319–333`) plus
  `hn_flat_key()` (`harmony.c:317`) picks flat spellings for the flat keys (F, Bb, Eb, Ab, Db, Gb) via
  a 12-bit mask `0x56A`, and appends `/bass` only when the bass pitch class differs from the root.
  Our display already shows a chord name; this is a cheap correctness upgrade for it.

### 2. Degree→chord derivation that handles pentatonics and blues

`hs_degree_chord()` (`harmony.c:136–176`) derives the default quality for a scale degree by stacking
thirds and fifths *in scale steps*, then classifying the resulting third/fifth pair into MAJ, MIN, DIM,
AUG, B5, SUS2, SUS4. The interesting part is the pentatonic/blues branch (`harmony.c:145–160`): for
scales with fewer than seven notes that still contain a fifth, it borrows the triad from a parent
seven-note scale (major `0xAB5` or minor `0x5AD`, chosen by whether the scale's third is major or
minor), and falls back to classifying by the third alone. The spec documents this as an explicit
assumption where the hardware's behaviour is unpublished
(`spec/docs/04-chord-engine-tables.md`, section 2, "Pentatonic and blues (assumption)").

That assumption-labelling is itself worth borrowing as a practice: the spec marks every guessed
behaviour `(assumption)` so it can be revisited against a real unit. Our `docs/` would benefit from
the same convention where we infer hardware behaviour.

### 3. Glide that distinguishes rate from time

`glide_set()` (`firmware/src/voice.c:227–241`) implements two glide modes with one parameter:
`P_GLMODE` selects between a fixed *rate* (constant semitones per tick, so long intervals take longer)
and a fixed *time* (the same duration for any interval). The time mode computes
`ticks = 1 + P_GLIDE * P_GLIDE / 8` — a quadratic curve over the parameter — then
`gstep = |delta| / ticks`, clamped to at least 1. Desert Island has a per-layer glide time (1–127) on
the existing engine time curve. The rate/time split is a genuinely useful extra mode and costs one
boolean plus about eight lines.

Note the guard at `voice.c:230`: `if (!glide || !v->pitch_cur)` snaps straight to the target. That
handles the first note of a voice without a special case at every call site.

### 4. Voice stealing with a soft/overload distinction

`voice_victim()` (`voice.c:99`), `voice_room()` (`voice.c:140`) and `voice_alloc()`
(`voice.c:169–224`) show a compact allocator: a budget check that can take a voice from *any* part
when the global budget is full, a "soft" flag for overload, and a kill that fades out over the next
block rather than cutting (`voice_kill()`, `voice.c:132`). The poly path picks "the free voice whose
last pitch is closest, so poly portamento moves each" (`voice.c:164–168`) — i.e. voice reuse is
pitch-aware specifically so glide sounds right.

Desert Island has two independent layers each with their own glide. Pitch-aware reuse is the detail
that stops a glide from jumping to a wildly wrong starting pitch when voices are recycled.

### 5. Versioned settings record with forward migration

`settings_persist.c` (87 lines) is a masterclass in small-format evolution. The record is a single
`persist_t` struct with a `magic` word, and `settings_import()` (`settings_persist.c:23–70`) accepts
**six** historical layouts (PER1 through PER6), each identified by its own magic (`0x50455231` …
`0x50455236`) *and* its own size. Each generation only zero-fills the fields it did not have:

```c
if (old1 || old2) p->bold = 0;
if (old1 || old2 || old3) memset(&p->favorites, 0, sizeof p->favorites);
if (!(current || old5)) memset(p->hcp, 0, sizeof p->hcp);
if (!current) memset(p->hcl, 0, sizeof p->hcl);
```

It returns 1 for current, 2 for migrated, 0 for invalid — so the caller can tell "loaded" from
"upgraded" from "corrupt". The header comment states the design rule plainly: "each feature updates
only its own fields, preserving the other feature's saved preferences when either is built
independently" (`settings_persist.c:2–3`). For a fork that has to survive upstream changes, that is
the right discipline, and it is only ~50 lines of actual logic.

### 6. A documented, assumption-labelled spec

`spec/docs/04-chord-engine-tables.md` (249 lines) is the implementation data behind `harmony.c`:
scale tables indexed to match the hardware's own CC numbering, a degree→quality matrix per scale, and
chord-type interval tables. It is the kind of doc that makes the code reviewable. Worth reading even
if we take none of the tables.

### 7. `spec/docs/10-emulator.md` — a documented emulator patch set

This is a second, independent contribution worth having. `spec/docs/10-emulator.md` documents patching
`simonjohansson/fm1-emulator` to run their firmware, and it is written as a bug report with evidence:

> "The released Rust core stops on our firmware with `unsupported instruction 0xeddc`, and stops the
> same way on unchanged Felucca 1.0.1 (the emulator's compatibility table was made against 0.9-beta and
> an older source build). Four patches in `tools/emulator/fm1-emulator-81b9ed9.patch` get both running."

And then a table of exactly which instruction forms were missing:

| Patch | What |
|---|---|
| `0xeddc` kind 1 | `h[++rB=rC] = rA`: the halfword pre-indexed store (the loads already existed) |
| `0xedd0..3` / `0xedd4..7` | the low two opcode bits extend the post-increment stride to a signed ten-bit value (`h[r8++=-2] = r9`) |
| `0xeb80..bf` | `[rA+off] += packed` with the ARM-style modified immediate ... at a signed six-bit word offset (`[r0+0] += 0x40000000`) |
| USB SIE | five endpoints: Felucca 1.0.1's USB audio input is EP4 |

with the validation note: "Each form was checked against the vendor disassembler and, for the
immediates, against what the toolchain's own encoder emits for `*p += constant`. The emulator's test
suite passes with the patches."

Two things make this valuable to us. First, the *method* is worth copying: when an emulator hits an
unsupported opcode, check the form against the vendor disassembler **and** against what the toolchain
emits for the same C construct, then add a test. Second, it is a concrete list of instruction forms
that a compiler emits for ordinary struct and array writes (`0xeddc` halfword pre-indexed store,
`0xedd0..7` extended post-increment stride, `0xeb80..bf` `[rA+off] += packed` with a modified
immediate) — useful if we ever move to an instruction-level emulator.

**It does not apply to our current emulator.** I checked: our `tools/emu/emu.c` (2050 lines) is a
HAL-level emulator — it implements the platform surface (`emu_hal_fw.h`, `emu_hooks.h`) rather than
interpreting pi32v2 instructions, and it contains no opcode dispatch at all. So we cannot hit
"unsupported instruction" failures, and there is nothing to port here. The relevant instruction-level
reference in this catalogue is Guru-600's `emulator/docs/isa-notes.md` (`187-guru600.md`).

`tools/emulator/run.sh` clones, patches, builds and runs the upstream emulator, so the whole thing is
reproducible. [VERIFIED — `spec/docs/10-emulator.md`; and our own `tools/emu/emu.c` inspected]

## Licence and compatibility

**GPL-3.0, compatible.** The hub lists `GPL-3.0`; the repo's `LICENSE` is the GNU GPL v3 text; source
files carry `SPDX-License-Identifier: GPL-3.0-only` headers (e.g. `harmony.c:1`,
`settings_persist.c:1`). Desert Island is GPL-3.0, so code can be taken directly with attribution and
the usual GPL obligations. Note the `-only` qualifier: GPL-3.0-**only** code cannot be relicensed
under GPL-3.0-or-later, but it can be combined into a GPL-3.0-only work, which is what we are.

One caveat worth stating: `harmony.c` is clean-room relative to *other instruments' firmware*
(`README.md`: "Clean-room: nothing from any other instrument's firmware"), but it is built on
Felucca. Since Felucca is also GPL-3.0 this does not create a licensing problem for us — we are
already a ChoralRoot fork and ChoralRoot is Felucca-derived too.

## Maturity and activity

- Last push: **2026-11-12** (today). [VERIFIED — GitHub GraphQL `pushedAt`]
- Stars: 15; hub installs: 315. [VERIFIED — hub catalogue]
- Not archived, not a fork. [VERIFIED — GitHub GraphQL `isArchived`, `isFork`]
- The README states it runs on real hardware: "running on an FM-1 (installed over USB-MIDI with
  `tools/fm1_install.py`, 28 % CPU at idle) and tested on the host simulator". [INFERRED — author's
  claim in `README.md`, not independently verified]
- Active and current. The code is dense but well-commented, and the comments explain *why* rather than
  *what*.

## What is NOT worth taking

- **The joystick modifier system** (`hq_modify()`, `harmony.c:66–117`). Five modes × eight directions
  = 40 hardcoded quality transitions, several marked `(assumption)`. It is a chord-machine emulation
  feature, and Desert Island deliberately has six plain assignable chord keys rather than a joystick.
  The table is interesting to read; the interaction model is not ours.
- **The drum/looper/sequencer surface.** Out of scope by design — no drums, sequencer, looper or
  auto-arp in Desert Island.
- **The Felucca-derived engine stack** (`eng_*.c`, `ui_*.c`, `fx.c`, `seq.c`). We already sit on the
  ChoralRoot/Felucca lineage; taking these would duplicate what we have.
- **`hq_flip()` and the `HQ_*` enum wholesale.** 29 qualities is more than six keys can express
  usefully. Take the *format* (append-only enum + fixed-width interval array), not the full table.
- **The strumplate interaction.** Nine keys that strum the last chord is elegant but it competes for
  the same physical keys our 20-key lead row uses.

## Concrete adoption candidates, with paths

| Idea | Source | Effort |
|---|---|---|
| Slot-indexed chord struct (ROOT/THIRD/FIFTH/BASS/EXT1/EXT2) | `firmware/src/harmony.c:189–200` | small |
| Scored voice-leading search across inversions × octaves | `firmware/src/harmony.c:275–317` | small |
| Enharmonic chord naming with flat-key mask | `firmware/src/harmony.c:317–333` | small |
| Append-only quality enum + `int8_t iv[N][5]` table | `firmware/src/harmony.c:10–45` | small |
| Glide rate-vs-time mode split | `firmware/src/voice.c:227–241` | small |
| Pitch-aware voice reuse for glide | `firmware/src/voice.c:164–224` | medium |
| Six-generation settings migration pattern | `firmware/src/settings_persist.c:23–70` | small |
| `(assumption)` labelling convention in specs | `spec/docs/04-chord-engine-tables.md` | trivial |
| Check our emulator for the same missing instruction forms (`0xeddc`, `0xedd0..7`, `0xeb80..bf`) | `spec/docs/10-emulator.md` | n/a — our emu is HAL-level |
| Emulator-opcode method: check vendor disassembler + toolchain encoder, then add a test | `spec/docs/10-emulator.md` | reference |
