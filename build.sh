#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments
# Build Desert Island FM-1 on macOS (see BUILDING.md): build/desert-island.fwsc (identity FM-1_9627184).
#   ./build.sh [--release X.Y]      (a release: build/desert-island-X.Y.fwsc, version "Desert Island X.Y", and the single-core
#                                    package desert-island-X.Y-1core.fwsc, "Desert Island X.Y 1-core": docs/DUALCORE.md)
#   CR_SINGLE_CORE=1 ./build.sh     (build/desert-island.fwsc as the single-core package)
#   DESERT_ISLAND=0 ./build.sh      (opt-out to the legacy standard profile; default 1: sampled vibe and flute, VA, CZ-1, WHEEL and FX)
#   FMEL_TAPES       path to FMEL-1 v1.3 mel_tapes.h (default: ../fmel-1/firmware/gen/mel_tapes.h; required for Desert Island)
#   BOARD            target board: fm1 (default) or smk37 (M-Vave SMK-37 -> build/desert-island-smk37.fwsc; SMK37.md)
#   MODEL            smk37: pro (default), elite or mke: the model name the keyboard reports
#   BOARD=smk37 ./build.sh --release X.Y-smk37   (the SMK test build: build/release-smk37/, the three models together)
#   JIELI_TOOLCHAIN  JieLi Linux toolchain (default: ~/.jieli/toolchain)
#   AC79_SDK         JieLi AC79 SDK checkout (default: ~/fw-AC79_AIoT_SDK if present, else tools/sdk: the three files, vendored)
set -e
cd "$(dirname "$0")"
export JIELI_TOOLCHAIN="${JIELI_TOOLCHAIN:-$HOME/.jieli/toolchain}"
if [ -z "${AC79_SDK:-}" ]; then                   # an SDK checkout if there is one, else the vendored files (tools/sdk)
    if [ -f "$HOME/fw-AC79_AIoT_SDK/cpu/wl82/tools/uboot.boot" ]; then AC79_SDK="$HOME/fw-AC79_AIoT_SDK"; else AC79_SDK="$PWD/tools/sdk"; fi
fi
export AC79_SDK
# Pillow finds Homebrew's libraqm (the UI fonts' kerning). macOS strips DYLD_* from the environment of /bin/sh,
# so an exported value does not reach this script: set it here.
if [ "$(uname -s)" = Darwin ] && [ -z "$DYLD_FALLBACK_LIBRARY_PATH" ] && [ -f /opt/homebrew/lib/libraqm.dylib ]; then
    export DYLD_FALLBACK_LIBRARY_PATH=/opt/homebrew/lib
fi
PY="${PYTHON:-python3}"
export BOARD="${BOARD:-fm1}"     # read by tools/build.py (--board overrides it)
export DESERT_ISLAND="${DESERT_ISLAND:-1}"
case "$DESERT_ISLAND" in
    0|1) ;;
    *) echo "build.sh: DESERT_ISLAND must be 0 or 1" >&2; exit 1 ;;
esac
di="$DESERT_ISLAND"
for arg in "$@"; do
    case "$arg" in
        --standard) di=0 ;;
        --desert-island) di=1 ;;
        --print-profile) exec "$PY" tools/build.py "$@" ;;
    esac
done
if [ "$di" = 1 ]; then
    TAPES="${FMEL_TAPES:-$(dirname "$PWD")/fmel-1/firmware/gen/mel_tapes.h}"
    [ -f "$TAPES" ] || { echo "build.sh: FMEL-1 tape header missing: $TAPES (set FMEL_TAPES=/path/to/mel_tapes.h)" >&2; exit 1; }
fi

"$PY" -c 'import PIL' 2>/dev/null || { echo "build.sh: $PY has no Pillow (pip3 install Pillow)"; exit 1; }
[ -x "$JIELI_TOOLCHAIN/pi32v2/bin/clang" ] || { echo "build.sh: no toolchain in $JIELI_TOOLCHAIN (run tools/get_toolchain.sh)"; exit 1; }
[ -f "$AC79_SDK/cpu/wl82/tools/uboot.boot" ] || { echo "build.sh: no JieLi AC79 SDK in $AC79_SDK"; exit 1; }
if [ "$(uname -s)" != Linux ] || [ "$(uname -m)" != x86_64 ]; then
    docker info >/dev/null 2>&1 || { echo "build.sh: Docker is not running"; exit 1; }
fi

exec "$PY" tools/build.py "$@"
