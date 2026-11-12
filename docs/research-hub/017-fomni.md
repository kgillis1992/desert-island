# 017 — FoMni (charlesvestal/fm1-fomni)

Catalogue entry #17. Hub URL used: <https://thefirmwarehub.com/> (data from
<https://thefirmwarehub.com/catalog.json>, `updated: 2026-11-12 21:02 UTC`).
Repo: <https://github.com/charlesvestal/fm1-fomni>. Licence: **GPL-3.0** (hub `lic` field; sources carry
`SPDX-License-Identifier: GPL-3.0-only`).

**Already studied in depth — short entry, noting only what is new.**

## What it is

An OM-84-style chord harp. Three sections as on the Omnichord: HARP (16 strings, one per white key,
each playing a tone of the current chord folded into an F#..F window), CHORD (the triad plus bass,
held or played by the rhythm), and RHYTHM (ten OM-84 rhythms). Nine chord types, all triads — "a 7th
drops its fifth, as on the Omnichord". [VERIFIED — `firmware/src/dsp/omni.h:2–12, 20–21`]

## What is new since the earlier study

1. **The strumplate window logic is documented precisely and is worth re-reading.** `omni.h:4–7`:
   "Each plays a tone of the current chord: the tones folded into an F#..F window, root / third /
   fifth, five windows up, a root on top (the OM-84 / OM-108 strumplate, extended down one octave to
   fill 16 keys)." That is a concrete, testable rule for mapping a chord's three tones across 16
   physical keys — directly comparable to our 20-key lead row, which instead walks the *scale* upward
   from the chord root. Two different answers to the same layout question; ours is scale-based, theirs
   is chord-tone-based with octave folding. [VERIFIED — `omni.h:4–7`]

2. **A clean audio-thread command pattern.** `omni.h:15–18`: "`om_render()` runs in the audio
   interrupt. Everything else posts commands (`om_cmd`), which the render drains at the start of a
   block; the state below marked (UI) is written by the render and only read elsewhere." A single
   command queue drained at block boundaries, with an explicit ownership annotation on every field.
   Our `cr_di_*` layer state is a plain public struct (`cr_di_layer_t`) with get/set/clamp — simpler,
   but it does not document which side owns which field. The `(UI)` annotation convention is a cheap
   improvement. [VERIFIED — `omni.h:15–18`]

3. **Generated tables from a CC0 upstream, with the importer checked in.** `omni.h:10–12`: "The waves,
   envelopes and rhythm patterns follow Chordian (Jan125/pb.chordian, CC0), an OM-84 emulator;
   `dsp/om_data.h` and `dsp/om_drums.h` are generated from it (`tools/import_chordian.py`)." This is
   the cleanest provenance story in the catalogue: CC0 upstream, named source, checked-in importer,
   generated headers. Compare HERA (`090-hera.md`), whose data is transcribed from a proprietary
   manual. If our sound bank needs a precedent for "documented provenance", this is the one to cite.
   [VERIFIED — `omni.h:10–12`]

4. **Recent activity** (all after the earlier study):
   - 2026-11-08 — `fm1_rescue` documents how to reach update mode on an FM-1 that boots normally.
   - 2026-11-05 — M-UPGRADE 3.11 compatibility: "`ota.c` answers its handshake with the identity's
     name". Firmware-identity handshaking is a recurring theme across the catalogue (see CORD's
     reserved-range note in `191-cord.md`).
   - 2026-11-05 — support for the UC25HQ80 flash part, after `fm1-base#35`.
   - 2026-10-31 — the screen reader (`announce.c`, `gen_words.py`) moved to `fm1-base` as its one copy
     under MPL-2.0.
   - 2026-10-31 — releases now built and attested by `zvenson/fm1-build@v1`.
   [VERIFIED — `gh api repos/charlesvestal/fm1-fomni/commits`]

   The flash-part support and the identity handshake are the two items that could matter to us: if the
   FM-1 ships with more than one flash chip, our settings/backup code needs to cope with both.

## Verdict (unchanged)

Not a source of chord-engine code for us — it is a triad-only Omnichord emulation with a fixed
16-string strumplate, whereas Desert Island needs six freely assignable chords and a scale-quantised
lead row. Its value is (a) the CC0-provenance precedent, (b) the audio-thread command-queue pattern,
and (c) the strumplate window rule as a contrasting design to our lead row.

## Concrete adoption candidates

| Idea | Source | Effort |
|---|---|---|
| `(UI)` ownership annotation on shared state fields | `firmware/src/dsp/omni.h:15–18` | trivial |
| CC0 upstream + checked-in importer + generated headers as a provenance precedent | `firmware/src/dsp/omni.h:10–12`, `tools/import_chordian.py` | reference |
| Check whether our flash/settings code handles both known FM-1 flash chips | commit 2026-11-05 | medium |
