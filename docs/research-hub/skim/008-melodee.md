# 008 Melodee — `keremimo/melodee`

**What it is.** A multi-engine groovebox on Felucca, notable for microtonal support and for being
the firmware that first documented the second-core startup that X0X and SLOOP's dualcore branch
build on.

**Idea worth taking — scale degrees as the note address.** Our lead row is quantized to the last
selected chord, which is a degree-addressing problem in disguise. Melodee does it properly for
arbitrary tunings:
- `assets/scales/` holds 26 Scala `.scl` files (Bohlen–Pierce, Partch 43, Ptolemy, meantone
  variants, maqam models, slendro, gamelan) with a `catalog.json` and a README that states the
  provenance (Huygens–Fokker Scala archive v94, March 2026) and the invariant that matters:
  *"IDs are stored in projects, presets and editor files, so never reorder existing entries."*
  New scales append; the 16 original IDs never move. That is the storage rule our sound bank needs.
- `assets/scales/README.md` documents the addressing modes precisely: MIDI note 60 is the root at
  `C4 + ROOT + TRN`; `ALL` advances one degree per key, `WHITE` one degree per white key, `MPC` one
  degree per pad, `SNAP` finds the scale tone nearest a conventional input pitch. Octave buttons
  advance one *scale period*, and Bohlen–Pierce repeats at 3:1 while measured slendro's period is
  1208 cents — so the code cannot assume an octave is 12 semitones or 1200 cents.
- It is honest about the limits: note addresses stay 0–127, out-of-range degrees are silent, dense
  tunings have a narrower playable register, and MIDI OUT sends degree addresses without tuning
  messages, so a receiver must share the tuning and root mapping.
- `firmware/src/audio_voice_contract.h` is a generated 1296×4 table (index `((a*6+b)*6+c)*6+d`)
  giving the sounding slot count per engine combination, *including release tails*, with drum parts
  reserving two circuits. A generated, testable answer to "how many voices will this actually take".

**Also worth reading.** `docs/BOOT-SAFETY.md` — and note the provenance line: Melodee's boot
protection is **adapted from ChoralRoot FM-1 v0.16** (`9c7445c`), retaining the shared `CRSTUB`
entry signature and `CRBM` marker format. We already have `firmware/stub/` and the same `CRBM`
magic (`0x4D425243`) in `firmware/src/cr_res.h`, so this is a round trip rather than a new idea —
but Melodee's write-up of the recovery UX (three short flashes = loader starting; sectors that
already match are skipped, so a retry restarts rather than resumes) is clearer than ours.

**Licence.** GPL-3.0-only. Compatible with our GPL-3.0: copy with attribution. The `.scl` files
carry their own historical provenance from the Scala archive; treat the tunings as data with
attribution, not as code we relicensed.

**Last activity.** 2026-11-04 (push).

**Labels.** VERIFIED — read `assets/scales/README.md`, `docs/BOOT-SAFETY.md` and the head of
`firmware/src/audio_voice_contract.h`. The `.scl` catalogue's musical claims are the repo's.
