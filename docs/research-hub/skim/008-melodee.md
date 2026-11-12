# 008 Melodee — `keremimo/melodee`

**What it is.** Multi-engine groovebox on Felucca; notable for microtonal support and for first documenting
the second-core startup X0X and SLOOP's dualcore branch build on.
**Idea worth taking — scale degrees as the note address. Our lead row is quantized to the last selected chord,
which is degree addressing in disguise; Melodee does it for any tuning.**
`assets/scales/`: 26 Scala `.scl` files (Bohlen–Pierce, Partch 43, Ptolemy, meantone, maqam, slendro, gamelan)
  with provenance (Huygens–Fokker Scala archive v94, 2026-03) and the invariant that matters: *"IDs are stored
  in projects, presets and editor files, so never reorder existing entries."* New scales append; the 16 original
  IDs never move — the storage rule our bank needs.
Addressing is precise: note 60 is the root at `C4 + ROOT + TRN`; `ALL` advances one degree per key, `WHITE`
  one per white key, `MPC` one per pad, `SNAP` takes the nearest scale tone to a conventional pitch. Octaves
  advance one *scale period* — Bohlen–Pierce repeats at 3:1 and measured slendro's is 1208 cents, so the code
  cannot assume 12 semitones or 1200. Limits are stated: addresses stay 0–127, out-of-range degrees are silent,
  dense tunings have a narrower register.
`audio_voice_contract.h`: a generated 1296×4 table giving sounding slots per engine combination *including
  release tails*, drum parts reserving two circuits — a testable answer to "how many voices will this actually
  take".
**Licence.** GPL-3.0-only — compatible, copy with attribution; the `.scl` files keep their Scala archive
provenance, so treat the tunings as attributed data. Activity 2026-11-04. Also `docs/BOOT-SAFETY.md`: its boot
protection is **adapted from ChoralRoot FM-1 v0.16** (`9c7445c`), keeping the shared `CRSTUB` signature and
`CRBM` marker. We already have `firmware/stub/` and that magic (`0x4D425243`), so it is a round trip; but its
recovery write-up (three short flashes = loader starting; matching sectors skipped, so a retry restarts not
resumes) is clearer than ours.
**Labels.** VERIFIED — read `assets/scales/README.md`, `docs/BOOT-SAFETY.md`, `audio_voice_contract.h`.
