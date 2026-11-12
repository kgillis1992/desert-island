# 096 SIDOU — `dsablic/sidou`

**What it is.** A C64 SID machine on the FM-1: two SID chips measured against real chips, a
GoatTracker 2 tracker and STEP sequencer, `.sid` playback. Unusually heavy host tooling: a Rust
workspace with `emu-gate`, `ergo`, `sidou-bench`, `sidou-patch` and `sidou-tests` crates.

**Idea worth taking — a screen-readability test that runs in CI.** `host/crates/ergo/` judges every
captured screen against a declared table of *which text a player actually reads*:
- `tables/readability.txt` is one rule per line: `view | class | pattern`. The class is
  `play` (read while playing: values, notes, names — must be big and contrasty), `glance` (labels,
  contrast only), `hint` (legends: contrast even when dim, never size) or `ignore` (art, credits,
  the boot screen). The pattern can be `any`, `hex`, `note`, `value`, `words A,B,C` or
  `contains TEXT`. The first matching rule decides; nothing matching is `glance`.
- `src/readability.rs` computes the real **contrast ratio** per text run from the palette
  (`contrast_ratio(pal[fg], pal[bg])`) and compares it against separate large-text and small-text
  thresholds, plus a glyph size in millimetres (`glyph_mm`). Failures become findings with a
  severity that escalates when a `play`-class run fails.
- The table reads text from the firmware's own screen grid, so a redesign needs no edit unless it
  adds a view or a name. That is the property that makes it survive.

This is the one test lane in the catalogue we have nothing like: our UI work is checked by golden
renders, not by whether a value is legible at arm's length. It also pairs naturally with the
existing `116-mope1.md` parameter-to-visual mapping finding.

**Also worth reading.** `docs/decisions/0001-test-and-benchmark-harness.md` records the harness
decision itself, and `bench/fm1/` holds on-device benchmark mains (`bench_main.c`, `bench_fx_main.c`,
`bench_scene_main.c`, `bench_slots_main.c`, `bench_song_main.c`) over shared `bench/workload*.c`
files — the same workload measured on the host and on the device.

**Licence.** GPL-3.0-or-later (SPDX on the files read). Compatible with our GPL-3.0: copy with
attribution.

**Last activity.** 2026-11-08 (push).

**Labels.** VERIFIED — read `host/crates/ergo/tables/readability.txt` in full and the first 50 lines
plus the contrast/judging functions of `host/crates/ergo/src/readability.rs`. I did not read the
`metrics.rs` implementations of `contrast_ratio`/`glyph_mm`.
