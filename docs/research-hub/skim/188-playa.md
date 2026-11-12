# 188 PLAYA — `juan-ms2lab/playa`

**What it is.** Performance firmware on Optimist: two synth layers on one keyboard (layered,
split, crossfaded), a drum kit with a step sequencer, send effects, 135 presets.

**Idea worth taking — a flash erase that does not stall the audio.
`firmware/hal/fm1_flash_slice.h` splits a 4 KiB sector erase into short interrupts-off windows
using the part's **erase suspend** (75h) and resume (7Ah), so the erase is no longer one
uninterruptible 17.2 ms window (three audio halves).**
Datasheet basis is cited with part and section (P25Q80H §5.4, §10.36–10.38: tESL 30 µs max, memory
  readable while suspended except the sector being erased, WIP 0 / SUS1 1, tERS ≥ 200 µs progress).
**Safe on a part that ignores suspend**: if WIP is still 1 after `FLS_SUS_US`, the window silences
  the audio buffer and waits the erase out, reporting `FLS_HELD`; after `FLS_SLICES_MAX` windows the
  last one does the same, so an erase that does not progress is never left suspended.
The logic runs against injected primitives (`FLS_NOW`, `FLS_SR1`, `FLS_SR2`, `FLS_ERASE`,
  `FLS_CMD`, `FLS_INVAL`) so `tests/flash_slice_test.c` runs it on a model of the part on the host —
  hardware timing logic as pure logic over a fake part.
`firmware/hal/fm1_flash_map.h`: the map as plain macros, so driver, storage and host tests check
  the same ranges. `FL_IN`/`FL_HITS` avoid the overflow trap a 1 MiB part's ignored high address
  bits create; `FL_NEVER` names the SDK VM, BTIF, USR area, key_mac and retired sectors.

**Licence.** GPL-3.0-only OR MPL-2.0 (SPDX on the files read) — take the GPL branch. Activity
2026-11-11.
**Labels.** VERIFIED — read `fm1_flash_slice.h` and `fm1_flash_map.h` (headers and map in full).
The 17.2 ms figure is the repo's own device measurement, not mine.
