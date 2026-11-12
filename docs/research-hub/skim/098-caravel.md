# 098 Caravel — `bonszaimusic/caravel`

**What it is.** An independent Felucca fork: four tracks sharing a budget of eight voices, with a
large experiment tree (action banks, engine-pair morph, home-perf) and a real host test suite.

**Idea worth taking — per-track voice reservations as a single published word.** Our product
contract has two independent layers (chord + lead) that must not starve each other. Caravel solves
exactly that, and the implementation is 25 lines:
- `firmware/src/voice_policy.h`: four 4-bit caps packed in one `uint32_t`, sum ≤ 8, `AUTO`/`FIXED`
  in bit 16. `voice_policy_normalize()` rejects any record that is not four caps of 1..5 summing to
  ≤ 8, returning 0 (= AUTO, prepared 2/2/2/2) — so a corrupt preference degrades to a safe default
  rather than a bad allocation.
- The header comment states the concurrency rule: *"One aligned word publishes the complete
  preference to the audio ISR; only that ISR changes voices."* A single aligned 32-bit store is the
  whole handoff — no lock, no torn read.
- `docs/voice-reservations.md` documents the user-facing semantics: in FIXED, idle reservations
  stay with their track; new notes, release tails, arps and drum hits replace only that track's own
  voices; CPU overload protection can still fade voices.
- `tests/voice_reserve_test.c` covers it, and the doc records the settings migration (Felucca's
  PER1..PER5 → PER6 with AUTO selected).

**Also worth reading.** `firmware/hal/fm1_flash.h` plus the Caravel README's UC25HQ80 note: it
accepts both flash JEDEC IDs (`0x856014` Puya, `0xB36014` UC25HQ80) from 0.12.0, and says plainly
that the fix rests on a host test and was not tried on a real UC25HQ80 unit.

**Licence.** GPL-3.0-only (SPDX headers in the files read). Compatible with our GPL-3.0: copy with
attribution; no `-or-later` relicensing.

**Last activity.** 2026-11-10 (push).

**Labels.** VERIFIED — read `voice_policy.h` and `docs/voice-reservations.md` in full. The
"hardware acceptance pending" status is the repo's own statement.
