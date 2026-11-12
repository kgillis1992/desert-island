# 144 Wanderer — `spinnicholas/lvm-wanderer-fm1`

**What it is.** A four-voice event-memory synth from Low Vision Music, designed by a visually
impaired musician: protect an idea as an Anchor, evolve a working copy with Melt and Drift, add a
second layer, reshape with Scatter and Print.

**Idea worth taking — accessibility as a feature list, not a checkbox.** If our screen work ever has
to be legible at arm's length in bad light, this is the reference implementation:
- **Adaptive Zoom** enlarges words to fit and wraps longer values; **Steady numeric Zoom** keeps
  numbers the same size across a parameter's range and across unit changes, so a value does not
  jump size when it crosses from `999` to `1.0K`. That second one is the subtle part and it is
  exactly what a naive "scale to fit" gets wrong.
- **Display hold**: two, five or ten seconds, or hold until dismissed.
- **Cues**: Off / Actions / Full, with a separate level; Full adds *rising/falling switch patterns
  and range landmarks* — audio feedback for state, not just for events.
- A shortcut that does not cost the page: **HOME + EDIT together**, then release both, toggles Zoom
  without leaving the current page.
- *"Four main knobs match the displayed parameters throughout the editor and settings pages"* — the
  knob strip always means what the screen shows, which is the same rule LOOM-8 writes down
  (`086-loom8.md`). Two firmwares, same conclusion.
- The release discipline is worth copying: a named binary, its identity (`FM-1_929`), its size and
  its SHA-256, plus a separate hardware-test record and a software verification report, and an
  explicit note that the published 1.4 keeps the tested binary *"without recompiling or changing its
  embedded version label."*

**Licence.** GPL-3.0. Compatible with our GPL-3.0: copy with attribution.

**Last activity.** 2026-11-07 (push). Note the README says 1.7 RC4 is hardware-tested but *not*
hosted on GitHub yet, so the newest installable release is 1.4.

**Labels.** VERIFIED — read `README.md` §"What is new in 1.4" and the release/verification section.
The hardware-test claims are the author's own records; I did not open them.
