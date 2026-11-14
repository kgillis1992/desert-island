# Desert Island settings and screen

These modules are opt-in (`CR_DESERT_ISLAND=1`). They do not yet replace the
session-only UI: the UI lane must install the hooks below. No device tooling is
needed to test them: run `sh tests/cr_di_settings_check.sh` from the repository
root. It runs both new tests and the existing backup, Desert Island settings,
shared settings and storage tests, failing on any failed assertion or command.
All storage in these tests is simulated RAM NOR.

## Fields

All values are plain integers. `layer[0]` is chord; `layer[1]` is lead. Units and
ranges are part of record version 1. The UI must convert native synth units to
these units when capturing, and convert back when applying.

| Field | Range | Default |
|---|---|---|
| `slots[0..5].root_pc` | 0..11, C through B | C, D, E, F, G, A (0,2,4,5,7,9) |
| `slots[].quality` | 1..12, engine `CR_Q_DIM` through `CR_Q_7B9` | major, minor, minor, major, major, minor (3,2,2,3,3,2) |
| `slots[].ext` | 0..15, bit mask: 1 sixth, 2 seventh, 4 major seventh, 8 ninth | 0 |
| `slots[].inversion` | 0..7 (`CR_DI_MAX_INVERSION`) | 0 |
| `slots[].assigned` | 0..1 | 1 |
| `selected` | -1 (none), 0..5 | -1 |
| `latch` | 0..1, boot latch preference | **0 (OFF)** |
| `layer[].sound` | 0..8191: engine tag in bits 8..12, pool position in bits 0..7; 65535 = UI default | 65535 |
| `layer[].level` | 0..100 percent | 100 |
| `layer[].mute` | 0..1 | 0 |
| `layer[].glide_on` | 0..1 | 0 |
| `layer[].glide_ms` | 0..2000 milliseconds | 0 |
| `layer[].fx[0]` | 0..100 percent, send 1 | 0 |
| `layer[].fx[1]` | 0..100 percent, send 2 | 0 |

Values outside their ranges saturate to the nearest bound. Sound values
8192..65534 take the UI-default sentinel; the UI must also resolve unavailable
engine/pool entries to its default sound. A selected unassigned slot becomes
-1. All six assignment flags are preserved, including empty slots. Latch is a
saved boot preference; the current latch shown on screen is a separate value.
A panic need not overwrite that preference.

`cr_di_settings_capture` captures assignments, selection and `engine.sticky`
into an existing settings state; it preserves the supplied layer settings.
If the UI's DI latch lives in its input module, override `state.latch` explicitly
(or retain the chosen boot preference). `cr_di_settings_apply` restores slots,
selected harmony and `engine.sticky`; it starts no notes. The UI still needs to
synchronize its input module and apply its own layer controls.

## Record and storage

The embedded 192-byte `cr_settings_t` block uses Desert Island's own
`CRS_DI_MAGIC = 0x31434944` (`DIC1` in little endian) and
`CRS_DI_VERSION = 1`. In a DI build, `CRS_MAGIC` and `CRS_VERSION` select these
constants. Its version history is independent of Desert Island and CoralFlower.
Any `CRS1` (`0x31535243`) block, including earlier DI builds that used that
identity, is rejected before reading its payload, checking its checksum, or
running any field migration. A foreign magic loads the entire embedded block's
defaults; there is no automatic migration from CRS1. Reconfigure and save those
preferences after switching to DI. The separately validated `DIS1` record below
retains valid DI assignments and layer settings. A flag-off build keeps
`CRS_MAGIC = 0x31535243`, `CRS_VERSION = 15`, and the original settings layout
byte for byte.

The wire record is exactly 64 bytes, explicitly little endian, independent of
C padding. Offsets 0..3 are `DIS1`, 4 is version 1, 5 is length 64, 6 is signed
selection, 7 is latch. Six five-byte slots follow at 8..37 in the table's order.
Two nine-byte layers follow at 38..55: sound (u16 LE), level, mute, glide on,
glide milliseconds (u16 LE), send 1, send 2. Bytes 56..59 are reserved and
written zero. Bytes 60..63 hold FNV-1a of bytes 0..59, little endian. Null,
truncated, oversized, wrong magic, wrong version, wrong length or bad checksum
records load **all defaults**. Valid records are clamped on import; packing also
clamps a copy without modifying the caller.

Only the opt-in build appends this record to the existing settings payload,
as PER6 (`0x50455236`). It uses the same `OBJ_SETTINGS` and existing two-sector
journal; no new flash sectors, object numbers, or flash layout. The storage
writer writes the inactive payload and then its CRC-protected commit header,
leaving the prior copy valid until commit. Failed saves leave the settings
mirror unchanged and return -1 for retry. Identical saves return 0 without a
write. The save bridge refuses unavailable flash, SAFE MODE, restore lock and
a busy UI. The UI must call it at its existing quiet-save point, not inside a
note event or while audio sounds; it does not implement a new save scheduler.

PER1..PER5 envelopes migrate with DI defaults while preserving their known
shared fields; an embedded CRS1 block is always reset as described above.
Existing backup object **1** automatically carries PER6; its restore normalizes
and validates the DI record through the same importer. It still clears the old
Desert Island session as before, but the appended DI settings remain in object 1.
The flag-off build has its original PER5 size and behavior and no DI code or
storage allocation. A PER6 backup requires a DI-enabled build; a standard build
does not understand the larger record. Save a separate standard backup before
switching builds if you need to return to standard Desert Island.

## Back up and restore

Once the UI hooks are integrated, let a pending DI settings save finish first;
backup reads export the last saved object, not unsaved controls. In the existing
web device manager (`web/manager.html`), choose **Back up everything** and keep
the downloaded `.json`. To restore on a DI-enabled build, choose **Install a
backup…**, select that file and follow the restore confirmation; let the restore
finish and restart. An older backup uses the same procedure and initializes DI
settings to the defaults above. These are instructions for the user; development
and verification in this lane use only host/emulator storage, never a device.

At the protocol level the identical operation is LIST (65), GET (66) of object 1
in chunks of at most 256 bytes, retaining its reported size/CRC, then PUT (67)
begin/data/commit with those bytes and CRC. A complete backup must also retain
the sound pool objects for user sound IDs to resolve after restoration. See
`web/EDITOR_PROTOCOL.md` for the existing packet framing and complete archive.

## UI integration hooks (owned by the UI lane)

Inside the existing `#if CR_DESERT_ISLAND` block in `cr_ui.c`, add:

```c
#include "cr_di_settings.h"
#include "cr_di_screen.c" /* after gfx.c; definitions included once */
static cr_di_settings_t cu_di_settings;
static cr_di_screen_t cu_di_screen;
```

After standard settings and sounds load and after DI input initialization:

```c
cr_di_settings_load(&cu_di_settings);
cr_di_settings_apply(&cu_di_settings, &cr);
cu_di_sync();
cr_di_input_latch_set(&cu_di_in.latch, cu_di_settings.latch);
```

Apply `cu_di_settings.layer[0..1]` to the UI lane's layer state (sounds, levels,
mutes, glide and sends) before reconciling output. `cu_di_sync()` is the current
UI's slot/harmony sync helper. Empty slots must also be cleared in the input
mirror if reloading during a session; the above boot calls start with an empty
input module. Preserve the chosen boot latch preference independently of panic.

After any persisted control changes, capture at the existing quiet-save point:

```c
cr_di_settings_capture(&cu_di_settings, &cr);
/* Fill layer[0..1] and latch from the UI's layer state and boot preference. */
int rc = cr_di_settings_save(&cu_di_settings);
/* Keep pending on rc == -1 and retry at the next quiet-save point. */
```

For the DI main screen, fill `cu_di_screen.settings` from current controls,
`cu_di_screen.latch` from the current input latch, and its two `sound_name`
arrays with resolved names (up to 31 bytes plus NUL), then call:

```c
cr_di_screen_draw(&cu_di_screen);
cr_draw_invalidate(); /* the standard renderer's cache must redraw on return */
```

Draw only in the DI main view so editors and dialogs remain usable. The screen
is a pure state-to-draw-calls renderer with no engine, theme, time or transport
reads. It uses six 240x40 strips, fixed colors, the existing AF_S font, two
columns of three slots (selected prefixed `>`), live latch, and both layer
names/levels/mutes. Long labels are ellipsised within their allotted width.
There is **no added pixel art: 0 bitmap bytes and 0 new font bytes**.

Add this line to `tests/run_cr_tests.sh` (after generated headers are available):

```sh
t sh tests/cr_di_settings_check.sh
```
