# 109 Monohull — `markterm/monohull`

**What it is.** A monosynth: one voice with no per-voice compromises, analogue-modelled oscillators
and five filters, unison, chorus, delay, reverb, on the pi32v2. `docs/spec.md` is 62 KB of design
with references and measurements — the most rigorous engineering document in the catalogue.

**Idea worth taking — a load-estimating scheduler that spends spare cycles on extras and sheds
them before they can glitch.** Directly applicable to our two-layer budget:
- **Measure, don't guess:** TIMER4 (24 MHz) timestamps the start and end of each 128-frame render,
  and the firmware keeps a *fast-attack, slow-release* estimate of the load (worst of the last
  ~1 s). The asymmetry matters: react instantly to a spike, recover slowly.
- **A priority ladder with hysteresis:** extras run in order (unison voices, stereo second filter,
  chorus, delay/reverb, filters at 4×) while load stays under 70 %; 4× is tried only below 55 %
  (35 % with stereo filters). A level that passes 80 % is dropped and stays off until the patch
  changes; the window just after a change drops only past 90 %, because it carries the change's own
  settling and one spike must not cascade. That two-threshold rule is the part most implementations
  get wrong.
- **Never audible:** extras change only between notes or with a 20 ms crossfade. A patch stores
  what it *asks* for; the LCD shows when the scheduler gives it less (`UNISON 5/7`).
- **Last resort:** above 90 % with every extra off, the filter ladder drops to its cheap solve
  until the next note-off, and the screen says `EFFICIENT (LOAD)`. *"Better a small change in drive
  character than a dropout."*
- **Core 1 only after a check:** used only once Felucca's `fm1_cpu1.h` check passes, because some
  units misread RAM on core 1 (`fm1-emu --flaky-core1` reproduces it). If it misses a deadline the
  work moves back to core 0 and stays there.

**Also worth reading.** §5 is a per-block instruction budget table against 5,440 cycles/sample per
core, with `[M]`/`[E]` provenance per row and an explicit "measure on hardware before tuning"
list — the same discipline as `060-frodhes.md`, applied to a different problem. §7 ("being cheap to
emulate") is a rare explicit treatment of emulator cost as a design constraint.

**Licence.** GPL-3.0. Compatible with our GPL-3.0: copy with attribution.

**Last activity.** 2026-10-26 (push).

**Labels.** VERIFIED — read `docs/spec.md` §5–§7 (the budget, the scheduler, the emulation note) and
the hardware table. The cycle figures are the author's estimates, and the document says so itself;
I did not verify them.
