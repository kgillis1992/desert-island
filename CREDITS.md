# Credits

Desert Island 1.0-beta1 is a GPL-3.0-only fork of ChoralRoot 0.41 for the M-VAVE FM-1. These credits cover the default cello build, its companion software and the release tools. See the [GPL-3.0 text](LICENSE), the [licensing record](LICENSING.md) and the [third-party licence texts](LICENSES/).

## Code in Desert Island

| Project | Author or copyright holder | Licence | What Desert Island uses |
| --- | --- | --- | --- |
| [ChoralRoot FM-1](https://github.com/Quixotic7/ChoralRootFM1) | Michael P Jones (Quixotic7) and contributors | GPL-3.0-only | The chord and voicing engine descended from the [MIT-licensed monome choralroot](https://github.com/Quixotic7/choralroot), scales, fixed-point VA synth, effects, UI and sound editor, settings and storage, recovery stub, web installer and device manager, and the browser and Mac emulators. |
| [Felucca](https://github.com/hugelton/Felucca) | Copyright 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments | GPL-3.0-only | The FM-1 hardware layer, update loader, WHEEL tonewheel organ, SAMPLE playback, audio and MIDI plumbing, effects and build tools, inherited through ChoralRoot. |
| [Melodee](https://github.com/keremimo/melodee) | Kerem Kilic (Ellic Studio), with USB host contributions from recursivefieldinstruments | GPL-3.0-only | The CZ-1 phase-distortion engine and its native tone format, eight banks and SysEx handling. Also the USB audio capture ring and clock servo, legacy bank storage for backups, BLE MIDI integration, USB MIDI host enumeration and input, and CPU1 job validation and fault recovery. |
| [MAME uPD933 model](https://github.com/mamedev/mame/blob/master/src/devices/sound/upd933.cpp) | Devin Acker | BSD-3-Clause | The CZ-1 engine's phase functions, envelope rate law and amplitude curve, adapted to fixed-point C in `cz_native.c` through Melodee. |
| [felucca-bsp flash wait](https://github.com/hugelton/felucca-bsp/pull/12) | Julius Vitkauskas | MPL-2.0 | The busy-safe wait in `fm1_flash_wait.h`, called by the flash driver to finish erase and write operations on both FM-1 flash chips. |
| [Velo](https://github.com/charlesvestal/fm1-velocity) and [MONK-1](https://github.com/charlesvestal/fm1-monk) | Charles Vestal | GPL-3.0-only | Velo's analog key scan, velocity state machine and ADC reads, and MONK-1's aftertouch and touch-velocity curves, adapted in ChoralRoot's key sensing and input layer. |
| [Optimist](https://github.com/w0ts/optimist) | w0ts | GPL-3.0-only | The Bluetooth LE stack and WL82 radio driver, via Melodee. The stack is linked into the FM-1 image and Bluetooth defaults to off. |
| [SLOOP 2.5](https://github.com/isod89/sloop-fm1) | isod89, building on Leo Kuroshita's Felucca | GPL-3.0-only | The 48 kHz USB audio resampler and 12-tap Q15 filter table, adapted for ChoralRoot's six-channel capture. |
| [fm1-x0x](https://github.com/charlesvestal/fm1-x0x) | Charles Vestal, building on Kerem Kilic's Melodee | GPL-3.0 | The standard package's second-core start-up, entry and job-wait loop. |
| [JieLi AC79 SDK](https://gitee.com/Jieli-Tech/fw-AC79_AIoT_SDK) | Zhuhai Jieli Technology Co., Ltd., with the radio calibration rewritten in C by Charles Vestal | Apache-2.0 | The radio calibration routines in `fm1_rf_cal.h`. Every `.fwsc` also contains three unmodified SDK files, `uboot.boot`, `cfg_tool.bin` and `eq_cfg_hw.bin`. |

## Sounds and data in Desert Island

| Source | Author or copyright holder | Licence or terms | What Desert Island uses |
| --- | --- | --- | --- |
| [FMEL-1 v1.3 tape set](https://github.com/AntonioAltea/fmel-1/blob/main/LICENSING.md) | Bernie Kornowicz (Taijiguy), recorded from a Mellotron M400S and packed for FMEL-1 by Antonio Altea | FMEL-1 firmware is GPL-3.0. The recordings are shared for non-commercial use under Taijiguy's terms as documented by FMEL-1. | D VIBES (Vibe 1), A FLUTE (Flute 1) and C CELLO (Strings 1). The build decodes and repacks five vibe, six flute and six cello zones from FMEL-1's tape header. |
| [Casio CZ-1 factory tones](assets/cz1-factory/README.md) | Casio Computer Co., Ltd., 1986 | No licence granted | All 64 native tones (A-1 through H-8), via Melodee. The sound catalog uses selected tones for its organs, piano, strings, brass, flutes and voices. |
| [Inter Tight](https://github.com/rsms/inter-tight) | Copyright 2022 The Inter Project Authors | SIL OFL 1.1 | The rasterized screen fonts, including the large home-screen type, and the site's text font. |
| [Desert Island pixel art](firmware/src/cr_di_screen.c) | Kyle Gillis (kgillis1992) | GPL-3.0-only | The pixel-art island drawn on the home and idle screens. |
| [M-VAVE V15 radio tables](docs/ble/BLE_MIDI.md) | M-VAVE, captured by Optimist and carried through Melodee | No upstream licence stated | The WL82 radio start-up register values in the FM-1 package's resource region. |

The VA and WHEEL sounds are synthesized in code. See the [licensing record](LICENSING.md) for notices covering legacy source code.

## Ideas and solutions we followed

| Project or instrument | Author or maker | Source licence | What Desert Island uses |
| --- | --- | --- | --- |
| [fm1_open](https://github.com/m-vave/fm1_open) | Copyright 2026 M-VAVE (珠海笙科智能科技有限公司) | GPL-3.0-only with an FM1 SDK linking exception | The ST7789V register values and their ordering from `app/board/lcd.inc`, expressed in Desert Island's own screen initialization table. |
| [Dinghy 0.6.1](https://github.com/zvenson/dinghy/commit/db6625d2) | zvenson | GPL-3.0 | The FM-1 screen fix based on M-VAVE's ST7789V start-up sequence. |
| [h1](https://github.com/jakehandy/h1) | Jake Handy | MIT | The finding that M-VAVE's register values fix the newer FM-1 displays, followed by Dinghy and Desert Island. |
| [SLOOP 2.6](https://github.com/isod89/sloop-fm1) | isod89 | GPL-3.0-only | The look-ahead limiter and two-tap stereo chorus designs, implemented in ChoralRoot's own fixed-point DSP. |
| [Melodee 1.4](https://github.com/keremimo/melodee) | Kerem Kilic (Ellic Studio) | GPL-3.0-only | The approach of sharing effects work between the two cores and using word-at-a-time memory operations, implemented in ChoralRoot's integer code. |
| [JieLi AC79 SDK](https://gitee.com/Jieli-Tech/fw-AC79_AIoT_SDK) | Zhuhai Jieli Technology Co., Ltd. | Apache-2.0 | The second-core start and hold sequence, power rail settings and USB host register sequences, expressed in the FM-1 hardware layer. |
| [Orchid](https://telepathicinstruments.com/) and [Omnichord](https://suzukimusic-global.com/) | Telepathic Instruments and Suzuki Musical Instrument Corporation | Commercial instruments | Orchid inspired ChoralRoot's chord and voicing logic. Omnichord inspired Desert Island's chord-and-lead playing layout. |

## Tools that ship with the release

The recovery tools are bundled unchanged in [the release source tree](tools/mflasher/). The signing workflow runs on GitHub.

| Tool | Author or copyright holder | Licence | What Desert Island uses |
| --- | --- | --- | --- |
| [M-Flasher v0.11.0](https://github.com/jvitkauskas/m-flasher/releases/tag/v0.11.0) | Copyright 2026 Julius Vitkauskas | MIT | The macOS, Windows and Linux binaries for flashing and recovering the FM-1 through its USB download mode. |
| [M-Bootloader v2.3](https://github.com/jvitkauskas/m-bootloader/releases/tag/v2.3) | Copyright 2026 Julius Vitkauskas | MIT | Four binaries for the optional replacement bootloader and its recovery menu. |
| [fm1-build](https://github.com/zvenson/fm1-build) | zvenson (The Firmware Hub) | MIT | The GitHub Actions workflow that builds the release and signs an attestation for each package and app image. |
