# SPDX-License-Identifier: GPL-3.0-only
# Sourced by the native Desert Island UI tests, from the repository root.
profile_flags=$(DESERT_ISLAND=1 python3 -c '
import contextlib
import sys
sys.path.insert(0, "tools")
import build
print(build.host_profile_flags())
with contextlib.redirect_stdout(sys.stderr):
    build.generate_samples()
')
