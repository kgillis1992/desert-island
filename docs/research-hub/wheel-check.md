# WHEEL: what it actually is in this firmware

**Branch:** `agent/perch-bonus-wheel-check` (from the Desert Island integration branch)
**Date:** 2026-11-12
**Method:** `grep -rin 'wheel' firmware/ docs/ README*` — 321 hits across 53 files. Every claim below was
checked by opening the file at the cited line. No firmware code was changed.

**Labels:** `VERIFIED` = read directly in the cited file:line. `INFERRED` = a conclusion drawn from verified
facts but not itself stated in the source.

---

## The answer

**WHEEL is a sound engine, not an organ stop, not a hardware wheel, and not a wheel-based synthesis method.**

It is a **tonewheel-style additive organ** — a software emulation of a Hammond-style drawbar organ, and the
`WHEEL` in its name refers to the **tonewheels** of that instrument, not to a pitch/mod wheel and not to a
physically modelled rotating wheel.

`VERIFIED` — `firmware/src/eng_wheel.c:3`:

```
/* WHEEL: a tonewheel-style additive organ. Felucca's own design.
```

So the question "is it an organ" has a plain answer: **yes, it is an organ.** It is not a wheel-based sound
engine in the sense of physical modelling (no rotating-wheel resonator, no motor, no mechanical model). The
"wheels" are conceptual: nine free-running sine partials standing in for the tonewheel generator's nine
drawbar footages.

`VERIFIED` — `firmware/src/eng_wheel.c:3-10` describes the nine partials at the classic drawbar footages
(16', 5 1/3', 8', 4', 2 2/3', 2', 1 3/5', 1 1/3', 1'), each with a level 0..8 at about 3 dB a step, one
free-running integer phase per partial, and a fold-back above ~6 kHz.

---

## The critical disambiguation

`wheel` appears in this tree in **five unrelated senses**. Three of them are nothing to do with the engine.
Conflating them is the obvious way to get this wrong, so they are separated explicitly.

| # | Sense | What it is | Verdict |
| --- | --- | --- | --- |
| 1 | **`WHEEL`** (uppercase, engine) | Engine 7, a tonewheel-style additive organ | **The organ. This is the answer.** |
| 2 | `wheel[2]` / `cr_smk_wheel*` (lowercase, hardware) | The SMK-37's physical pitch and mod wheels | Hardware input, not an engine |
| 3 | `P5_WHEEL_*` / `wheel[]` in P5 | The Prophet-5's wheel **modulation source** (an LFO+noise signal) | A mod source inside another engine |
| 4 | `WHEEL` in FM6's CTRL page | DX7-style wheel controller range/destination | A controller param inside FM6 |
| 5 | `LCZ_WHEEL` in CZ-1 | A CZ-1 patch field (wheel sensitivity) | A patch field inside CZ-1 |

Senses 2–5 are all the *hardware controller* meaning. Only sense 1 is the engine.

`VERIFIED` — sense 1 vs sense 2 are different identifiers in different files: `ENG_WHEEL` /
`WHEEL_PRESETS` / `drw_*` (`eng_wheel.c`) versus `fm1_in.wheel[]` (`hal/smk_input.h:150`) and
`cr_smk_bend` / `cr_smk_modw` (`cr_out.c:267-268`).

---

## Part 1 — WHEEL the engine (VERIFIED)

### Registration and identity

| Claim | Evidence | Label |
| --- | --- | --- |
| Engine index is 7 | `firmware/src/engines.c:129` — `&ENG_WHEEL, /* 7 */` | VERIFIED |
| Display name is the string `"WHEEL"` | `firmware/src/eng_wheel.c:291` — `.name = "WHEEL"` | VERIFIED |
| Name appears in the engine-name table at index 7 | `firmware/src/params.c:34` — `N_ENGNAME[]` = `{..., "TRIO", "WHEEL", "GRAIN", ...}` | VERIFIED |
| Shown in the picker after PROPHET, before GRAIN | `firmware/src/engines.c:171-175` — `ENGINE_ORDER` has `ENGI_PROPHET`, then `7, /* WHEEL */`, then `8` | VERIFIED |
| It is a live, selectable engine (not retired) | `firmware/src/engines.c:129` is a real `&ENG_WHEEL`, not `&ENG_GONE`; the retired slots 0–6, 9–11 are `&ENG_GONE` | VERIFIED |
| It is compiled in unconditionally | `firmware/src/engines.c:9` — `#include "eng_wheel.c"` sits outside every `#if FELUCCA_*` guard | VERIFIED |
| Source is 309 lines | `wc -l firmware/src/eng_wheel.c` → 309 | VERIFIED |

### What the DSP actually does

| Claim | Evidence | Label |
| --- | --- | --- |
| Nine sine partials per voice | `eng_wheel.c:35` — `#define DRW_NP 9`; `eng_wheel.c:141` loops `k < DRW_NP` | VERIFIED |
| Partials are at drawbar footages via shift-and-add ratios | `eng_wheel.c:72-85` — `drw_ratio()`: `x>>1` (16'), `x+(x>>1)` (5 1/3'), `x`, `x<<1`, `x*3`, `x<<2`, `x*5`, `x*6`, `x<<3` | VERIFIED |
| Above ~6 kHz a partial folds down an octave | `eng_wheel.c:36` — `DRW_FOLD 584366000u`; `eng_wheel.c:224-225` — `while (x > DRW_FOLD_LIM[k]) x >>= 1;` | VERIFIED |
| Each partial has a free-running phase, spread at note-on | `eng_wheel.c:192-193` — `V->ph[k] = (k * 0x9E3779B9u) ^ (vi * 0x7F4A7C15u);` | VERIFIED |
| Drawbar level 0..8 maps to Q15 at ~3 dB a step | `eng_wheel.c:40` — `DRW_LV[9] = {0, 2920, 4125, 5827, 8231, 11627, 16423, 23198, 32767}` | VERIFIED |
| 16 named registrations, one digit per bar | `eng_wheel.c:43-61` — `N_DRW_REG[]` (FLUTE … FULL) and `DRW_REG[16][10]` | VERIFIED |
| Soft normalisation so full bars do not stack to clipping | `eng_wheel.c:146-149` — `norm = (2u * 39322u * 32768u) / (s + 49152)` | VERIFIED |
| Percussion: decaying partial on 2nd (4') or 3rd (2 2/3'), single-trigger | `eng_wheel.c:151-153`; `eng_wheel.c:197` — `V->perc = held ? 0 : 32767;` | VERIFIED |
| With PERC on, the 1' bar is silenced | `eng_wheel.c:141` — `perc && k == DRW_NP - 1u ? 0 : ...` | VERIFIED |
| Key click: high-passed noise burst, half level at release | `eng_wheel.c:22`; `eng_wheel.c:252-254` — `V->clk = 16384;` on gate release | VERIFIED |
| Per-voice tanh overdrive | `eng_wheel.c:23`; `eng_wheel.c:273-275` — `softclip(...)` | VERIFIED |
| Rotary speaker: two rotors split at ~800 Hz, SLOW/FAST with ramps | `eng_wheel.c:37` — `DRW_XOVER 77915000u`; `eng_wheel.c:89-92` — `DRW_ROT_SPD[2][3]`; `eng_wheel.c:227` — `r = inc < DRW_XOVER;` | VERIFIED |
| Rotor gives both amplitude and Doppler pitch modulation | `eng_wheel.c:170-171` — `T->am[k]` and `T->fm[k]` | VERIFIED |
| Rotor is folded into per-block gains, no per-sample cost | `eng_wheel.c:24-27` (comment) and `eng_wheel.c:227-228` (code) | VERIFIED |
| Per-part work runs once per block via the engine's `block` hook | `eng_wheel.c:308` — `.block = wheel_block`; called from `firmware/src/voice.c:1032` — `if (e->block) e->block(t);` | VERIFIED |
| Five factory presets | `eng_wheel.c:281-288` — FULL ORGAN, JAZZ PERC, GOSPEL, SOFT FLUTE, ROCK DRIVE | VERIFIED |
| Eight editable parameters | `eng_wheel.c:293-302` — REG, SUB, BODY, TOP, PERC, CLICK, DRV, ROTR | VERIFIED |
| Two page titles, `BARS` and `TONE` | `eng_wheel.c:292` — `.page_title = {"BARS", "TONE"}` | VERIFIED |
| Four knob assignments | `eng_wheel.c:307` — `.knob = {P_E0, P_E4, P_E6, P_E7}` (REG, PERC, DRV, ROTR) | VERIFIED |

### State and storage

| Claim | Evidence | Label |
| --- | --- | --- |
| Per-part state lives in the shared `eng_state` union | `firmware/src/engines.c:43` — `drw_part_t wheel;` inside the union | VERIFIED |
| The accessor returns NULL for a part with no state, and the engine then stays silent | `firmware/src/engines.c:53-56` — `drw_of()` returns `0` when `part >= ENG_STATE_NPART`; `eng_wheel.c:136-137` and `eng_wheel.c:185-186` return early on `!D` | VERIFIED |
| WHEEL has **no** deep patch store (unlike VA/FM6/CZ-1/FM TONE) | `docs/DEVICE-MANAGER.md:112-113` — "VA, FM6, CZ-1 and FM TONE carry their patches; WHEEL's are records (the sound is the record's values)" | VERIFIED |
| WHEEL has no deep patch store | `docs/HISTORY.md:710` — "`quad_store.c` (32 x 80 B, ...); WHEEL (and the retired engines) have none" | VERIFIED |
| Favourites reserve 2 bytes for WHEEL (5 presets) | `firmware/src/cr_favs.c:67` — `{7, 2}, /* WHEEL: 5 presets */` | VERIFIED |
| Settings keep a fixed pool-position slot 8 for WHEEL | `firmware/src/cr_settings.h:259` — "8 WHEEL, 9 PHYS, 10 NOISE" | VERIFIED |
| WHEEL is not modulatable in the editor matrix | `docs/EDITOR.md:657` — "WHEEL (A4) `not modulatable`" | VERIFIED |

### The one thing that looks like a contradiction (resolved)

The manual gives WHEEL five editor groups including `LFO` and `MOD` (`docs/MANUAL.md:1772-1782`), but
`ENG_WHEEL.edit` only declares eight parameters and no LFO/MOD entries. Not a contradiction: those pages are
the **platform's generic pages**, not the engine's own.

`VERIFIED` — `docs/EDITOR.md:157-168`: the section "Engines without deep pages (WHEEL; …)" lists OSC and FILT
as the engine's two `edit8` rows, then ENV, LFO and MOD as the platform's fixed pages
(`P_ATK P_DEC P_SUS P_REL`, `P_LRATE P_LWAVE P_LD_PIT P_LD_FLT`, and four fixed MOD routes).
`VERIFIED` — `firmware/src/cr_edit.c:1359-1360` — "an engine without deep pages: the platform's ENV and LFO
(WHEEL)".

So the manual's LFO/MOD rows for WHEEL are real UI, but they are not implemented in `eng_wheel.c`.

---

## Part 2 — the hardware wheels (VERIFIED, NOT the engine)

These are the SMK-37's physical pitch and mod wheels. They are a separate subsystem and have nothing to do
with engine 7.

| Claim | Evidence | Label |
| --- | --- | --- |
| Two wheel inputs exist in the input HAL | `firmware/hal/smk_input.h:150` — `uint16_t wheel[2], pedal, batt;` | VERIFIED |
| They arrive on mux C addresses 4 and 5 | `firmware/hal/smk_input.h:100` — "4, 5 wheels; 6 pedal; 7 battery" | VERIFIED |
| Raw readings are smoothed by a 4-tap IIR | `firmware/hal/smk_input.h:560` — `fm1_in.wheel[a - 4u] = ... + ((int32_t)raw - ...) / 4);` | VERIFIED |
| Wheel 0 is pitch, wheel 1 is mod | `firmware/src/cr_ui.c:6706` — "mux C addresses 4 = pitch, 5 = mod" | VERIFIED |
| The pitch wheel self-calibrates, with a dead band and a slowly drifting centre | `firmware/src/cr_ui.c:6710-6746` — `cr_smk_wheels()`, `DEAD = 12`, `rest > 200` drift | VERIFIED |
| Pitch becomes a 14-bit bend; mod becomes 0..127 | `firmware/src/cr_ui.c:6741-6746` | VERIFIED |
| The audio ISR plays them once a block | `firmware/src/cr_out.c:269` — `cr_smk_wheel_block()`; called at `cr_out.c:1190` | VERIFIED |
| Pitch bends both parts; mod is a 5.5 Hz vibrato plus the MODW source | `firmware/src/cr_out.c:263-266` (comment) | VERIFIED |
| Both are also sent out as MIDI pitch bend and CC 1 | `firmware/src/cr_out.c:284` (pitch bend) and `:292` (CC 1) | VERIFIED |
| They are read in the UI idle loop, not the audio path | `firmware/src/main.c:484` — `cr_smk_wheels();` | VERIFIED |
| They are exposed for debugging | `firmware/src/console.c:406-407` — `con_kv("wheel0", ...)`, `con_kv("wheel1", ...)` | VERIFIED |
| MIDI CC 1 is called the mod wheel in the track struct | `firmware/src/core.h:518` — `uint8_t mw, at; /* CC1 mod wheel, channel aftertouch */` | VERIFIED |

**Why this matters:** if someone greps `wheel` and finds `cr_smk_wheels`, they may conclude WHEEL is a
hardware feature. It is not. The hardware wheels are an input device; WHEEL is an engine. The two share a
word and nothing else.

---

## Part 3 — the other three senses (VERIFIED, NOT the engine)

### Prophet-5's wheel modulation source

| Claim | Evidence | Label |
| --- | --- | --- |
| P5 has a "wheel" modulation source with five destinations | `firmware/src/prophet_patch.c:19-20` — `P5_WHEEL_MIX, P5_WHEEL_FREQ_A, P5_WHEEL_FREQ_B, P5_WHEEL_PW_A, P5_WHEEL_PW_B, P5_WHEEL_FILTER` | VERIFIED |
| It is an LFO waveform mixed with noise, scaled by an amount | `firmware/src/eng_prophet_test.c:408-414` — `p5_mod_samples()`, `w = ...lfo_wave(...)*(1-mix) + noise*mix`, then `* amount` | VERIFIED |
| It is computed once per part per block, shared by all voices | `eng_prophet_test.c:406-407` (comment) and `:414` — `s->wheel[i] = (int16_t)w;` | VERIFIED |
| It drives pitch through an exponential cents ratio | `eng_prophet_test.c:405` — `P5_WHEEL_PITCH_Q14 12834 /* 235/1200 octave per 16384 */` | VERIFIED |
| The editor calls this page `WHEEL` / `WHEEL+` | `eng_prophet_test.c:1114-1115` | VERIFIED |

This is the closest thing in the tree to a "wheel-based sound engine", and it is still not one: it is a
modulation source inside the PROPHET engine, named after the Prophet-5's hardware mod wheel.

### FM6's wheel controller

| Claim | Evidence | Label |
| --- | --- | --- |
| FM6 has a `WHEEL` parameter with a destination | `firmware/src/eng_fm6.c:1338` — `FD_("WHEEL", F_INT, 0, 99, 99)` and `FD_N("W.DST", ...)` | VERIFIED |
| It is one of four controllers: wheel, foot, breath, aftertouch | `firmware/src/eng_fm6.c:519` — `for (k = 0; k < 4u; k++) /* wheel, foot, breath, aftertouch */` | VERIFIED |
| Each maps to pitch / amp / both by a destination bitfield | `firmware/src/eng_fm6.c:520-525` — `if (tg & 1u) c->pmod = ...; if (tg & 2u) c->amod = ...` | VERIFIED |
| Default range is 99 (full) | `eng_fm6.c:1338` — default arg `99` | VERIFIED |

### CZ-1's wheel field

| Claim | Evidence | Label |
| --- | --- | --- |
| CZ-1 has a patch field `LCZ_WHEEL` | `firmware/src/cz_legacy.h:8` — `LCZ_BEND, LCZ_WHEEL, LCZ_ATV, LCZ_ATA,` | VERIFIED |
| It sits among the function settings | `firmware/src/cz_edit.h:8` — "Function settings (bend, wheel, aftertouch, portamento, glide, chorus)" | VERIFIED |

`INFERRED` — `LCZ_WHEEL` is a wheel-sensitivity patch field, by analogy with the adjacent `LCZ_BEND`,
`LCZ_ATV` and `LCZ_ATA` (bend, aftertouch vibrato, aftertouch amount) and with the CZ-1's documented function
settings. I did not find the code that consumes `LCZ_WHEEL` in this tree, so its exact scaling is unverified.

---

## Part 4 — what the docs say (VERIFIED)

| Claim | Evidence | Label |
| --- | --- | --- |
| The manual calls it "a tonewheel organ with nine drawbars" | `docs/MANUAL.md:1389` | VERIFIED |
| The manual lists it with 5 factory presets | `docs/MANUAL.md:1389` | VERIFIED |
| The manual gives it OSC/FILT/ENV/LFO/MOD groups | `docs/MANUAL.md:1772-1782` | VERIFIED |
| The manual documents its MIDI CC map | `docs/MANUAL.md:2277-2288` | VERIFIED |
| README lists WHEEL among the seven engines | `README.md:137` | VERIFIED |
| README does not describe what WHEEL is | `README.md:133-139` — it describes FM6, FM TONE, VA, CZ-1, P5 and GRAIN, then names WHEEL with no gloss | VERIFIED |
| The editor doc says WHEEL has no deep pages | `docs/EDITOR.md:157` | VERIFIED |
| The device manager shows a WHEEL tab | `docs/DEVICE-MANAGER.md:30-31` | VERIFIED |
| The sound table lists WHEEL as engine 7 | `docs/SOUNDS.md:110` | VERIFIED |
| The preset doc gives WHEEL 5 presets | `docs/PRESETS.md:20` | VERIFIED |
| History records the owner considering removing it, and keeping it | `docs/HISTORY.md:683-685` — "On the fence about removing wheel, keep it for now." | VERIFIED |
| History records a request not to add preset slots to WHEEL | `docs/HISTORY.md:692` — "don't add more preset slots to Wheel, 6 is plenty" | VERIFIED |
| The FX doc measures WHEEL sounds against the limiter | `firmware/src/fx.c:98` and `docs/INTEGRATION.md:1266` | VERIFIED |

`VERIFIED` — `docs/HISTORY.md:683-685` also records that the engine was nearly cut in 0.18 alongside PHYS,
and was kept. That is the only place in the tree where anyone questions whether WHEEL should exist.

---

## Part 5 — direct answers

**Is WHEEL an organ?** Yes. `VERIFIED` — `eng_wheel.c:3` says "a tonewheel-style additive organ"; the code
implements nine drawbar partials, 16 registrations, percussion, key click, overdrive and a rotary speaker.
`docs/MANUAL.md:1389` says "a tonewheel organ with nine drawbars".

**Is WHEEL a wheel-based sound engine?** No, not in the physical-modelling sense. There is no rotating wheel,
no motor, no mechanical resonator anywhere in `eng_wheel.c`. The name refers to the tonewheel *generator* of
the organ being emulated, and the implementation is additive synthesis of nine sine partials.
`VERIFIED` by reading all 309 lines: the only oscillators are `SINE[ph >> 22]` table lookups
(`eng_wheel.c:238`, `:245`) plus a noise generator for the key click (`eng_wheel.c:262-268`).

**Is WHEEL a hardware feature?** No. That is a different subsystem (`fm1_in.wheel[]`, `cr_smk_wheels`,
`cr_smk_wheel_block`). See Part 2.

**Is WHEEL a preset bank or a mode?** No. It is an engine with its own preset pool, selected like any other
engine. `VERIFIED` — `engines.c:129`, `params.c:34`, `cr_favs.c:67`.

**Is it still live?** Yes. It is compiled unconditionally, sits at engine index 7, and is in the picker's
order. It is not one of the retired engines. `VERIFIED` — `engines.c:9`, `:129`, `:173`.

---

## Coverage note

`grep -rin 'wheel' firmware/ docs/ README*` returned 321 hits in 53 files. This document accounts for them
by category rather than one row per hit, because most are repetitions of the same fact across release notes
and history entries (e.g. "WHEEL's ENV screen" appears in five release files). The categories are exhaustive
over the distinct *meanings*; the per-line inventory is reproducible with the grep above.

Files with `wheel` hits not individually cited above, and why: `docs/releases/*.md` (release notes repeating
the picker order and the WHEEL ENV screen), `docs/notes/melodee-p5-dualcore-review.md` (P5's wheel block
optimisation), `docs/FM6.md`, `docs/PROPHET.md`, `docs/CZ1.md`, `docs/GRAIN.md`, `docs/FX.md`,
`docs/INTEGRATION.md`, `docs/LAYOUT-TOOL.md`, `docs/SETTINGS.md`, `docs/AUDIO-QUALITY.md`,
`docs/DUALCORE.md`, `docs/HANDOFF.md`, `docs/HISTORY.md` (all cited senses above, plus performance
measurements), `firmware/src/eng_fm6.c`, `fm6_core.c`, `fm6_store.c`, `cz_edit.h`, `cz_legacy.h`,
`prophet_patch.c`, `eng_prophet_test.c`, `smk_uart_tx.h`, `fm1_flash_map.h`, `choralroot.c`,
`cr_settings.h`, `cr_edit.c`, `cr_favs.c`, `cr_out.c`, `cr_ui.c`, `console.c`, `main.c`, `voice.c`, `fx.c`,
`params.c`, `core.h`, `engines.c`, `eng_wheel.c`.

One item worth flagging for a future pass: `firmware/hal/fm1_flash_map.h:37` reserves
`0xC1000-0xC1FFF USRTRIM (key/pad/wheel calibration, "trimdat")` — that is the **hardware** wheel
calibration record, marked NEVER in the flash map, not the engine.
