# 075 FMini-1 — `ruppert/fmini-1`

**What it is.** A Minimoog Model D emulation for the FM-1 and SMK-37, plus polyphonic mode (12 voices), arp,
sequencer, USB audio and internal FX. Supports the newer UC25HQ80 flash units.

**Idea worth taking — a dual-core test that proves the split is bit-identical, under ThreadSanitizer. If our
chord and lead layers ever render on separate cores, this is the test that makes the split safe to trust.**
`tests/dualcore_test.c` renders *"four parts of the same engine at once (every preset of every engine), and
  mixes of different engines"*, each part carrying something that keeps state of its own while it renders: an
  INSERT, the SLICER (part 1), SPREAD (part 2), the matrix with LFO S&H *"which draws from the shared generator
  (parts 0 and 3)"*, ENV SYNC (part 0), and PHYS's model changed under a sounding note.
Each scene renders on one core, then again with a thread standing in for core 1 (`tests/c1_host.h`) taking
  **every split of the parts in turn** — the firmware's own choice (`mix_split`) and fixed splits. *"The outputs
  must be bit for bit the same."*
Built with `-fsanitize=thread` (`run_tests.sh TSAN=1`): *"nothing two parts share may be touched by both at
  once."* That is the assertion a golden render cannot make. The test's header records its lineage — *"after
  Jangada's tests/dualcore_test.c"* — so the idea has already propagated between projects.

**Licence.** GPL-3.0-only (SPDX on the test file) — compatible, copy with attribution; the file credits
`gospodindilly-ops` and Jangada's `zednaked`, so preserve both. Activity 2026-11-12. Also:
`firmware/hal/fm1_cpu1.h` and `fm1_cpu1.S` are the core-1 start-up and handshake the SLOOP dualcore branch and
X0X use; `tests/fuzz_proj.c` and `tests/fuzz_ed.c` are project and editor fuzzers.
**Labels.** VERIFIED — read `tests/dualcore_test.c` (header and scene setup) and confirmed `fm1_cpu1.h`/`.S`
exist. INFERRED for the split's mechanism: I read the test's description of `mix_split`, not its
implementation.
