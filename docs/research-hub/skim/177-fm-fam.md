# 177 FM-FAM — `davidamomusic/fm-fam`

**What it is.** A DFAM-style 16-step sequencer and drum synth on fm1-base, and also an **MPL-2.0
base and template** for FM-1 firmware on felucca-bsp with a host simulator, browser emulator,
Bluetooth MIDI, WiFi and USB audio.

**Idea worth taking — a backup with a declared contents list and a distinct magic. Our settings
path is where the known collision lives (`052-coralflower.md`); this is a clean model of what to
write instead.**
*"`fam/app.h` lists what a backup holds (the sound, the eleven banks, the five user presets and
  the four projects; never the panel's [state])."* The manifest is a header file naming every field,
  so "what is in a backup" is answerable by reading one file.
*"A backup file is fm1-base's (`tools/fm1_backup.py` reads and writes the same file: `--magic
  FAMB`)"* — a distinct magic per product, and a Python tool that round-trips the format the
  firmware writes. One format, two implementations, a magic that says whose it is.
Tested in two layers: `projects_page_test.mjs` (files, slots, a project into another slot, a
  simulated FM-1) and `projects_browser_test.mjs` (the page in headless Chromium on a fake Web
  MIDI). A UI tested against a fake device is a lane we do not have.
The README pins its base — *"a copy of fm1-base at commit `b5cf814`, with its submodule `bsp` at
  `91583ec`"* — and gives the command to see what changed outside `fam/`.

**Licence.** MPL-2.0 — **not clean for us**; borrowed files stay MPL-2.0. Read the design and
write our own. Activity 2026-11-12; beta, and the installer and mirror write to flash.
**Labels.** VERIFIED — read `fam/README.md` (base commit, backup contents, magic, test commands).
INFERRED for `device/backup.c`'s record layout: I did not read it.
