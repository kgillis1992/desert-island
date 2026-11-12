# 102 FIZZ — `Quixotic7/FIZZ`

**What it is.** A step sequencer for **FM TONE, ChoralRoot's own FM synth voice**, on the FM-1: eight
tracks sharing 16 voices, track defaults with per-step overrides, p-locks, a pool of 128 sounds,
pages with their own start and end, conditions, chance, ratchets, chords of up to six notes. Phase 1
runs as an FM1VST core on the Mac with the FM-1 as its panel through RemoteFM1; phase 2 is the
firmware itself.

**Why it matters to us specifically.** This is the only other project in the catalogue that treats
ChoralRoot's FM voice as a component, and it is by the same author as our upstream. Its licence
history is the interesting part for our fork:
- FIZZ was GPL-3.0-only until 2026-10-23 (L1), then MPL-2.0. The README is explicit that *"Felucca's
  code was rewritten, not relicensed"* and points at `research/PROVENANCE.md`. That is the correct
  way to change licence class on derived code, and it is the precedent to follow if we ever need to.
- FM TONE, the effects and the output chain are credited to *"ChoralRoot FM-1 v0.25.1, the owner's
  (relicensed MPL-2.0 by him)"*. So the same FM voice we ship is available to us under GPL-3.0
  through our own upstream, and to FIZZ under MPL-2.0 through the owner. No conflict, but worth
  knowing before anyone copies FIZZ code into our tree.
- **Bit-exact conformance tests against ChoralRoot**: `make -C tools test` runs *"bit-exact checks
  against ChoralRoot"*, reading ChoralRoot's tagged source from a checkout next to FIZZ's
  (`CR_REPO`, default `../ChoralRootFM1`). That is the same golden-reference idea as
  `114-berlinan.md`, applied to our own engine — and it is a test we could run in reverse to prove
  our fork has not changed default ChoralRoot behaviour, which is a standing rule for this lane.
- `make -C tools frames` renders every screen to PNG and the idle screen to a GIF; `make -C tools
  audio` renders the demo patterns to WAV. Deterministic C99 with simulated time, no OS calls.

**Licence.** MPL-2.0 for the core (MPL since 2026-10-23); `site/` and the bit-exact tests' oracles
stay GPL-3.0-only. **Not clean for us** — do not copy core files into our GPL-3.0 tree. The test
*approach* is the transferable part.

**Last activity.** 2026-11-11 (push).

**Labels.** VERIFIED — read `README.md` in full (features, build/test commands, licence history,
credits). INFERRED for the conformance test's mechanics: the README names the mechanism and the
`CR_REPO` variable, but I did not read the test sources.
