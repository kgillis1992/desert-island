#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Print the header path only after verifying the upstream release commit.
set -eu
tag=v1.3
commit=cb21b680568a1239c0705c5e6b33730241c50d97
checkout=$(mktemp -d "${RUNNER_TEMP:-${TMPDIR:-/tmp}}/fmel-1.XXXXXX")
git clone --quiet --depth 1 --branch "$tag" https://github.com/AntonioAltea/fmel-1.git "$checkout"
actual=$(git -C "$checkout" rev-parse HEAD)
if [ "$actual" != "$commit" ]; then
    echo "FMEL-1 $tag resolved to $actual (expected $commit)" >&2
    exit 1
fi
header="$checkout/firmware/gen/mel_tapes.h"
if [ ! -s "$header" ]; then
    echo "FMEL-1 $tag has no tape header at $header" >&2
    exit 1
fi
printf '%s\n' "$header"
