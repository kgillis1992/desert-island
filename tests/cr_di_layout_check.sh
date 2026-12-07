#!/bin/sh
# Headless checks against actual synth gates, including physical keyboard aliases.
set -eu
cd "$(dirname "$0")/.."
mkdir -p build/host
python3 - <<'PY'
from pathlib import Path
import json
upper = ['Q','W','E','R','T','Y','U','I','O','P','[']
lower = ['A','S','D','F','G','H','J','K','L',';',"'",']','2','3','4','5']
roots = [0,2,4,5,7,9,11,0,2,5,7]
steps = ['wait 2100']
expected = []
chord = ()
lead = ()
def event(key, down, c, l):
    global chord, lead
    steps.extend([f'btn {key} {"down" if down else "up"}', 'wait 30'])
    chord, lead = tuple(c), tuple(l)
    expected.append([list(chord), list(lead)])
# No chord touched: lower keys must never fall through to chromatic playback.
for key in lower:
    event(key, True, (), ())
    event(key, False, (), ())
for slot, key in enumerate(upper):
    root = 60 + roots[slot]
    minor = slot in (1,2,5)
    notes = [root, root + (3 if minor else 4), root + 7]
    scale = {(roots[slot] + x) % 12 for x in ([0,2,3,5,7,8,10] if minor else [0,2,4,5,7,9,11])}
    mapping = [n for n in range(root,128) if n % 12 in scale][:16]
    event(key, True, notes, ())
    # Test every lower key both during a chord and after release.
    for held in (True, False):
        if not held:
            event(key, False, (), ()) # latch is off at clean boot
        for low, note in zip(lower, mapping):
            event(low, True, notes if held else (), (note,))
            event(low, False, notes if held else (), ())
            # Polyphonic LUSH PAD tails occupy voices after gate-off. Let
            # them settle before the next immediate-gate mapping snapshot.
            steps += ['wait 10000']
# Latch on while sounding, release holds, next chord replaces even if old key
# remains down; its stale release cannot stop or restore the previous chord.
event('Q', True, (60,64,67), ())
event('PLAY', True, (60,64,67), ())
steps += ['btn PLAY up', 'wait 30']
event('Q', False, (60,64,67), ())
event('W', True, (62,65,69), ())
event('E', True, (64,67,71), ())
event('W', False, (64,67,71), ())
event('E', False, (64,67,71), ())
event('A', True, (64,67,71), (64,))
event('A', False, (64,67,71), ())
event('PLAY', True, (), ())
steps += ['btn PLAY up', 'wait 30']
event('A', True, (), (64,)) # turning latch off retains last chord's scale
event('A', False, (), ())
# Former hidden switch: SEL+B3 must leave the instrument in DI.
steps += ['btn SEL down', 'btn B3', 'btn SEL up', 'wait 30']
expected += [[[], [69]], [[], []]]
event('[', True, (67,71,74), ())
event('[', False, (), ())
steps += ['quit']
Path('build/host/cr_di_layout.txt').write_text('\n'.join(steps)+'\n')
Path('build/host/cr_di_layout_expected.json').write_text(json.dumps(expected))
PY
build/host/emu --headless --no-flash --script build/host/cr_di_layout.txt > build/host/cr_di_layout.log
python3 - <<'PY'
from pathlib import Path
import json, re
log = Path('build/host/cr_di_layout.log').read_text()
rows = re.findall(r'^desert-island: part ([01]) notes(.*)$', log, re.M)
assert rows and len(rows) % 2 == 0, 'missing DI synth diagnostics; build with DESERT_ISLAND=1'
assert all(row[0] == str(i % 2) for i,row in enumerate(rows)), 'incomplete part snapshot'
states = [[list(map(int, rows[i][1].split())), list(map(int, rows[i+1][1].split()))] for i in range(0,len(rows),2)]
expected = json.loads(Path('build/host/cr_di_layout_expected.json').read_text())
assert len(states) == len(expected), (len(states),len(expected))
for i,(actual,want) in enumerate(zip(states,expected)):
    assert actual == want, f'gesture {i}: synth {actual}, expected {want}'
assert 'desert-island: off' not in log, 'hidden Desert Island switch survived'
print('cr_di_layout_check: all 11 top-row chords and 16 lower scale keys passed (held and retained harmony)')
print('cr_di_layout_check: default latch off, PLAY hold/switch/release, overlapping keys and fixed DI layout passed')
PY
# The rightmost slot must survive the settings journal, not alias an engine slot.
rm -f build/host/cr_di_layout_flash.bin
cat > build/host/cr_di_layout_save.txt <<'SCRIPT'
wait 2100
btn GLO
wait 80
btn F#5 down
wait 80
btn F#5 up
wait 80
knob SELECT +1
wait 80
btn GLO
wait 80
btn F#5 down
wait 80
btn F#5 up
# the autosave waits for 3 s of idle (no key, knob or sounding note)
wait 6000
quit
SCRIPT
build/host/emu --headless --flash build/host/cr_di_layout_flash.bin --script build/host/cr_di_layout_save.txt > build/host/cr_di_layout_save.log
cat > build/host/cr_di_layout_load.txt <<'SCRIPT'
wait 2100
btn F3 down
wait 80
btn F3 up
wait 80
btn F#5 down
wait 80
btn F#5 up
wait 80
quit
SCRIPT
build/host/emu --headless --flash build/host/cr_di_layout_flash.bin --script build/host/cr_di_layout_load.txt > build/host/cr_di_layout_load.log
python3 - <<'PY'
from pathlib import Path
import re
log = Path('build/host/cr_di_layout_load.log').read_text()
rows = re.findall(r'^desert-island: part ([01]) notes(.*)$', log, re.M)
states = [[list(map(int,rows[i][1].split())),list(map(int,rows[i+1][1].split()))] for i in range(0,len(rows),2)]
assert states == [[[],[68]],[[],[]],[[68,72,75],[]],[[],[]]], states
print('cr_di_layout_check: slot 11 assignment and retained scale survive power cycle')
PY

# Tap-only chord editor: root, basic voicings, inversion, custom notes, and
# independent octave movement of the most recently touched layer.
cat > build/host/cr_di_edit.txt <<'SCRIPT'
wait 2100
btn GLO
wait 80
btn Q
wait 80
knob SELECT +6
wait 80
knob KNOB1 +1
wait 80
knob KNOB2 +1
wait 80
knob KNOB3 +1
wait 80
knob KNOB3 -1
wait 80
knob KNOB4 +8
wait 80
knob KNOB4 -8
wait 80
btn GLO
wait 80
btn Q down
wait 80
btn OCT+
wait 80
btn A down
wait 80
btn OCT-
wait 80
btn A up
wait 80
btn Q up
wait 80
btn GLO
wait 80
btn W
wait 80
knob KNOB1 +9
wait 80
knob KNOB1 +1
wait 80
knob KNOB1 -1
wait 80
btn GLO
wait 80
btn ENV
wait 80
knob SELECT +1
wait 80
knob KNOB4 +1
wait 80
btn ENV
wait 80
btn LFO
wait 80
knob SELECT +2
wait 80
knob KNOB4 +1
wait 80
btn LFO
wait 80
quit
SCRIPT
build/host/emu --headless --no-flash --script build/host/cr_di_edit.txt > build/host/cr_di_edit.log
python3 - <<'PY'
from pathlib import Path
import re
log = Path('build/host/cr_di_edit.log').read_text()
edits = [tuple(map(int, row)) for row in re.findall(
    r'desert-island: slot (\d+) root (\d+) quality (\d+) ext (\d+) inversion (\d+)', log)]
assert edits[:7] == [(1,6,3,0,0), (1,6,2,0,0), (1,6,2,0,1),
                      (1,6,3,0,1), (1,6,2,0,1), (1,6,2,8,1), (1,6,2,0,1)], edits
# Dm starts at basic index 1: +9 wraps to Maj, +1 Min, -1 Maj.
assert edits[-3:] == [(2,2,3,0,0), (2,2,2,0,0), (2,2,3,0,0)], edits
rows = re.findall(r'^desert-island: part ([01]) notes(.*)$', log, re.M)
states = [tuple(tuple(map(int,row[1].split())) for row in rows[i:i+2]) for i in range(0,len(rows),2)]
assert states[:8] == [((),()), ((69,73,78),()), ((81,85,90),()),
                      ((81,85,90),(66,)), ((81,85,90),(54,)),
                      ((81,85,90),()), ((),()), ((),())], states
assert 'desert-island: octave 0 1' in log and 'desert-island: octave 1 -1' in log
assert 'desert-island: envelope 0' in log and 'desert-island: envelope 1' in log
print('cr_di_layout_check: GLO toggle, slot selection, root, basic voicing wrap, inversion, custom notes, envelope screens and per-layer octaves passed')
PY
