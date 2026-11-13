# 098 Caravel — `bonszaimusic/caravel`

**What it is.** Independent Felucca fork: four tracks sharing eight voices, a large experiment
tree (action banks, engine-pair morph, home-perf) and a real host test suite.

**Idea worth taking — per-track voice reservations as a single published word. Our contract has
two independent layers that must not starve each other; Caravel solves that in 25 lines.**
`firmware/src/voice_policy.h`: four 4-bit caps packed in one `uint32_t`, sum ≤ 8, `AUTO`/`FIXED`
  in bit 16. `voice_policy_normalize()` rejects any record that is not four caps of 1..5 summing to
  ≤ 8, returning 0 (= AUTO, prepared 2/2/2/2) — a corrupt preference degrades to a safe default.
The header states the concurrency rule: *"One aligned word publishes the complete preference to
  the audio ISR; only that ISR changes voices."* One aligned 32-bit store is the whole handoff.
`docs/voice-reservations.md`: in FIXED, idle reservations stay with their track; new notes,
  release tails, arps and drum hits replace only that track's own voices; CPU overload protection
  can still fade voices. It also records the settings migration (Felucca PER1..PER5 → PER6, AUTO).
`tests/voice_reserve_test.c` covers it. Also `firmware/hal/fm1_flash.h` and the README's UC25HQ80
  note: both flash JEDEC IDs accepted from 0.12.0 (`0x856014` Puya, `0xB36014` UC25HQ80), and it
  says plainly the fix rests on a host test and was not tried on a real UC25HQ80 unit.

**Licence.** GPL-3.0-only (SPDX in the files read) — compatible, copy with attribution, no
`-or-later` relicensing. Activity 2026-11-10.
**Labels.** VERIFIED — read `voice_policy.h` and `docs/voice-reservations.md` in full. "Hardware
acceptance pending" is the repo's own statement.
