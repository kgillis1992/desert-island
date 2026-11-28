# Credits

Desert Island is free software (GPL-3.0-only, [LICENSE](LICENSE)) and stands on other people's work. This page names
every open-source project, sample source and tool whose code, data, samples or ideas the firmware, its build tools, the
web pages or the bundled tools use. [LICENSING.md](LICENSING.md) is the detailed record (file by file, with the
licence texts in [LICENSES/](LICENSES/)); this page is the short, readable version of it. The credits are in the
repository's documents only, not in the instrument's screens.

"Verified" says how the licence was checked on 2026-11-28: **repo** is the licence GitHub reports for the project's
repository (read with `gh api`) and, where noted, its LICENSE file; **vendored** is the licence file that is in this
repository; **notice** is a statement in a project's own licensing document that this repository reproduces. Anything
marked **not verified** I could not check at its source.

## Where it comes from

| Project | Author and copyright | Licence | What Desert Island uses | Verified |
| --- | --- | --- | --- | --- |
| [ChoralRoot](https://github.com/Quixotic7/ChoralRootFM1) (ChoralRootFM1) | Michael P Jones (Quixotic7) | GPL-3.0 | Everything. Desert Island is a fork of ChoralRoot 0.41: the chord engine, the voicings and scales, the VA engine, the sound editor, the screens and theme, the settings and storage, the installers and the web pages, and the Mac and browser emulators. Its GRAIN engine (`FELUCCA_GRAIN=0`) is in the source tree and switched off in Desert Island's default build. The full history is kept. | repo |
| [choralroot](https://github.com/Quixotic7/choralroot) (monome grid) | Michael P Jones (Quixotic7) | MIT | The chord logic and musical engine ChoralRoot began as; reached through ChoralRoot. | repo |
| [Felucca](https://github.com/hugelton/Felucca) | Leo Kuroshita (@kurogedelic), Hügelton Instruments | GPL-3.0 | The platform: the hardware layer, the update loader, the boot stub, the build tools, the web installer, the WHEEL tonewheel organ (Felucca's own design), the effects and the base sound engines. Most source files still carry his copyright line. | repo, notice |
| [felucca-bsp](https://github.com/hugelton/felucca-bsp) (busy-safe flash wait, PR #12) | Julius Vitkauskas; merged by Charles Vestal | MPL-2.0 | `fm1_flash_wait.h` and its host test, unchanged: an erase or write never goes back to running from flash while the chip is busy. This is what makes the slower flash chip of the late-2026 FM-1s work. The files keep MPL-2.0; the rest is GPL-3.0-only. | repo |
| [fm1_open](https://github.com/m-vave/fm1_open) (m-vave/fm1_open), `app/board/lcd.inc` | M-VAVE (Copyright (c) 2026, 珠海笙科智能科技有限公司) | GPL-3.0-only with a linking exception for the FM1 SDK | The ST7789V screen register values (porch, gate, VCOM, supplies, 60 Hz frame rate, both gamma curves, one data line, full brightness) that Desert Island sends at start-up, in M-VAVE's order, so that the newer FM-1s show correct colours. Only these values are taken; none of M-VAVE's code or its binary SDK is in Desert Island. | repo (`LICENSE.md` and the file's SPDX header read) |
| [Dinghy](https://github.com/zvenson/dinghy) 0.6.1 (`db6625d2`) | zvenson (The Firmware Hub) | GPL-3.0 | The newer-FM-1 screen fix: its table of M-VAVE's register values for the FM-1 (Desert Island's `LCD_SEQ` follows it) and its write-up, docs/NEWER-FM1-SCREEN.md. | repo |
| [h1](https://github.com/jakehandy/h1) 0.3.1 | Jake Handy | MIT | Found that sending M-VAVE's own register values fixes the newer FM-1 screens; Dinghy's fix, and so Desert Island's, follows his. Credit only: no h1 code is in this repository. | repo |
| [FMEL-1](https://github.com/AntonioAltea/fmel-1) v1.3 | Antonio Altea | GPL-3.0 | The sampler's tapes: `tools/gen_samples.py` reads FMEL-1's `mel_tapes.h` (fetched pinned by `tools/fetch_fmel_tapes.sh`) and decodes its tape data into the Vibe 1 (D VIBES), Flute 1 (A FLUTE, six keys) and cello (C CELLO, Strings 1) samples. The tapes are not in this repository; the build fetches them. | repo, notice |
| Mellotron M400S tapes (via FMEL-1) | Bernie Kornowicz (Taijiguy), who recorded them | Not GPL: his terms, "free to use" but not for commercial, for-profit software (as FMEL-1's LICENSING.md states). FMEL-1 asks that the tapes and the firmware containing them be shared freely and kept out of sale. | The recordings behind the three sampled sounds above. Desert Island is free and is not for sale. | **not verified** at the original source (his 2021 forum post and the Wayback copy); taken from FMEL-1's LICENSING.md |
| [Melodee](https://github.com/keremimo/melodee) | Kerem Kilic (Ellic Studio) | GPL-3.0 | The CZ-1 engine (native Casio CZ-1 tones, the 144-byte tone, the eight banks, Casio tone SysEx), which supplies many of the sounds; the second processor core's bring-up and its reliability fixes; the USB audio recording function; the Bluetooth MIDI glue and USB host; and, in the source tree but switched off in Desert Island's default build, the FM6 and P5 (Prophet) engines (GRAIN and FM TONE are also switched off in the default build: `FELUCCA_GRAIN=0`, `FELUCCA_QUAD=0`). | repo |
| MAME uPD933 model, by Devin Acker | Devin Acker | BSD-3-Clause | The CZ-1 engine's phase functions, envelope rate law and amplitude curve, ported to fixed point (through Melodee). | vendored (`LICENSES/BSD-3-Clause-uPD933.txt`) |
| Casio CZ-1 factory tones (A-1 to H-8) | Casio Computer Co., Ltd., 1986 | Casio's; no licence granted | The 64 factory tones as data (`assets/cz1-factory/`), which several catalog sounds (the jazz and pipe organs, piano, strings, brass, flutes, voices) are. The rights stay with Casio; included for CZ-1 compatibility. | notice (LICENSING.md); **not verified** with Casio |
| [Dexed](https://github.com/asb2m10/dexed) and [MSFA](https://github.com/google/music-synthesizer-for-android) | Pascal Gauthier (Dexed); Google Inc. (MSFA) | GPL-3.0 (Dexed); Apache-2.0 (MSFA) | The FM6 engine's synthesis, through Melodee. The FM6 engine is in the source tree and switched off in Desert Island's default build. | repo |
| [FIZZ](https://github.com/Quixotic7/FIZZ) and the Digitone import | Michael P Jones (Quixotic7) | MPL-2.0 | The FM TONE engine and the Digitone sound-file import (`web/fm1dnsnd.js`, `tools/dnsnd_*.mjs`, `tools/digitone/`) in the source tree; FM TONE is switched off in Desert Island's default build. The file format was decoded from files, clean-room, with no Elektron code or data; FIZZ's research notes on the Digitone II format were followed. Elektron and Digitone are trademarks of their owner. | repo (FIZZ); the clean-room statement is in `web/fm1dnsnd.js` |
| Rosen's ChoralRoot 0.14-dev remix ("Choralroot-remix-step20-timing") | Rosen (u/Creative_One919) | GPL-3.0-only | `P5_STAGE36` sample-loop optimisations in `firmware/src/eng_prophet_test.c` and the P5 page plan (switched off in Desert Island's default build, `FELUCCA_PROPHET=0`; documented in `LICENSING.md`). | notice (LICENSING.md) |
| Prophet-5 factory programs v1.03 | Sequential, 2025 | Sequential's; no licence granted | Not in Desert Island's default build (compiled in only with `FELUCCA_P5_FACTORY=1`). `assets/prophet5-factory/` holds the data, as ChoralRoot does. The rights stay with Sequential. | notice (LICENSING.md) |
| [Velo](https://github.com/charlesvestal/fm1-velocity) and [MONK-1](https://github.com/charlesvestal/fm1-monk) | Charles Vestal | GPL-3.0 | Key velocity and aftertouch sensing (`cr_sense.c`, the input and ADC layers), through ChoralRoot. | repo |
| [Optimist](https://github.com/w0ts/optimist) (through Melodee) | w0ts | GPL-3.0 | The bare-metal Bluetooth LE stack and WL82 radio driver. The radio's start-up table (`ble_rf_tables.h`) is data captured from M-VAVE's stock V15 firmware, with no licence stated upstream; LICENSING.md has the details. | repo |
| [SLOOP](https://github.com/isod89/sloop-fm1) | isod89 | GPL-3.0 | USB audio at 48 kHz (the resampler and its filter) and the designs of the look-ahead limiter and the stereo chorus (written anew). | repo |
| [fm1-x0x](https://github.com/charlesvestal/fm1-x0x) and Melodee's dual-core audio, after the JieLi SDK's `EnableOtherCpu` | Charles Vestal; Kerem Kilic | GPL-3.0 | The second core's bring-up and waiting loop. | repo (fm1-x0x), notice (LICENSING.md) |
| [genkigenki's SMK-37 port of Felucca](https://github.com/genkigenki/Felucca) | M. Geisler (genkigenki / makkuro) | GPL-3.0 | The SMK-37 board layer (`BOARD_SMK37`), carried since ChoralRoot's PR #14. No SMK-37 package of Desert Island is released in 1.0-beta1. | repo |
| [fm1-to-smk37](https://github.com/genkigenki/fm1-to-smk37) and [Vector37](https://github.com/genkigenki/Vector37) | M. Geisler (genkigenki / makkuro) | CC BY-NC 4.0 (the kit's text and tables); GPL-3.0 (Vector37) | Hardware notes and an emulator panel arrangement the SMK-37 build was checked against. Credit only; no text or code copied. | repo (the kit's LICENSE read) |
| [Skiff](https://github.com/illuminus5/skiff) | illuminus5 | GPL-3.0 | The SMK-37's TRS MIDI out driver (`smk_uart_tx.h`), brought to ChoralRoot by finlaysteven1-netizen. | repo |

## Fonts, icons, samples

| Project | Author and copyright | Licence | What Desert Island uses | Verified |
| --- | --- | --- | --- | --- |
| Inter Tight | The Inter Project Authors (Copyright 2022) | SIL OFL 1.1 | The screen's text and the web pages' text. Rasterised into the firmware at build time (`tools/gen_aa_font.py`). | vendored (`assets/fonts/OFL.txt`) |
| [Fukiai](https://github.com/hugelton/Fukiai) | Leo Kuroshita (Hügelton Instruments) | MIT | The icons: the screen's, rasterised at build time (`tools/gen_aa_icons.py`), and the web editor's icon font. | repo, vendored (`web/FUKIAI-LICENSE.txt`) |
| Versilian Studios VSCO-2 Community Edition and VCSL | Sam Gossner | CC0 1.0 | `assets/samples-cc0/`: instrument samples from ChoralRoot's tree. Not used by Desert Island's sampled profile. | repo (both) |

## Tools

| Project | Author and copyright | Licence | What Desert Island uses | Verified |
| --- | --- | --- | --- | --- |
| [M-Flasher](https://github.com/jvitkauskas/m-flasher) v0.11.0 | Julius Vitkauskas (Copyright (c) 2026) | MIT | The desktop app for putting a firmware on the FM-1 through the chip's USB download mode; bundled unmodified in `tools/mflasher/` for switching firmwares and recovery, checksum-verified (`sh tools/mflasher/verify.sh`). | repo (LICENSE file read), vendored (`tools/mflasher/LICENSE-MIT.txt`) |
| [M-Bootloader](https://github.com/jvitkauskas/m-bootloader) v2.3 | Julius Vitkauskas (Copyright (c) 2026) | MIT | The replacement boot loader with a recovery menu; its four files are bundled unmodified in `tools/mflasher/bootloader/`. | repo, vendored (`tools/mflasher/NOTICE.md`) |
| JieLi AC79 SDK | Zhuhai Jieli Technology Co., Ltd. | Apache-2.0 | Three unmodified files (`uboot.boot`, `cfg_tool.bin`, `eq_cfg_hw.bin`) that every `.fwsc` package holds, vendored in `tools/sdk/`; register sequences restated (no SDK code copied) for the second core and the radio calibration. The JieLi compiler toolchain is downloaded at build time and is not distributed here. | vendored (`tools/sdk/LICENSE`); the toolchain's licence **not verified** |
| [fm1-build](https://github.com/zvenson/fm1-build) (The Firmware Hub's shared build workflow) | zvenson | MIT | Builds and signs the release packages on GitHub (`.github/workflows/release.yml`); no code from it is in the package. | repo |
| [MvaveFM1Unbricker](https://github.com/Quixotic7/MvaveFM1Unbricker) and [FM-1-transporter](https://github.com/kurogedelic/FM-1-transporter) | Michael P Jones (Quixotic7); Leo Kuroshita | MIT | Recovery tools the docs and installers point to; nothing of them is bundled. | repo |
| Emscripten, SDL2, Pillow, fontTools, Python, Node | Their authors | Their own | Build and test tools (the browser and Mac emulators, the font and icon rasteriser, the web tests). None is distributed in the repository. | **not verified** |

## Ideas and inspiration

- The Telepathic Instruments Orchid (ORC-1): ChoralRoot's chord logic was made after it, and Desert Island's playing
  style is an Omnichord's. Desert Island is independent of and unaffiliated with Telepathic Instruments, Suzuki,
  M-VAVE or any maker named here. Orchid, Omnichord, M-VAVE, FM-1, SMK-37, Elektron, Digitone, Casio, CZ, Sequential
  and Prophet are trademarks of their owners.
- Rosen (u/Creative_One919) suggested some features ChoralRoot has, such as a full keyboard mode (his `P5_STAGE36` Prophet-5 code in `eng_prophet_test.c` is listed in the table above).
- [The Firmware Hub](https://thefirmwarehub.com) (zvenson): the install and update path, the signed builds and the
  rescue notes.

## Licence of Desert Island itself

GPL-3.0-only. Desert Island's changes on top of ChoralRoot, including its pixel art, are by Kyle Gillis (kgillis1992), made with AI coding assistants;
ChoralRoot's and Felucca's authors keep their copyright on their parts (see the headers and [LICENSING.md](LICENSING.md)).
