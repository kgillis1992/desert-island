# 022 — Dinghy (zvenson/dinghy)

Catalogue entry #22. Hub URL used: <https://thefirmwarehub.com/> (data from
<https://thefirmwarehub.com/catalog.json>, `updated: 2026-11-12 21:02 UTC`).
Repo: <https://github.com/zvenson/dinghy>. Licence: **GPL-3.0** (hub `lic` field; sources carry
`SPDX-License-Identifier: GPL-3.0-only`).

## What it is

"Your base for your own FM-1 or SMK-37 firmware: everything under it done and documented (updates, USB
rescue, MIDI over USB and the TRS jack with clock...)". [VERIFIED — hub `what` field]

It is a **starter template**, not an instrument — which makes it unusually relevant to us: it is the
distilled answer to "what does a correct FM-1 firmware need underneath?".

## What is genuinely valuable for Desert Island

### 1. `firmware/src/store.h` — a flash map with compile-time guards

69 lines, and the best single file I found on flash layout safety. The header comment is a table of
where data lives, per board:

```
             FM-1                          SMK-37 (Pro, Elite, MKE-P37)
  settings   0xFC000, 1 sector             0x9D000, 1 sector
  blobs      0xF4000.. NBLOB sectors       0x9E000.. NBLOB sectors
  slots      0x97000.. NSLOT x SLOT_SECT   0xC2000.. NSLOT x SLOT_SECT
  owner tag  -                             0xAF000: "SMK37DATA" + DATA_FAMILY
```

Three things here are directly applicable to our settings/backup work:

- **Give your fork its own magic.** `store.h:20`: "On the FM-1 the other firmwares of the family keep
  their data in 0x97000..0xFBFFF too: a new firmware finds the magic or the length wrong and starts
  fresh (give your fork its own STORE_MAGIC)." And `store.h:24–26`: `#ifndef STORE_MAGIC / #define
  STORE_MAGIC 0x59474E44u /* "DNGY" */ ... your fork: your own`. Desert Island shares flash with
  ChoralRoot and CoralFlower; a distinct magic is what stops us reading their records as ours. (We do
  have `CRS_MAGIC` — but note it is the *same* magic CoralFlower uses, per `052-coralflower.md`. That is
  a genuine collision worth fixing.)
- **An explicit allow-list of writable flash ranges.** `FL_RANGE_OK(off, n)` is a macro listing exactly
  the ranges the app may write: OTA region, settings sector, blobs, slots. Anything else is refused.
  `store.h:14–17` also notes the belt-and-braces: "FL_RANGE_OK below is the app's allow-list, and the
  RAM flash driver refuses every protected range on its own as well (FL_GUARD,
  hal/fm1_flash_map.h)." Two independent layers, because a flash write to the wrong sector bricks the
  device.
- **`_Static_assert` on the layout.** `store.h:40–48` asserts at compile time that settings sit inside
  the data region, that blobs do not overlap the owner tag, that slots sit inside the sample region,
  and that no window overlaps a protected range. A layout mistake becomes a build failure instead of a
  bricked unit.

For Desert Island this is the pattern to adopt wholesale: our backup/restore writes to flash, and the
consequence of a bad offset is a dead device.

### 2. The "new firmware on shared flash" contract

`store.h:14–16` describes the social contract of the FM-1 flash: multiple firmwares occupy the same
addresses, and the way they coexist is that each checks magic and length and **starts fresh** if they
do not match. That means:

- Never parse a record you did not write.
- Never assume a sector is yours because the address is right.
- Give your fork a distinct magic.

This is the same conclusion CORD reached with backup object ids (`191-cord.md`), arrived at
independently. Two projects, same answer.

### 3. A minimal, documented firmware skeleton

`firmware/src/dinghy.c` is 305 lines and the whole tree is 71 files — a working firmware with boot
guard, LCD, libc, MIDI UART, OTA, platform, recovery, USB and a UAC FIR table. If we ever need to
verify that our own platform layer is complete, this is the checklist: `bootguard.h`, `lcd.c`,
`libc.c`, `midi_uart.c`, `ota.c`, `platform.c`, `recovery.c`, `usb.c`.

### 4. `smk_wheel.h` and the SMK-37 wheel

Minor, but if the SMK-37's wheel handling is ever relevant, it is here.

## Licence and compatibility

**GPL-3.0, compatible.** Sources are `GPL-3.0-only`. Borrowing `store.h`'s structure (the allow-list
macro, the static asserts, the per-board table) is straightforward with attribution to zvenson.

Note the file includes `fm1_flash_map.h` (`FL_DATA_LO`, `FL_GUARD`, `FL_WIN_SAFE`), which comes from
the platform layer — check whether our tree has an equivalent before copying the asserts.

## Maturity and activity

- Last push: **2026-11-07**. [VERIFIED — GraphQL `pushedAt`]
- Stars: 53; hub installs: not in the top sort. [VERIFIED — hub catalogue]
- Not archived, not a fork. [VERIFIED — GraphQL]
- Actively maintained (it is the template the ecosystem's newer firmwares start from).

## What is NOT worth taking

- **The SMK-37 board support.** We target the FM-1.
- **The rest of the platform layer** (`usb.c`, `ota.c`, `recovery.c`, `lcd.c`). We have our own working
  versions; replacing them would be a rewrite for no gain. Read them to check we have not missed a
  safety step.
- **The "blobs" and "slots" abstractions.** Our backup format is ChoralRoot's object model; adding a
  second storage abstraction would be duplication.

## Concrete adoption candidates, with paths

| Idea | Source | Effort |
|---|---|---|
| Explicit `FL_RANGE_OK` allow-list of writable flash ranges | `firmware/src/store.h:33–38` | small |
| `_Static_assert` the flash layout at compile time | `firmware/src/store.h:40–48` | small |
| Per-board flash map table in a header comment | `firmware/src/store.h:2–12` | trivial |
| Give Desert Island its own distinct `STORE_MAGIC` | `firmware/src/store.h:20–23` | small |
| Never parse a record whose magic/length is not ours; start fresh | `firmware/src/store.h:14–16` | policy |
| Use the file list as a platform-completeness checklist | `firmware/src/` (71 files) | reference |
