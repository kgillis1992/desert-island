# 188 PLAYA — `juan-ms2lab/playa`

**What it is.** A performance firmware built on Optimist: two synth layers on one keyboard
(layered, split, crossfaded), a drum kit with a step sequencer, send effects, 135 presets.

**Idea worth taking — a flash erase that does not stall the audio.** `firmware/hal/fm1_flash_slice.h`
splits a 4 KiB sector erase into short interrupts-off windows using the part's **erase suspend**
command (75h) and resume (7Ah), so the erase no longer runs as one uninterruptible 17.2 ms window
(three audio halves). This is the most concrete "saving a setting must not glitch the sound"
mechanism I found in the whole catalogue, and it is exactly the problem our settings/backup path
has.
- The header documents the datasheet basis with part numbers and section references (P25Q80H §5.4,
  §10.36–10.38: tESL 30 µs max, memory readable while suspended except the sector being erased,
  WIP 0 / SUS1 1 while suspended, and the tERS ≥ 200 µs progress requirement).
- It is **safe on a part that ignores suspend**: if WIP is still 1 after `FLS_SUS_US`, the window
  silences the audio buffer and waits the erase out as before, and reports `FLS_HELD`. After
  `FLS_SLICES_MAX` windows the last one does the same, so an erase that does not progress is never
  left suspended.
- The logic is written against injected primitives (`FLS_NOW`, `FLS_SR1`, `FLS_SR2`, `FLS_ERASE`,
  `FLS_CMD`, `FLS_INVAL`) so `tests/flash_slice_test.c` runs it on a model of the part on the host.
  That is the pattern to copy: hardware timing logic as pure logic over a fake part.
- Everything runs with XIP off, inlined into `.ram_text`: no libcalls, no `.rodata`, no division by
  a variable.

**Also worth reading.** `firmware/hal/fm1_flash_map.h` — the flash map as plain macros with no code
or data, so the RAM flash driver, the storage and the host tests all check the same ranges. It has
`FL_IN`/`FL_HITS` written to avoid the overflow trap that a 1 MiB part's ignored high address bits
create, an explicit `FL_NEVER` list (the stock firmware's SDK VM, BTIF, USR area, key_mac, retired
sectors) and a `FL_STORE_OK` allow-list. Three named layout steps (normal / L1 / S0) generated from
one table.

**Licence.** GPL-3.0-only OR MPL-2.0 (SPDX on the files read). The GPL-3.0 option is compatible
with ours; take the GPL branch, not the MPL one, to keep the tree clean.

**Last activity.** 2026-11-11 (push).

**Labels.** VERIFIED — read `fm1_flash_slice.h` and `fm1_flash_map.h` (headers and map in full).
The 17.2 ms measurement is the repo's own device figure, not mine.
