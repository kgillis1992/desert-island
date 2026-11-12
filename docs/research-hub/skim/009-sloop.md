# 009 SLOOP — `isod89/sloop-fm1`

**What it is.** A four-track live groovebox (three synths + drum machine) on Felucca. The most
engineered firmware in the catalogue: ~50 host tests, a golden-render suite, a CPU baseline file.

**Idea worth taking — the RAM budget as a measured, itemised ledger.** `RAM.md` is a branch
document that takes the 96 KiB RAM region down to 58,220 B of 98,304 in five commits, each with a
measured delta, and states which corner cases change. Two mechanisms are directly reusable:
- **A single `main_scratch` struct** for short-lived buffers that are never alive together (storage
  payload, visualiser snapshot, oscilloscope, OTA staging), with the aliasing rules written down:
  main loop only, filled and consumed within one call, never from the audio ISR, never across a
  return to the main loop. `firmware/src/scratch.h`.
- **Read user banks in place through the flash XIP window** instead of mirroring them in RAM; a
  write stages into the project buffer and goes through the normal save path. `storage.c st_xip`,
  `upreset.c up_bank_xip[]`.
Also useful: `.lowram` — 29.5 KB of SRAM below the RAM region that Felucca's map leaves for a
debug build, proved and zeroed at boot like `.pool`. And `tests/drum_steal_test.c`: a per-kit test
that a kick is never cut short by another drum taking its voice (it found 11–13 of 16 kicks cut on
three kits). `tests/cpu_baseline.txt` is a per-engine cost table with a +25 %/+35 % regression gate.

**Licence.** GPL-3.0 (the RAM branch says GPL-3.0-only). Compatible with our GPL-3.0: copy with
attribution. Note the branch is offered as issues, not merged upstream.

**Last activity.** 2026-11-04 (push). RAM/DUALCORE branches dated 2026-10-11.

**Labels.** VERIFIED — read `RAM.md`, `DUALCORE.md`, `tests/drum_steal_test.c`,
`tests/cpu_baseline.txt` in full or in part. The device figures quoted in `RAM.md` are the author's
own measurements, not mine.
