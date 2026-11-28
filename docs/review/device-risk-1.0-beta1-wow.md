# FM-1 Device-Risk + Code Review: `b98a386` (`[codex-b] wow`)

**Reviewed range:** `e60f7bb..b98a386` (including `552fa43` hiding sampler `SET`, `a8eeb82` making trimmed flute + 6-key trimmed cello the default build, `c66e94a` research merge, and `b98a386` adding `WOW` on `P_E0` and moving `SET` to hidden `P_E5`).

**Summary answer:** **No.** Flashing `b98a386` onto an FM-1 carrying the reviewed `9322aec` boot stub cannot brick the unit, fail to boot, corrupt flash, or crash/hang/glitch in normal play. `firmware/stub/`, `firmware/loader/`, `firmware/hal/`, `firmware/app.ld`, `tools/fm1pkg_make.py`, and all flash storage layouts (`storage.c`, `di_songs_storage.h`, `cr_settings.h`) are untouched since `e60f7bb`. Switching default sample generation to `DI_FLUTE_TRIM=1, DI_CELLO_KEYS=6, DI_CELLO_TRIM=1` (`a8eeb82`) actually **reduces** `SMP_DATA` from `79,232 B` to `78,238 B` (`-994 B`, ~850 B net XIP saving after adding 6 `smp_zone_t` entries), expanding the ~25.7 KB XIP margin cleared at `e60f7bb`. No `blocker` was found; one `should-fix` migration gap for pre-`b98a386` saved songs/sessions/user presets and two `nit`s are documented below.

---

## Findings

1. **`should-fix` — `firmware/src/cr_settings.c:1004-1009` (also `firmware/src/cr_ui.c:469-473,5698-5710` and `firmware/src/upreset.c:73`)**
   - **Concrete scenario:** On a unit that ran `e60f7bb`..`c66e94a` (where `SAMPLE` stored `SET` in `P_E0` and `0` in `P_E5`), a user selected `Flute 1` (`preset=1`, `p[P_E0]=1, p[P_E5]=0`) or `Strings 1` (`preset=2`, `p[P_E0]=2, p[P_E5]=0`) and saved a Session (`OBJ_SESSION`), saved/switched one of the 11 Desert Island Songs (`DI_SONG_OBJ_0..10` -> `cu_di_song_apply` -> `css_apply` -> `css_part_put`), or saved a User Preset (`up_rec_t`). After flashing `b98a386`, `css_part_put` copies `r->p[0..P_COUNT-1]` verbatim without migrating `ENGI_SAMPLE`: `trk[l].preset` restores to `1` or `2` so `cr_di_sound_index_of` (`firmware/src/cr_di_sound.c:204-208`) labels the layer `"Flute 1"` or `"Strings 1"` on Home, while `trk[l].p[P_E5] == 0` causes `sample_note_on` (`firmware/src/eng_sample.c:69`) to play **D VIBES** (`Vibe 1`) with `WOW = 1` or `2` (`depth = 0`) until the user re-selects the sound on the Sound knob.
   - **Device-risk impact:** Safe against crash, OOB access, or flash corruption (`P_E5 = 0` and `P_E0 = 1..2` are valid in-range values, and `(uint32_t)t->p[P_E5] % SMP_NSETS` bounds all `int16_t` inputs). Because `SET` (`P_E5`) is hidden and non-editable in `b98a386`, every valid post-`b98a386` `PK_FACTORY` `ENGI_SAMPLE` snapshot satisfies `p[P_E5] == preset`; `css_part_put` can deterministically heal pre-`b98a386` sessions and songs when `e == ENGI_SAMPLE && r_kind == PK_FACTORY && r->p[P_E5] != (int16_t)r_preset` by setting `t->p[P_E5] = (int16_t)r_preset` (and `t->p[P_E0] = 0` if `r->p[P_E0] == (int16_t)r_preset`).

2. **`nit` — `firmware/src/eng_sample.c:137-140`**
   - **Concrete scenario:** Two minor edge behaviors in the `WOW` depth calculation:
     1. At `WOW = 1..4`, `(461u * p[P_E0] * p[P_E0] + 8192u) >> 14` rounds to `depth = 0` (`461 * 16 + 8192 = 15568 < 16384`), so turning Knob 1 (`WOW`) from `0` to `1..4` marks the sound edited without producing pitch movement until `WOW = 5` (`depth = 1`, ~0.026 ct).
     2. `css_part_put` (`firmware/src/cr_settings.c:1008-1009`) restores `int16_t r->p[]` without per-parameter range clamping; unlike `p[P_E4]` and `p[P_E2]` at `firmware/src/eng_sample.c:151-152`, `p[P_E0]` is not clamped with `clamp(p[P_E0], 0, 127)`. This is still UB-free and deadline-safe for every `int16_t` (`-32768..32767`) because `461u` promotes the product to `uint32_t` (modulo $2^{32}$, max `depth <= 262143`), `stepq * depth + 32768u` is unsigned, `span` is clamped to `<= 65536u - stepq`, and `if (stepq > 65536u) stepq = 65536u` caps the result.

3. **`nit` — `firmware/src/eng_sample.c:3` and `firmware/src/cr_favs.c:73`**
   - **Concrete scenario:** Both comments still describe `ENGI_SAMPLE` as `"D VIBES and A FLUTE"` after `a8eeb82` made the 3-set build (`D VIBES`, `A FLUTE`, `C CELLO` / `Strings 1`) the default. Functionally safe: `CRF_SEC` at `firmware/src/cr_favs.c:73` allocates `1` byte (`8` preset bits, `0..7`) for tag `4` (`ENGI_SAMPLE`), so marking `Strings 1` (`preset = 2`) as a Favourite persists and restores cleanly.

---

## Detailed Verification by Check Area

### 1. `track_t` Layout Change & Dual-Core / RAM Headroom

- **Struct growth (`firmware/src/core.h:464-470,548`):** Adding `uint32_t block_frames` (4 B) and `motor` (`3 * uint32_t + 3 * int32_t` = 24 B) at offset 0 before `int16_t p[P_COUNT]` grows `track_t` by **28 bytes** (4-byte aligned) and `static track_t trk[NTRK]` (`NTRK = 4`, `.bss`) by **`4 * 28 = 112` bytes**. Placing both fields before `p[]` keeps them at small base+displacement offsets from `t` on `pi32v2` ahead of `v[16]` and `step[64]`. Because `trk` is already a multi-kilobyte array, growing it in place does not introduce new small statics that could shift `.bss` block alignment between `mix_r`/`mix_l` (`firmware/src/cr_favs.c:79-82`).
- **Never written raw to flash:** Audited `storage.c`, `di_songs_storage.{c,h}`, `cr_settings.{c,h}`, `cr_di_settings.{c,h}`, `cr_favs.c`, `upreset.c`, `upool.c`, `cr_bank.c`, and `cr_backup.c`. All persisted records (`cr_settings_t` 192 B, `cr_session_t` 1024 B / `css_part_t` 384 B, `di_song_t` 1024 B, `up_rec_t` 192 B, SysEx backup) serialize individual named fields and `t->p[0..P_COUNT-1]`; none `memcpy`s or writes `track_t` raw.
- **Part/song/preview copies:** `css_part_get`/`css_part_put` (`firmware/src/cr_settings.c:919-1031`), `cu_di_song_capture`/`cu_di_song_apply` (`firmware/src/cr_ui.c:5670-5732`), and picker previews (`cu_pick_begin`/`cu_pick_end` via `css_part_t`, `firmware/src/cr_ui.c:4110-4174`) copy explicit fields only. Zero-initializers in tests (`track_t t = {0};`) start `motor` cleanly (`rng = 0` advances via the odd LCG increment `1013904223u` on the first `slow` wrap). No positional `track_t` initializer exists anywhere in the tree.
- **Assembly, linker scripts, `_Static_assert`:** Grepped all `*.S`, `*.ld`, and `_Static_assert`s. Neither `fm1_cpu1.S` nor `firmware/app.ld` nor `tools/ram_code.py` references `track_t` or `trk` offsets/sizes.
- **Dual-core sharing:** Desert Island compiles as a single translation unit (`firmware/src/desert-island.c`), so core 0 and core 1 share the exact `track_t` definition. In split rendering (`firmware/src/fx.c:1175-1207,1468-1514`), core 0 runs `mod_begin` and `track_lfo_tick` on `trk[0]` and `trk[1]` before `cr_c1_run` (`csync` barrier in `firmware/hal/fm1_cpu1.h:68-96`), then core 1 runs `track_render_x(&trk[1], ...)` while core 0 runs `track_render_x(&trk[0], ...)`. `ENG_SAMPLE.split == 0`, so `p5x` never splits `SAMPLE` voices across cores, and `trk[0]` and `trk[1]` are separated by `sizeof(track_t) > 2 KB` (no cache-line false sharing on `block_frames` or `motor`).
- **RAM headroom on both cores:** `.bss` grows by `112 B` inside the `96 KiB` (`98,304 B`) `RAM` region (`firmware/app.ld:19,45`), which had >15 KiB free at `e60f7bb`. Core 1's stack (`_c1_ustack`, `2,816 B` in `.bss.c1stack`, `firmware/hal/fm1_cpu1.S:30-32`) and core 0's stacks (`_ustack` / `_sstack`, ~23.75 KiB / 7.75 KiB with 256 B guard bands, `firmware/app.ld:48-49`) are unaffected: `sample_block` uses only register locals + inlined `osc_sine` and returns before `sample_render` begins, so peak stack depth is unchanged.

### 2. `stepq` Bound, Headroom Span, Decay Accounting, and Arithmetic Overflow

- **`osc_sine` and `sample_block` ranges (`firmware/src/dsp.c:17-23`, `firmware/src/eng_sample.c:100-114`):**
  - `SINE_TAB[0..256]` spans `0..32767`; `osc_sine(ph)` returns `y` or `-y`, so `osc_sine(ph) ∈ [-32767, +32767]` (`-32768` never occurs).
  - `t->motor.from` and `t->motor.to` start at `0` (`.bss`) and are only assigned `(int32_t)(t->motor.rng >> 24) ∈ [0, 255]`.
  - `(t->motor.to - t->motor.from) ∈ [-255, +255]` and `(int32_t)(t->motor.slow >> 16) ∈ [0, 65535]`. Their `int32_t` product is in `[-16,711,425, +16,711,425]` (no overflow), and `speed ∈ [0, 255]`.
  - Per-frame phase increments are `43826u + 152u * speed ∈ [43,826, 82,586]` (`0.450..0.848 Hz`) and `486958u + 1145u * speed ∈ [486,958, 778,933]` (`5.000..7.998 Hz`). Multiplied by `block_frames = 32` (`<= 24,925,856`), `uint32_t` addition wraps cleanly modulo $2^{32}$.
  - `7 * osc_sine(slow) + osc_sine(fast) ∈ [-262,136, +262,136]`; shifting right by 3 yields `t->motor.wave ∈ [-32767, +32767]`.
- **`depth`, `span`, and final `stepq <= 65536` (`firmware/src/eng_sample.c:130-150`):**
  - Pre-`WOW` `stepq` computation (lines 130–136) is unchanged from `e60f7bb`: for all `pitch16 ∈ [0, 2047]`, `TUNE ∈ [-24, +24]`, `FINE ∈ [-50, +50]`, unison/bend/glide `m->fine`, and every zone in all 3 sets (`z->rate = 16384`), `r < 2^29`, `rate < 2^27`, and `stepq` fits in `uint32_t`.
  - When `p[P_E0] ∈ [1, 127]` and `stepq < 65536u`:
    - `461u * p[P_E0] * p[P_E0] + 8192u <= 7,443,661 < 2^32`, giving `depth ∈ [0, 454]` (`115` = 3.03 ct at `WOW=64`; `454` = 11.95 ct at `WOW=127`).
    - `stepq * depth + 32768u <= 65535 * 454 + 32768 = 29,785,658 < 2^32`, giving `span ∈ [0, 454]`. Furthermore, for every `stepq ∈ [0, 65535]` and `depth <= 454`, `span <= stepq` (`span = 0` when `stepq <= 72`).
    - Lines 142–143 clamp `(uint32_t)span <= 65536u - stepq`, tapering both upward and downward excursion symmetrically by the upward headroom so chords with a high voice near the `65536` ceiling do not bias flat.
    - `span * t->motor.wave + 16384 ∈ [-14,859,834, +14,892,602]` (fits `int32_t` with >140x margin), and `delta = (span * t->motor.wave + 16384) >> 15 ∈ [-span, +span]`.
    - Because `-stepq <= -span <= delta <= +span <= 65536 - stepq`, `stepq += delta` never wraps below `0` and lands in `[0, 65536]` before lines 149–150 (`if (stepq > 65536u) stepq = 65536u`) enforce the hard cap for `stepq >= 65536u` inputs as well.
  - Thus `sample_next` still runs at most once per output frame in the render loop (`frac + stepq <= 65535 + 65536 = 131071`, `firmware/src/eng_sample.c:172-177`), plus at most one prime fetch on a newly started voice (`line 166`).
- **Decay accounting (`firmware/src/eng_sample.c:156-164`):** Placed **after** both the `WOW` offset and the `65536u` cap, so `ran = (frac + stepq * n) >> 16` uses the exact same `frac` and final `stepq` as the per-sample loop (`ran <= 32` for `n = CTL = 32`, `loss <= 32 * 65535 < 2^24`).

### 3. `WOW = 0` Bit-Identity, Motor Rate, and `block_frames` Coverage

- **`WOW = 0` bit-identical:** When `p[P_E0] == 0` (the default in `SMP_PRESET_TABLE` and `ENG_SAMPLE.edit[0].def`), `if (p[P_E0] && stepq < 65536u)` short-circuits immediately; `sample_render` executes the exact instruction path of `c66e94a` / `e60f7bb`. `check_dry()` in `tests/sample_trim_cello_test.sh:64-86` confirms bit-identical FNV-1a hashes over `1024 * 32` rendered frames across all 3 sets (`D VIBES`, `A FLUTE`, `C CELLO`), even while `ENG_SAMPLE.block(&t)` advances `t->motor` every block.
- **Motor advances once per block per part:** `e->block(t)` is called once at `firmware/src/voice.c:1096-1097` outside the `for (i = 0; i < NVOICE; i++)` voice loop (`line 1107`), so `t->motor` advances once per part per block whether `0`, `1`, or `8` voices are sounding, and all sounding voices on that part share the same `t->motor.wave` in that block.
- **`block_frames` set on every path and core:** `firmware/src/voice.c:1096-1097` is the **sole** call site of `->block(` in `firmware/`. Line 1095 (`t->block_frames = n;`) unconditionally precedes `if (e->block) e->block(t);` on:
  - the very first audio block after boot (`trk` zeroed in `.bss`),
  - single-core `mix_part` -> `track_render` -> `track_render_x(..., n = CTL, 0)` (`firmware/src/fx.c:1142`, `voice.c:1216`),
  - dual-core `mix_parts_split` -> core 0 `track_render_x(&trk[0], ..., CTL, &c1_lfo[0])` and core 1 `c1_part1_job` -> `track_render_x(&trk[1], ..., CTL, &c1_lfo[1])` (`firmware/src/fx.c:1178,1499`), and
  - engine-switch crossfades (`fade = t->xf_on && t->xf`, `firmware/src/voice.c:1080,1088-1097,1207-1211`), where `pe_old[0..7]` is swapped into `t->p[P_E0..P_E7]` before `t->block_frames = n; e->block(t);` and restored after voice rendering.

### 4. `P_E5` Set Selection, Catalog, Settings, Favourites, Songs, and Web Tooling

- **Factory presets & catalog (`tools/gen_samples.py:95-98`, `firmware/src/cr_di_sound.c:30,40,59`):**
  - `SMP_PRESET_TABLE` generates `{0, 0, 0, 0, 127, i, 0, 0}` for `i = 0, 1, 2`, setting `P_E0 (WOW) = 0`, `P_E4 (CUT) = 127`, and `P_E5 (SET) = i`.
  - `cr_di_catalog` maps `Vibe 1` -> `{ENGI_SAMPLE, 0, DI_VIBE}` (`D VIBES`), `Strings 1` -> `{ENGI_SAMPLE, SMP_CELLO_SET (2), DI_STRINGS}` (`C CELLO`), and `Flute 1` -> `{ENGI_SAMPLE, 1, DI_FLUTE}` (`A FLUTE`).
  - `cr_di_sound_select` -> `cu_load` (`firmware/src/cr_ui.c:341-342`) copies `pr->e[0..7]` into `t->p[P_E0..P_E7]`, and `sample_note_on` (`firmware/src/eng_sample.c:69`) selects `si = (uint32_t)t->p[P_E5] % SMP_NSETS`.
- **Editor & layout hiding (`firmware/src/eng_sample.c:196-205,212`, `design/layouts/sample.json`):**
  - `ENG_SAMPLE.knob` maps `{P_E0 (WOW), P_E4 (CUT), P_ATK, P_REL}`.
  - `ENG_SAMPLE.edit[5]` uses label `"-"` (hidden by `ce_row_trk` at `firmware/src/cr_edit.c:413` and excluded from MIDI CC lane assignment) while retaining `.min = 0, .max = SMP_NSETS - 1` so SysEx / `SET_PARAM` range clamping preserves `P_E5 = 0..2`.
  - Modulation matrix slots routed to `MD_E6` (`P_E5`) only apply inside `mod_begin`..`mod_end` around `track_render`, never during `events_block` where `sample_note_on` reads `t->p[P_E5]`.
- **Settings, Favourites, Songs, User Presets, and Web:**
  - `OBJ_SETTINGS` (`cr_settings_t.chord_sound` / `bass_sound`) and `cr_di_settings_t.layer[l].sound` store `(engine, pool_pos)` where `C CELLO` was appended at `preset = 2` (`pool_pos = 3`), keeping `D VIBES` (`0`) and `A FLUTE` (`1`) at their prior indices.
  - Favourites (`firmware/src/cr_favs.c:73`) key by `(engine, preset)` or user slot, not `P_E0`.
  - `OBJ_SESSION`, `DI_SONG_OBJ_0..10`, and `OBJ_PRESET_0..63` store raw `p[P_E0..P_E7]`: fresh saves in `b98a386` store `SET` in `P_E5` and `WOW` in `P_E0`; pre-`b98a386` saves have `SET` in `P_E0` and `0` in `P_E5` (Finding 1, `should-fix`).
  - Audited `firmware/`, `tools/`, `web/`, and `tests/` for any lingering `SAMPLE` `P_E0` set reads: none remain (`web/editor.html` and `web/test_web.mjs` were updated in `b98a386`).

### 5. Audio IRQ Cost (`sample_block` and Per-Voice-Block `WOW` Math)

- **Inner loop (`tests/target_budget.py`):** `sample_render`'s per-sample `for` loop (`firmware/src/eng_sample.c:170-186`) and `sample_next` (`lines 41-65`) are completely untouched, so the loop-weighted target budget score remains **114 / 188** (`56` loop instructions + `58` `sample_next` instructions; `sample_next` **58 / 65**). `sample_block` contains zero loops and zero divides (`cost = 0` under `target_budget.py`'s backward-branch metric).
- **`sample_block` per-part cost (`firmware/src/eng_sample.c:100-114`):** Runs once per 32-frame block (`CTL = 32`) per `SAMPLE` part = `4` calls per 128-frame (`2,902 µs`) half-buffer per part (`4` calls/half/core in 2-core mode, `<= 8` calls/half on `1core`). Consists of 3 integer multiplies, shifts/adds, an LCG update once every `1.18..2.22 s`, and two 257-entry `SINE_TAB` lookups (`osc_sine`, ~12 insns each) — ~45 `pi32v2` instructions/call = **~180 instructions per 128-frame half per part (< 1 µs)**.
- **`sample_render` per-voice-block setup (`firmware/src/eng_sample.c:137-145`):**
  - At `WOW = 0`: 1 load + 1 branch (~2–3 cycles/voice-block).
  - At `WOW > 0`: 3 × 32-bit multiplies + 5 shifts/adds/clamps (~14 `pi32v2` instructions/voice-block, zero 64-bit math, zero divides). At the 8-voice `SAMPLE` cap (`16` budget units / `2` units per voice) × `4` blocks/half = `32` voice-blocks/half = **~450 instructions per 128-frame half (~2 µs, < 0.1% of the 2,902 µs half-buffer budget)**.

---

## Host Verification Run

1. `bash tests/sample_trim_cello_test.sh` — **PASS (exit 0)**
   - Verified invalid env rejection, baseline `0/0/0` (`79,232 B` ADPCM, 2 sets), `check_dry` 1024-block FNV-1a PCM bit-identity against `c66e94a` across all 3 sets, `check_wow` cent ranges (`WOW 64: -3.07 to +3.06 cents`, `WOW 127: -12.09 to +11.90 cents`) and exhaustive `note 0..127 × bend -32..32` ceiling/symmetry assertions (`up <= 65536 && up - dry == dry - down`), loop-seam continuity across >= 3 wraps on every zone, and full MIDI `0..127` `C CELLO` coverage across `1/4/1` (`69,511 B`), `1/5/1` (`74,115 B`), default `1/6/1` (`78,238 B`, 17 zones), and `0/5/0` (`116,992 B`).
2. `FMEL_TAPES=../fmel-1/firmware/gen/mel_tapes.h bash tests/run_cr_tests.sh` — **Expected pre-existing failure only**
   - `cr_di_layer_test` passed; script stopped at `tests/cr_di_input_test.c` failing solely on the 5 pre-existing lines noted in the review prompt (`761, 762, 766, 767, 781`).

VERDICT: SAFE TO FLASH
