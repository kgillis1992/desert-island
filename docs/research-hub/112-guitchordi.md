# 112 — GuitChordi (stoogs/guitchordi)

Catalogue entry #112. Hub URL used: <https://thefirmwarehub.com/> (data from
<https://thefirmwarehub.com/catalog.json>, `updated: 2026-11-12 21:02 UTC`).
Repo: <https://github.com/stoogs/guitchordi>. Licence: **GPL-3.0** (hub `lic` field; repo root
`LICENSE` is GPL-3.0-only per `docs/license-audit.md` line 5: "Root combined-project license is
GPL-3.0-only. Full GPL text retained.").

## What it is

A six-string guitar/string instrument simulator for the FM-1: 16 instruments (guitars, harp, bowed
violin, pizzicato cello, bass, dulcimer), 50 chord styles across eleven black-key chord slots, fourteen
guitar tunings, and Freeplay / Strum / Arp performance modes. White keys are string attacks; black keys
select chord slots. [VERIFIED — `README.md`; `docs/firmware-simulator.md`]

Headline features: 294 explicit six-string voicings and 50 distinct eleven-slot style banks generated
at build time from JSON; a three-second SEL hold to lock a chord; per-slot voicing shapes (1–6);
a shared room tail; transposition; versioned settings persistence. [VERIFIED —
`docs/firmware-simulator.md` and `firmware/app.c`]

Honest status note that is itself worth respecting: the README says "**Hardware: tested beta on one
FM-1**" and explicitly separates what was demonstrated from what was not — "Recovery USB enumeration
and a full-flash backup were verified; physical interrupted-write resume and backup restoration remain
untested." [VERIFIED — `README.md`]

## What is genuinely valuable for Desert Island

### 1. The `fw_*` accessor harness — the single best test idea in the catalogue

This is the thing I would take first. `firmware/app.h` (66 lines) exposes the *entire* application
state through a flat, boring, testable C API — no UI, no hardware, no globals leaking:

```c
void fw_boot(void);
void fw_keys(uint32_t mask);
void fw_button(int button, int down);
void fw_encoder(int role, int delta);
float *fw_render(int frames);
uint16_t *fw_frame(void);
uint32_t fw_lights(void);
uint32_t fw_attacks(void);
uint32_t *fw_store(void);
int fw_restore(void);
int fw_slot_pitch(int slot, int string_id);
int fw_voicing(void);
...
```

`firmware/host_test.c` then drives that API with plain `assert()` and no test framework at all. It
boots, advances time in 128-frame blocks (`advance()` at `host_test.c:5–9`), and asserts real
behaviour — boot screen timing, encoder role timeouts, chord lock, voicing changes, and settings
round-trips:

```c
fw_button(7,1);fw_button(7,0);uint32_t shape_save[FW_STORE_WORDS];
memcpy(shape_save,fw_store(),sizeof shape_save);
fixture_boot();memcpy(fw_store(),shape_save,sizeof shape_save);
assert(fw_restore() && fw_slot_voicing(0)==2 && fw_slot_voicing(1)==1);
fw_store()[21]=6;assert(!fw_restore() && fw_slot_voicing(0)==2);
fw_store()[0]=0x474d0004u;assert(fw_restore() && fw_voicing()==0);
```

That last pair is the clever bit: it corrupts a field and asserts the restore *rejects* it, then sets
an old magic and asserts the restore *migrates* it. Testing the rejection path and the migration path
from the same harness is exactly what our `cr_di_*` tests should do for `cr_di_layer_t`.

Desert Island already has `tests/run_cr_tests.sh` and a `cr_di_layer_test`. The gap is that our test
surface is narrower than this one: GuitChordi asserts on *rendered framebuffer* (`fw_frame`), *LED
mask* (`fw_lights`), and *attack count* (`fw_attacks`) — i.e. it tests what the user sees, not just
internal state. Our `cr_di_emu_check.sh` does some of this at the emulator level, but a host-level
`fw_frame`-style accessor would make display regressions catchable without booting the emulator.

### 2. Version-in-magic settings, with per-version validation

`firmware/app.c` uses a 46-word (`FW_STORE_WORDS`) settings array where **the version is encoded in
the magic word itself**: `0x474d0001` through `0x474d000d` (`app.c:348`). `save()` writes
`settings[0] = 0x474d000du` (`app.c:337`), and `fw_restore()` (`app.c:347–375`) validates field by
field, with the *rules themselves* version-dependent:

```c
settings[2] >= (settings[0] >= 0x474d0003u ? (uint32_t)gm_tone_count() : 3u)
settings[3] > 100 || (settings[0] < 0x474d0004u && settings[4] < 10) || settings[4] > 100
if (settings[0] >= 0x474d0005u) for(int i=0;i<11;i++) if(settings[21+i]>=shape_counts[settings[8+i]]) return 0;
```

And migrations are explicit, with comments explaining intent:

```c
if(settings[0]==0x474d0006u) { const int legacy_divisions[]={3,6,9,11,12,14};
    for(int i=0;i<2;i++)rhythm[i][1]=legacy_divisions[rhythm[i][1]]; }
if(settings[0]<0x474d0008u)rhythm[0][3]=10; // Old K4 was humanity; migrate it to globals.
```

Compare with fm1-chord's approach (`settings_persist.c`, separate magic *and* size per generation).
Both work; GuitChordi's is more compact because the version lives in one word and the struct never
changes size. For Desert Island's backup format, the version-in-magic trick plus per-version range
validation is the cheaper of the two, and the "reject out-of-range, don't clamp" policy
(`return 0` rather than fixing the value) is the safer default for a restore path.

### 3. JSON data tables generated into firmware at build time

`web/chords.json` (3556 lines) is a clean, explicit voicing bank:

```json
{ "schemaVersion": 1,
  "stringOrder": ["E","A","D","G","B","e"],
  "slots": ["C","G","D","Am","Em","F","Dm","A","E","G7","B7"],
  "voicings": { "C": [null,48,52,55,60,64], "G": [43,47,50,55,59,67], ... } }
```

`null` means "this string is not played" — an explicit mute, not a zero. `scripts/generate-firmware-bank.py`
compiles `web/chords.json` + `web/styles.json` into the firmware bank at build time. That is exactly
the pattern our "small sound bank with documented provenance" wants: human-readable, reviewable JSON in
the repo, a generator step, and generated C that is never hand-edited. It also makes provenance
auditable — you can diff the JSON, and the generator is the only writer.

### 4. A written licence/provenance audit

`docs/license-audit.md` (45 lines) is a recorded engineering inventory rather than a legal claim, and
it says so: "This is a recorded engineering inventory, not a guarantee about future imports or all
possible legal uses." It records SHA-256 checks of all 33 pinned platform files against an import
manifest, notes that no imported file was edited to add their notices ("adaptations stay in our own
files"), and distinguishes research-only references from copied dependencies ("Melodee/FoMni and other
research-only references are distinguished from copied dependencies").

For our sound bank provenance requirement this is a directly reusable template, and the "adaptations
stay in our own files" rule is good hygiene for a GPL fork.

### 5. A shared C application compiled to both native and WASM

`docs/firmware-simulator.md` describes the architecture: "`firmware/app.c` is a new portable
application layer... The same application source builds into a native host test executable and WASM."
The browser "only forwards input and displays C outputs" — the DSP and app logic are not reimplemented
in JS. That is the same discipline as our emulator, and it is worth noting they got a 240×240 RGB565
framebuffer and key/LED masks through the same C code path.

### 6. Honest measurement culture

`docs/` carries actual measurement JSON (`dsp-measurements.json`, `fm1-build-measurements.json`,
`processor-qualification-results.json`, `rhythm-measurements.json`) and a hardware test log. The README
quotes "peak render 2511 µs, late buffers 0, invalid samples 0" as user-reported stress telemetry. Even
if we do not take the numbers, the habit of recording them next to the claim is worth copying.

## Licence and compatibility

**GPL-3.0-only, compatible with our GPL-3.0 project.** Root licence is GPL-3.0-only
(`docs/license-audit.md` line 5). Note the project vendors third-party code under other licences:
`third_party/clipper-phys/` is MIT (Electrosmith / Emilie Gillet / Leo Kuroshita, per the audit), and
`third_party/fm1-platform/` carries its own `AC79-SDK-LICENSE.txt`. If we lifted anything from those
subtrees we would inherit MIT obligations, not GPL — but the files I recommend above
(`firmware/app.h`, `firmware/app.c`, `firmware/host_test.c`) are the project's own code, so GPL-3.0
applies and borrowing is fine with attribution.

One caution: `third_party/fm1-platform/` is pinned to a specific SDK commit
(`d179b4484759423312073f5fbb232501aa491047` per the audit) and the audit explicitly declines to assert
general permission for other SDK libraries. Do not take anything from that subtree.

## Maturity and activity

- Last push: **2026-10-26**. [VERIFIED — GitHub GraphQL `pushedAt`]
- Stars: 2; hub installs: 98. [VERIFIED — hub catalogue]
- Not archived, not a fork. [VERIFIED — GitHub GraphQL]
- Self-described as a **working beta on one FM-1**, with an explicit list of untested paths
  (interrupted-write resume, backup restoration). [VERIFIED — `README.md`]
- The engineering is unusually disciplined for the star count: licence audit, measurement JSON,
  host tests, a documented simulator. Low adoption, high quality.

## What is NOT worth taking

- **The physical-modelling DSP** (`dsp/engine.c`, `dsp/bow-wave.h`, `third_party/clipper-phys/`).
  Fourteen plucked/bowed string voices is a different instrument from Desert Island's chord+lead
  layers, and the MIT-licensed `phys_dsp.c` would drag in a second licence regime for no benefit.
- **The guitar-specific interaction model.** Eleven chord slots on black keys, six strings on white
  keys, strum/arp modes, fourteen tunings. Desert Island has six assignable chord keys and a 20-key
  quantised lead row; the mapping does not transfer.
- **The 50 chord styles / 294 voicings bank.** Nice data, wrong instrument — those are guitar
  voicings with explicit per-string mutes, not keyboard chord voicings.
- **The Docker/WASM simulator stack.** We already have `tools/emu/` with a host and web build. Adding
  a second simulator architecture would be duplication.
- **`third_party/fm1-platform/`** — pinned SDK sources with unclear downstream permissions; we have
  our own HAL.

## Concrete adoption candidates, with paths

| Idea | Source | Effort |
|---|---|---|
| Flat `fw_*` accessor API over all app state, for host tests | `firmware/app.h:1–66` | medium |
| `assert()`-only host test that drives boot→input→render→store | `firmware/host_test.c:1–45` | small |
| Test the *reject* path and the *migrate* path of settings restore | `firmware/host_test.c` (store/restore block) | small |
| Version encoded in the magic word + per-version range validation | `firmware/app.c:337–375` | small |
| JSON voicing bank compiled to C at build time | `web/chords.json` + `scripts/generate-firmware-bank.py` | medium |
| Explicit `null` = string not played (not zero) | `web/chords.json` | trivial |
| Licence/provenance audit as a recorded inventory | `docs/license-audit.md:1–45` | trivial |
| Assert on rendered framebuffer / LED mask, not just state | `firmware/app.h` (`fw_frame`, `fw_lights`) | medium |
