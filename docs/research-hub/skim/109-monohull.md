# 109 Monohull — `markterm/monohull`

**What it is.** A monosynth: one voice with no per-voice compromises, analogue-modelled oscillators and five
filters, unison, chorus, delay, reverb, on the pi32v2. `docs/spec.md` is 62 KB of design with references and
measurements — the most rigorous engineering document in the catalogue.
**Idea worth taking — a load-estimating scheduler that spends spare cycles on extras and sheds them before
they can glitch.**
**Measure, don't guess:** TIMER4 (24 MHz) timestamps the start and end of each 128-frame render, and the
  firmware keeps a *fast-attack, slow-release* estimate of the load (worst of the last ~1 s). React instantly to
  a spike, recover slowly.
**A priority ladder with hysteresis:** extras run in order (unison voices, stereo second filter, chorus,
  delay/reverb, filters at 4×) while load stays under 70 %; 4× only below 55 % (35 % with stereo filters). A
  level that passes 80 % is dropped until the patch changes, but the window just after a change drops only past
  90 % — one spike must not cascade. That two-threshold rule is what most implementations get wrong.
**Never audible:** extras change only between notes or with a 20 ms crossfade; the LCD shows when the
  scheduler gives less (`UNISON 5/7`). Above 90 % with every extra off, the ladder drops to its cheap solve
  until the next note-off and says `EFFICIENT (LOAD)` — *"better a small change in drive character than a
  dropout."*
**Core 1 only after a check:** used only once Felucca's `fm1_cpu1.h` check passes, because some units misread
  RAM on core 1 (`fm1-emu --flaky-core1` reproduces it); a missed deadline moves the work back to core 0 for
  good.
**Licence.** GPL-3.0 — compatible, copy with attribution. Activity 2026-10-26.
**Labels.** VERIFIED — read `docs/spec.md` §5–§7 and the hardware table. The cycle figures are the author's
estimates and the document says so; I did not verify them.
