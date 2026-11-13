#!/bin/sh
# End-to-end headless emulator check for Desert Island chord ENV and lead LFO screens:
# - Knob 4 controls Decay (different from Knob 1 Glide) on both screens.
# - Attack, Release, and Decay (min vs max) produce clearly different output envelopes on both chord and lead.
set -eu
cd "$(dirname "$0")/.."
mkdir -p build/host

EMU="build/host/emu"
if [ ! -x "$EMU" ]; then
    DESERT_ISLAND=1 sh tools/emu/build.sh
fi

# 1. Verify Knob 1 (Glide) vs Knob 4 (Decay) on both ENV (chord) and LFO (lead).
cat > build/host/envlfo_knobs.txt <<'SCRIPT'
wait 1200
btn ENV
knob KNOB1 +10
wait 50
knob KNOB4 +10
wait 50
btn ENV
btn LFO
knob KNOB1 +10
wait 50
knob KNOB4 +10
wait 50
btn LFO
quit
SCRIPT

"$EMU" --headless --no-flash --script build/host/envlfo_knobs.txt > build/host/envlfo_knobs.log

python3 - <<'PY'
from pathlib import Path
import re

log = Path('build/host/envlfo_knobs.log').read_text()
rows = re.findall(
    r'^desert-island: envelope ([01]) glide (\d+) attack (\d+) release (\d+) decay (\d+)$',
    log, re.M
)
assert len(rows) == 4, f'expected 4 envelope trace lines, got {len(rows)}: {rows}'
for layer, idx in ((0, 0), (1, 2)):
    l1, g1, a1, r1, d1 = map(int, rows[idx])
    l2, g2, a2, r2, d2 = map(int, rows[idx + 1])
    assert l1 == layer and l2 == layer, (l1, l2, layer)
    assert g1 > 0, f'layer {layer} KNOB1 did not increase glide: {rows[idx]}'
    assert g2 == g1, f'layer {layer} KNOB4 changed glide ({g1} -> {g2})'
    assert d2 != d1, f'layer {layer} KNOB4 did not change decay ({d1} -> {d2})'
    assert a1 == a2 and r1 == r2, f'unexpected attack/release change on layer {layer}'
print('envlfo_check: knob 1 (glide) and knob 4 (decay) are distinct on both chord ENV and lead LFO')
PY

# 2. Helper to render a single note/chord gesture and measure RMS in a time window (ms from start).
python3 - <<'PY'
import math, subprocess, wave, struct
from pathlib import Path

EMU = 'build/host/emu'

def run_case(name, layer, atk_delta, rel_delta, dec_delta, hold_ms, tail_ms):
    btn = 'ENV' if layer == 0 else 'LFO'
    lines = ['wait 1200']
    if layer == 1:
        # Establish chord harmony so lead keys are active.
        lines += ['btn F#3 down', 'wait 40', 'btn F#3 up', 'wait 120']
    lines += [
        f'btn {btn}',
        f'knob KNOB2 {atk_delta:+d}' if atk_delta else 'wait 1',
        f'knob KNOB3 {rel_delta:+d}' if rel_delta else 'wait 1',
        f'knob KNOB4 {dec_delta:+d}' if dec_delta else 'wait 1',
        f'btn {btn}',
        'wait 40',
    ]
    # Note starts at (total_ms - hold_ms - tail_ms - ~15ms for key-up frame).
    key = 'F#3' if layer == 0 else 'F3'
    lines += [
        f'btn {key} down',
        f'wait {hold_ms}',
        f'btn {key} up',
        f'wait {tail_ms}',
        'quit',
    ]
    script = Path(f'build/host/envlfo_{name}.txt')
    wav_path = Path(f'build/host/envlfo_{name}.wav')
    script.write_text('\n'.join(lines) + '\n')
    subprocess.run(
        [EMU, '--headless', '--no-flash', '--script', str(script), '--wav', str(wav_path)],
        check=True, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL
    )
    with wave.open(str(wav_path), 'rb') as w:
        total_ms = w.getnframes() * 1000.0 / w.getframerate()
    t0_ms = total_ms - hold_ms - tail_ms - 15.0
    return wav_path, t0_ms

def rms_window(wav_path, start_ms, end_ms):
    with wave.open(str(wav_path), 'rb') as w:
        sr = w.getframerate()
        ch = w.getnchannels()
        nframes = w.getnframes()
        raw = w.readframes(nframes)
    samples = struct.unpack(f'<{nframes * ch}h', raw)
    i0 = max(0, int(start_ms * sr / 1000) * ch)
    i1 = min(len(samples), int(end_ms * sr / 1000) * ch)
    assert i1 > i0, (i0, i1, len(samples))
    seg = samples[i0:i1]
    return math.sqrt(sum(s * s for s in seg) / len(seg))

for layer, lname in ((0, 'chord'), (1, 'lead')):
    # Attack: min (-127) vs max (+127), with decay=max (+127), release=min (-127)
    w_amin, t0 = run_case(f'{lname}_amin', layer, -127, -127, +127, 250, 50)
    w_amax, t1 = run_case(f'{lname}_amax', layer, +127, -127, +127, 250, 50)
    r_amin = rms_window(w_amin, t0 + 20, t0 + 180)
    r_amax = rms_window(w_amax, t1 + 20, t1 + 180)
    assert r_amin > 100 and r_amin > r_amax * 4.0, (
        f'{lname} attack min/max failed: min_rms={r_amin:.1f}, max_rms={r_amax:.1f}'
    )
    print(f'envlfo_check: {lname} attack min={r_amin:.1f} vs max={r_amax:.1f} (early window)')

    # Decay: min (-127) vs max (+127), with attack=min (-127), release=min (-127)
    w_dmin, t0 = run_case(f'{lname}_dmin', layer, -127, -127, -127, 350, 50)
    w_dmax, t1 = run_case(f'{lname}_dmax', layer, -127, -127, +127, 350, 50)
    r_dmin = rms_window(w_dmin, t0 + 80, t0 + 320)
    r_dmax = rms_window(w_dmax, t1 + 80, t1 + 320)
    assert r_dmax > 200 and r_dmax > r_dmin * 2.0, (
        f'{lname} decay min/max failed: min_rms={r_dmin:.1f}, max_rms={r_dmax:.1f}'
    )
    print(f'envlfo_check: {lname} decay min={r_dmin:.1f} vs max={r_dmax:.1f} (sustain window)')

    # Release: min (-127) vs max (+127), with attack=min (-127), decay=max (+127)
    w_rmin, t0 = run_case(f'{lname}_rmin', layer, -127, -127, +127, 300, 450)
    w_rmax, t1 = run_case(f'{lname}_rmax', layer, -127, +127, +127, 300, 450)
    r_rmin = rms_window(w_rmin, t0 + 350, t0 + 680)
    r_rmax = rms_window(w_rmax, t1 + 350, t1 + 680)
    assert r_rmax > 100 and r_rmax > r_rmin * 3.0, (
        f'{lname} release min/max failed: min_rms={r_rmin:.1f}, max_rms={r_rmax:.1f}'
    )
    print(f'envlfo_check: {lname} release min={r_rmin:.1f} vs max={r_rmax:.1f} (release window)')

print('envlfo_check: all chord ENV and lead LFO envelope and knob checks passed')
PY
