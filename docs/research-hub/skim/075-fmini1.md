# 075 FMini-1 — `ruppert/fmini-1`

**What it is.** A Minimoog Model D emulation for the FM-1 and SMK-37, plus polyphonic mode (12
voices), arp, sequencer, USB audio and internal FX. Supports the newer UC25HQ80 flash units.

**Idea worth taking — a dual-core test that proves the split is bit-identical, under ThreadSanitizer.**
If our chord layer and lead layer ever render on separate cores, this is the test that makes the
split safe to trust, and it is the strongest concurrency test in the catalogue:
- `tests/dualcore_test.c` renders *"four parts of the same engine at once (every preset of every
  engine), and mixes of different engines"*, with each part carrying something that keeps state of
  its own while it renders: an INSERT, the SLICER (part 1), SPREAD (part 2), the matrix with LFO
  S&H *"which draws from the shared generator (parts 0 and 3)"*, ENV SYNC (part 0), and PHYS's model
  changed under a sounding note.
- Each scene is rendered on one core, then again with a thread standing in for core 1
  (`tests/c1_host.h`) taking **every split of the parts in turn** — the firmware's own choice
  (`mix_split`) and fixed splits. *"The outputs must be bit for bit the same."*
- Built with `-fsanitize=thread` (`run_tests.sh TSAN=1`): *"nothing two parts share may be touched by
  both at once."* That is the assertion that catches the class of bug a golden render cannot.
- The test's own header records its lineage: *"after Jangada's tests/dualcore_test.c"* (GPL-3.0), so
  the idea has already propagated between projects — a sign it works.

**Also worth reading.** `firmware/hal/fm1_cpu1.h` and `fm1_cpu1.S` — the core-1 start-up and the
handshake, the same HAL family SLOOP's dualcore branch and X0X use. `tests/cpu_baseline.txt` and
`tests/golden.txt` give the cost and render baselines. `tests/fuzz_proj.c` and `tests/fuzz_ed.c` are
project- and editor-fuzzers (compare with `039-skiff.md`, which is the deeper fuzz treatment).

**Licence.** GPL-3.0-only (SPDX on the test file). Compatible with our GPL-3.0: copy with
attribution. Note the file credits `gospodindilly-ops` and Jangada's `zednaked` — preserve both.

**Last activity.** 2026-11-12 (push).

**Labels.** VERIFIED — read `tests/dualcore_test.c` (header comment and scene setup) and confirmed
`fm1_cpu1.h`/`.S` exist in the tree. INFERRED for the split's actual mechanism: I read the test's
description of `mix_split`, not its implementation.
