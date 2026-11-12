# 155 Veffbox — `galfaroth/veffbox`

**What it is.** A resampling sound-design instrument: pick a source (OP4 FM, ANLG, DRUM, or a
resample as SAMP/GRAN/CHOP), play it as notes, a sequence or a strummed chord sequence, modulate it,
stack up to 8 effects, then **RESAMPLE** — the resample becomes the next source.

**Idea worth taking — a sound that stores its own recipe, so it can be rebuilt bit-exactly.** This
is the answer to our "compact preset/sound format" requirement that I did not expect to find:
- *"Every resample keeps its recipe, so each of the 64 bank sounds has a generation tree you can
  branch from or rebuild bit-exactly."* A bank sound is not a blob of audio; it is a node in a tree
  with a recipe, and `SAVE` gives `LOAD / EDIT / REBUILD` on that tree.
- The consequence is a preset format that is small and *auditable*: the recipe is the data, the
  audio is derived. It also means a sound can be regenerated after an engine change instead of
  being silently wrong, and a branch is a cheap variation rather than a copy.
- Chord handling that suits our lead row: chord sequences of 16 chords of up to 8 notes with a BASS
  tone and voicings, chords by degree from the keys (KEY, SCALE, a chord pad with modifiers), and
  `SNAP` puts keys and sequences on the chord that is playing. That is our "quantized to the last
  selected chord" behaviour, arrived at independently.
- A per-track resource rule stated plainly: *"the track in focus holds the resample and the
  buffered effects; the others up to 5 voices each."* Focus gets the expensive path, the rest get a
  cheap one — a concrete way to keep two layers independent inside one budget.
- Tooling worth copying: `tools/fm1_build.sh`, `tools/fm1_remote.py stats|press` (CPU load, late
  buffers, app state, and button/encoder/key presses over USB SysEx), and `make shots` rendering
  every screen to PNG with the firmware's own UI code.

**Licence.** GPL-3.0. Compatible with our GPL-3.0: copy with attribution.

**Last activity.** 2026-11-12 (push).

**Labels.** VERIFIED — read `README.md` in full (status, chord sequences, per-track voice rule,
tooling table). INFERRED for the recipe format's on-flash encoding: the README says the tree lives
in flash and rebuilds bit-exactly, but I did not read the encoder.
