# M-Flasher and M-Bootloader

This repository bundles **M-Flasher** (`v0.11.0`) and **M-Bootloader** (`v2.3`) under [`tools/mflasher/`](../tools/mflasher/) as a safety and recovery tool for FM-1 users.

Before using the bundled files, you can verify their integrity with:

```sh
sh tools/mflasher/verify.sh
```

## Switching Firmware with M-Flasher

1. Extract or install the M-Flasher archive for your OS from `tools/mflasher/mflasher/`:
   - **macOS:** `M-Flasher-0.11.0-macos.dmg`
   - **Windows:** `M-Flasher-0.11.0-windows.zip`
   - **Linux (x86_64):** `m-flasher-0.11.0-linux-x86_64.tar.gz`
2. Connect the FM-1 directly to your computer with a USB data cable and open M-Flasher.
3. Back up your unit first in M-Flasher before writing anything.
4. Select the firmware package (`.fwsc`) you want to switch to (for example, Desert Island or M-VAVE's official FM-1 firmware) and start the flash.
5. Wait until M-Flasher reports completion before disconnecting the cable.

If a custom firmware install fails or leaves the unit unable to boot, put the FM-1 into download mode, open M-Flasher, and restore your backup or flash a working firmware package (or restore the bootloader via **Flash bootloader**).

## One-Time M-Bootloader Install

M-Bootloader (`tools/mflasher/bootloader/`) is a one-time replacement bootloader for the FM-1 that adds a recovery menu and automatic USB MIDI recovery mode if the firmware is missing or damaged:

- **Via M-Flasher:** Put the FM-1 in download mode, choose **Flash bootloader -> m-bootloader**, and select `tools/mflasher/bootloader/fm1-uboot.boot`.
- **Via M-UPGRADE / firmware updater:** Flash `tools/mflasher/bootloader/fm1-uboot.fwsc` like a normal firmware update.

Once installed, hold **PLAY** at power-on to open the bootloader menu, or let it open MIDI mode automatically if the main firmware cannot start. Note that official M-VAVE updates restore the stock bootloader; reinstall M-Bootloader afterwards if desired.

(`mflr-loader-a.bin` and `mflr-loader-b.bin` are the flash loader binaries used by M-Flasher.)

## Credit & Disclaimer

M-Flasher and M-Bootloader are by Julius Vitkauskas (`github.com/jvitkauskas`), MIT licensed, bundled unchanged and checksum-verified; all bundled files are unmodified.

See [`tools/mflasher/LICENSE-MIT.txt`](../tools/mflasher/LICENSE-MIT.txt), [`tools/mflasher/NOTICE.md`](../tools/mflasher/NOTICE.md), and [`tools/mflasher/SHA256SUMS`](../tools/mflasher/SHA256SUMS) for full license and checksum details.

This firmware's author is not responsible for hardware damage.
