# Desert Island emulator

Build the FM-1 emulator with `DESERT_ISLAND=1 sh tools/emu/build.sh`, then run
`build/host/emu`. For the browser, use
`DESERT_ISLAND=1 sh tools/emu/web/build_web.sh` and serve `build/emu-web/`.
The same environment variable controls both builds. Omit it (or set it to `0`)
for standard ChoralRoot. Build prerequisites and generated headers are described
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

Chord keys play part 0; the lead row plays part 1. The same pitch on both parts
sounds twice and releases independently. PRESETS selects the chord sound;
ALGORITHM selects the lead sound (the existing UI calls part 1 “bass”). Use
GLO + the corresponding selector to change that part's engine. EDIT opens the
chord sound editor; ENV held + EDIT opens the lead editor. Each part keeps its
own sound parameters, level, glide, and FX sends. ENV held + ALGORITHM adjusts
the lead level; the sound editors expose the respective part's level/glide/sends.
ARP toggles chord mute; an ENV tap toggles lead mute. Muting preserves the
other part and each part's level setting. Unmuting resumes keys still held.

OCT- and OCT+ together panic: both parts stop and latch returns off; harmony and
assignments remain. SEQ, PLAY, and REC are inactive in Desert Island. There is
no drum layer, bass sequence, looper, or automatic arpeggiator in its key path.

## Host checks

`sh tests/run_cr_tests.sh` includes every `cr_di_*` host test. The wiring test
uses the real physical-key scanner and asserts actual gated pitches on each
synth part, including assignment, latch, retained harmony, mute, scale changes,
runtime switching, and panic.

`sh tests/cr_di_emu_check.sh` builds flag-OFF and flag-ON Mac emulator binaries,
boots both without persistent emulated storage, and runs a headless physical
key script on the ON binary. It checks exact pitches on both parts, independent
releases, retained lead mapping, latch, runtime switching, panic, and audible
samples. Any build, scenario, or assertion failure exits nonzero. Logs and
scripts are in `build/host/cr_di_*`; binaries are `build/host/emu_di_{off,on}`.
These commands use only the host/emulator.
