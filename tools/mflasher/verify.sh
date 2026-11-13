#!/bin/sh
set -eu

DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
cd "$DIR"

if command -v sha256sum >/dev/null 2>&1; then
    exec sha256sum -c SHA256SUMS
elif command -v shasum >/dev/null 2>&1; then
    exec shasum -a 256 -c SHA256SUMS
else
    echo "error: neither sha256sum nor shasum is available" >&2
    exit 1
fi
