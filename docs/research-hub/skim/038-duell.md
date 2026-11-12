# 038 DUELL — `oscillr/DUELL`

**What it is.** A bitimbral synth: two complete parts, three ways to play them together (layered, split,
crossfaded), a morph that glides between two versions of every sound, ten engines.
**Idea worth taking — a shared voice pool across two parts, spread over both cores, degrading gracefully. The
closest thing in the catalogue to our chord-layer/lead-layer split.**
*"Both parts play from one shared pool of voices, spread over the chip's two cores: every voice goes to the
  core with more room."* No static partition, no user switch — the allocator decides.
The failure path is the interesting part: *"If the second core does not answer, misreads or stalls, DUELL
  plays on one core for the rest of that session without a break in the music; after a crash or hang that
  involved the second core, the next start uses one core too and the one after tries two again."* A two-strikes
  policy with automatic retry, degrading by losing capacity not sound. Capacity is made honest: each part's
  `AVAILABLE VOICES` shows how many more notes it can play right now, *"and that number is what really plays."*
Two-level gain structure worth copying for our layer mixing: the sound has a **TRIM** (its own loudness, saved
  with the patch) and the mixer a **LEVEL** (the user's volume for the part, which loading a sound does not
  change). That is the separation our independent chord/lead levels need — the difference between "preset
  changed my mix" and not.
`docs/MIDI_MAP_DEFAULTS.csv` generates the CC map (70 direct, 23 locked/input, 35 unused), and the README says
  which parameters are learn-only and why. A generated map beats a hand-kept one.
**Licence.** GPL-3.0 — compatible, copy with attribution; its `NOTICE.md` credits the key velocity/aftertouch
method to Velo, worth following if we take that part. Activity 2026-11-11.
**Labels.** VERIFIED for the shared-pool, degradation, AVAILABLE VOICES and TRIM/LEVEL claims (read in
`README.md` §"Two cores", §"A part has two levels", §"Effects", §"MIDI CC map"). INFERRED for the allocator
internals — I read the description, not the code, so "core with more room" is unverified.
