# 034 Polly — `charlesvestal/fm1-polly`

**What it is.** A QY70-style pocket arranger: a style plays eight instruments and the chords you play steer
it. Sounds from Sonivox EAS's GM set; MIDI in plays them too, so it doubles as a GM module.

**Idea worth taking — a chord table that carries its own implied scale. Our lead row is quantized to the last
selected chord, and the hard case is a chord that lacks the degree the player reaches for.**
`app/dsp/chords.c`: 26 chord types, each with **seven degrees in `DEG_*` order (R, 9, 3, 11, 5, 13, 7)**, so
  the same index means the same harmonic function in every type — a `7(b9)` and a `m7(b5)` are addressed
  identically. That is the right axis for a lead row: the player picks a *degree*, not a semitone.
*"The chord's own tones where it has them; between them, its implied scale: major types ionian (lydian for
  7(#11)), 7ths mixolydian, minors dorian (aeolian for m(b13)-less sets), m7(b5) locrian, dim diminished; a
  triad's missing 7th folds to the octave (12), a 6 chord's 7th degree is its 6th."* So `CH_MAJ =
  {0,2,4,5,7,9,12}` — a plain triad's 7th degree is the octave, not a wrong note. `CH_7SUS4 = {0,2,5,5,7,9,10}`
  repeats 5 for the 3rd and 11th slots deliberately.
A parallel `TONES[]` bitmask (bit *i* = *i* semitones over the root) serves naming and recognition, so one
  chord is represented twice for two jobs: degrees for playing, tones for identifying.
Naming is derived: `chord_name()` builds `root + type + "/bass"`, suppressing the type for a plain major and
  the slash when bass equals root. Enharmonics fixed per pitch class (`C#, Eb, F#, Ab, Bb`).

**Licence.** GPL-3.0-only (SPDX on `chords.c`) — compatible, copy with attribution; the GM sound set has its
own terms, check before shipping its data. Activity 2026-11-11. Also `app/dsp/eas/eas_voicemgt.c` (Sonivox
voice management, the family `031` and `026` draw on) and `tests/host/style_chords_test.c`.
**Labels.** VERIFIED — read the `DEG`, `TONES`, `TYPE_NAME` tables and `chord_name()`. INFERRED for how the
arranger consumes the degrees: I read the table and its comment, not the style engine.
