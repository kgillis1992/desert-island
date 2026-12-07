#!/bin/sh
# Host emulator only, no hardware. Playing chord keys must never touch the flash; a real edit saves once after 3 s idle.
# Needs FMEL_TAPES (build.sh's note). Run: FMEL_TAPES=... sh tests/cr_di_tap_flash_check.sh
set -eu
cd "$(dirname "$0")/.."
mkdir -p build/host
DESERT_ISLAND=1 sh tools/emu/build.sh >/dev/null
emu=build/host/emu
erases() { sed -n 's/.*quiet writes: erases \([0-9]*\) .*/\1/p' | tail -n 1; }
# 1. 20 chord taps, 300 ms apart, latch off, then 6 s of rest: zero erases (the flash file stays untouched)
{
    echo "wait 3000"
    i=0
    while [ $i -lt 20 ]; do
        if [ $((i % 2)) -eq 0 ]; then k='F#3'; else k='F3'; fi
        echo "tap $k 100"; echo "wait 200"; i=$((i + 1))
    done
    echo "wait 6000"; echo "dump"; echo "quit"
} > build/host/cr_di_tap.txt
n=$($emu --headless --no-flash --no-audio --script build/host/cr_di_tap.txt | erases)
[ "$n" = 0 ] || { echo "cr_di_tap_flash_check: $n flash erases while tapping chords (want 0)" >&2; exit 1; }
# 2. a real edit (HOME knob 1): nothing is written before 3 s of idle, exactly one save (3 song + 1 settings erase) after,
#    and none more while idle
cat > build/host/cr_di_edit.txt <<'T'
wait 3000
knob KNOB1 +3
wait 1500
dump
wait 4000
dump
wait 5000
dump
quit
T
out=$($emu --headless --no-flash --no-audio --script build/host/cr_di_edit.txt | grep "quiet writes" | sed 's/.*erases \([0-9]*\) .*/\1/' | tr '\n' ' ')
[ "$out" = "0 4 4 " ] || { echo "cr_di_tap_flash_check: edit erases '$out' (want '0 4 4 ')" >&2; exit 1; }
echo "cr_di_tap_flash_check: 20 chord taps -> 0 flash erases; a real edit -> none before 3 s idle, one save (4 erases) after"
