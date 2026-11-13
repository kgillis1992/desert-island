# 102 FIZZ — `Quixotic7/FIZZ`

**What it is.** A step sequencer for **FM TONE, ChoralRoot's own FM synth voice**, on the FM-1: eight tracks sharing 16
voices, track defaults with per-step overrides, p-locks, a pool of 128 sounds, pages with their own start and end,
conditions, chance, ratchets, chords of up to six notes. Phase 1 runs as an FM1VST core on the Mac with the FM-1 as its
panel through RemoteFM1; phase 2 is firmware.
**Why it matters to us — the only other project treating ChoralRoot's FM voice as a component, by the same author as our
upstream, and its licence history is the interesting part.**
FIZZ was GPL-3.0-only until 2026-10-23 (L1), then MPL-2.0. The README is explicit that *"Felucca's code was rewritten, not
  relicensed"* and points at `research/PROVENANCE.md`. That is the correct way to change licence class on derived code, and
  the precedent to follow if we ever need to.
FM TONE, the effects and the output chain are credited to *"ChoralRoot FM-1 v0.25.1, the owner's (relicensed MPL-2.0 by
  him)"*. The same FM voice we ship is available to us under GPL-3.0 through our upstream and to FIZZ under MPL-2.0 through
  the owner — no conflict, but know it before anyone copies FIZZ code into our tree.
**Bit-exact conformance tests against ChoralRoot**: `make -C tools test` runs *"bit-exact checks against ChoralRoot"*,
  reading ChoralRoot's tagged source from a checkout beside FIZZ's (`CR_REPO`, default `../ChoralRootFM1`). The
  golden-reference idea of `114-berlinan.md` applied to our own engine — and a test we could run in reverse to prove our fork
  has not changed default ChoralRoot behaviour, which is a standing rule for this lane.
`make -C tools frames` renders every screen to PNG and the idle screen to a GIF; `make -C tools audio` renders the demo
  patterns to WAV. Deterministic C99, simulated time, no OS calls.
**Licence.** MPL-2.0 for the core; `site/` and the bit-exact oracles stay GPL-3.0-only. **Not clean for us** — do not copy
core files into our tree; the test *approach* is the transferable part. Activity 2026-11-11.
**Labels.** VERIFIED — read `README.md` in full (features, build/test commands, licence history, credits). INFERRED for the
conformance test's mechanics: the README names the mechanism and `CR_REPO`, but I did not read the test sources.
