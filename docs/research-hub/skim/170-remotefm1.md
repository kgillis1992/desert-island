# 170 RemoteFM1 — `Quixotic7/RemoteFM1`

**What it is.** RemoteFM1 forwards every key, button, encoder and the MASTER pot to a computer and
draws what comes back on its LEDs and screen. The firmware under test runs at full speed on the
host (`.rfm1` WebAssembly, a native core, or the emulator) and uses the real FM-1 as its panel.
**Why it matters to us — our rule is host tests and emulator only, never flashing a device, and
this is the one project that turns that constraint into a feature.**
A firmware can be exercised with real panel hardware and real key velocity without writing flash:
  the difference between "the emulator says the screen looks right" and "the chord latch behaves
  under a real finger".
Screen protocol built for a slow link: **16×16 tiles**, only changed tiles sent, each in the
  smallest of five encodings — *"a typical UI frame is about 2 KB; a full redraw of a busy screen is
  2–10 KB."* Over Bluetooth the host paces frames and reduces tiles to 4 colours *until the screen
  is still, then sends them exactly*.
From 0.2.2 the FM-1 keeps the old screen until the new one has fully arrived, then switches at
  once (TILES `HOLD`), so a turning knob shows whole screens. Protocol in `docs/PROTOCOL.md`,
  constants in `proto/rfm1.h`, and a `--pattern` mode tests screens with no firmware.
**Licence.** MPL-2.0 — **not clean for us**; borrowed files stay MPL-2.0. Read for design, write
our own. Activity 2026-11-12.
**Labels.** VERIFIED — read `README.md` (architecture, screen protocol, host commands) and
`fm6_voice_policy.h` in full. INFERRED for the `.rfm1` pipeline: I did not read RemoteFM1FW. That
header also holds our layer-glide problem in ~20 lines: on note-on with portamento on, each of six
operators' pitch targets starts from the previous voice's `porta[]`, and a legato transition
changes base frequencies *without* restarting the operator or pitch envelopes.
