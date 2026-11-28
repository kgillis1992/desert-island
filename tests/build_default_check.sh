#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Host check for the default Desert Island build profile and DESERT_ISLAND=0 opt-out (no Docker or toolchain needed).
set -eu
cd "$(dirname "$0")/.."

pass=0
fail=0
ok() {
    if [ "$1" -eq 0 ]; then
        echo "  ok   $2"
        pass=$((pass + 1))
    else
        echo "  FAIL $2" >&2
        fail=$((fail + 1))
    fi
}

# 1. ./build.sh and tools/build.py dry/print mode: default is Desert Island, DESERT_ISLAND=0 / --standard opts out.
out_sh_def=$(env -u DESERT_ISLAND ./build.sh --print-profile)
echo "$out_sh_def" | grep -q '^profile=desert-island DESERT_ISLAND=1$'
ok $? "./build.sh defaults to desert-island (DESERT_ISLAND=1)"

out_sh_opt=$(DESERT_ISLAND=0 ./build.sh --print-profile)
echo "$out_sh_opt" | grep -q '^profile=standard DESERT_ISLAND=0$'
ok $? "DESERT_ISLAND=0 ./build.sh selects standard (DESERT_ISLAND=0)"

out_sh_std=$(env -u DESERT_ISLAND ./build.sh --standard --print-profile)
echo "$out_sh_std" | grep -q '^profile=standard DESERT_ISLAND=0$'
ok $? "./build.sh --standard selects standard (DESERT_ISLAND=0)"

out_py_def=$(env -u DESERT_ISLAND python3 tools/build.py --print-profile)
echo "$out_py_def" | grep -q '^profile=desert-island DESERT_ISLAND=1$'
ok $? "tools/build.py defaults to desert-island"

out_py_opt=$(DESERT_ISLAND=0 python3 tools/build.py --print-profile)
echo "$out_py_opt" | grep -q '^profile=standard DESERT_ISLAND=0$'
ok $? "DESERT_ISLAND=0 python3 tools/build.py selects standard"

# 2. tools/build.py host flags, compiler flags (mocked tc_all), and missing FMEL_TAPES failure.
python3 - <<'PY'
import os
import sys
from unittest.mock import patch

sys.path.insert(0, "tools")
import build


def capture_flags(env):
    captured = []

    class Captured(Exception):
        pass

    def fake_tc_all(*cmds):
        captured.extend(cmds)
        raise Captured

    with patch.dict(os.environ, env, clear=True):
        build.configure_profile()
        with patch.object(build, "tc_all", fake_tc_all):
            try:
                build.build_app(b"")
            except Captured:
                pass
        return captured[-1], build.host_profile_flags().split()


def_flags, def_host = capture_flags({})
assert "-DCR_DESERT_ISLAND=1" in def_flags, def_flags
assert "-DFELUCCA_SAMPLE=1" in def_flags, def_flags
assert "-DFELUCCA_FM6=0" in def_flags and "-DFELUCCA_QUAD=0" in def_flags, def_flags
assert "-DCR_DESERT_ISLAND=1" in def_host and "-DFELUCCA_SAMPLE=1" in def_host, def_host

std_flags, std_host = capture_flags({"DESERT_ISLAND": "0"})
assert "-DCR_DESERT_ISLAND=1" not in std_flags, std_flags
assert std_host == ["-DCR_DESERT_ISLAND=0"], std_host

for call in (lambda: build.generate(), lambda: build.generate_samples()):
    with patch.dict(os.environ, {"FMEL_TAPES": "/nonexistent/mel_tapes.h"}, clear=True):
        try:
            call()
        except SystemExit as e:
            assert "FMEL_TAPES" in str(e), str(e)
        else:
            raise AssertionError("expected missing FMEL_TAPES to raise SystemExit")
print("  ok   tools/build.py compiler defines, host flags, and missing FMEL_TAPES check")
PY
ok $? "tools/build.py Python API checks"

# 3. Missing FMEL_TAPES stops ./build.sh, tools/build.py, and tools/hub_build.sh with one clear line naming FMEL_TAPES.
check_missing_tapes() {
    label="$1"
    shift
    set +e
    msg=$(FMEL_TAPES="/nonexistent/mel_tapes.h" env -u DESERT_ISLAND "$@" 2>&1)
    rc=$?
    set -e
    lines=$(printf '%s\n' "$msg" | grep -c . || true)
    if [ "$rc" -ne 0 ] && [ "$lines" -eq 1 ] && printf '%s\n' "$msg" | grep -q 'FMEL_TAPES'; then
        ok 0 "$label"
    else
        echo "    rc=$rc lines=$lines msg=$msg" >&2
        ok 1 "$label"
    fi
}

check_missing_tapes "./build.sh stops cleanly when FMEL_TAPES is missing" ./build.sh
check_missing_tapes "tools/build.py stops cleanly when FMEL_TAPES is missing" python3 tools/build.py
check_missing_tapes "tools/hub_build.sh stops cleanly when FMEL_TAPES is missing" bash tools/hub_build.sh 1.0

# 4. Resolved defaults in build scripts and workflows.
grep -q 'DESERT_ISLAND="${DESERT_ISLAND:-1}"' tools/hub_build.sh
ok $? "tools/hub_build.sh defaults DESERT_ISLAND to 1"

grep -q 'DESERT_ISLAND="${DESERT_ISLAND:-1}"' tools/emu/build.sh
ok $? "tools/emu/build.sh defaults DESERT_ISLAND to 1"

grep -q 'DESERT_ISLAND="${DESERT_ISLAND:-1}"' tools/emu/web/build_web.sh
ok $? "tools/emu/web/build_web.sh defaults DESERT_ISLAND to 1"

grep -q 'DESERT_ISLAND=1 bash tools/hub_build.sh' .github/workflows/release.yml
ok $? ".github/workflows/release.yml runs hub_build.sh with DESERT_ISLAND=1"

grep -q 'DESERT_ISLAND: "1"' .github/workflows/pages.yml
ok $? ".github/workflows/pages.yml sets DESERT_ISLAND=1"

echo "build_default_check: $pass passed, $fail failed"
[ "$fail" -eq 0 ]
