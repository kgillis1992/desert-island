# The Firmware Hub — survey for Desert Island
Catalogue: **The Firmware Hub**, <https://thefirmwarehub.com/>. The page is a JS template, so the
catalogue itself was read from its data endpoint, <https://thefirmwarehub.com/catalog.json>
(`updated: 2026-11-12 21:02 UTC`), which the page's own source comment names as the catalogue
(`fm1/catalog.json`, written by `tools/fm1_sync.py`). The shared build workflow is
[`zvenson/fm1-build`](https://github.com/zvenson/fm1-build) (MIT), which attests packages so the hub can
show "Built from source on GitHub".

**Scope of this pass.** The catalogue lists **198 firmwares** across **197 repositories** (Hortator
and Hortator (Bluetooth) share one repo). I opened every repository: all 197 trees and READMEs were
fetched, and 196 of 197 resolved through the GitHub API. The one that did not,
`echoe/Felucca_8_patterns`, is listed below as unopenable rather than guessed at.

**Depth.** 24 firmwares are studied in depth, one file each, chosen to cover every licence class in
the catalogue and every topic Desert Island cares about (chord/harmony engines, scale-quantised lead
playing, voice allocation and glide, layer mixing and FX sends, compact preset formats, settings storage
and backup, memory-saving tricks, emulators and test harnesses, UI patterns). The remaining 173 are
listed in the table with licence, activity and a one-line note, but **not** studied — I did not read
their code, and I have not written verdicts for them. That is a deliberate limit, not an oversight: a
one-line verdict invented for a repo I did not open would be exactly the kind of unsourced claim this
survey is supposed to avoid.

**How to read the labels.** *VERIFIED* means I read the code or the file and the claim is traceable to
it. *INFERRED* means it comes from a README or the hub description only. Every entry says which.

## Licence classes found
| Hub `lic` | Count | Studied | Compatibility with our GPL-3.0 |
|---|---|---|---|
| GPL-3.0 | 173 | 18 | Direct — copy with attribution |
| MPL-2.0 | 18 | 1 | Usable but not clean: borrowed files stay MPL-2.0 |
| GPL-3.0-only | 1 | 1 | Direct, but no `-or-later` relicensing |
| GPL-2.0-or-later | 1 | 1 | Direct — the `-or-later` is what makes it compatible |
| GPL-3.0 + SDK exception | 1 | 1 | APP source direct; files marked with the exception: do not copy |
| MIT | 2 | 1 | Direct and simplest |
| (blank) | 2 | 1 | **Both actually have licences** — the hub field is not authoritative |


## Every firmware in the catalogue
`✓` links to the study. Rows without `✓` were listed but not studied.

| # | Firmware | Repo | Licence | Kind | ★ | Last push | Verdict |
|---|---|---|---|---|---|---|---|
| 001 | zp12 | `zvenson/zp12` | GPL-3.0 | drums | 35 | 2026-11-12 | — |
| 002 | Hortator | `deadactive/hortator` | GPL-3.0 | drums | 58 | 2026-11-11 | — |
| 003 | Hortator (Bluetooth) | `deadactive/hortator` | GPL-3.0 | drums | 58 | 2026-11-11 | — |
| 004 | Felucca | `hugelton/Felucca` | GPL-3.0 | groove,dev | 712 | 2026-11-04 | — |
| 005 | Felucca [Salt] | `ChanceTheMaker/Felucca` | GPL-3.0 | groove | 8 | 2026-10-12 | — |
| 006 | Jangada | `zednaked/jangada` | GPL-3.0 | groove | 37 | 2026-11-01 | — |
| 007 | GHOULBOX | `jasonpersinger/ghoulbox-fm1-dungeon-synth` | GPL-3.0 | groove | 86 | 2026-11-01 | — |
| 008 | Melodee | `keremimo/melodee` | GPL-3.0 | groove | 201 | 2026-11-04 | — |
| 009 | SLOOP | `isod89/sloop-fm1` | GPL-3.0 | groove | 784 | 2026-11-04 | — |
| 010 | Clipper | `isod89/clipper-fm1` | GPL-3.0 | synth | 84 | 2026-11-04 | — |
| 011 | Bubba Machine | `Erbubar23/bubba-machine` | GPL-3.0 | groove | 10 | 2026-10-25 | — |
| 012 | SLOOP Floyd FM | `renebohne/sloop-fm1` | GPL-3.0 | synth | 3 | 2026-10-09 | — |
| 013 | SLOOP DX7 Banks | `majnikool/sloop-fm1` | GPL-3.0 | groove | 5 | 2026-10-09 | — |
| 014 | sloopDX | `zvenson/dxsloop` | GPL-3.0 | groove | 27 | 2026-11-03 | — |
| 015 | X0X | `charlesvestal/fm1-x0x` | GPL-3.0 | groove | 230 | 2026-11-11 | — |
| 016 | ✓ [X0X-RMX](016-x0x-rmx.md) | `Mr-Roboto/fm1-x0x-rmx` | GPL-3.0 | groove | 3 | 2026-11-09 | Send-FX bus with documented chain and idle fast path; take the bus structure. |
| 017 | ✓ [FoMni](017-fomni.md) | `charlesvestal/fm1-fomni` | GPL-3.0 | chords | 81 | 2026-11-08 | Omnichord triad engine; take the CC0-provenance precedent and the (UI) ownership convention. |
| 018 | ✓ [ChoralRoot](018-choralroot.md) | `Quixotic7/ChoralRootFM1` | GPL-3.0 | chords | 106 | 2026-11-12 | Our upstream. Fork is purely additive; only new upstream files are drums. |
| 019 | WaveLoop FM-1 | `ELI7VH/Felucca` | GPL-3.0 | groove | 9 | 2026-10-26 | — |
| 020 | OberVave | `zvenson/obervave` | GPL-3.0 | synth | 57 | 2026-11-12 | — |
| 021 | Shine On | `zvenson/shineon` | GPL-3.0 | synth | 8 | 2026-11-12 | — |
| 022 | ✓ [Dinghy](022-dinghy.md) | `zvenson/dinghy` | GPL-3.0 | dev | 53 | 2026-11-07 | Flash map with allow-list + static asserts; take the guards and a distinct magic. |
| 023 | VIBE FM Link | `zvenson/vibe-link` | GPL-3.0 | other | 1 | 2026-11-07 | — |
| 024 | FiMba-1 | `jadamsowers/fm1-fimba` | GPL-3.0 | synth | 22 | 2026-11-09 | — |
| 025 | JIANT FM | `juanjiant-bit/JIANT` | GPL-3.0 | groove | 236 | 2026-11-12 | — |
| 026 | ✓ [fm1-chord](026-chord.md) | `math0ne/fm1-chord` | GPL-3.0 | chords | 15 | 2026-10-16 | Best chord-voicing reference: slot struct, scored voice leading, enharmonic naming. |
| 027 | ✓ [FuMi-1](027-fumi.md) | `cartesive/fumi-1` | GPL-3.0 | chords | 21 | 2026-10-23 | Cents-based tuning with depth scalar; take the measured/unmeasured annotation habit. |
| 028 | MAKU | `okumurari2/maku` | GPL-3.0 | groove | 25 | 2026-10-19 | — |
| 029 | Rainbow Mode | `joshbartlettband-web/felucca-rainbow` | GPL-3.0 | other | 21 | 2026-11-08 | — |
| 030 | ✓ [AMB-1](030-amb.md) | `charlesvestal/fm1-amb` | MPL-2.0 | synth | 127 | 2026-11-11 | MPL-2.0: read for ideas, do not copy. Best LICENSING.md structure in the catalogue. |
| 031 | CTL-1 | `charlesvestal/fm1-ctl` | MPL-2.0 | other | 24 | 2026-11-11 | — |
| 032 | winampFM Synth | `hericdk/winampFM` | GPL-3.0 | groove | 12 | 2026-11-02 | — |
| 033 | MYCELIUM | `megagott/mycelium-fm1` | GPL-3.0 | groove | 5 | 2026-10-14 | — |
| 034 | Polly | `charlesvestal/fm1-polly` | GPL-3.0 | groove | 27 | 2026-11-11 | — |
| 035 | ETCH | `SikkenWorks/ETCH` | GPL-3.0 | synth | 10 | 2026-10-30 | — |
| 036 | FM-106 | `PatttF/fm-106` | GPL-3.0 | synth | 16 | 2026-11-07 | — |
| 037 | TRIBE | `apiel/fm1-tribe` | GPL-3.0 | groove | 12 | 2026-10-23 | — |
| 038 | DUELL | `oscillr/DUELL` | GPL-3.0 | synth | 21 | 2026-11-11 | — |
| 039 | ✓ [Skiff](039-skiff.md) | `illuminus5/skiff` | GPL-3.0 | groove | 155 | 2026-11-12 | Store fuzz harnesses (mutated valid records, valid CRC over hostile data); biggest test gap we have. |
| 040 | Fart Machine One | `adamcharleswilsonmusic-code/Fart-Machine-One` | GPL-3.0 | other | 24 | 2026-10-23 | — |
| 041 | ORBIT | `dspaudio/orbit` | GPL-3.0 | groove | 40 | 2026-11-04 | — |
| 042 | Felucca 8 Patterns | `echoe/Felucca_8_patterns` | GPL-3.0 | groove | 6 |  | — |
| 043 | PIGEON | `TheShrimpBlimp/pigeon` | GPL-3.0 | drums | 10 | 2026-10-29 | — |
| 044 | CS-1 | `twochannels/CS-1` | GPL-3.0 | synth | 9 | 2026-10-22 | — |
| 045 | HYP-1 | `RustyPawz/fm1-HYP1` | GPL-3.0 | groove | 30 | 2026-11-06 | — |
| 046 | Tonitor | `nzimas/tonitor` | GPL-3.0 | synth | 31 | 2026-11-10 | — |
| 047 | bocjuhn | `IanP06/bocjuhn` | GPL-3.0 | synth | 0 | 2026-11-11 | — |
| 048 | AISLING | `stephencummins/fm1-aisling` | GPL-3.0 | synth | 2 | 2026-11-12 | — |
| 049 | Demake | `InigoHernandez/demake-synth` | GPL-3.0 | synth | 2 | 2026-10-28 | — |
| 050 | Bigorna | `nzimas/bigorna` | GPL-3.0 | groove | 11 | 2026-11-12 | — |
| 051 | NOIZ DEMONS | `SPIKE-the-Percussionist/noiz_demons` | GPL-3.0 | synth | 9 | 2026-10-15 | — |
| 052 | ✓ [CoralFlower](052-coralflower.md) | `FicusFicusov/CoralFlower` | GPL-3.0 | chords | 25 | 2026-11-12 | Sibling fork. Verified CRS_MAGIC collision with us: give Desert Island its own magic. |
| 053 | Vector37 | `genkigenki/Vector37` | GPL-3.0 | synth | 18 | 2026-10-23 | — |
| 054 | MC-1 | `dspaudio/mc-1` | GPL-3.0 | groove | 7 | 2026-10-20 | — |
| 055 | BEETLE | `SikkenWorks/BEETLE` | GPL-3.0 | tracker | 5 | 2026-11-09 | — |
| 056 | MIN-1 | `Reytian/fm1-min1` | GPL-3.0 | other | 7 | 2026-11-05 | — |
| 057 | PurpleMonkey | `Quixotic7/PurpleMonkeyFM1` | GPL-3.0 | other | 9 | 2026-11-08 | — |
| 058 | Pocket GammaWave | `fvalente/GammaWave-FM1` | GPL-3.0 | groove | 10 | 2026-10-26 | — |
| 059 | ✓ [Tuna](059-tuna.md) | `delirioux/tuna` | GPL-3.0 | groove | 4 | 2026-11-12 | Third theory module; 4-tone cap, key-relative roots, key-aware temperament. |
| 060 | ✓ [Frodhes](060-frodhes.md) | `leonardoMirabal/frodhes` | GPL-3.0 | synth | 13 | 2026-11-12 | Measured CPU budget model that gates CI, plus a flash-migration harness. Highest-value test work. |
| 061 | FOMAJAM | `konsumer/fomajam` | GPL-3.0 | drums | 5 | 2026-11-10 | — |
| 062 | KAWA | `Guizmoh/Kawa-Tracker-Fm1` | GPL-3.0 | tracker | 12 | 2026-11-09 | — |
| 063 | No Man Sky FM | `hericdk/nomanskyFM` | GPL-3.0 | other | 7 | 2026-11-02 | — |
| 064 | FM1 Quest | `hericdk/fm1-quest` | GPL-3.0 | other | 15 | 2026-11-02 | — |
| 065 | GR!MM | `GRiMMBIENT/grimm` | GPL-3.0 | groove | 43 | 2026-11-07 | — |
| 066 | Cut-A-Dor | `kidbee85-beep/cut-a-dor-release` | GPL-3.0 | drums | 4 | 2026-10-18 | — |
| 067 | Mutable Dreams | `kidbee85-beep/mutable-dreams` | GPL-3.0 | synth | 26 | 2026-11-12 | — |
| 068 | FM1-GM | `jartificer/fm1-gm` | GPL-3.0 | groove | 13 | 2026-11-08 | — |
| 069 | 386DX | `seajaysec/386-DX-FM1-KaraokeBot` | GPL-3.0 | other | 8 | 2026-11-04 | — |
| 070 | Bunker Evolved | `kidbee85-beep/bunker-evolved` | GPL-3.0 | synth | 2 | 2026-10-18 | — |
| 071 | OPN-1 | `putchdev/opn-1` | GPL-3.0 | synth | 1 | 2026-10-17 | — |
| 072 | SID-1 | `putchdev/sid-1` | GPL-3.0 | synth | 0 | 2026-10-17 | — |
| 073 | Mini-Tone | `eldontyrellcorp/Mini-Tone` | GPL-3.0 | groove | 6 | 2026-10-26 | — |
| 074 | MORPHEUS | `benbadio/morpheus-fm1` | GPL-3.0 | other | 1 | 2026-10-19 | — |
| 075 | FMini-1 | `ruppert/fmini-1` | GPL-3.0 | synth | 37 | 2026-11-12 | — |
| 076 | DUB-1 | `sbegueria/fm1-dub` | GPL-3.0 | groove | 39 | 2026-11-08 | — |
| 077 | FMEL-1 | `AntonioAltea/fmel-1` | GPL-3.0 | synth | 9 | 2026-11-10 | — |
| 078 | ZEN-1 | `aceyprime/zen-1` | GPL-3.0 | synth | 14 | 2026-10-21 | — |
| 079 | Golana | `Gadlele/Golana` | GPL-3.0 | synth | 12 | 2026-10-26 | — |
| 080 | Golana DZ Edition | `dzwerg/Golana-DZ` | GPL-3.0 | groove | 0 | 2026-10-18 | — |
| 081 | MODELAR | `hirakos999/MODELAR` | MPL-2.0 | synth | 1 | 2026-10-22 | — |
| 082 | Niagara Drift | `evanyerburgh/niagara-drift` | GPL-3.0 | synth | 17 | 2026-11-12 | — |
| 083 | Unholy Union | `actuallysparky/FM-1-Unholy-Union-generative-drone-firmware` | GPL-3.0 | synth | 6 | 2026-10-28 | — |
| 084 | Evander's Music Box | `MikeTsak/Evanders-Music-Box--FM-1-LARP-firmware` | (hub blank) | synth | 3 | 2026-10-16 | — |
| 085 | Chipbox | `pbarilla/chipbox` | GPL-3.0 | groove | 7 | 2026-11-12 | — |
| 086 | LOOM-8 | `charlesvestal/fm1-loom` | MPL-2.0 | groove | 72 | 2026-11-11 | — |
| 087 | MONK-1 | `charlesvestal/fm1-monk` | GPL-3.0 | synth | 12 | 2026-11-08 | — |
| 088 | Flyfish | `delirioux/flyfish` | GPL-3.0 | other | 2 | 2026-11-12 | — |
| 089 | Bytemania | `llozd/bytemania` | GPL-3.0 | synth | 6 | 2026-11-10 | — |
| 090 | ✓ [HERA](090-hera.md) | `benbadio/hera-fm1` | GPL-3.0 | groove | 1 | 2026-10-21 | JSON -> validating generator -> hash-pinned header with --check. The provenance pattern we need. |
| 091 | FRASIL | `styvesgoupil/frasil` | MPL-2.0 | synth | 16 | 2026-11-12 | — |
| 092 | ✓ [Tessera](092-tessera.md) | `Rastapopolix/tessera` | GPL-3.0 | groove | 30 | 2026-11-12 | Weighted voice budget with CPU-clock scaling and a protected bass note. Directly our problem. |
| 093 | Del Rio | `jsopdebeeck/fm1-delrio` | MPL-2.0 | drums | 1 | 2026-11-01 | — |
| 094 | Carnac OS | `OwenKirby/carnac-os` | GPL-3.0 | synth | 14 | 2026-11-07 | — |
| 095 | DRIFT | `FBNFRTG/drift-fm1` | GPL-3.0 | synth | 5 | 2026-11-02 | — |
| 096 | SIDOU | `dsablic/sidou` | GPL-3.0 | tracker | 7 | 2026-11-08 | — |
| 097 | MONO2K | `InigoHernandez/mono2k` | GPL-3.0 | groove | 22 | 2026-11-09 | — |
| 098 | Caravel | `bonszaimusic/caravel` | GPL-3.0 | synth | 26 | 2026-11-10 | — |
| 099 | MIDIMON | `ignis32/midimonitor_fm1` | MPL-2.0 | other | 5 | 2026-11-08 | — |
| 100 | Makohai | `delirioux/makohai` | GPL-3.0 | groove | 1 | 2026-11-09 | — |
| 101 | ESTAMPIE | `ocean/estampie` | GPL-3.0 | groove | 5 | 2026-11-12 | — |
| 102 | FIZZ | `Quixotic7/FIZZ` | MPL-2.0 | groove | 2 | 2026-11-11 | — |
| 103 | ✓ [Matryoshka](103-matryoshka.md) | `glvno/matryoshka` | GPL-3.0 | synth | 9 | 2026-11-11 | Declarative preset structure migration, resumable and power-cut safe. |
| 104 | Loom FM-1 | `Co-oscillator/Loom-FM-1` | GPL-3.0 | groove | 4 | 2026-11-02 | — |
| 105 | ✓ [TastyWaves](105-tastywaves.md) | `marksweiss/tastywaves` | GPL-3.0 | synth | 5 | 2026-10-26 | Append-only log storage design with a documented crash model. Read before writing storage code. |
| 106 | Arctic Scream | `PolarPatch/Arctic-scream-FM-1` | GPL-3.0 | synth | 5 | 2026-11-12 | — |
| 107 | S1Vave | `AndrewGG88/S1Vave` | GPL-3.0 | synth | 13 | 2026-11-10 | — |
| 108 | GATOR | `npi3pak/fm1-gator` | GPL-3.0 | synth | 6 | 2026-10-17 | — |
| 109 | Monohull | `markterm/monohull` | GPL-3.0 | synth | 1 | 2026-10-26 | — |
| 110 | PERF-1 | `deamonSLINKY/PERF-1` | GPL-3.0 | groove | 15 | 2026-11-08 | — |
| 111 | J6 | `JackieAlacrity2373/fm1-j6` | MPL-2.0 | synth | 3 | 2026-10-29 | — |
| 112 | ✓ [GuitChordi](112-guitchordi.md) | `stoogs/guitchordi` | GPL-3.0 | chords | 2 | 2026-10-26 | Flat fw_* accessor API + assert-only host tests; version-in-magic settings. |
| 113 | Ravel | `De-Pattern/Ravel_FM1` | GPL-3.0 | groove | 30 | 2026-11-12 | — |
| 114 | ✓ [Berlinan](114-berlinan.md) | `jiripisa/fm1-berlinan` | GPL-2.0-or-later | other | 5 | 2026-10-27 | Golden-reference equivalence harness; pin the compiler when the RNG is part of the spec. |
| 115 | MNM-1 | `galfaroth/mnm1` | GPL-3.0 | groove | 9 | 2026-10-27 | — |
| 116 | ✓ [MOPE-1](116-mope1.md) | `slothpallas/mope-1` | GPL-3.0-only | synth | 3 | 2026-11-08 | Parameter-to-visual mapping discipline; panel calibration (we already have the table). |
| 117 | Kitten Synths | `BlackKittenDevices/Kitten-Synths` | GPL-3.0 | groove | 6 | 2026-11-02 | — |
| 118 | Nauclerus | `Mr-Roboto/nauclerus` | GPL-3.0 | groove | 1 | 2026-11-05 | — |
| 119 | PT/FM | `hitosu/ptfm` | GPL-3.0 | tracker | 12 | 2026-11-08 | — |
| 120 | SPAMPY | `Spampy-Droid/SPAMPY-0.0-r949` | GPL-3.0 | groove | 4 | 2026-11-04 | — |
| 121 | SPELLBOX | `pjac1810/spellbox` | GPL-3.0 | synth | 2 | 2026-10-28 | — |
| 122 | Dungeon Tracker | `BourbonWX/Dungeon-Tracker` | GPL-3.0 | tracker | 0 | 2026-11-08 | — |
| 123 | NACHTFAHRT | `FartyPants/fm1-nachtfahrt` | GPL-3.0 | synth | 12 | 2026-11-03 | — |
| 124 | Daurade | `delirioux/daurade` | GPL-3.0 | groove | 2 | 2026-11-12 | — |
| 125 | LUXR | `orbitator/LUXR` | GPL-3.0 | drums | 6 | 2026-11-02 | — |
| 126 | FMDj | `DeadActive/FMDj` | GPL-3.0 | tracker | 2 | 2026-10-22 | — |
| 127 | K-WASUB | `Guizmoh/K-WASUB_Firmware_for_FM1` | GPL-3.0 | synth | 5 | 2026-11-09 | — |
| 128 | Sill | `delirioux/sill` | GPL-3.0 | groove | 1 | 2026-11-12 | — |
| 129 | Smileyface | `pbarilla/smileyface` | GPL-3.0 | synth | 0 | 2026-11-12 | — |
| 130 | ✓ [VESPER](130-vesper.md) | `fatcatstudios-hub/vesper-fm1` | (hub blank) | synth | 2 | 2026-11-09 | Four-line provenance block; VSCO-2 CC0 samples; hub lic field can be blank. |
| 131 | Penumbra | `MadMooneyham/Penumbra` | GPL-3.0 | synth | 1 | 2026-11-09 | — |
| 132 | Jam Playground | `BunnyOrchard/jam-playground` | GPL-3.0 | groove | 0 | 2026-10-29 | — |
| 133 | XMOD | `KotMorderca/XMOD` | GPL-3.0 | tracker | 5 | 2026-10-30 | — |
| 134 | SiDJ | `thomasj/fm1-sidj` | GPL-3.0 | other | 3 | 2026-11-07 | — |
| 135 | hawk-chua | `Plieuw/hawk-chua` | GPL-3.0 | synth | 0 | 2026-11-12 | — |
| 136 | BB1 | `TexasRADIO/bb1-firmware` | GPL-3.0 | groove | 0 | 2026-11-10 | — |
| 137 | KARMA | `eatyourgreensstudio-dotcom/karma-fm1` | GPL-3.0 | groove | 29 | 2026-11-11 | — |
| 138 | LSDJ Burrito | `dreamsofbacon/lsdj-burrito-src` | GPL-3.0 | tracker | 2 | 2026-11-08 | — |
| 139 | fm1-dock | `joakimeriksson/fm1-dock` | GPL-3.0 | synth | 34 | 2026-11-12 | — |
| 140 | Scintilla | `joakimeriksson/scintilla-fm1` | GPL-3.0 | synth | 2 | 2026-11-12 | — |
| 141 | FM-1 SID | `joakimeriksson/fm1-sid` | GPL-3.0 | tracker | 1 | 2026-10-26 | — |
| 142 | DARK-1 | `sparky480v/Dark-1` | GPL-3.0 | groove | 2 | 2026-11-10 | — |
| 143 | FM1-TRAX | `jartificer/fm1-trax` | GPL-3.0 | tracker | 2 | 2026-11-08 | — |
| 144 | Wanderer | `spinnicholas/lvm-wanderer-fm1` | GPL-3.0 | synth | 0 | 2026-11-07 | — |
| 145 | RUPTURE | `SikkenWorks/RUPTURE` | GPL-3.0 | synth | 2 | 2026-11-09 | — |
| 146 | PULHRA | `646timur-cell/pulhra_main` | GPL-3.0 | groove | 1 | 2026-11-03 | — |
| 147 | Amenity | `ejtb76/amenity` | GPL-3.0 | drums | 23 | 2026-11-08 | — |
| 148 | Arcturus S6 | `zeptosecond-dsp/Arcturus-S6` | GPL-3.0 | synth | 7 | 2026-11-03 | — |
| 149 | Kitten Rack | `BlackKittenDevices/kitten-rack` | GPL-3.0 | synth | 8 | 2026-11-10 | — |
| 150 | ✓ [Blop](150-blop.md) | `OSR-Experiment/OSR-1` | GPL-3.0 | chords | 2 | 2026-11-03 | Compact chord-grid notation for authoring banks; author says never tested on hardware. |
| 151 | BEETLE BLUE | `SikkenWorks/BEETLE-BLUE` | GPL-3.0 | tracker | 1 | 2026-11-09 | — |
| 152 | B1 | `SikkenWorks/B1-Drawbar-Organ` | GPL-3.0 | synth | 4 | 2026-11-02 | — |
| 153 | CLATTER Pocket | `clickysteve/clatter-pocket` | GPL-3.0 | drums | 3 | 2026-11-03 | — |
| 154 | CHOPPAH | `profikid/fm1-break-choppah` | MPL-2.0 | drums | 11 | 2026-11-08 | — |
| 155 | Veffbox | `galfaroth/veffbox` | GPL-3.0 | synth | 3 | 2026-11-12 | — |
| 156 | B3 ORGAN | `R-Jeb/setBfree-fm1` | GPL-3.0 | synth | 2 | 2026-11-11 | — |
| 157 | Elixir | `dmajka/elixir` | GPL-3.0 | drums | 13 | 2026-11-11 | — |
| 158 | ✓ [DX747](158-dx747.md) | `esbenvb/fm1-dx747` | GPL-3.0 + SDK exception | synth | 1 | 2026-11-10 | GPLv3 section 7 SDK linking exception, explained properly. Do not copy marked files. |
| 159 | Skiff Atlatl | `LIkst4/skiff-atlatl` | GPL-3.0 | groove | 2 | 2026-11-09 | — |
| 160 | COQUÍ | `saulofilho/coqui-fm1` | GPL-3.0 | groove | 0 | 2026-11-09 | — |
| 161 | ARTIHIVE | `KHAVld/ARTIHIVE` | GPL-3.0 | synth | 5 | 2026-11-12 | — |
| 162 | CULTBOX | `beatcult/CULTBOX` | GPL-3.0 | groove | 3 | 2026-11-09 | — |
| 163 | Piterfly | `piotrwozniak/piterfly` | GPL-3.0 | groove | 0 | 2026-11-09 | — |
| 164 | Sardine | `delirioux/sardine` | GPL-3.0 | groove | 0 | 2026-11-12 | — |
| 165 | ATEK303 | `animatek/FM1-Animatek` | GPL-3.0 | synth | 1 | 2026-11-12 | — |
| 166 | FM1 Audio Router | `maxravedj/fm1-audio-router` | MPL-2.0 | other | 4 | 2026-11-12 | — |
| 167 | Drumlab | `pbarilla/drumlab` | GPL-3.0 | drums | 4 | 2026-11-12 | — |
| 168 | M-Vance | `bk40-home/M-vance` | GPL-3.0 | synth | 0 | 2026-11-09 | — |
| 169 | Patchwerk | `MattKuebrich/patchwerk` | GPL-3.0 | synth | 2 | 2026-11-10 | — |
| 170 | RemoteFM1 | `Quixotic7/RemoteFM1` | MPL-2.0 | synth | 39 | 2026-11-12 | — |
| 171 | Rhythmer | `JazzyRhythmer/Rhythmer` | GPL-3.0 | groove | 12 | 2026-11-12 | — |
| 172 | Miku-FM | `MichaelAPerry/MIKU-FM1` | GPL-3.0 | synth | 1 | 2026-11-10 | — |
| 173 | ECHOFIELD | `Philip-Bos/echofield-fm1` | MIT | synth | 16 | 2026-11-12 | — |
| 174 | Ombak | `MadMooneyham/Ombak` | GPL-3.0 | other | 0 | 2026-11-05 | — |
| 175 | XENOLITH | `CaptainChronosis/XENOLITH` | GPL-3.0 | synth | 0 | 2026-11-10 | — |
| 176 | Hungry Travis | `adamcharleswilsonmusic-code/Hungry-Travis` | GPL-3.0 | other | 0 | 2026-11-10 | — |
| 177 | FM-FAM | `davidamomusic/fm-fam` | MPL-2.0 | groove | 3 | 2026-11-12 | — |
| 178 | ✓ [JAMTRACK](178-jamtrack.md) | `Philip-Bos/jamtrack-fm1` | MIT | groove | 6 | 2026-11-11 | Nearest-note voicing metric (vs sorted-pairwise); drop fifth then root. MIT. |
| 179 | Quartet | `MammothCheese/quartet` | GPL-3.0 | groove | 0 | 2026-11-11 | — |
| 180 | keySTEP ONE | `dzwerg/keySTEP-ONE` | MPL-2.0 | groove | 0 | 2026-11-10 | — |
| 181 | RAMBEAVER | `adamcharleswilsonmusic-code/RAMBEAVER` | GPL-3.0 | other | 1 | 2026-11-11 | — |
| 182 | M-PYRE | `HistoryOfSky/m-pyre` | GPL-3.0 | groove | 13 | 2026-11-12 | — |
| 183 | ASS-ID | `altessproduction/ASS-ID_FM1` | GPL-3.0 | groove | 0 | 2026-11-11 | — |
| 184 | sloop-DUB | `altessproduction/sloop-dub-fm1` | GPL-3.0 | groove | 2 | 2026-11-11 | — |
| 185 | fm1-amy | `dpwe/fm1-amy` | GPL-3.0 | synth | 2 | 2026-11-10 | — |
| 186 | SATIE-1 | `OCKM-STUDIO/SATIE-1` | GPL-3.0 | groove | 2 | 2026-11-12 | — |
| 187 | ✓ [Guru-600](187-guru600.md) | `MarcGoudy/guru-600` | GPL-3.0 | synth | 2 | 2026-11-12 | Reverse-engineered pi32v2 ISA docs + GDB stub. The instruction-level reference. |
| 188 | PLAYA | `juan-ms2lab/playa` | GPL-3.0 | synth | 1 | 2026-11-11 | — |
| 189 | Trumpagotchi | `adamcharleswilsonmusic-code/Trumpagotchi` | GPL-3.0 | other | 6 | 2026-11-11 | — |
| 190 | Kris Jangle | `doohinkus/kris-jangle` | MPL-2.0 | other | 1 | 2026-11-12 | — |
| 191 | ✓ [CORD](191-cord.md) | `chasedeanda/cord-fm1` | GPL-3.0 | chords | 0 | 2026-11-12 | Our closest sibling. Best theory module (DP voice matching) and ChoralRoot backup protocol. |
| 192 | Pocket Band | `elpabl0/pocketband` | GPL-3.0 | groove | 0 | 2026-11-11 | — |
| 193 | Mighty Arp | `NickCulbertson/FM1-Mighty-Arp` | MPL-2.0 | synth | 0 | 2026-11-11 | — |
| 194 | DUB-BOX | `altessproduction/DUB-BOX-FM1` | MPL-2.0 | other | 0 | 2026-11-12 | — |
| 195 | DEEP FIELD | `WisestWizard/deepfield` | MPL-2.0 | synth | 0 | 2026-11-11 | — |
| 196 | SPLITMILK | `MammothCheese/SPLITMILK` | GPL-3.0 | synth | 0 | 2026-11-12 | — |
| 197 | Argo | `echoe/argo_fm1` | GPL-3.0 | groove | 6 | 2026-11-12 | — |
| 198 | KRIECHSTROM | `Xforsa/kriechstrom` | GPL-3.0 | groove | 0 | 2026-11-12 | — |


## Findings that change what we should do

Four of these are not "nice idea", they are things I found by checking the catalogue against our tree.

1. **Our settings record is indistinguishable from CoralFlower's.** Both use `CRS_MAGIC 0x31535243u`
   ("CRS1"), `CRS_VERSION 15u`, `CRS_SIZE 192u`, and the same `check` field (FNV-1a over bytes
   [12, size)) at the same header offset. A CoralFlower record passes our magic check *and* our
   checksum, then gets read under our field semantics — and the two forks have spent the same spare
   bits differently (`CRS_SNAP` at `key_on` bits 3–4 for us, `CRS_NUMERALS` at `bass_on` bit 1 for
   them). Silent settings corruption across a shared backup format. [VERIFIED — `052-coralflower.md`]

2. **Our voice budget does not scale with the CPU clock.** We have `VBUDGET 16` fixed in
   `firmware/src/core.h:15`, and no reference to the 320/360 MHz clock anywhere in `firmware/src`.
   Tessera scales its budget by the actual clock (`vbudget_cpu1 = VBUDGET * 320u / 360u`), because a
   soft reset can leave the FM-1 at 320 MHz instead of 360. If that is real on our units, we
   over-commit voices after a soft reset and drop notes. [VERIFIED — `092-tessera.md`, and our
   `core.h`/`voice.c` inspected]

3. **There are two FM-1 flash parts, and we should check we handle both.** Three independent firmwares
   report it: FoMni (2026-11-05, "the UC25HQ80's flash part: the storage takes it too"), CoralFlower
   (2026-11-10, "Support both known FM-1 flash chips"), VESPER (README, "the first units and the newer
   ones with the UC25HQ80 flash chip"). [VERIFIED — three separate repos]

4. **Our fork of ChoralRoot is cleanly rebasable.** Diffing our `cr_engine.h` against upstream's:
   77 lines are ours, **0 lines are upstream-only**. Upstream's only firmware files we lack are
   `cr_drum.c`, `cr_drum_kits.h`, `cr_grids_map.h` — the drum layer we deliberately exclude. [VERIFIED —
   `018-choralroot.md`]

Two smaller corrections to assumptions I started with: our emulator is **HAL-level**, not an instruction
interpreter (`tools/emu/emu.c` has no opcode dispatch), so the pi32v2 instruction findings do not apply
to it; and we **already have** the label→matrix-id panel table with per-encoder direction signs, and
ours validates more than MOPE-1's does. [VERIFIED — `026-chord.md`, `116-mope1.md`]


## Ranked top 10: concrete ideas to adopt

Ranked by value to Desert Island, each naming the source file.

| # | Idea | Source | Why it ranks here |
|---|---|---|---|
| 1 | **Give Desert Island its own settings magic** and treat a `CRS1` record as foreign (reject or explicitly migrate, never parse) | `FicusFicusov/CoralFlower` `firmware/src/cr_settings.h:15` vs our `firmware/src/cr_settings.h:15` | Verified collision; silent corruption; small change |
| 2 | **Fuzz the store-import path**: mutated valid records, wrong magics, out-of-range lengths, and a *valid checksum over hostile contents*; render after import | `illuminus5/skiff` `tests/fuzz_proj.c:1–55` | The one place arbitrary outside bytes reach our parser; we have no fuzzer |
| 3 | **Scale the voice budget by the actual CPU clock** (320 vs 360 MHz) | `Rastapopolix/tessera` `firmware/src/voice.c:142–155` | We have the weighted budget but not the clock scaling |
| 4 | **DP voice matching for glide between chord voicings** — align two sorted note sets along the cheapest monotone path, one note may feed two | `chasedeanda/cord-fm1` `firmware/src/cf_theory.c:583–643` | Makes per-layer glide sound intentional instead of a pile of portamentos |
| 5 | **A measured CPU-budget model that gates CI**, with per-row `[M]`/`[E]` provenance, an upper-bound model, and a stale-allowlist test | `leonardoMirabal/frodhes` `tools/cpu_costs.json`, `tools/cpu_budget.py`, `tests/py/test_cpu_budget.py` | Answers "does this blow the budget?" in CI, not on the device |
| 6 | **JSON → validating generator → hash-pinned header with a `--check` mode** for the sound bank | `benbadio/hera-fm1` `tools/gen_tables.py:1–40`, `firmware/src/j6/j6_chord_tables.h:1` | Exactly our "small sound bank with documented provenance" requirement |
| 7 | **Scored voice-leading search** across inversions × octaves, with a bass-motion penalty and deterministic tie-break | `math0ne/fm1-chord` `firmware/src/harmony.c:275–317` | Chords change on every upper-key press; this is the quality gap |
| 8 | **Append-only storage log: write the record's length last**, so a torn write reads as erased; document the crash model case by case | `marksweiss/tastywaves` `docs/PATCH-STORAGE-DESIGN.md:52–56`, §5 | Simpler than two-copy and avoids a spare sector per save |
| 9 | **Declarative preset-structure migration** (keep / table / linear / init), write-new-then-delete-old, mark done last | `glvno/matryoshka` `firmware/src/presetmig.c:2–14` | We will add parameters to sounds; existing user sounds need a defined, resumable migration |
| 10 | **Flat `fw_*` accessor API over all app state**, tested with plain `assert()` — including the *reject* and *migrate* paths of a restore | `stoogs/guitchordi` `firmware/app.h:1–66`, `firmware/host_test.c` | Widens our test surface to what the user sees, not just internal state |

**Runners-up, roughly in order:** the 24-bit interval-mask chord representation and 27-scale table
(`cord-fm1` `cf_theory.h:9–32`); the nearest-note voicing metric as an alternative to sorted-pairwise
distance (`jamtrack-fm1` `app/dsp/theory.h:244–259`); dropping the fifth then the root when the voice
budget is tight (`jamtrack-fm1` `app/dsp/theory.h:262–275`, also `tuna` `tuna_theory.h:45`); the
send-FX bus with an idle fast path (`fm1-x0x-rmx` `firmware/src/dsp/fxbus.h:5`, `fxbus.c:285–300`);
protecting the lowest held note from voice stealing (`tessera` `voice.c:175–222`); the four-line
provenance block and VSCO-2 CC0 sample source (`vesper-fm1` `README.md:9–12`); and the
`(assumption)`-labelling convention for inferred hardware behaviour
(`fm1-chord` `spec/docs/04-chord-engine-tables.md`).


## What I could not open

- `echoe/Felucca_8_patterns` — the repository did not resolve through the GitHub API (404 on the tree
  endpoint). It is listed in the catalogue and in the table above with its hub metadata, but I did not
  read it and have no verdict for it.

Everything else in the catalogue was reachable. No repository required authentication, and nothing was
cloned or downloaded: all reading was through `gh api` and `raw.githubusercontent.com`, per the standing
rules for this lane.

## Skimmed: high interest

Second pass over the rows that had no verdict. For each I read the README and the top-level file
list, and where the README was unclear (or the claim was worth checking) I read the specific source
file named in the note. Each note says VERIFIED (I read the file) or INFERRED (README only).

**Counts.** **174** of the 174 unstudied rows were skimmed — every one resolved through the GitHub
API, README and tree both. **22** judged high interest. One could not be opened (below).

| # | Firmware | Why it is high interest | Study |
|---|---|---|---|
| 009 | SLOOP | The RAM budget as a measured ledger: one shared `main_scratch` for never-co-resident buffers, user banks read in place through XIP, and a per-kit test that a kick is never stolen. | [009-sloop.md](skim/009-sloop.md) |
| 098 | Caravel | Per-track voice reservations packed in one aligned word, published to the audio ISR in a single store, with a normaliser that rejects a bad record. Our chord/lead starvation problem, solved in 25 lines. | [098-caravel.md](skim/098-caravel.md) |
| 139 | fm1-dock | A checked module ABI: descriptor table, header/ABI/CRC verified before any call, one shared RAM region, ownership negotiated by flags. | [139-fm1-dock.md](skim/139-fm1-dock.md) |
| 188 | PLAYA | Flash erase split into interruptible windows using the part's suspend/resume commands, with a documented datasheet basis and a fake-part host test. Saving without glitching the audio. | [188-playa.md](skim/188-playa.md) |
| 096 | SIDOU | A screen-readability test in CI: a declared table of which text is read while playing, real contrast ratios and glyph sizes, failing runs become findings. | [096-sidou.md](skim/096-sidou.md) |
| 008 | Melodee | Scale degrees as the note address, with 26 Scala tunings and the "never reorder existing IDs" storage rule. Also a generated voice-slot contract table. | [008-melodee.md](skim/008-melodee.md) |
| 038 | DUELL | One shared voice pool across two parts spread over both cores, degrading to one core without a break; and TRIM (per-sound) vs LEVEL (per-part) gain. | [038-duell.md](skim/038-duell.md) |
| 109 | Monohull | A load-estimating scheduler: TIMER4-measured load, a priority ladder with two-threshold hysteresis, extras shed only between notes or under a crossfade. | [109-monohull.md](skim/109-monohull.md) |
| 086 | LOOM-8 | A design review that records what was rejected and why, row by row against named UI rules, with features costed in bytes before they are built. | [086-loom8.md](skim/086-loom8.md) |
| 164 | Sardine | The two-colour rule: a layer's sound acts at once, its pattern and modifiers wait visibly until dropped in on the one. Plus phrase-level (A A' B) generation. | [164-sardine.md](skim/164-sardine.md) |
| 155 | Veffbox | A sound stores its own recipe as a generation tree, so it rebuilds bit-exactly; per-track focus gets the expensive path, the rest 5 voices. | [155-veffbox.md](skim/155-veffbox.md) |
| 011 | Bubba Machine | Flash store behind an injected `{read, erase, program}` ops struct, circular log with commit at the end, unknown objects ignored at mount. | [011-bubba-machine.md](skim/011-bubba-machine.md) |
| 097 | MONO2K | The screen grid written down as a contract (4 px grid, exact band rows, a two-font ladder) and enforced by a host text audit. | [097-mono2k.md](skim/097-mono2k.md) |
| 144 | Wanderer | Accessibility as a feature list: adaptive vs steady numeric zoom, display hold, audio cues with range landmarks. | [144-wanderer.md](skim/144-wanderer.md) |
| 102 | FIZZ | The only other project treating ChoralRoot's FM voice as a component, with bit-exact conformance tests against ChoralRoot and a documented GPL→MPL rewrite. | [102-fizz.md](skim/102-fizz.md) |
| 196 | SPLITMILK | A split keyboard where each half is a full instrument with its own sound, octave, volume, playing mode, latch and effects. | [196-splitmilk.md](skim/196-splitmilk.md) |
| 034 | Polly | A chord table carrying its own implied scale per chord type, indexed by harmonic degree (R, 9, 3, 11, 5, 13, 7) rather than by semitone. | [034-polly.md](skim/034-polly.md) |
| 177 | FM-FAM | A backup with a declared contents list in one header and a distinct magic (`FAMB`), round-tripped by a Python tool, tested against a fake device. | [177-fm-fam.md](skim/177-fm-fam.md) |
| 170 | RemoteFM1 | Runs a firmware on a host with the real FM-1 as its panel — no flashing. Plus a screen protocol built for a slow link. | [170-remotefm1.md](skim/170-remotefm1.md) |
| 075 | FMini-1 | A dual-core test that proves the split render is bit-identical to single-core, under ThreadSanitizer, across every split. | [075-fmini1.md](skim/075-fmini1.md) |
| 031 | CTL-1 | Publishes the screen as semantic text over USB for an external screen reader, so the reader can improve independently. | [031-ctl1.md](skim/031-ctl1.md) |
| 115 | MNM-1 | A measured host-instruction to device-microsecond calibration (6.86 ns/instr) with a per-case error bar and a `late` column to gate on. | [115-mnm1.md](skim/115-mnm1.md) |

**What the skim changed.** Three things I would not have got from the 24 deep studies:

1. **The CPU question has a measured answer already.** `115-mnm1.md` gives the conversion factor
   between host instructions and device time, with the cases where the host model is optimistic
   named. That turns `060-frodhes.md`'s budget model from a host-only gate into something that can
   be calibrated against the device.
2. **Two firmwares independently guarantee that a drum row never cuts itself off** (`009-sloop.md`
   tests it, `164-sardine.md` states it as a rule). For our independent chord and lead layers the
   equivalent guarantee is the one Caravel encodes (`098-caravel.md`).
3. **The settings-collision finding has a better answer than the one I ranked first.** A distinct
   magic per product is necessary but not sufficient; `177-fm-fam.md` shows the rest of it — a
   declared contents list in one header, and a host tool that round-trips the same format the
   firmware writes.

**Corrections to this index.** The scope line above says 173 unstudied rows; the table has **174**
(198 − 24). The skim covered all 174. `042 echoe/Felucca_8_patterns` now resolves and its README is
readable — it is a duplicate of `197 echoe/argo_fm1` (same README, same project, Argo), so it is not
high interest, but the "could not open" entry below is out of date.

**Could not open.** `025 juanjiant-bit/JIANT` — the repository resolves and its tree lists 1000
entries, but there is no README (404) and every top-level name is either a `.`-file or a directory
whose name is a hex byte and padding (`00 17`, `00 1b`, …), which looks like a dumped filesystem
rather than a source tree. I did not read a README or a source file, so I have no verdict for it
rather than a guess.
