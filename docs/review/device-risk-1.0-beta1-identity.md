# FM-1 device-risk review of `37d5a62` (`FM-1_9627184` device/package identity)

**Reviewed commit:** `37d5a62f3eb025f87d80464c3655a007db17558c` (`Give Desert Island its own device identity, FM-1_9627184`) on branch `agent/agy-carbon-device-risk-id`.
**Target scenario:** Flashing a `37d5a62` build onto the owner's M-Vave FM-1 currently running Desert Island `1.0-beta1` on `FM-1_920` via `python3 tools/fm1_install.py PACKAGE --yes`.

## Direct risk answers

| Risk question | Answer | Why |
|---|---|---|
| **Could this brick the unit?** | **No.** | `firmware/stub/` (`stub.lock` v3), `firmware/loader/` (`FELUCCA-LOADER-1`), flash boundaries, chip key `0x980F`, and SDK head `[0, 0x4000)` are untouched. Because the owner's unit already has stub v3 and `tools/fm1pkg_make.py` compensates `app.bin`'s CRC-16 to constant `0x4352`, sector `0x4000` is byte-identical and skipped by `ldr_core.c` — leaving **0 unprotected power-cut points** across the entire write. |
| **Could it fail to boot?** | **No.** | Neither the JieLi SPL, the boot stub (`firmware/stub/stub_core.h`), nor the app startup (`firmware/src/main.c`, `cr_bootguard.h`) checks `FELUCCA_ID`. `FELUCCA_ID` is referenced in only one function in the app (`firmware/src/ota.c:154`, `ota_reply_identity`). |
| **Could it fail to reach update mode?** | **No.** | All update/rescue entry paths are independent of `FELUCCA_ID`: (1) holding `OCT-` at power-on enters the staged Felucca loader (`ota-FM-1_900`) via the boot stub; (2) holding `OCT-` + `OCT+` + `HOME` for 5 s writes `UPDATA_PARM` (`"ota-FM-1_015"`) and reboots into the staged loader; (3) `F0 22 24 35 7F F7` (`ota_req`) stages the incoming package's loader; (4) `F0 22 24 35 7D F7` (`uboot_req`) enters `WL82 UBOOT1.00` ROM boot. |
| **Could it corrupt flash or stored data?** | **No.** | Staging stays confined to `0xE0000..0xE4FFF`; `ldr_core.c` writes only `0x4000..0x92FFF` and `.res` `0x93000..0x9EFFF`. Settings, songs, sound pool, loops, favourites, calibration, and BLE trims (`firmware/src/storage.c`, `cr_backup.c`) never embed or check `FELUCCA_ID`. |
| **Could it block installing the next firmware or leaving Desert Island?** | **No.** | `tools/fm1_install.py` and `web/fm1ota.js` classify all `FM-1_<num>` with `num >= 900` (except `FM-1_52...` RemoteFM1) by backup SysEx `INFO` (`"Desert Island 1.0-beta1"` -> `"allow"`). From `FM-1_9627184`, `tools/fm1_install.py` installs newer/older Desert Island (`FM-1_9627184` or `FM-1_920`), ChoralRoot (`FM-1_920`), Felucca (`FM-1_910`), Melodee, and stock V15 (`FM-1_015`) without `--force`; `web/index_pkg.html` installs Desert Island and stock V15; The Firmware Hub and `M-Flasher` accept `FM-1_9627184` packages and can flash any other firmware back. Two non-blocking `should-fix` items affect direct convenience with external tools while the app is running (see Findings below), both with immediate workarounds. |

---

## Findings

No `blocker` findings. Two `should-fix` findings (neither blocks flashing the owner's unit or traps the device, but both should be addressed before public `1.0-beta1` release) and three `nit` findings:

### 1. `[should-fix]` `firmware/src/ota.c:152-160` (also `docs/releases/1.0-beta1.md:78`, `docs/MANUAL.md:2568`, `web/index_pkg.html:392`) — M-VAVE `M-UPGRADE 3.11` / `M-Updater` rejects >3-digit identities on a running unit

- **Mechanism:** `ota_reply_identity()` copies all 12 bytes of `FELUCCA_ID` (`"FM-1_9627184"`) into the 27-byte `cmd 0x11` handshake body in response to the plain 7-byte `00 59 11` query. M-VAVE's official desktop updater (`M-UPGRADE 3.11.0318` / `M-Updater`) validates the handshake reply against `[^_\t\r\n]+_[0-9]{1,3}` (1 to 3 digits after `_`) and rejects 7-digit identities as `"Invalid device identity"` (`"A USB MIDI device is present but did not answer"`), as previously hit by PERF-1 (`FM-1_7XXYYZZ`, `deamonSLINKY/PERF-1@775106b`) and FoMni (`FM-1_8000400`, `charlesvestal/fm1-fomni@17a740b7`; noted in `docs/research-hub/017-fomni.md:45-47`). On `FM-1_920` (3 digits), M-VAVE's updater recognized the running unit directly.
- **Concrete scenario:** A user on `FM-1_9627184` follows `docs/releases/1.0-beta1.md:78` or `web/index_pkg.html:392` (*"Back to the stock firmware completely: use M-VAVE's own updater, M-Updater"*) while Desert Island is on its normal home screen; M-VAVE's updater reports that the device did not answer.
- **Why this does not trap the unit:** (a) Holding `OCT-` at power-on enters the staged Felucca loader, which answers `"ota-FM-1_900"` (3 digits, passes M-VAVE's regex); (b) running `tools/fm1_install.py FM-1.fwsc --yes` or clicking **Return to official V15** on `web/index_pkg.html` writes stock V15 (`FM-1_015`, 3 digits), after which M-Updater sees `FM-1_015` and reflashes V15 with factory presets; (c) `M-Flasher` (`tools/mflasher`) restores full backups or `.fwsc` images through ROM download mode without `cmd 0x11`.
- **Remediation before release:** Either adopt the `PERF-1` / `felucca-bsp` two-form `cmd 0x11` handshake (`"FM-1_962"` to the plain 7-byte query for M-UPGRADE 3.11, full `"FM-1_9627184"` to the 8-byte query with body `0x01`, updating `fm1_install.py`/`fm1ota.js` accordingly — note that The Firmware Hub's `backAs` already accepts 3-digit prefix replies via `/^[^_]+_\d{3}$/.test(t) && product.startsWith(t)`), or document in `MANUAL.md` / `1.0-beta1.md` / `index_pkg.html` that M-Updater requires booting into update mode (`OCT-`) or installing V15 first.

### 2. `[should-fix]` `firmware/src/usb.c:326,329,377` (pre-existing since `86bfcdb`; caught by `tests/cr_usbaudio_test.c:184`) — USB product string `"Desert Island FM-1"` (18 chars) is truncated to `"Desert Island FM"` (16 chars)

- **Mechanism:** Commit `86bfcdb` renamed `USB_STRS[2]` from `"ChoralRoot FM-1"` (15 chars) to `"Desert Island FM-1"` (18 chars), while `usb_str` at `firmware/src/usb.c:329` remained `uint8_t usb_str[2 + 2 * 16]` (34 B) and `get_desc` at `firmware/src/usb.c:377` kept `for (i = 0; USB_STRS[k][i] && i < 16u; i++)`. There is **no buffer overflow** (writes are bounded to `usb_str[0..33]` with `bLength = 34`), and `37d5a62` did not touch `usb.c` (the owner's unit on `1.0-beta1` already enumerates this way), but the trailing `"-1"` is dropped on the wire (`tests/cr_usbaudio_test.c:184` currently fails `str_is(2, "Desert Island FM-1")`).
- **Concrete scenario:** On USB enumeration, the host sees MIDI port `"Desert Island FM"` instead of `"Desert Island FM-1"`. Desert Island's own `tools/fm1_install.py:86` and `web/fm1ota.js:18` match `"desert island"` and work normally, and update mode (`OCT-` at power-on) enumerates via `FELUCCA_LOADER` (`usb.c:287`) as `"Felucca Update"` (14 chars). However, while the app is running normally, third-party tools that filter MIDI ports by `"FM-1"` miss `"Desert Island FM"`:
  - `M-Flasher` v0.11.0 (`src/midi.rs:21`: `name.contains("FM-1") || name.contains("SINCO") ...`) cannot auto-send `DOWNLOAD MODE` (`F0 22 24 35 7D F7`) to the running app;
  - `MvaveFM1Unbricker` (`fm1_unbrick.py:2295`: `"fm-1" in n.lower()`) refuses `softkey` unless `--port "Desert Island FM"` is passed;
  - The Firmware Hub (`thefirmwarehub.com`: `FM1_PORT = /fm-1|fm1|felucca|sloop|.../i`) skips auto-probing `"Desert Island FM"`, requiring the user to click its `"this is my FM-1"` port button;
  - Upstream `ChoralRootFM1` and `Felucca` web installers (`/fm-1|felucca|choralroot|.../i`) do not list the running port until the user enters update mode (`OCT-` -> `"Felucca Update"`).
- **Remediation before release:** Widen `usb_str` in `firmware/src/usb.c:329` to `2 + 2 * 18` (38 B, well within the 64-byte EP0 `bMaxPacketSize0`) and change the loop bound at `firmware/src/usb.c:377` from `16u` to `18u`.

### 3. `[nit]` `tests/site_test.py:187` (pre-existing since `364bde9`) — `StopIteration` on beta-only `web/releases.json`

- **Scenario:** `stable0 = next(r["version"] for r in RELEASES["releases"] if not r.get("beta"))` has no default value, so `python3 tests/site_test.py` raises `StopIteration` now that `web/releases.json` contains only `1.0-beta1` (`"beta": true`). `tests/releases_test.py:159` and `web/make_site.py:279,297,305` already handle a beta-only list cleanly; changing line 187 to `next(..., None)` makes all checks in `site_test.py` pass (`site: ALL OK`). Zero device or site-build impact.

### 4. `[nit]` `tools/make_stub_test_pkg.py:44,49` — Default `--product` is still `FM-1_920`

- **Scenario:** Running `python3 tools/make_stub_test_pkg.py bad-marker` without `--product` stamps `FM-1_920` instead of `tools/build.py`'s `PRODUCT` (`FM-1_9627184`). Because `bad-marker` intentionally fails stub verification and lands in `ota-FM-1_900` before the good package is installed, the rescue test still works, but defaulting `--board fm1` to `FM-1_9627184` avoids confusion.

### 5. `[nit]` `web/test_web.mjs:1224-1248` — `classifyFirmware` unit-test table omits `FM-1_9627184`

- **Scenario:** `tests/install_test.py:284-291` and `web/test_installer.mjs:499` added explicit `FM-1_9627184` install-policy cases, whereas `web/test_web.mjs`'s direct `classifyFirmware` table still tests only `FM-1_920` rows (`test_web.mjs:1088` does test `productOf(raw) === "FM-1_9627184"`).

---

## Detailed verification by area

### 1. Identity string consumers, `.fwsc` marker encoding, buffers, OTA handshake, USB, and stored records

1. **`.fwsc` marker encoding & every reader/writer:**
   - Format (`tools/fm1pkg_make.py:333-342`): 20 blocks at the start of the `.fwsc` file, each `0x2F` (47) logical UFW bytes followed by 1 marker byte (`stride = 0x30 = 48` B; file head `20 × 0x30 = 0x3C0` B), then the rest of the logical UFW image verbatim (`len(raw) == len(logical) + 20`). Marker byte `i` is `(ord(product[i]) + i + 1) & 0xFF` for `i < len(product)` and `0x7D` (`125`) when unused.
   - `"FM-1_9627184"` has length **12** (`<= 20`). Its 12 marker bytes are `[0x47, 0x4F, 0x30, 0x35, 0x64, 0x3F, 0x3D, 0x3A, 0x40, 0x3B, 0x43, 0x40]` — none equals `0x7D`; slots `12..19` carry `0x7D`.
   - Verified across every `.fwsc` reader/writer:
     - `tools/fm1pkg_make.py:334-342`: enforces `len(product) <= 20` and no `0x7D` collision; writes 20 blocks.
     - `tools/fm1_install.py:208-228` (`product_of`, `logical_image`): supports `n` in `20..64` marker blocks; decodes `"FM-1_9627184"` and strips the 20 marker bytes identically.
     - `web/fm1pkg.js:232-241` (`productOf`, `logicalImage`): supports `20..64` marker blocks; decodes `"FM-1_9627184"`.
     - `web/make_site.py:90-92,160-168`: reads 20 marker blocks; `check_package` regex `r"FM-1_9\d{2,7}"` accepts 3-to-8-digit `9...` suffixes (`920` and `9627184`), while `collect` (`lines 237, 264`) enforces that all offered standard and `-1core` packages match the current build's `product`.
     - `tools/transporter/tools/_fm1pkg.py:16-25,77-84` & `fm1_ota.py:16-18,34,53`: `CR_IDENTITIES = ("FM-1_920", "FM-1_9627184")`, decodes 20 blocks, accepts both `0x93000` and `0x9F000` `flash.bin` images carrying `FELUCCA-LOADER-1`.
     - **The Firmware Hub** (`https://thefirmwarehub.com/` & `/submit/`): `productOf` reads 20 blocks (`i * 0x30 + 0x2F`); `/submit/#check` validates `/^FM-1_\d{3,8}$/` (7 digits passes) and checks live `catalog.json` (344 firmwares inspected: 0 exact `product` matches, 0 numeric range collisions, 0 reserved-prefix collisions).
     - **`M-Flasher` v0.11.0** (`tools/mflasher/`, `jvitkauskas/m-flasher` `src/formats.rs:479-499`): counts marker blocks starting at `n = 20` and stops when `raw[n * 48 + 47] != 0x7D`; at `n = 20`, logical byte `940 + 47 = 987` lies in the `0xFF`-filled gap before `flash.bin` (`0x400 = 1024`), so `0xFF != 0x7D` stops cleanly at `n = 20` and decodes `product = "FM-1_9627184"`, `pkg.model() = "FM-1"`.
     - **`MvaveFM1Unbricker`** (`Quixotic7/MvaveFM1Unbricker` `fm1_unbrick.py:287-305`): `parse_fwsc` reads 20 blocks and decodes `"FM-1_9627184"`.
     - **Boot stub & update loader** (`firmware/stub/stub_core.h`, `firmware/loader/ldr_core.c`): neither ever sees `.fwsc` marker bytes; the host strips them (`logical_image`) before serving `cmd 0x30` read requests.

2. **Fixed-size buffers, length assumptions (8 vs 12), and OTA handshake (`ota.c` & loader):**
   - `firmware/src/ota.c:129-160`: `ota_msg[8 + 32]` (40 B), `ota_wire[2 + 48]` (50 B), `uint8_t id[27]`. For `FELUCCA_ID = "FM-1_9627184"`, `sizeof ID == 13` (`12 <= 27`); `ota_reply_identity` copies 12 ASCII bytes and zero-fills `id[12..26]`. `ota_send_msg(0x11, id, 27)` always sends a fixed 27-byte body (`34` decoded bytes -> `41` wire bytes `F0 .. F7`), identical in length to `"FM-1_920"` (and shorter than SMK-37's 16-byte `"SMK-37 Elite_920"`, which already runs the same `ota.c`).
   - `UPDATA_PARM` record (`firmware/src/ota.c:382-395` & `firmware/stub/stub_core.h:201-223`): hardcodes 12-byte `"ota-FM-1_015"` in `parm[8..19]` (SMK: `"ota-" SMK_MODEL "_016"`), independent of `FELUCCA_ID`.
   - `firmware/loader/loader.c:17-21`: defines its own `#define FELUCCA_ID "ota-FM-1_900"` (SMK: `"ota-" SMK_MODEL "_900"`), unaffected by `tools/build.py`'s `-DFELUCCA_ID` (which is passed only in `build_app`, `tools/build.py:678-683`, not `build_loader` at `lines 272-277` or `build_stub` at `lines 305-315`).
   - Host handshake parsers (`tools/fm1_install.py:190-199`, `web/fm1ota.js:75-81`, Hub `parseIdentity`, `fm1_unbrick.py:2082-2090`): all verify `len(d) == 34`, read `d[6:33]` to the first `\0`, and parse `^([^_]+)_(\d+)$` (`9627184` fits standard 32-bit signed integers and JS safe integers).

3. **USB descriptors, SysEx identity/INFO replies, and settings/backup/sound-export records:**
   - `firmware/src/usb.c`: does not include or reference `FELUCCA_ID` (`VID:PID` stays `1209:0001`, loader `1209:0002`; see Finding #2 regarding the pre-existing 16-char truncation of `"Desert Island FM-1"`).
   - MIDI Universal Device Inquiry (`F0 7E .. 06 01 F7`) is not implemented; `usb.c:96-114` routes `F0 7D 46 4C .. F7` to `cr_backup.c` and other SysEx to `ota.c`.
   - Backup SysEx `INFO` (`F0 7D 46 4C 01 F7`, `firmware/src/cr_backup.c:1141-1169`) sends `CR_VERSION` (`"Desert Island 1.0-beta1"` or `"Desert Island 1.0-beta1 1-core"`), unit ID, editor engine count, and protocol tags — never `FELUCCA_ID`.
   - Flash records (`firmware/src/storage.c`, `cr_settings.c`, `di_songs_storage.c`, `upreset.c`, `upool.c`, `cr_favs.c`, `cr_ble.c`), JSON whole-unit backups (`web/fm1backup.js`, `tools/fm1_install.py` `capture`/`restore`), and JSON/`.syx` sound exports (`web/fm1sounds.js` `exportSound`/`readSoundFile`/`quadV6Of`) store or check `CR_VERSION` / binary struct magics, never `FELUCCA_ID`. A backup taken on `FM-1_920` `1.0-beta1` restores cleanly onto `FM-1_9627184` `1.0-beta1` and vice versa.

---

### 2. Install-over policy, leaving Desert Island, MvaveFM1Unbricker, and M-Flasher

1. **Installing `FM-1_9627184` over `FM-1_920` and other firmwares (`tools/fm1_install.py:336-376`, `web/fm1ota.js:100-123`):**
   - On the owner's unit (`identity = "FM-1_920"`, `INFO = "Desert Island 1.0-beta1"`), `classify_firmware` / `classifyFirmware` sees `model = "FM-1"`, `num = 920 >= 900`, matches `^(choralroot|desert island)\b/i` -> `("allow", "choralroot")`.
   - `same_keyboard("FM-1_920", "FM-1_9627184")` (`fm1_install.py:1079-1081`) compares `model_of` (`"FM-1" == "FM-1"`).
   - Step 1 stages the new package's `ota.bin` (`FELUCCA-LOADER-1`), step 2 writes `flash.bin` (`0x4000..0x9EFFF`), and post-reboot verification (`fm1_install.py:1342`, `web/fm1ota.js:349`) waits for `back.text == product` (`"FM-1_9627184"`), matching what the newly booted firmware answers.
   - Installing `FM-1_9627184` over ChoralRoot (`FM-1_920`), stock V15 (`FM-1_015`), Felucca >=1.0 (`FM-1_910`), Melodee, and RemoteFM1 (`FM-1_52...`) likewise returns `"allow"` without `--force`.

2. **Installing `FM-1_920` ChoralRoot / stock V15 / other firmwares over a unit reporting `FM-1_9627184`:**
   - **Via Desert Island's `tools/fm1_install.py OTHER.fwsc --yes`:** `classify_firmware("FM-1_9627184", "Desert Island 1.0-beta1", ...)` parses `num = 9627184` (`>= 900`, does not match `REMOTEFM1_ID = ^52(?:00|\d{6})$`), checks `INFO`, and returns `("allow", "choralroot")`. Installing ChoralRoot (`FM-1_920`), older Desert Island (`FM-1_920`), Felucca (`FM-1_910`), Melodee, or stock V15 (`FM-1_015`) succeeds without `--force`; for packages <= `0x93000` (e.g., V15, Felucca 1.0, older ChoralRoot), `ldr_core.c` writes in address order and leaves `0x93000..0x9EFFF` untouched (verified by `ldr_test`).
   - **Via Desert Island's `web/index_pkg.html`:** "Return to official V15" validates `FM-1.fwsc` (`FM-1_015`) and installs it over `FM-1_9627184` with no refusal.
   - **Via The Firmware Hub (`https://thefirmwarehub.com/`) or Felucca's web installer:** Neither gates on `classifyFirmware`; once the MIDI port is chosen (or from `"Felucca Update"`), `parseIdentity` accepts `"FM-1_9627184"` (`model: "FM-1"`), stages the target package's loader through Desert Island's `ota_stage` (which accepts both official V15 loader CRCs `0xEBAA`/`0x5881` and any `FELUCCA-LOADER-1` loader, `ota.c:302-313`), writes the target firmware, and verifies the target's `product`.
   - **Note on upstream `ChoralRootFM1`'s own installer (`Quixotic7/ChoralRootFM1`):** Upstream ChoralRoot's `classifyFirmware` checks `/^choralroot\b/i.test(v)` on `INFO`, which *already* refused `"Desert Island 1.0-beta1"` on `FM-1_920` without `--force` / override checkbox. Changing `920` -> `9627184` does not alter this (`9627184 >= 900` reaches the same `INFO` check).

3. **`M-Flasher` (`tools/mflasher`, v0.11.0) & `M-Bootloader` (`v2.3`):**
   - `sh tools/mflasher/verify.sh` passes all 7 SHA-256 checksums; `fm1-uboot.fwsc` (`FM-1_099`) installs cleanly via `fm1_install.py` if desired (`ota_stage` accepts official loader CRCs `0xEBAA`/`0x5881`).
   - In ROM download mode (entered via `M-Bootloader` `REC` key, `OCT-` double-arrival, or `fm1_unbrick.py softkey --port "Desert Island FM"`), `M-Flasher` identifies the FM-1 board from flash layout + JEDEC ID (`certain = true`, `src/boards.rs:115-160`), independent of `FM-1_9627184` (`find_identities` scans `app.bin` for `FM-1_\d{3}` for informational display only, extracting `"962"`). Flashing a `FM-1_9627184` `.fwsc` or flashing any other `.fwsc` over `FM-1_9627184` succeeds (`pkg.model() == "FM-1"`, `0x4000..0x9F000` written).

4. **`MvaveFM1Unbricker` (`Quixotic7/MvaveFM1Unbricker`):**
   - `softkey`: checks `re.fullmatch(r"FM-1_\d+", ident)` (`fm1_unbrick.py:2378`), which accepts `"FM-1_9627184"` without `--i-know` (pass `--port "Desert Island FM"` until Finding #2 is fixed).
   - `restore FM-1.fwsc`: writes stock V15 in `WL82 UBOOT1.00` SCSI mode without inspecting installed firmware identity.
   - Package classification note: `fm1_unbrick.py:341` has `IDENTITY_RE = re.compile(r"^FM-1_(\d{3})$")`, which classifies `FM-1_9627184` as `"unknown"` (`--i-know`), though `check_fits_firmware_region` (`0x9F000 > 0x93000`) *already* refuses `fm1_unbrick.py restore` on all resource-region Desert Island packages (`FM-1_920` included); `tools/transporter` (updated in `37d5a62`) accepts both `FM-1_9627184` and `FM-1_920`.

---

### 3. Interrupted update resume & boot stub recovery

1. **Zero unprotected window on the owner's unit:**
   - The owner's unit runs `1.0-beta1` on `FM-1_920` with stub v3 (`firmware/stub/stub.lock`). `tools/fm1pkg_make.py:224-269` places the 2-byte CRC compensation before `STUB_MARK_OFF` so `app.bin`'s CRC-16 in the flash directory at `0x4080` stays constant (`0x4352`), keeping sector `0x4000..0x4FFF` byte-for-byte identical between the installed `FM-1_920` build and the new `FM-1_9627184` build.
   - `ldr_core.c` compares each sector before erasing and skips `0x4000` completely. Exhaustive simulation in `tests/ldr_test.c` (cutting power after every single sector erase and 256-byte page program across all **596** operations from an `FM-1_920` v3-stub image to an `FM-1_9627184` v3-stub image) produced **595 rescue states, 1 boot state (the final marker write), and 0 unprotected states**.

2. **Stub & loader behaviour on resume:**
   - `ldr_core.c` erases marker sector `0x91000` first and writes it last (after both the app body `0x5000..0x92FFF` and `.res` `0x93000..0x9EFFF`). On any interruption, `stub_decide` (`firmware/stub/stub_core.h:264-307`) sees `STUB_MK_MAGIC` / `STUB_MK_BODY`, verifies the kept loader at `0xE0000` (`stub_loader_check`, checking `LOADER.BIN` CRCs, LZ4 block chain, and `"FELUCCA-LOADER-1"`), writes `"ota-FM-1_015"` to `UPDATA_PARM` in RAM, and jumps into the SPL, which starts the Felucca loader.
   - The loader enumerates as `"Felucca Update"` (`1209:0002`) and answers `ota-FM-1_900`.
   - Re-running `python3 tools/fm1_install.py PACKAGE --yes` (or clicking Install in `web/index_pkg.html` or on The Firmware Hub) matches `same_keyboard("ota-FM-1_900", "FM-1_9627184")` (`"FM-1" == "FM-1"`), skips step 1 and backup, resumes step 2 (skipping already-written sectors), writes `0x91000`, reboots into the app, and verifies `FM-1_9627184`.

---

### 4. Single-core package and SMK-37 models

1. **Single-core package (`-1core`):**
   - `tools/build.py:714-739` (`build_1core_variant`) compiles with `-DCR_SINGLE_CORE=1` and packages with the same `PRODUCT = "FM-1_9627184"`.
   - `firmware/src/cr_ui.h:27-29` appends `" 1-core"` to `CR_VERSION` (`"Desert Island 1.0-beta1 1-core"`), which `classify_firmware` / `classifyFirmware` allow (`^(choralroot|desert island)\b/i`).
   - `web/make_site.py:264` verifies `check_package(src, b) == product` (`"FM-1_9627184"`), and `cr_c1_bar_1core_test` passes for both `CR_SINGLE_CORE=1` and `0`.

2. **SMK-37 models (`SMK-37 Pro`, `SMK-37 Elite`, `MKE-P37`):**
   - `tools/build.py:80,676-683` defines `SMK_ID_SUFFIX = "_920"` (decoupled from `PRODUCT = "FM-1_9627184"`), and `firmware/src/desert-island.c:93-95` keeps fallback `#define FELUCCA_ID "SMK-37 Pro_920"` under `#if BOARD_SMK37`.
   - All three SMK-37 models retain `"SMK-37 Pro_920"`, `"SMK-37 Elite_920"`, and `"MKE-P37_920"`, matching `classify_smk` (`tools/fm1_install.py:388`, `web/fm1ota.js:132`) and `web/make_site.py:363` (`_9\d\d`), while `SMK_DATA_FAMILY = "CHORAL"` (`storage.c:199`), `ota-MODEL_016` (`ota.c:380`), and `ota-MODEL_900` (`loader.c:18`) remain unchanged. `web/releases-smk37.json` is currently empty (`[]`).

---

## Verification commands and results

All commands were run inside the worktree without Docker, device access, network writes, or tracked-file edits (temporary `build/` outputs removed afterwards):

- `python3 tests/install_test.py` -> **PASS** (`install tests passed`, including `FM-1_9627184` guard, install-over-`FM-1_920`, and install-`FM-1_920`/V15-over-`FM-1_9627184` cases)
- `python3 tests/transporter_shim_test.py` -> **PASS** (`transporter shim: all ok`, accepting both `FM-1_9627184` and `FM-1_920`)
- `python3 tests/releases_test.py` -> **PASS** (`releases: ALL OK`)
- `python3 tests/stub_pkg_test.py` -> **PASS** (`265 checks, 0 failed`)
- `python3 tests/desert_island_build_profile_test.py` -> **PASS** (`136/136 checks passed; 0 failures`)
- `node web/test_web.mjs` -> **PASS**
- `node web/test_installer.mjs` -> **PASS**
- `node web/test_smk_installer.mjs` -> **PASS**
- `node web/test_backup.mjs` -> **PASS**
- `node web/test_sounds.mjs` -> **PASS**
- `node web/test_manager.mjs` -> **PASS**
- `sh tools/mflasher/verify.sh` -> **PASS** (all 7 SHA-256 sums OK; `fm1-uboot.fwsc` valid)
- `cr_stub_test` (`tests/cr_stub_test.c` with ASan+UBSan) -> **PASS** (`16143 checks, 0 failed`)
- `smk_flash_test` & `smk_owner_test` (`tests/smk_flash_test.c`, `tests/smk_owner_test.c`) -> **PASS**
- `ota_test` (`tests/ota_test.c` `-DOWN_PKG=1`, both default and `FELUCCA_ID="FM-1_9627184"`, plus `-DBOARD_SMK37=1` Pro/Elite/MKE) -> **PASS** (`ota test passed` on all 5 builds; 20,000 damaged-loader agreement checks each)
- `smk_pkg_test.py` on synthetic `SMK-37 Pro_920`, `SMK-37 Elite_920`, `MKE-P37_920` packages -> **PASS** (`smk package test passed` on all 3)
- `ldr_test` (`tests/ldr_test.c` interruption model: `no-stub -> FM-1_9627184`, `owner-920 -> FM-1_9627184` [596 cuts, **0 unprotected**], dark-unit, `old-stub -> FM-1_9627184`, and `FM-1_9627184 -> no-stub` downgrade) -> **PASS** (`loader test passed` on both runs)
- `cr_backup_test` (`tests/cr_backup_test.c`), `cr_restart_test` (`tests/cr_restart_test.c`), `cr_c1_bar_1core_test` (`CR_SINGLE_CORE=1` and `0`) -> **PASS** (`236`, `34`, `10`, and `10` checks, 0 failed)
- `cr_usbaudio_test` (`tests/cr_usbaudio_test.c`) -> `54 passed, 1 failed` (`str_is(2, "Desert Island FM-1")` due to pre-existing `usb.c:329,377` 16-char truncation -> Finding #2)
- `python3 tests/site_test.py` -> hits pre-existing `StopIteration` at `tests/site_test.py:187` on beta-only `releases.json` (Finding #3); with `next(..., None)` in memory, `site: ALL OK`

VERDICT: SAFE TO FLASH
