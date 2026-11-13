# 009 SLOOP — `isod89/sloop-fm1`

**What it is.** Four-track live groovebox (three synths + drums) on Felucca; the most engineered
firmware in the catalogue (~50 host tests, golden renders, a CPU baseline file).

**Idea worth taking — the RAM budget as a measured ledger. `RAM.md` takes the 96 KiB RAM region to
58,220 B of 98,304 in five commits, each with a measured delta and the corner cases it changes.**
**One `main_scratch` struct** for short-lived buffers never alive together (storage payload,
  visualiser snapshot, oscilloscope, OTA staging), with the aliasing rules written down: main loop
  only, filled and consumed within one call, never from the audio ISR. `firmware/src/scratch.h`.
**Read user banks in place** through the flash XIP window instead of mirroring in RAM; a write
  stages into the project buffer and goes through the normal save path (`storage.c st_xip`).
  `.lowram` claims 29.5 KB of SRAM below the RAM region that Felucca's map leaves for a debug build,
  proved and zeroed at boot like `.pool`.
`tests/drum_steal_test.c`: per-kit test that a kick is never cut short by another drum taking its
  voice — it found 11–13 of 16 kicks cut on three kits. `tests/cpu_baseline.txt` gates CPU cost at
  +25 %/+35 %.

**Licence.** GPL-3.0 (RAM branch GPL-3.0-only) — compatible, copy with attribution; the branch is
offered as issues, not merged. Activity 2026-11-04.
**Labels.** VERIFIED — read `RAM.md`, `DUALCORE.md`, `drum_steal_test.c`, `cpu_baseline.txt`.
Device figures are the author's measurements, not mine.
