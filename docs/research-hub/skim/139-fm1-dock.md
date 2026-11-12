# 139 fm1-dock — `joakimeriksson/fm1-dock`

**What it is.** One firmware installed once, with other synths as *modules* in its flash slots:
hold HOME, pick another, play. Fifteen modules so far, deployed over USB-MIDI.

**Idea worth taking — a checked module ABI for loading foreign code. `firmware/dock/hb_module.h`
is the cleanest small-code-loading design in the catalogue.**
The module exports a **descriptor table** at a fixed section (`.hb_desc`, `hb_module_t`) and
  *links against nothing of the host's*. The host checks its **header, ABI version and CRC before
  anything of it runs** (`HB_ABI 2u`).
One fixed RAM region shared by all modules (`HB_MOD_RAM` at `0x01C30000`, 272 KiB): one runs at a
  time; the host copies `.data`, clears `.bss`, calls `init()`, `release()` on switch-away.
  `render()` runs in the audio interrupt, everything else in the main loop.
A 16 KiB `.ram_text` region with an explicit far-call helper (`HB_FAR`), because XIP→RAM is beyond
  the 23-bit call range — a real pi32v2 constraint worth knowing.
Ownership is negotiated by flags, not assumed: `HB_F_SCREEN`, `HB_F_PANEL` (module owns keys and
  buttons, including OCT−/OCT+/HOME, delivered as events), `HB_F_DATA`, `HB_F_XBTN`. Panel, encoder
  and LED ids are fixed enums, so a module addresses hardware by name; `HB_TOP 24` reserves the top
  rows for the host unless the module claims the whole screen. A module that crashes twice in a row
  is not started again.

**Licence.** GPL-3.0 — compatible, copy with attribution; each module keeps its own author's
terms. Activity 2026-11-12.
**Labels.** VERIFIED — read `hb_module.h` (descriptor, ABI, memory map, event enums) and the
README's module/options sections. Per-module CPU shares and sizes are the README's own.
