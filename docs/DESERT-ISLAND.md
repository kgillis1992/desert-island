# Desert Island emulator

Build the FM-1 emulator with `DESERT_ISLAND=1 sh tools/emu/build.sh`, then run
`build/host/emu`. For the browser, use
`DESERT_ISLAND=1 sh tools/emu/web/build_web.sh` and serve `build/emu-web/`.
The same environment variable controls both builds. Omit it (or set it to `0`)
for standard Desert Island. Build prerequisites and generated headers are described
in BUILDING.md under “Host side”; browser builds also require Emscripten.

## Playing and assigning keys

The seven upper keys F3 through B3 have these jobs:

- F3, F#3, G3, G#3, A3, A#3: six independent chord assignments.
- B3 (far right): toggle latch. Latch starts **off**. With latch off, release
  stops the chord. With latch on, release holds it until another chord replaces
  it, latch is switched off, or panic is pressed.

The 20 lower keys C4 through G5 form one ordered lead row. Select an upper
chord first: lower keys ascend from its root through its harmony scale, retaining
that mapping after the upper key is released. With Key Mode enabled, its tonic
and scale supply the lead scale; changes apply to subsequent presses. A held
lead key keeps its pitch until released.

To assign any upper chord key, hold SEL, tap that key, and turn KNOB 1–4 for
root pitch class, chord quality, extension mask, and inversion respectively.
Release SEL to play. The display shows the chord name; emulator logs include
all four values. Assignment fields wrap through their full ranges. Assignments
are kept for this session, including across panic and runtime mode changes;
they are not saved across a restart.

Hold SEL and tap B3 to switch Desert Island off or back on at runtime. Switching
silences both layers and clears latch before changing the key map.

## Two independent sounds

Chord keys play part 0; the lead row plays part 1. They start with FM6 TINE EP
and VA DEEP SUB respectively. PRESETS selects the chord sound; ALGORITHM selects
the lead sound from that part's existing engine sound list (including user sounds).
Sound changes in these lists preserve held voice gates and ages.

Hold **ARP** for chord controls or **ENV** for lead controls. The display prompts
for knobs; turn **SELECT** left for page 1 or right for page 2:

| Page | KNOB 1 | KNOB 2 | KNOB 3 | KNOB 4 |
| --- | --- | --- | --- | --- |
| 1 | Sound | Level | Mute | Glide on/off |
| 2 | Glide time | Delay send | Reverb send | Mute |

Every edit shows the layer, field and value through the message popup. Sound is
a zero-based pool position; levels/sends are 0–127; glide time is 1–127 using the
existing engine time curve. Switches turn on clockwise and off counterclockwise.
A tap of ARP or ENV toggles that layer's mute. Turning controls while held does
not toggle mute on release. Defaults are level 100, mute/glide off, glide time 40,
and delay/reverb sends zero. Glide operates on each part independently.

Mute sets that part's gain to zero, including its sends. It retains the held
voices, so unmuting does not restart their envelopes. Existing shared FX tails
may ring out. Other live edits also retain held notes; keys released while muted
stay released. State is the public plain `cr_di_layers` object of type `cr_di_layer_t`
(`cr_di_layer.h`), with defaults,
get/set and clamp functions. The sound field is a position in the part's engine
pool; the UI clamps it to that pool's current size. This lane does not save state.

OCT- and OCT+ together panic: both parts stop and latch returns off; harmony and
assignments remain. SEQ, PLAY, and REC are inactive in Desert Island. There is
no drum layer, bass sequence, looper, or automatic arpeggiator in its key path.

## Host checks

`sh tests/run_cr_tests.sh` includes every `cr_di_*` host test. The wiring test
uses the real physical-key scanner and asserts actual gated pitches on each
synth part, including assignment, latch, retained harmony, mute, scale changes,
runtime switching, panic, live sound changes without voice restarts, per-part
levels/mute/glide and both FX sends. `cr_di_layer_test` exercises every state
field and its clamps.

`sh tests/cr_di_emu_check.sh` builds flag-OFF and flag-ON Mac emulator binaries,
boots both without persistent emulated storage, and runs a headless physical
key script on the ON binary. It checks exact pitches on both parts, independent
releases, retained lead mapping, latch, runtime switching, panic, and audible
samples, different actual part sounds, and nonzero audio with either part
muted while both layers hold keys. The default binary contains no DI routing
functions or ownership arrays (checked with `nm`). Any build, scenario, or assertion failure exits nonzero. Logs and
scripts are in `build/host/cr_di_*`; binaries are `build/host/emu_di_{off,on}`.
These commands use only the host/emulator.
