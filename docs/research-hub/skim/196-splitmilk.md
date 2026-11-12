# 196 SPLITMILK — `MammothCheese/SPLITMILK`

**What it is.** Two instruments on one keyboard: the lower keys play CHOC, the upper keys play
BERRY, at the same time, each with its own sound, octave, volume and playing mode. A drum machine
and a pad sequencer complete it. Grown out of QUARTET, running on Dinghy.

**Idea worth taking — a split keyboard where each half is a full instrument, including its own
latch.** Our contract gives us six chord keys and a 20-key lead row, which is a split in all but
name. SPLITMILK's model is the closest working example:
- Each half has its own sound, octave, volume *and playing mode* (single notes, one-key chords
  major/minor/7th, octaves, or an arpeggiator). The split point moves to any key.
- **Latch is per-instrument and explicit:** *"hold a chord or an arpeggio, press REC, and let go: it
  keeps playing."* Our far-right key is a latch that is OFF by default; this is the same gesture with
  a different binding, and it confirms that latch-as-a-held-then-armed action is the natural one.
- **Effects are per instrument** (reverb, delay, distortion, chorus, phaser), not global — which is
  what our independent chord/lead FX sends require.
- A wave editor per sound (oscillators, filter, envelope, LFO), 4 save slots, and *"your current
  setup is kept when you switch off"* — the settings-storage behaviour we need, stated as a product
  promise rather than an implementation detail.
- The install section is unusually honest about the storage collision: *"SPLITMILK stores its
  settings and save slots where the original firmware keeps its presets, so without a backup you may
  need to use System → Reset Patches on the original firmware afterwards."* That is precisely the
  class of problem our `052-coralflower.md` magic collision finding is about, and SPLITMILK's answer
  is documentation rather than a distinct magic. We should do better than that.

**Licence.** GPL-3.0. Compatible with our GPL-3.0: copy with attribution. It credits Dinghy,
Felucca, SLOOP, OberVave, the SMK-37 layer and Skiff's loader idea, so its chain is long.

**Last activity.** 2026-11-12 (push).

**Labels.** VERIFIED — read `README.md` in full (highlights, quick start, install/recovery, credits).
INFERRED for the per-half voice allocation: the README does not say how CHOC and BERRY share voices.
