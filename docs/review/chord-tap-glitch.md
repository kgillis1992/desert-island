# Chord-tap glitch: playing wrote to flash

## What I heard and saw
Tapping chord keys rhythmically with latch off made the sound glitch or lag, and the key LEDs flickered. Latched playing was fine.

## Cause
Every frame, `cr_ui_frame()` (cr_ui.c) captures the song and hashes it. Two things in that capture changed just by playing:

- the live chord and the latch state (bytes 6 and 7 of the settings record), and
- the lead part's voice mode, which `cr_di_play()` rewrites on the first note (1 to 0).

So the first tap made the song "dirty". Key presses in Desert Island return before `cu_activity()`, so they never update `cu.last_input`. That meant the existing "no erase near playing" guard (`cr_erase_near()`, which needs 2 s without input) did not see the taps. Half a second after the first tap, in a gap between two taps, the unit saved: three sector erases for the song bank, one for the settings record, plus page programs.

Emulator numbers (headless, 20 taps 300 ms apart, latch off, 45 ms per erase in the model):

| | before | after |
|---|---|---|
| flash erases | 4 (first at 525 ms after the first tap) | 0 |
| time interrupts masked | 231 ms | 0 |
| silent audio blocks from stalls | 64 | 0 |

Erase and program stall execution on this chip, which delays key scan, LED refresh and audio. That fits the delay and the flicker. An idle unit never saved, so the taps were the trigger.

## Fix
- `cu_di_song_hash()` (cr_ui.c): the dirty check ignores the live chord, the latch, the record checksum and the lead/chord P_VOICE. A real save still stores them.
- `cr_ui_frame()` (cr_ui.c): autosave now needs 3 s of idle (`CU_DI_SAVE_IDLE_MS`). The clock restarts on a held key or button, any sounding or pending note (latched notes too), any input, and any edit. The `cr_erase_near()` guard stays. Song switching still saves right away.
- `di_song_save()` (di_songs_storage.c): if flash already holds this song and active-song byte, it returns without erasing. The settings save already compared before erasing.

I did not change the screen redraw. I did not measure it as a per-tap cost worth fixing.

## Tests
- New: `tests/cr_di_tap_flash_check.sh` (needs `FMEL_TAPES`). It builds the emulator and checks that 20 chord taps give 0 erases, and that a real edit (HOME knob 1) writes nothing before 3 s idle, then exactly one save (4 erases), and nothing more. It fails on the old code (4 erases).
- `tests/cr_di_songs_check.sh` now uses the new hash. `tests/cr_di_layout_check.sh` waits 6 s instead of 3 s before quitting, because autosave needs 3 s idle.

## Not tested on hardware
Everything above is the host emulator's model of erase time. I did not flash a unit, so the reduction in glitching and LED flicker on a real FM-1 is untested. One trade-off: a chord or latch change made just before power-off, with no other edit, is no longer stored.
