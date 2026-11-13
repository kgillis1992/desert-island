# 164 Sardine — `delirioux/sardine`

**What it is.** A live club groovebox with four layers always present — LEAD, CHORD, BASS, DRUMS.
Everything synthesised, no samples; twenty styles; a DJ-style style blend.
**Idea worth taking — the two-colour "armed vs sounding" rule for a layer.**
*"A layer's sound acts at once; its pattern, steps and modifiers (FAST, SLOW, REV, EVERY, THIN,
  EUCLID, SHIFT, LEN, OCT, PLY) wait, in the second colour, until SEQ drops them in on the one."* A
  parameter change is immediate; a *structural* change is quantised and visibly pending. Two colours
  carry the whole state — no menu, no confirmation.
**STYLE MIX** (GLO held) blends into another style like a DJ: *"the bass or kick plays on, the
  rest fades out, the new style fades in around it, in a key next door, at your volumes, the tempo
  gliding along."* Keeping one element and moving everything else, in a neighbouring key, at the
  player's own levels, is a good model for switching chord sets under a held lead.
**Tunes, not loops:** four-bar phrases (A A' B) where bar 3 lifts and bar 4 answers on the root
  and leaves room for the fill; a PART B with its own lines and chords; EVOLVE reworks each part
  while it rests. Phrase-level structure rather than pattern repetition is what makes a generated
  part sound intentional.
Drum rows *"never cut each other off"* — the same guarantee SLOOP's `drum_steal_test.c` enforces
  by test (`009-sloop.md`). Two independent firmwares converged on it, which is a signal.
**Licence.** GPL-3.0 — compatible, copy with attribution; built on Daurade, Tuna and Felucca, so
its attribution chain needs preserving. Activity 2026-11-12.
**Labels.** VERIFIED for the two-colour rule, STYLE MIX, the phrase structure and the drum-row
guarantee — read in `README.md` §"The top ten", §"The layers", §"Tunes, not loops". INFERRED for
how the second colour is rendered: I read the description, not the UI code.
