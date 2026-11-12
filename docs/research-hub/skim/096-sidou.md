# 096 SIDOU — `dsablic/sidou`

**What it is.** A C64 SID machine on the FM-1: two SID chips measured against real chips, a
GoatTracker 2 tracker and STEP sequencer, `.sid` playback. Heavy host tooling — a Rust workspace
with `emu-gate`, `ergo`, `sidou-bench`, `sidou-patch`, `sidou-tests`.
**Idea worth taking — a screen-readability test that runs in CI. We have nothing like it: our UI
is checked by golden renders, not by whether a value is legible at arm's length.**
`host/crates/ergo/tables/readability.txt` is one rule per line, `view | class | pattern`. Class is
  `play` (read while playing — big and contrasty), `glance` (labels, contrast only), `hint`
  (legends: contrast even when dim, never size) or `ignore` (art, credits, boot). Pattern is `any`,
  `hex`, `note`, `value`, `words A,B,C` or `contains TEXT`. First match decides; no match is
  `glance`.
`src/readability.rs` computes the real **contrast ratio** per text run from the palette
  (`contrast_ratio(pal[fg], pal[bg])`) against separate large- and small-text thresholds, plus glyph
  size in millimetres (`glyph_mm`). Failures become findings, severity escalating when a
  `play`-class run fails.
The table reads text from the firmware's own screen grid, so a redesign needs no edit unless it
  adds a view or a name — that is why it survives. Pairs with `116-mope1.md`'s parameter-to-visual
  mapping finding.
**Licence.** GPL-3.0-or-later — compatible, copy with attribution. Activity 2026-11-08. Also
`docs/decisions/0001-test-and-benchmark-harness.md`, and `bench/fm1/` holds on-device benchmark
mains over shared `bench/workload*.c` files.
**Labels.** VERIFIED — read `tables/readability.txt` in full and the first 50 lines plus the
contrast/judging functions of `src/readability.rs`. I did not read `metrics.rs`.
