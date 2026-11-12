#!/bin/sh
# Host emulator only: builds both variants and checks actual gated part pitches.
set -eu
cd "$(dirname "$0")/.."
mkdir -p build/host
DESERT_ISLAND=0 sh tools/emu/build.sh
cp build/host/emu build/host/emu_di_off
# The default image must not retain the layer routing or ownership tables.
if nm build/host/emu_di_off | grep -E 'cr_di_(own|pnote|ono|route|forget_part|reset|panic|note_on|note_off|layers|layer_get|layer_set|layer_defaults|layer_clamp)$'; then
    echo 'default image retains Desert Island routing' >&2
    exit 1
fi
DESERT_ISLAND=1 sh tools/emu/build.sh
cp build/host/emu build/host/emu_di_on
# Both variants must really boot; a missing flag must fail the scenario below.
printf 'wait 100\nquit\n' > build/host/cr_di_off.txt
build/host/emu_di_off --headless --no-flash --script build/host/cr_di_off.txt > build/host/cr_di_off.log
cat > build/host/cr_di_scenario.txt <<'SCRIPT'
wait 1200
btn F3 down
wait 80
btn C4 down
wait 80
expect sound
dump
btn F3 up
wait 80
btn C4 up
wait 80
# Released C chord remains the lead harmony: key 9 is E4.
btn D4 down
wait 80
btn D4 up
wait 80
# Latch on, hold after release, then switch off.
btn B3
btn F3
wait 80
btn B3
wait 80
# Runtime off, then on: neither toggle plays a latch note.
btn SEL down
btn B3
btn SEL up
wait 80
btn SEL down
btn B3
btn SEL up
wait 80
btn F3 down
wait 80
btn C4 down
wait 80
# Two different actual part sounds. Mute chord while both keys stay held;
# lead must still render audio, then chord alone must render audio.
btn ARP
wait 100
expect sound
btn ARP
btn ENV
wait 100
expect sound
btn ENV
# Physical panic: octave button pair.
btn OCT- down
btn OCT+ down
wait 80
btn OCT+ up
btn OCT- up
btn F3 up
btn C4 up
wait 80
quit
SCRIPT
build/host/emu_di_on --headless --no-flash --script build/host/cr_di_scenario.txt > build/host/cr_di_emu.log
python3 - <<'PY'
from pathlib import Path
import re
log = Path('build/host/cr_di_emu.log').read_text()
rows = re.findall(r'^desert-island: part ([01]) notes(.*)$', log, re.M)
assert len(rows) % 2 == 0 and rows, 'no DI part diagnostics (flag missing?)'
states = []
for i in range(0, len(rows), 2):
    assert rows[i][0] == '0' and rows[i+1][0] == '1', 'incomplete part snapshot'
    states.append(tuple(tuple(map(int, row[1].split())) for row in rows[i:i+2]))
# Exact order matters: equal pitch on both parts, independent release,
# retained harmony, latch holds on key release, then stops on toggle.
expected = [
    ((60,64,67), ()), ((60,64,67), (60,)), ((), (60,)), ((), ()),
    ((), (64,)), ((), ()), ((), ()), ((), ()),
    ((60,64,67), ()), ((60,64,67), ()), ((), ()),
]
assert states[:len(expected)] == expected, f'wrong pitches/parts/latch: {states}'
assert states[-5:] == [((60,64,67), ()), ((60,64,67), (60,)), ((), ()), ((), ()), ((), ())], f'panic failed before releases: {states[-5:]}'
assert 'desert-island: off' in log and 'desert-island: on' in log, 'runtime switch failed'
assert re.search(r'part 0: .*voices 3,', log), 'chord did not reach synth part 0'
assert re.search(r'part 1: .*voices 1,', log), 'lead did not reach synth part 1'
assert re.search(r'expect: [1-9]\d* ok, 0 failed', log), 'no audible samples'
gains = re.findall(r'^desert-island: gains (\d+) (\d+) engines (\d+) (\d+) sounds (.*?) / (.*?)$', log, re.M)
assert gains, 'no actual part gain/sound diagnostics'
assert any(int(a) == 0 and int(b) > 0 and c != d and e != f for a,b,c,d,e,f in gains), gains
assert any(int(a) > 0 and int(b) == 0 and c != d and e != f for a,b,c,d,e,f in gains), gains
off = Path('build/host/cr_di_off.log').read_text()
assert 'desert-island:' not in off, 'default build unexpectedly includes DI path'
print('cr_di_emu_check: ON/OFF builds, separate part pitches, retained lead, latch, switch, panic and audio passed')
PY
