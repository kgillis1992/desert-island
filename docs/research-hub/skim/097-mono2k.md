# 097 MONO2K — `InigoHernandez/mono2k`

**What it is.** A Monomachine-style six-track synth: six mono machines, a 64-step sequencer with
parameter locks, trig conditions and ratchets, a lofi bus, on a 1-bit screen.

**Idea worth taking — a screen grid written down as a contract, with a text audit that enforces
it.** Our UI work has no such document, and this is the cheapest one to copy:
- `docs/screen-grid.md` fixes the 240×240 layout as bands with exact row ranges: header 0–15,
  knobs 16–59, a dotted rule at 60, stage 64–199, steps 204–223, footer 224–239. *"Every position,
  size, gap and text baseline is a multiple of 4"*, content keeps 4 px from the sides, `[4, 236)`.
- Type is specified as a ladder, not a size: two fonts (`F_S` x2, capitals 10 rows; `F_L` x3,
  capitals 15 rows), one weight on a 1 px grid, strokes 1 px and 3–5 wide, and `fit_font` steps down
  when a string does not fit. Glyphs are stored at native size (a byte a row) and widened as drawn
  (`FONT_Z2`, `FONT_Z3`) — *"every design pixel a 2×2 or 3×3 block, never a half pixel"*.
- The font is a real licensed asset with its provenance recorded: the owner's `mono2k-font.otf`
  (FontStruction "Elektron Pixel Font" by savingaurora, CC BY-SA 3.0, adapted), with the licence and
  readme beside it, and the generated bitmaps under the same licence. `tools/gen_font.py` holds each
  glyph to the font rendered at 16 and 24 px, pixel for pixel.
- *"The host's text audit enforces the rules below."* That is the part we lack: the grid is not a
  style guide, it is checked.

**Also worth reading.** `firmware/fm1/gen/sense_tables.h` with `tools/fm1/gen_sense.py` — key
force-sensing calibration as a generated table, and `firmware/fm1/src/sense.c` as the state machine
(open / touched / down / lifting). `move/test/bench.c` is a host bench for the screen code.

**Licence.** GPL-3.0. Compatible with our GPL-3.0 for the code. **The font is CC BY-SA 3.0**, which
is *not* compatible with our GPL-3.0 tree — do not copy the font or its bitmaps; copy the grid
discipline and generate our own font.

**Last activity.** 2026-11-09 (push).

**Labels.** VERIFIED — read `docs/screen-grid.md` (grid bands, type ladder, font provenance) and the
README's status section. I did not read `m2k_gfx.c` or the audit implementation.
