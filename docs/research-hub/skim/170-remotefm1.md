# 170 RemoteFM1 — `Quixotic7/RemoteFM1`

**What it is.** *"The firmware for your firmware so you can run firmwares without installing
firmwares."* RemoteFM1 itself does almost nothing: it forwards every key, button, encoder and the
MASTER pot to a computer, and draws whatever comes back on its LEDs and 240×240 screen. The firmware
under test runs at full speed on the host (`.rfm1` WebAssembly, a native core, or the emulator) and
uses the real FM-1 as its panel. Without a host it is its own instrument (saadet's FM6 DX7, a MIDI
controller, a 16-loop looper, arp, scales).

**Why it matters to us specifically.** Our standing rule for this lane is host tests and emulator
only, never flashing a real device. RemoteFM1 is the one project in the catalogue that turns that
constraint into a *feature*: a firmware can be exercised with real panel hardware and real key
velocity without ever writing flash. For Desert Island it is the difference between "the emulator
says the screen looks right" and "the chord latch behaves correctly under a real finger".

**Idea worth taking — a screen protocol built for a slow link.** Worth reading even if we never use
the remote path, because it is a good design for any screen diffing:
- The screen goes as **16×16 tiles**; only tiles that changed are sent, oldest first, each in the
  smallest of five encodings. *"A typical UI frame is about 2 KB; a full redraw of a busy screen is
  2–10 KB."*
- Over Bluetooth the host paces frames (~5.5 KB/s, at most 20 a second) and reduces tiles to 4
  colours *until the screen is still, then sends them exactly* — degrade while moving, be exact at
  rest. From 0.2.2 the FM-1 keeps the old screen until the new one has fully arrived and then
  switches at once (the TILES `HOLD` flag), so a turning knob shows whole screens rather than a
  half-drawn one.
- The protocol is specified in `docs/PROTOCOL.md` with its constants in `proto/rfm1.h`, and
  `host/build/fm1remote --device --port FM-1 --stats --pattern` tests screens only, with no firmware
  involved. A protocol with a constants header and a screen-only test mode is testable without a
  device.
- Bluetooth has room for the screen *or* the sound, not both; sound over Bluetooth is mono
  22,050 Hz IMA ADPCM (~13.7 KB/s, ~30 dB SNR, ~150–200 ms), off by default. Stating the trade-off
  instead of pretending both fit is the right call.

**Also worth reading.** `firmware/third_party/saadet-fm6/fm6_voice_policy.h` (MPL-2.0, Kerem Kilic):
the FM6 voice lifecycle, where *"allocation and mono key priority belong to the common instrument;
there is no parallel shadow keyboard or voice bank."* Its glide rule is compact and correct-looking:
on note-on, if portamento is on and a previous voice exists, each of the six operators' pitch
targets starts from the previous voice's `porta[]`; on a legato transition the base frequencies
change *without* restarting the operator or pitch envelopes. That is our layer-glide problem solved
in ~20 lines.

**Licence.** MPL-2.0 for RemoteFM1. **Not clean for us**: borrowed files stay MPL-2.0. The
`fm6_voice_policy.h` above is MPL-2.0 too. Read for design; write our own.

**Last activity.** 2026-11-12 (push); 0.3.1 released 2026-10-31, tested on an FM-1 2026-10-28.

**Labels.** VERIFIED — read `README.md` (architecture, screen protocol, Bluetooth trade-off, host
commands) and `fm6_voice_policy.h` in full. INFERRED for the `.rfm1` build pipeline: the README
describes it, I did not read RemoteFM1FW.
