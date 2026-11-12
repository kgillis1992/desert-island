# 034 Polly — `charlesvestal/fm1-polly`

**What it is.** A QY70-style pocket arranger: a style plays a band of eight instruments and the
chords you play steer it. Sounds come from the General MIDI set of Sonivox EAS; MIDI in plays them
too, so it doubles as a GM sound module. Built on fm1-base and felucca-bsp.

**Idea worth taking — a chord table that carries its own implied scale.** Our lead row is quantized
to the last selected chord, and the hard case is a chord that does not contain the degree the player
reaches for. `app/dsp/chords.c` answers it in a table, and the comment states the rule:
- 26 chord types, each with **seven degrees in `DEG_*` order (R, 9, 3, 11, 5, 13, 7)**, so the same
  index means the same harmonic function in every chord type — a `7(b9)` and a `m7(b5)` are addressed
  identically. That is the right axis for a lead row: the player picks a *degree*, not a semitone.
- *"The chord's own tones where it has them; between them, its implied scale: major types ionian
  (lydian for 7(#11)), 7ths mixolydian, minors dorian (aeolian for m(b13)-less sets), m7(b5) locrian,
  dim diminished; a triad's missing 7th folds to the octave (12), a 6 chord's 7th degree is its 6th."*
  So `CH_MAJ = {0,2,4,5,7,9,12}` — the 7th degree of a plain triad is the octave, not a wrong note.
  `CH_7SUS4 = {0,2,5,5,7,9,10}` deliberately repeats 5 for the 3rd and 11th slots, and
  `CH_7_S11` uses 6 for the 11th. The table encodes the musical decision, not an accident.
- A parallel `TONES[]` bitmask (bit *i* = *i* semitones over the root) is kept alongside for naming
  and recognition, so the same chord is represented twice for two different jobs: degrees for
  playing, tones for identifying. `CH_NONE = 0x001` is a single root bit, and the screens show one
  dash for "no chord yet".
- Naming is derived, not stored: `chord_name()` builds `root + type + "/bass"` and suppresses the
  type for a plain major and the slash when the bass equals the root. Enharmonics are fixed per
  pitch class (`C#, Eb, F#, Ab, Bb`), which is a decision worth making once.

**Also worth reading.** `app/dsp/eas/eas_voicemgt.c` — Sonivox's voice management, the same file
family `031 CTL-1` and `026 fm1-chord` draw on for allocation. `tests/host/style_chords_test.c` and
`tests/scenarios/chords.polly` test the chord logic through the scenario runner.

**Licence.** GPL-3.0 (SPDX `GPL-3.0-only` on `chords.c`). Compatible with our GPL-3.0: copy with
attribution. The GM sound set comes from Sonivox EAS, which has its own terms — check before
shipping any of its data.

**Last activity.** 2026-11-11 (push).

**Labels.** VERIFIED — read `app/dsp/chords.c` (the `DEG`, `TONES`, `TYPE_NAME` tables and the
`chord_name()` function) and the README. INFERRED for how the arranger consumes the degrees: I read
the table and its comment, not the style engine.
