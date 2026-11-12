# 139 fm1-dock — `joakimeriksson/fm1-dock`

**What it is.** One firmware installed once, with other synths as *modules* in its flash slots:
hold HOME, pick another, play. Fifteen modules so far (Dinghy's sine, GATOR, Niagara Drift,
FMini-1, Scintilla, CS-1, FM-106, ARTIHIVE, PROPHET, B3 ORGAN, …), deployed over USB-MIDI.

**Idea worth taking — a checked module ABI for loading foreign code.** `firmware/dock/hb_module.h`
is the cleanest small-code-loading design in the catalogue, and it is directly relevant to our
"compact preset/sound format" and "settings storage" areas:
- The module exports a **descriptor table** at a fixed section (`.hb_desc`, `hb_module_t`), and
  *links against nothing of the host's*. The host checks the module's **header, ABI version and
  CRC before anything of it runs** (`HB_ABI 2u`).
- One fixed RAM region shared by all modules (`HB_MOD_RAM` at `0x01C30000`, 272 KiB): only one
  module runs at a time; the host copies `.data`, clears `.bss`, calls `init()`, and `release()` on
  switch-away. `render()` runs in the audio interrupt, everything else in the main loop.
- A 16 KiB `.ram_text` region with an explicit far-call helper (`HB_FAR`) because XIP→RAM is
  beyond the 23-bit call range. That is a real pi32v2 constraint worth knowing.
- Flags negotiate ownership rather than assuming it: `HB_F_SCREEN` (module owns the display),
  `HB_F_PANEL` (module owns keys and buttons, including OCT−/OCT+/HOME, delivered as events),
  `HB_F_DATA` (host forwards computer-sent data), `HB_F_XBTN` (SMK-37 extras).
- Panel ids, encoder ids and LED ids are a fixed enum, so a module addresses the hardware by name
  and not by magic number. `HB_TOP 24` reserves the top 24 screen rows for the host unless the
  module claims the whole screen.
- A crash policy: a module that crashes twice in a row is not started again.

**Licence.** GPL-3.0. Compatible with our GPL-3.0: copy with attribution. Each module is its
author's own code under its own licence, so a module's terms travel with the module.

**Last activity.** 2026-11-12 (push).

**Labels.** VERIFIED — read `firmware/dock/hb_module.h` (first 80 lines, the descriptor, ABI,
memory map and event enums) and the README's module/options sections. Per-module CPU shares and
sizes are the README's own measurements, not mine.
