# 155 Veffbox — `galfaroth/veffbox`

**What it is.** A resampling sound-design instrument: pick a source (OP4 FM, ANLG, DRUM, or a resample as
SAMP/GRAN/CHOP), play it as notes, a sequence or a strummed chord sequence, modulate it, stack up to 8
effects, then **RESAMPLE** — the resample becomes the next source.
**Idea worth taking — a sound that stores its own recipe, so it can be rebuilt bit-exactly.**
*"Every resample keeps its recipe, so each of the 64 bank sounds has a generation tree you can branch from or
  rebuild bit-exactly."* A bank sound is not a blob of audio; it is a node in a tree with a recipe, and `SAVE`
  gives `LOAD / EDIT / REBUILD` on that tree.
The consequence is a preset format that is small and auditable: the recipe is the data, the audio is derived.
  A sound can be regenerated after an engine change instead of being silently wrong, and a branch is a cheap
  variation rather than a copy.
Chord handling that suits our lead row: 16 chords of up to 8 notes with a BASS tone and voicings, chords by
  degree from the keys (KEY, SCALE, a chord pad with modifiers), and `SNAP` puts keys and sequences on the chord
  that is playing — our "quantized to the last selected chord" behaviour, arrived at independently.
A per-track resource rule stated plainly: *"the track in focus holds the resample and the buffered effects;
  the others up to 5 voices each."* Focus gets the expensive path, the rest a cheap one — a concrete way to keep
  two layers independent inside one budget.
**Licence.** GPL-3.0 — compatible, copy with attribution. Activity 2026-11-12. Tooling worth copying:
`tools/fm1_remote.py stats|press` reports CPU load, late buffers and app state and presses buttons over USB
SysEx; `make shots` renders every screen to PNG with the firmware's own UI code.
**Labels.** VERIFIED — read `README.md` in full (status, chord sequences, per-track voice rule, tooling
table). INFERRED for the recipe format's on-flash encoding: the README says the tree lives in flash and
rebuilds bit-exactly, but I did not read the encoder.
