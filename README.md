# Desert Island FM-1

An Omnichord-style chord instrument for the **M-VAVE FM-1**, as a custom firmware. The top row of keys plays chords,
the lower keys play a lead over them, and the chord and the lead each have their own sound. The home screen is a
small pixel-art desert island.

Desert Island 1.0-beta1 is the first public release. It is a beta: it may have bugs, and the maker has so far tested
it on an original FM-1 only; reports from owners of the newer FM-1s are welcome.

**Built on ChoralRoot by Michael P Jones (Quixotic7)** ([github.com/Quixotic7/ChoralRootFM1](https://github.com/Quixotic7/ChoralRootFM1)):
Desert Island is a fork of ChoralRoot 0.41 and keeps its history. ChoralRoot is itself built on
[Felucca](https://github.com/hugelton/Felucca) by Leo Kuroshita (@kurogedelic), Hügelton Instruments, for the platform
and the base engines. Everything else it uses is listed in [CREDITS.md](CREDITS.md). Desert Island is independent of
and unaffiliated with Telepathic Instruments and M-VAVE.

## What it does

- **Chords across the top row.** All 11 top-row keys are chord keys, each holding its own chord slot (11 slots in all).
  The lower keys play a lead over the current chord and its scale, and keep following it after you let go.
- **Two layers, two sounds.** Chord and lead each have their own sound, level, mute, glide and effect sends.
- **48 sounds in ten groups**, in the same order for both layers: Organ, Piano, Vibe, Pad, Strings, Brass, Lead,
  Flute, Choir, Synth. They come from the VA, CZ-1 and WHEEL (tonewheel organ) engines and a sampler.
- **Sampled Mellotron tapes** (Vibe 1, Flute 1, and the cello as Strings 1, from [FMEL-1](https://github.com/AntonioAltea/fmel-1)),
  with WOW tape wobble and a low- and high-pass filter on the sampler's first edit page (knob 1 WOW, 2 TUNE, 3 FINE,
  4 FILT).
- **An effects chain**: Chorus, Tremolo, Delay, Reverb.
- **Playing aids**: PLAY latches a chord and its scale; ARP mutes the chord so you can play a lead over the key;
  SEQUENCE enters song mode (11 saved songs, top-row keys 1 to 11); tap GLO to enter chord-edit mode (`CHORD EDIT` screen) and change a chord on the fly (root,
  voicing, inversion, quality, added notes); SEL opens a small menu for the lead (polyphony, scale mode, tone, drive);
  ENV and LFO open the chord layer's and the lead layer's envelope screens; the sound editor's header says whether you
  are editing the CHORD or the LEAD.
- **Both FM-1 production runs.** The original units (flash chip 0x856014) and the late-2026 units (flash chip
  0xB36014, which is slower to erase, and a screen that needs M-VAVE's own start-up values) are both handled: see the
  [release notes](docs/releases/1.0-beta1.md).

It replaces the FM-1's firmware while it is installed, and you can switch to another firmware, or the stock one, when
you like. The stock sequencer, sampler and drum sounds are not in it.

## Try it, install it

Try it in the browser first (the same firmware, with sound, no FM-1 needed): <https://kgillis1992.github.io/desert-island/emu/>.

**From the browser:** open the installer at <https://kgillis1992.github.io/desert-island/webapp/installer/> in Chrome
or Edge, connect the FM-1 and press Install. The button names the version it writes. Nothing is installed on the
computer: the page talks to the FM-1 over Web MIDI, and the firmware files come from the site itself, with their
SHA-256, which the page checks before it writes. Do not unplug while it writes; an interrupted install is resumed by
pressing Install again. Afterwards the FM-1 restarts and reports the identity `FM-1_9627184`. Before installing, the page
saves a backup of what is stored on the FM-1; its Back up and Restore buttons do the same at any time. A "Single core"
package (Advanced > Hardware fallback) is the same firmware on one processor core, for an FM-1 that crashes or freezes
with the standard one.

**Before any install:** charge the FM-1 fully (it updates on its battery), connect it straight to the computer with a
data cable (no hub), keep the computer awake, and leave the cable alone until the installer prints "done".

**From the command line:** download `desert-island-X.Y.fwsc` from
[Releases](https://github.com/kgillis1992/desert-island/releases) (`SHA256SUMS` next to it), then

```
pip3 install python-rtmidi
python3 tools/fm1_install.py desert-island-X.Y.fwsc --backup .   # back up to ./desert-island-backup-YYYYMMDD.json, install
python3 tools/fm1_install.py --info          # identity of the connected FM-1
python3 tools/fm1_install.py --restore FILE  # a backup back onto the FM-1
```

Each release is built and signed by GitHub from its tag's source; anyone can check a package (BUILDING.md,
"Checking a package").

**Saves from ChoralRoot are not carried over.** Settings, sounds and loops saved by ChoralRoot or by Desert Island's
0.x builds are not read; Desert Island starts from its own defaults. Back up first if you may go back.

**Over which firmware:** the stock firmware, Felucca 1.0 or later, Melodee, ChoralRoot and Desert Island. The installers
refuse Sloop, the Felucca 0.x betas, Bubba Machine and firmwares they cannot identify: an FM-1 has been bricked by an
install over Sloop, and Felucca 0.9-beta to 1.0 bricked several
([docs/INSTALL-COMPAT.md](docs/INSTALL-COMPAT.md)). Over any of those, install with
[M-Flasher](https://github.com/jvitkauskas/m-flasher) and the [M-Bootloader](https://github.com/jvitkauskas/m-bootloader)
(Windows, macOS, Linux; also bundled in `tools/mflasher/`, [docs/MFLASHER.md](docs/MFLASHER.md)): M-Flasher works through
the chip's USB download mode whatever runs on the FM-1, backs up the whole flash first and installs any firmware's
`.fwsc` package, Desert Island's included.

**Switching away, and back to stock:** M-Flasher with the other firmware's package. For the stock firmware completely,
with its factory presets, use M-VAVE's own updater, M-Updater, from M-VAVE's [downloads page](https://www.m-vave.com/download)
(the installer's "Return to official V15" writes the V15 firmware without the presets). No other firmware can use
Desert Island's sounds or settings: back up in Desert Island's installer first.

**If an install was interrupted:** switch the FM-1 on. The key LEDs flash three times, the screen stays black and the FM-1
is in update mode: open the installer and press Install, it finishes the write. The same on purpose: hold OCT- (alone)
while switching on. From a running Desert Island, hold OCT-, OCT+ and HOME for 5 seconds.

**If the FM-1 no longer starts** (black screen, the computer shows a USB disk "WL82 UBOOT1.00"): leave it on for 2
minutes, try holding OCT- and OCT+ while switching on (10 s), and check what the computer sees
([docs/INSTALL-COMPAT.md](docs/INSTALL-COMPAT.md), "If an FM-1 is dark"); then
[MvaveFM1Unbricker](https://github.com/Quixotic7/MvaveFM1Unbricker). If it does not show up as that disk either, the
hardware route is [FM-1-transporter](https://github.com/kurogedelic/FM-1-transporter).

**SAFE MODE.** If Desert Island crashes twice in a row within 30 s of starting, it starts in SAFE MODE (a yellow screen):
it plays its factory sounds and ignores what is stored in the flash, which stays untouched; installing and backing up
still work.

Installing firmware is at your own risk.

## The manual

[docs/MANUAL.md](docs/MANUAL.md) is the manual for the platform Desert Island inherits from ChoralRoot 0.39: the panel,
the sound editor, MIDI and USB, updating and recovery, a quick-reference table. **It does not describe what is new in
Desert Island**, and parts of it (the looper, the bass part, the performance modes, the FM6 and FM TONE engines) are
ChoralRoot's and are not in Desert Island's build. What Desert Island does is in the list above and in the
[1.0-beta1 release notes](docs/releases/1.0-beta1.md); [docs/DESERT-ISLAND.md](docs/DESERT-ISLAND.md) and
[docs/DESERT-ISLAND-SETTINGS.md](docs/DESERT-ISLAND-SETTINGS.md) are developer notes from its early design and are
partly out of date. The older release notes in [docs/releases/](docs/releases/) are ChoralRoot's.

## Known limits (1.0-beta1)

- Old ChoralRoot and Desert Island 0.x saves are not migrated.
- Sampled notes stop rising more than two octaves above a sample's root.
- Tested on an original FM-1 only. The slower flash chip and the newer screens are handled from M-VAVE's source and
  other firmwares' reports, not yet confirmed on a newer unit.
- No SMK-37 build: ChoralRoot's SMK-37 port is still in the source ([SMK37.md](SMK37.md)), but Desert Island is not built
  or tested for it.

## Layout

| Path | What |
| --- | --- |
| `docs/MANUAL.md` | the platform manual (its screenshots: `docs/manual/`) |
| `docs/releases/` | the release notes; `1.0-beta1.md` is Desert Island's, the others are ChoralRoot's |
| `CREDITS.md`, `LICENSING.md`, `LICENSES/` | who made what Desert Island uses, and under which licence |
| `PLAN.md`, `design/` | ChoralRoot's plan and screen mock-ups (the interface specification the project grew from) |
| `docs/` | the design documents (the editor, the engines, presets, settings, USB audio, boot safety), `docs/HUB-LISTING.md` (listing on The Firmware Hub) and `docs/research-hub/` (notes on other FM-1 firmwares) |
| `firmware/` | the firmware: Felucca's `hal/`, `src/` and `loader/`, ChoralRoot's `src/cr_*.c`, Desert Island's `src/cr_di_*.c` and `src/di_*` |
| `tools/` | the build, generators, installer and bundled tools; `tools/emu/` the Mac emulator, `tools/emu/web/` the browser one |
| `tests/` | host tests; `tests/cr_*` are ChoralRoot's and Desert Island's |
| `web/` | the landing page (`web/site/`), the web installer and `make_site.py` (the GitHub Pages site) |
| `.github/workflows/` | `release.yml` builds and signs the package on a tag, `pages.yml` publishes the site |
| `assets/` | the UI font, icons and factory-sound data |

## Building

See [BUILDING.md](BUILDING.md). Builds default to the Desert Island sampled profile, which needs `FMEL_TAPES` set to
`mel_tapes.h` from a local FMEL-1 v1.3 checkout (or a sibling `../fmel-1` checkout; missing tapes stop the build; the
release build fetches the pinned tapes itself). Pass `DESERT_ISLAND=0` to build ChoralRoot's standard profile instead.
The host side (tests and the emulator) needs only Xcode's clang, Python 3 with Pillow and fontTools, and SDL2; the device
build needs Docker and the JieLi toolchain (on Linux x86-64 the toolchain runs natively, without Docker).

## Licence and credits

GPL-3.0-only ([LICENSE](LICENSE)). [CREDITS.md](CREDITS.md) lists every project whose code, data, samples or ideas
Desert Island uses, with author, licence and what is used; [LICENSING.md](LICENSING.md) is the file-by-file record. The
sampled tapes are Taijiguy's Mellotron M400S recordings, via FMEL-1, shared freely for non-commercial use; Desert Island
is free and not for sale. The bundled font, icons, ported DSP, tapes and SDK files have their own terms, listed there.
Orchid, M-VAVE and FM-1 are trademarks of their owners.
