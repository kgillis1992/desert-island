#!/bin/sh
# Host emulator only: builds both variants and checks actual gated part pitches.
set -eu
cd "$(dirname "$0")/.."
mkdir -p build/host
# Visibility alone is insufficient: removed options must leave the navigation table.
python3 - <<'PY_MENU'
from pathlib import Path
import re
src = Path('firmware/src/cr_ui.c').read_text()
table = re.search(r'static const uint8_t O_ORD\[\] = \{(.*?)\};', src, re.S).group(1)
entries = re.findall(r'\b(?:O_\w+|CU_G_END)\b', table)
assert entries == [
    'O_VEL', 'O_TOUCH', 'O_VSENS', 'O_VCURVE', 'O_ATSENS', 'O_HOLD', 'CU_G_END',
    'O_OUTPUT', 'O_USB_IN', 'O_USB_LEVEL', 'O_USB_RATE', 'CU_G_END',
    'O_SAFE', 'O_ERASE', 'CU_G_END',
], entries
groups = re.search(r'enum \{ (CU_G_KEYS.*?) \};', src).group(1).split(', ')
assert groups == ['CU_G_KEYS', 'CU_G_AUDIO', 'CU_G_SAFE', 'CU_G_N'], groups
print('cr_di_emu_check: O_ORD contains only Keys, Audio and Safe, with matching group count and terminators')
PY_MENU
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
btn F#3 down
wait 80
btn F3 down
wait 80
expect sound
dump
btn F#3 up
wait 80
btn F3 up
wait 80
# Released C chord remains the lead harmony: third lower key is E4.
btn A3 down
wait 80
btn A3 up
wait 80
# Latch on, hold after release, then switch off.
btn PLAY
btn F#3
wait 80
btn PLAY
wait 80
# Former SEL + B3 shortcut must stay in DI (B3 is a lead key).
btn SEL down
btn B3
btn SEL up
wait 80
btn F#3 down
wait 80
btn F3 down
wait 80
# Two different actual part sounds. Mute chord while both keys stay held;
# lead must still render audio; ENV opens chord envelope without muting lead.
btn ARP
wait 100
expect sound
btn ARP
# Restore chord, then exercise both envelope screens.
btn ENV
knob KNOB2 +1
wait 100
expect sound
btn ENV
btn LFO
knob KNOB3 +1
btn LFO
# Physical panic: octave button pair.
btn OCT- down
btn OCT+ down
wait 80
btn OCT+ up
btn OCT- up
btn F#3 up
btn F3 up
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
    ((), (64,)), ((), ()), ((), ()),
    ((60,64,67), ()), ((60,64,67), ()), ((), ()),
]
assert states[:len(expected)] == expected, f'wrong pitches/parts/latch: {states}'
assert states[-5:] == [((60,64,67), ()), ((60,64,67), (60,)), ((), ()), ((), ()), ((), ())], f'panic failed before releases: {states[-5:]}'
assert 'desert-island: off' not in log, 'DI layout can be disabled'
assert re.search(r'part 0: .*voices 3,', log), 'chord did not reach synth part 0'
assert re.search(r'part 1: .*voices 1,', log), 'lead did not reach synth part 1'
assert re.search(r'expect: [1-9]\d* ok, 0 failed', log), 'no audible samples'
gains = re.findall(r'^desert-island: gains (\d+) (\d+) engines (\d+) (\d+) sounds (.*?) / (.*?)$', log, re.M)
assert gains, 'no actual part gain/sound diagnostics'
assert any(int(a) == 0 and int(b) > 0 and c == d and e == f for a,b,c,d,e,f in gains), gains  # both layers start on the same shared sound
assert all(int(b) > 0 for a,b,c,d,e,f in gains), 'ENV muted lead'
assert 'desert-island: envelope 0' in log and 'desert-island: envelope 1' in log
off = Path('build/host/cr_di_off.log').read_text()
assert 'desert-island:' not in off, 'default build unexpectedly includes DI path'
print('cr_di_emu_check: ON/OFF builds, separate part pitches, retained lead, latch, fixed layout, panic and audio passed')
PY
# Change only the battery source between HOME frames while keeping a chord selected. Each reading is 3 counts
# past its threshold (531 / 561 / 591): HOME moves the icon only then (the dead-band in cu_di_home_state).
mkdir -p build/emu/test
cat > build/host/cr_di_home_battery.txt <<'SCRIPT'
wait 2100
btn F#3
battery 530
wait 100
shot build/emu/test/di_home_battery_0.ppm
battery 534
wait 100
shot build/emu/test/di_home_battery_1.ppm
battery 564
wait 100
shot build/emu/test/di_home_battery_2.ppm
battery 594
wait 100
shot build/emu/test/di_home_battery_3.ppm
battery usb
wait 100
shot build/emu/test/di_home_battery_4.ppm
btn PLAY
wait 100
shot build/emu/test/di_home_latch.ppm
quit
SCRIPT
build/host/emu_di_on --headless --no-flash --script build/host/cr_di_home_battery.txt > build/host/cr_di_home_battery.log
python3 - <<'PY_BATTERY'
from pathlib import Path

def badge(name):
    header, pixels = Path(f'build/emu/test/di_home_{name}.ppm').read_bytes().split(b'\n', 3)[2:]
    assert header == b'255' and len(pixels) == 240 * 240 * 3
    return [
        [pixels[(y * 240 + x) * 3:(y * 240 + x + 1) * 3] for x in range(188, 236)]
        for y in range(6, 24)
    ]

# PPM colors for CR_TH_WIN_BG, CR_TH_ALERT, CR_TH_LABEL and CR_TH_ACCENT.
bg, alert, label, accent = map(bytes.fromhex, ('082042', 'ff3031', '8ce3ff', '42ff4a'))
for level in range(4):
    pixels = badge(f'battery_{level}')
    ink = alert if level == 0 else label
    assert pixels[3][8:36] == [ink] * 28, level
    assert pixels[9][36:39] == [ink] * 3, level
    for segment, x in enumerate((10, 18, 26)):
        assert pixels[9][x:x + 7] == [ink if segment < level else bg] * 7, level
    assert pixels[0] == [bg] * 48, level
charging = badge('battery_4')
assert charging[9][8:39] == [accent] * 11 + [bg] * 7 + [accent] * 13
latch = badge('latch')
assert latch[0] == [accent] * 48 and bg in latch[9]
print('cr_di_emu_check: HOME battery levels, charging and latch verified in build/emu/test/')
PY_BATTERY

# Scroll both layers through every catalog position with actual panel input.
python3 - <<'PY_CATALOG'
from pathlib import Path
# the sampled C CELLO is Strings 1 only in a build whose generated sample header has it (DI_CELLO_KEYS > 0)
cello = 1 if '#define SMP_HAS_CELLO 1' in Path('build/gen/felucca_samples.h').read_text() else 0
counts = [10, 2, 2, 6, 7 + cello, 5, 4, 4, 4, 3]
steps = ['wait 2100', 'dump']
for _ in range(sum(counts) - 1):
    steps += ['knob PRESETS +1', 'knob ALGORITHM +1', 'wait 100', 'dump']
steps += ['knob PRESETS +1', 'knob ALGORITHM +1', 'wait 100', 'dump', 'quit']
Path('build/host/cr_di_catalog.txt').write_text('\n'.join(steps) + '\n')
PY_CATALOG
build/host/emu_di_on --headless --no-flash --script build/host/cr_di_catalog.txt > build/host/cr_di_catalog.log
python3 - <<'PY_CATALOG'
from pathlib import Path
import re
log = Path('build/host/cr_di_catalog.log').read_text()
cello = 1 if '#define SMP_HAS_CELLO 1' in Path('build/gen/felucca_samples.h').read_text() else 0
groups = [('Organ', 10), ('Piano', 2), ('Vibe', 2), ('Pad', 6), ('Strings', 7 + cello),
          ('Brass', 5), ('Lead', 4), ('Flute', 4), ('Choir', 4), ('Synth', 3)]
expected = [f'{group} {n}' for group, count in groups for n in range(1, count + 1)]
expected += [expected[-1]]  # At the end both knobs clamp instead of wrapping.
for layer in ('chord', 'bass'):
    rows = re.findall(rf'^  session {layer}: (.*?) / (.*?) edited', log, re.M)
    assert [name for _, name in rows] == expected, (layer, rows)
    assert all(engine not in ('FM6', 'FM TONE') for engine, _ in rows), rows
print(f'cr_di_emu_check: both layers scrolled all {sum(c for _, c in groups)} positions, Organ 1 through Synth 3, and clamped at the end')
PY_CATALOG

# UI wiring persistence: cr_ui_init load + baseline, cr_ui_frame debounced save + key-held guard,
# cu_di_press retains selection; cr_ui_draw -> cr_di_screen_draw.
rm -f build/host/cr_di_persist_flash.bin build/host/cr_di_r1_init.ppm build/host/cr_di_r1_saved.ppm build/host/cr_di_r2_loaded.ppm
cat > build/host/cr_di_persist_r1.txt <<'SCRIPT'
wait 2100
dump
shot build/host/cr_di_r1_init.ppm
btn G#3 down
wait 650
dump
btn G#3 up
wait 1000
dump
btn PLAY
wait 3500
dump
knob KNOB1 +3
wait 1500
dump
wait 4000
dump
shot build/host/cr_di_r1_saved.ppm
quit
SCRIPT
build/host/emu_di_on --headless --flash build/host/cr_di_persist_flash.bin --script build/host/cr_di_persist_r1.txt > build/host/cr_di_persist_r1.log
cat > build/host/cr_di_persist_r2.txt <<'SCRIPT'
wait 2100
dump
shot build/host/cr_di_r2_loaded.ppm
btn A3 down
wait 80
btn A3 up
wait 80
btn F#3 down
wait 80
btn F#3 up
wait 80
quit
SCRIPT
build/host/emu_di_on --headless --flash build/host/cr_di_persist_flash.bin --script build/host/cr_di_persist_r2.txt > build/host/cr_di_persist_r2.log
python3 - <<'PY'
from pathlib import Path
import re
r1 = Path('build/host/cr_di_persist_r1.log').read_text()
r2 = Path('build/host/cr_di_persist_r2.log').read_text()
w1 = [int(x) for x in re.findall(r'flash: [^,]+, (\d+) writes,', r1)]
# Playing (a chord key, latch on PLAY) never saves by itself (1.0-beta2: flash writes between chord taps glitched
# the audio); a real edit (HOME knob 1) saves after 3 s of idle, and that save keeps the chord and the latch too.
assert len(w1) == 6, f'expected 6 flash dumps in run 1, got {w1}'
assert w1[0] == 0, f'baseline mismatch caused boot save: {w1}'
assert w1[1] == 0, f'save fired while key held: {w1}'
assert w1[2] == 0, f'a chord key alone saved: {w1}'
assert w1[3] == 0, f'latch alone saved: {w1}'
assert w1[4] == 0, f'save fired before 3 s of idle: {w1}'
assert w1[5] > 0, f'the edit was not saved after 3 s of idle: {w1}'

w2 = [int(x) for x in re.findall(r'flash: [^,]+, (\d+) writes,', r2)]
assert w2 == [0], f'baseline mismatch on reload caused idle save: {w2}'
assert 'record: current' in r2, 'run 2 did not load saved settings record'

rows = re.findall(r'^desert-island: part ([01]) notes(.*)$', r2, re.M)
assert len(rows) % 2 == 0 and rows, 'no DI part diagnostics in run 2'
states = [tuple(tuple(map(int, row[1].split())) for row in rows[i:i+2]) for i in range(0, len(rows), 2)]
# Restored slot 1 (Dm): third lead key plays F4 (65).
# Restored latch ON: F#3 release keeps C-major (60, 64, 67) held on part 0.
expected_r2 = [((), (65,)), ((), ()), ((60, 64, 67), ()), ((60, 64, 67), ())]
assert states == expected_r2, f'wrong restored state in run 2: {states}'

s_init = Path('build/host/cr_di_r1_init.ppm').read_bytes()
s_saved = Path('build/host/cr_di_r1_saved.ppm').read_bytes()
s_loaded = Path('build/host/cr_di_r2_loaded.ppm').read_bytes()
assert len(s_init) == 172815 and s_init != s_saved, 'DI screen did not update after slot/latch change'
assert s_saved == s_loaded, 'reloaded DI screen does not match saved screen'
print('cr_di_emu_check: UI wiring (init load, baseline, key-held guard, 500ms debounce, screen draw) passed')
PY

# Navigate the actual DI Options UI, including both ends of each picker.
python3 - <<'PY_OPTIONS'
from pathlib import Path
steps = ['wait 2100', 'btn GLO', 'wait 150', 'dump',
         'btn REC down', 'wait 800', 'dump', 'btn REC up',
         'wait 150', 'dump', 'knob SELECT -99', 'dump', 'btn OCT+', 'dump']
for _ in range(5):
    steps += ['knob SELECT +1', 'dump']
steps += ['knob SELECT +99', 'dump', 'btn OCT-', 'knob SELECT +1', 'dump',
          'knob SELECT +99', 'dump', 'btn OCT+', 'dump']
for _ in range(3):
    steps += ['knob SELECT +1', 'dump']
steps += ['knob SELECT +99', 'dump', 'btn REC', 'dump',
          'btn REC', 'dump', 'btn GLO', 'dump', 'btn REC', 'dump', 'quit']
steps = [line for step in steps for line in (['wait 150', step] if step == 'dump' else [step])]
Path('build/host/cr_di_options.txt').write_text('\n'.join(steps) + '\n')
PY_OPTIONS
build/host/emu_di_on --headless --no-flash --script build/host/cr_di_options.txt > build/host/cr_di_options.log
python3 - <<'PY_OPTIONS'
from pathlib import Path
import re
log = Path('build/host/cr_di_options.log').read_text(encoding='latin-1')
rows = [(int(a), int(b), int(c), d) for a,b,c,d in re.findall(
    r"^  options: open (\d+) entry (\d+) of (\d+) '([^']*)'", log, re.M)]
keys = ['Velocity', 'Key Touch', 'Velocity Sens', 'Velocity Curve', 'Aftertouch Sens', 'Hold Time']
audio = ['Output', 'USB Record', 'USB Level', 'USB Rate']
expected = [(0, 0, 2, 'Keys')]  # GLO never opens Options.
expected += [(1, 0, 2, 'Keys')] * 3  # REC down opens; hold/release don't toggle.
expected += [(1, i, 6, name) for i,name in enumerate(keys)]
expected += [(1, 5, 6, keys[-1])]
expected += [(1, 1, 2, 'Audio')] * 2  # No hidden groups after Audio.
expected += [(1, i, 4, name) for i,name in enumerate(audio)]
expected += [(1, 3, 4, audio[-1]), (0, 3, 4, audio[-1]),
             (1, 3, 4, audio[-1]), (1, 3, 4, audio[-1]), (0, 3, 4, audio[-1])]
assert rows == expected, f'Options navigation/routing mismatch: {rows}'
print('cr_di_emu_check: Options groups/order, REC tap/hold/reopen, and GLO routing passed')
PY_OPTIONS
cat > build/host/cr_di_options_safe.txt <<'SCRIPT'
wait 2100
btn REC
wait 150
dump
knob SELECT +1
wait 150
dump
btn OCT-
wait 150
dump
knob SELECT -99
wait 150
dump
knob SELECT +1
wait 150
dump
knob SELECT +99
wait 150
dump
quit
SCRIPT
build/host/emu_di_on --headless --no-flash --boot-fail 1 --reset-reason wdt --script build/host/cr_di_options_safe.txt > build/host/cr_di_options_safe.log
python3 - <<'PY_OPTIONS'
from pathlib import Path
import re
log = Path('build/host/cr_di_options_safe.log').read_text(encoding='latin-1')
rows = [(int(a), int(b), int(c), d) for a,b,c,d in re.findall(
    r"^  options: open (\d+) entry (\d+) of (\d+) '([^']*)'", log, re.M)]
assert rows == [(1, 0, 2, 'Safe Mode'), (1, 1, 2, 'Flash Data'),
                (1, 2, 3, 'Safe Mode'), (1, 0, 3, 'Keys'),
                (1, 1, 3, 'Audio'), (1, 2, 3, 'Safe Mode')], rows
print('cr_di_emu_check: Safe Mode-only entries and group order passed')
PY_OPTIONS

# The eleven-song journal and complete patch switching use the same firmware.
sh tests/cr_di_songs_check.sh

# DI five-block audio routing and layer-specific controls.
sh tests/cr_di_fx_chain_check.sh
