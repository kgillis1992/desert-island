# FM-1 Device-Risk Re-Review (r2): `3e995d1`..`11ca9e9` (`SAMPLE` Filter Fixes & Budget Baseline)

**Reviewed range:** `agent/agy-carbon-device-risk-filter` (`b3038ed`, over `7848b6b`) .. `HEAD` (`11ca9e9`), covering:
- `3e995d1` (`[codex-b] filter-fix`): adds `track_t.dj.tail_blocks` (`firmware/src/core.h`), `ENG_SAMPLE.tail = sample_tail` and silent tail discharge in `sample_filter` (`firmware/src/eng_sample.c`), unconditional `dj` clearing in `eng_state_clear` (`firmware/src/engines.c`), IRQ-guarded `dj` clearing in `css_part_put` (`firmware/src/cr_settings.c`), `check_filter_release` and `check_filter_load` tests (`tests/sample_trim_cello_test.sh`), and `"sample_filter"` tracking in `tests/target_budget.py` / `tests/target_budget.txt`.
- `11ca9e9` (`Record sample_filter's measured target cost (301) as its budget baseline`): updates `sample_filter` in `tests/target_budget.txt` from `40` to its measured `pi32v2` target cost `301`.

**Summary answer — any new risk of brick, boot failure, flash corruption, crash, hang, or audible glitch?**
**No.** Boot/OTA/HAL/flash/linker paths (`firmware/stub/`, `firmware/loader/`, `firmware/hal/`, `firmware/app.ld`, `storage.c`, `di_songs_storage.{c,h}`, `upreset.c`, `upool.c`, `tools/fm1pkg_make.py`) remain untouched. `track_t.dj.tail_blocks` adds `4 B` per track (`+16 B` across `trk[4]`, `112 B` total `dj` `.bss` vs >`15 KB` free RAM) with no serialized `sizeof(track_t)` or assembly offset coupling. Both Round-1 `should-fix` click/state findings (`1`: instant state zeroing on `!nr`; `2`: stale `dj` across song/engine switches) and the Round-1 budget `nit` (`3`: `sample_filter` unwatched in `target_budget.py`) are cleanly resolved. Zero `blocker` or `should-fix` issues exist; two minor non-blocking `nit` observations are noted below.

---

## Findings

1. **`nit` — `firmware/src/voice.c:921-942,1155-1156,1200-1206` (cross-engine switch cuts post-filter energy after `XF_BLOCKS = 4`, matching `PROPHET`)**
   - **Scenario:** Staccato releases (`REL = 0`) and same-engine `SAMPLE -> SAMPLE` preset loads now discharge cleanly through `sample_tail`. If a player holds a loud low-cutoff chord (`FILT = -64` or `FILT = +9`) and switches the part to a *different* engine (`VA`, `CZ`, `WHEEL`), `track_render_x` fades voice `m.amp1` over `XF_BLOCKS = 4` (`2.9 ms`) *before* `e->post` (`voice.c:1156` vs `1200`), and on block `4` (`t->xf == 0`) `engine_block` zeroes `dj` via `eng_state_clear` and switches `t->engine` immediately without draining `e->tail` (likewise if switched mid-tail when `any == 0`). This is the identical `voice.c` crossfade contract used by `PROPHET`'s `p5_post`/`p5_tail` so queued `xp_note[]` notes on the incoming engine never wait up to `186 ms` for an outgoing tail.

2. **`nit` — `firmware/src/cr_settings.c:1008-1009` and `firmware/src/eng_sample.c:134` (carry-over from r1: edited `4c8fe9c` beta records with non-zero `BITS` or `FINE`)**
   - **Scenario:** Unedited `4c8fe9c` `SAMPLE` sounds have `P_E2 = 0, P_E3 = 0` and load identically. An edited `SAMPLE` sound saved in `OBJ_SESSION` or `DI_SONG_OBJ` on `4c8fe9c` with `BITS > 0` (`P_E2 = 1..127`) or `FINE != 0` (`P_E3 = -50..50`) restores `P_E2` into `FINE` (`+1..+127 ct`) and `P_E3` into `FILT` (`-50..50`) until re-selected or edited. Completely safe against UB or deadline overrun (`stepq` capped at `65536u` at `eng_sample.c:150-151`; `target` clamped to `[-64, 63]` at `eng_sample.c:199`).

---

## Resolution of Round-1 Findings & Requested Checks

### 1. `ENG_SAMPLE.tail` (`sample_tail`), Mixer Order, Boundedness, Bit-Identity, and Final-Block Consistency

- **Mixer execution order (`firmware/src/voice.c:1082-1083,1199-1206`, `firmware/src/fx.c:1040-1048,1100-1108`):**
  1. `track_render_x` clears `out[0..n-1] = 0` (`voice.c:1082-1083`, `n = CTL = 32` on Core 0 `part_buf` and Core 1 `c1_buf`).
  2. Active voices render and increment `nr` (`voice.c:1107-1194`).
  3. `e->post(t, out, n, nr)` runs `sample_filter` (`voice.c:1199-1200`).
  4. `if (!nr && e->tail) nr = e->tail(t);` (`voice.c:1205-1206`) queries `sample_tail(t)` (`return t->dj.tail_blocks != 0;`).
  5. `mix_part_out` (`fx.c:1040-1048`) sees `nr == 1` on every rendered tail block: it mixes `out[0..31]` at the part's full held `fx_lvq` level (`fx.c:1100-1107`), pan, and sends, and keeps `t->tail = 16` armed so any `P_DIST > 0` distortion tail drains *after* `sample_tail` completes rather than cutting early.
- **Exact equivalence & last tail block consistency (`firmware/src/eng_sample.c:199-264`):**
  - Across all exit paths of `sample_filter` when `n = 32` and `nr == 0`, `sample_tail(t)` returns `1` **if and only if** `sample_filter` rendered samples into `out[0..31]`:
    - `!old && !target` (`lines 202-206`): zeroes `tail_blocks` if non-zero, leaves `out[]` untouched (`0`), `sample_tail` returns `0`.
    - `!old || tail_blocks >= 256u || (|y1| <= 16 && |y2| <= 16)` (`lines 210-216`): snaps `position = target`, zeroes `x1..y2, error, tail_blocks`, leaves `out[0..31] == 0`, `sample_tail` returns `0`.
    - Active tail block (`lines 217-258`): increments `t->dj.tail_blocks++` (`1..256`, cannot wrap) *before* the sample loop and leaves `tail_blocks` non-zero at `lines 256-258` even if the block's final sample settles into `[-16, +16]` or slews `pos` to `0`. Thus `mix_part_out` **always mixes the final rendered tail block**, and only on the *next* silent block (with `out[0..31]` freshly zeroed) does `sample_filter` clear `tail_blocks = 0` and let `mix_part_out` drop the part.
  - Because `out[31] == y1` whenever `|pos| >= 8` (`wet = 32768`) and `|out[31]| < |y1|` for `|pos| < 8` on zero input, terminating at `|y1| <= 16 && |y2| <= 16` bounds both the final sample-to-zero step (`<= 16` units = `-69.5 dB` vs 1 voice's `48,000` peak, `-87.6 dB` vs an 8-voice chord) and slope step (`|y1 - y2| <= 32` units/sample). Exhaustive simulation across all `FILT` $\in [-64, 63]$ and `32.7..2000 Hz` on an 8-voice full-scale chord (`±384,000`) confirms max end-of-tail step **`16`** (`check_filter_release`: `FILT -64` peak release step drops from `12,919` to **`142`** vs dry `624`; `FILT +9` drops from `28,785` to **`94`** vs dry `108`).
- **Bounded (`256` blocks), cannot stay alive forever, cannot run on another engine:**
  - `tail_blocks` is only reset to `0` when `nr > 0` (`line 209`) or when a tail terminates (`lines 204, 215`). Every silent rendered block increments `tail_blocks` strictly (`1..256`), guaranteeing termination in at most **`SAMPLE_FILTER_TAIL_BLOCKS = 256u` blocks (`8,192` samples = `185.76 ms`)**. In practice, even a full-scale 8-voice chord at the slowest pole (`FILT = +1`, `21.75 Hz` HP, $r \approx 0.99781$) decays to `<= 16` in **`<= 129` blocks (`93.6 ms`)**.
  - Continuous knob turns or LFO modulation on `P_E3` (`mod.c` `MD_E4`) on an idle part (`nr == 0`) cannot keep a part alive: once at rest (`y1 == y2 == 0`), any `target` change hits `|y1| <= 16 && |y2| <= 16` at `lines 211-216`, snapping `position = target` with `tail_blocks = 0` and returning without running the loop or waking `mix_part_out`. Even if an LFO sweeps `P_E3` continuously *during* an active tail, `tail_blocks` still increments monotonically to at most `256`.
  - `ENGINES[t->engine]->tail` is `&sample_tail` only when `t->engine == ENGI_SAMPLE`, and `dj` (including `tail_blocks`) is zeroed on every engine/song transition.
- **`FILT = 0` at rest:** When `dj.position == 0`, `target == 0`, and `dj.tail_blocks == 0`, `sample_filter` exits at `lines 202-205` with zero writes to `out[]` or `t->dj`; `check_dry` confirms exact 1024-block FNV-1a PCM bit-identity across all 3 sample sets.

### 2. Unconditional `dj` Clear in `eng_state_clear` and IRQ-Guarded Clear in `css_part_put`

- **`eng_state_clear` (`firmware/src/engines.c:91-99`):** Dropping `&& trk[part].engine == ENGI_SAMPLE` clears `trk[part].dj` (`28 B`, including `position` and `tail_blocks`) unconditionally for any `part < NTRK` on both exit from and entry to `SAMPLE` in `engine_block` (`voice.c:939-941`). Safe because `dj` is exclusively owned by `SAMPLE`.
- **`css_part_put` (`firmware/src/cr_settings.c:1029-1036`) on every path:**
  - **Success path (`return 1`):** `fm1_irq_off(); memset(&t->dj, 0, sizeof t->dj); t->engine = t->eng_req; fm1_irq_on();` atomically zeroes `t->dj` alongside `t->engine = t->eng_req` after `t->p[]` (`1008-1009`) has already been updated. If Song 2 has `SAMPLE` with `FILT != 0`, the first silent block (`nr == 0, old == 0`) hits `else if (!old ...)` at `eng_sample.c:210-216` and snaps `t->dj.position = target` before the first note plays.
  - **Dual-Core safety under `fm1_irq_off()`:** `css_part_put` runs only on Core 0 in main-loop/UI context (`cr_settings_load`, `cu_di_song_apply`, `cr_settings_reset`, `cr_settings_revert`). Core 1 jobs (`c1_part1_job`, `c1_fx_job`) are dispatched exclusively inside `fm1_alnk0_irq` and joined via `cr_c1_wait()` before `fm1_alnk0_irq` returns (`fx.c:1437,1501`). Masking IRQs on Core 0 in main-loop context therefore guarantees both that `fm1_alnk0_irq` cannot preempt and that Core 1 is idle in `fm1_c1_poll`, preventing any concurrent read/write of `trk[0].dj` or `trk[1].dj`.
  - **Early-return (`return 0`) paths (`lines 964, 990, 999, 1002`):**
    - When `x->part[i].valid != 0` and `css_part_put` returns `0`, `css_apply` (`cr_settings.c:1129-1130`) calls `cr_di_sound_select(i, 0)` (`Organ 1`, `ENGI_VA`), so `engine_block` transitions `t->engine` via `eng_state_clear(i)` and zeroes `t->dj`.
    - When `x->part[i].valid == 0`, `css_part_put` returns `0` before modifying `trk[i]` (at boot `trk[i].dj` is zeroed in `.bss`; if ever reached at runtime, `trk[i]` retains its current engine, parameters, and matching `dj` state).
  - **`cr_settings_reset` / `cr_settings_revert` (`cr_settings.c:1302-1308`):** Even if `trk[1].engine` is assigned `ENGI_VA` at line `1303` with `css_have == 0`, `ENG_VA` never touches `dj`, and any subsequent switch back to `SAMPLE` (via `engine_block` -> unconditional `eng_state_clear(1)`, or `css_part_put`) zeroes `trk[1].dj` before `SAMPLE` renders.

### 3. Target Budget (`301`) & Real `pi32v2` Per-Half Cost (`2,902 µs` Deadline)

- **Why `target_budget.py` reports `301` (`180` insns, `157` in loops, `3` divides):**
  - `tests/target_budget.py` (`lines 88-111`) weights instructions inside $d$ backward-branch spans by $4^{d-1}$ and multiplies divides by $1 + 8 = 9$. In `sample_filter`, a cold epilogue backward branch wraps `157` of the `180` instructions (`d = 1`), placing the `3` setup `int32` divides (`lines 228-230`, executed only when `pos != old`) at `d = 1` and nesting the real per-sample `for` loop at `d = 2` (`weight = 4`). Solving $(157 - M)\cdot 1 + 4M + 3\cdot 8 = 301 \implies 181 + 3M = 301 \implies M = \mathbf{40}$ **instructions/sample** in the inner biquad loop (`0` loop divides, `0` calls).
  - `"sample_filter"` is present in `FUNCS` (`target_budget.py:20`), excluded on the `standard` profile (`line 138`), and recorded at `301` in `tests/target_budget.txt:8`.
- **Per-`128`-frame-half (`4` blocks of `32` frames, `2,902 µs` deadline, `2,467 µs` 85% shed threshold) on `pi32v2`:**
  - **Filter cost per active part:** `4 * (<= 140 setup + 32 * 40 loop) ≈ 5,680` `pi32v2` instructions per half (`+12` `int32` divides `≈ +1 µs` only while slewing). At the unit's `205` insns/µs rate (`tools/p5_cost.py:41`) through `1.54x` (`PROPHET` measured XIP factor) to `1.70x` (`CZ-1` worst XIP factor):
    - **1 part active:** **`~28–49 µs` / half (`1.0%–1.7%` of `2,902 µs`)** (`FILT = 0` at rest: `< 0.2 µs`).
    - **2 parts active (`Dual Core On`, `C1_OK`):** `trk[0]` runs `sample_filter` on Core 0 concurrently with `trk[1]` on Core 1 (`fx.c:1497-1500`), adding only **1 part's time (`~28–49 µs`, `1.0%–1.7%`)** to the critical path.
    - **2 parts active (`1core` build `CR_SINGLE_CORE=1` or `Dual Core Off`):** Core 0 runs both parts sequentially, adding **`~57–97 µs` (`2.0%–3.4%` of `2,902 µs`)**.
  - **Full half with `8` `SAMPLE` voices sounding + 2 filtered parts + mixer/FX/master:**
    - On `1core` / `Dual Core Off`, the shared `16`-unit voice budget (`voice_units = 2` for `SAMPLE`) caps total `SAMPLE` voices to **`8` combined across both parts**. At musical pitches (`11,025 Hz` roots, `sample_next` stepping ~1 in 4 samples, ~`75–140` insns/sample/voice) through worst-case `+24 st` (`stepq = 65536`, `188` insns/sample/voice), `8` `SAMPLE` voices cost **`~550–1,210 µs`** normal (`<= 1,470–1,620 µs` if all 8 voices are transposed `+24 st` simultaneously).
    - Adding **`2 × sample_filter` (`57–97 µs`)** + hardware-measured Core 0 `tick + fx + master` (`~670 µs` avg / `~1,049 µs` chord-change dry peak, `docs/INTEGRATION.md:1098-1105`) yields **`~1,280–1,980 µs` (`44%–68%` of `2,902 µs`)** typical and **`<= 2,235–2,356 µs` (`77%–81%`, below the `2,467 µs` shed line)** on worst-case 8-note chord-change peaks at root pitch (with `Dual Core On` lower still by ~`300–600 µs` as Core 1 offloads `trk[1]` voices + filter and `mix_fx_split` reverb).

---

## Verification Commands & Results

1. `bash tests/sample_trim_cello_test.sh` — **PASS (exit 0)** across all 5 sample configurations (`0/0/0`, `1/4/1`, `1/5/1`, `1/6/1`, `0/5/0`), including `check_filter`, `check_filter_release` (`FILT -64 peak release step 142 (dry 624)`, `FILT 9 peak release step 94 (dry 108)`), `check_dry`, `check_wow`, and `check_filter_load` (song apply & `engine_block` `dj` clearing in both directions).
2. `node web/test_web.mjs` — **PASS (exit 0, `web tests passed`)**.
3. `bash tests/run_c1_thread_test.sh` — **PASS (exit 0, `ThreadSanitizer: 0 reports over 26 pairs`)**.
4. `FMEL_TAPES=../fmel-1/firmware/gen/mel_tapes.h bash tests/cr_di_songs_check.sh` — **PASS (exit 0)**.
5. `FMEL_TAPES=../fmel-1/firmware/gen/mel_tapes.h bash tests/cr_di_sound_check.sh` — **PASS (exit 0)**.
6. `python3 tests/target_budget.py` — **PASS (exit 0, clean skip without `build/desert-island.dis`)**.

VERDICT: SAFE TO FLASH
