# SPDX-License-Identifier: GPL-3.0-only
# Sourced by the native emulator, browser emulator and layout module from the repo root.
if [ "${1:-}" = --standard ]; then
    export DESERT_ISLAND=0
    shift
fi
if [ "${1:-}" = --print-profile ]; then
    exec python3 tools/build.py --print-profile
fi
DI=$(python3 -c 'import sys; sys.path.insert(0, "tools"); import build; print(build.host_profile_flags())')
python3 -c 'import sys; sys.path.insert(0, "tools"); import build; build.generate_samples(); build.generate_prophet_factory()'
