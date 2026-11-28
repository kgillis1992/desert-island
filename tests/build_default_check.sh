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

check() {
    label="$1"
    shift
    if "$@"; then ok 0 "$label"; else ok 1 "$label"; fi
}

check_profile() {
    label="$1"
    expected="$2"
    shift 2
    if out=$("$@" 2>&1) && [ "$out" = "$expected" ]; then
        ok 0 "$label"
    else
        printf '    expected: %s\n    got: %s\n' "$expected" "$out" >&2
        ok 1 "$label"
    fi
}

default='profile=desert-island DESERT_ISLAND=1'
standard='profile=standard DESERT_ISLAND=0'
check_profile "./build.sh defaults to desert-island" "$default" env -u DESERT_ISLAND ./build.sh --print-profile
check_profile "./build.sh honors DESERT_ISLAND=0" "$standard" env DESERT_ISLAND=0 ./build.sh --print-profile
check_profile "./build.sh --standard overrides the environment" "$standard" env DESERT_ISLAND=1 ./build.sh --standard --print-profile
check_profile "tools/build.py defaults to desert-island" "$default" env -u DESERT_ISLAND python3 tools/build.py --print-profile
check_profile "tools/build.py honors DESERT_ISLAND=0" "$standard" env DESERT_ISLAND=0 python3 tools/build.py --print-profile

# 2. tools/build.py host flags, compiler flags (mocked tc_all), and missing FMEL_TAPES failure.
check "tools/build.py compiler defines, host flags, and missing FMEL_TAPES" python3 - <<'PY'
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
assert "-DFELUCCA_P5_FACTORY=0" in std_flags, std_flags
assert std_host == ["-DCR_DESERT_ISLAND=0", "-DFELUCCA_P5_FACTORY=0"], std_host

for call in (lambda: build.generate(), lambda: build.generate_samples()):
    with patch.dict(os.environ, {"FMEL_TAPES": "/nonexistent/mel_tapes.h"}, clear=True):
        try:
            call()
        except SystemExit as e:
            assert "FMEL_TAPES" in str(e), str(e)
        else:
            raise AssertionError("expected missing FMEL_TAPES to raise SystemExit")
PY

# The real entry points must fail before invoking or discovering any compiler.
check_missing_tapes() {
    label="$1 stops cleanly when FMEL_TAPES is missing"
    shift
    if msg=$(env -u DESERT_ISLAND GITHUB_ACTIONS=false FMEL_TAPES=/nonexistent/mel_tapes.h "$@" 2>&1); then
        rc=0
    else
        rc=$?
    fi
    lines=$(printf '%s\n' "$msg" | awk 'NF { n++ } END { print n+0 }')
    if [ "$rc" -ne 0 ] && [ "$lines" -eq 1 ] &&
        printf '%s\n' "$msg" | grep -q 'FMEL-1 tape header missing: .*set FMEL_TAPES='; then
        ok 0 "$label"
    else
        echo "    rc=$rc lines=$lines msg=$msg" >&2
        ok 1 "$label"
    fi
}

check_missing_tapes "./build.sh" ./build.sh
check_missing_tapes "tools/build.py" python3 tools/build.py
check_missing_tapes "tools/hub_build.sh" bash tools/hub_build.sh 1.0
for script in tools/emu/build.sh tools/emu/web/build_web.sh tools/layout/build_layout.sh; do
    check_profile "$script defaults to desert-island" "$default" env -u DESERT_ISLAND sh "$script" --print-profile
    check_profile "$script honors DESERT_ISLAND=0" "$standard" env DESERT_ISLAND=0 sh "$script" --print-profile
    check_profile "$script --standard overrides the environment" "$standard" env DESERT_ISLAND=1 sh "$script" --standard --print-profile
    check_missing_tapes "$script" sh "$script"
done

check "tools/hub_build.sh defaults DESERT_ISLAND to 1" grep -Fq 'DESERT_ISLAND="${DESERT_ISLAND:-1}"' tools/hub_build.sh
check ".github/workflows/release.yml runs hub_build.sh with DESERT_ISLAND=1" grep -Fq 'DESERT_ISLAND=1 bash tools/hub_build.sh' .github/workflows/release.yml
check ".github/workflows/pages.yml sets DESERT_ISLAND=1" grep -Fq 'DESERT_ISLAND: "1"' .github/workflows/pages.yml

echo "build_default_check: $pass passed, $fail failed"
[ "$fail" -eq 0 ]
