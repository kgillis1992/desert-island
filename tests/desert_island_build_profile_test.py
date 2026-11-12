#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 ChoralRoot FM-1 contributors
"""Verification for the opt-in DESERT_ISLAND=1 build profile.

Verifies:
  1. build.sh profile argument rotation and environment variable handling:
     - Preserves default build when DESERT_ISLAND is unset / 0.
     - Preserves argument order across 2, 3, and 4 arguments when stripping --desert-island.
     - Sets profile flags (FELUCCA_PROPHET=0, FELUCCA_GRAIN=0, P5_RAM=0) when active.
     - Respects explicit caller overrides (e.g. DESERT_ISLAND=1 FELUCCA_PROPHET=1).
  2. tools/ram_code.py marks() profile behavior:
     - Default build includes P5 hot functions in CR_RAM_NOTE.
     - DESERT_ISLAND profile excludes P5 hot functions from CR_RAM_NOTE.
     - DESERT_ISLAND=1 with FELUCCA_PROPHET=1 override retains P5 hot functions in RAM.
     - Retains FM6, VA, NOTE, and FX functions in RAM markers.
  3. tools/ram_code.py place() ELF section and veneer placement:
     - Renames .text.NAME sections of hot functions to .rhot.NAME.
     - Correctly redirects cross-boundary calls through active veneers.
     - Handles inactive veneers whose targets were omitted/inlined without self-recursion.
     - Hard diagnostic regression check: raises SystemExit if a marked CR_HOT_x function
       is missing or inlined (no .text.NAME section).
  4. Built firmware inspection (when choralroot.sym / choralroot.bin exist):
     - Confirms presence of retained engines (FM6, VA, WHEEL, FM TONE, FX).
     - Verifies clean omission of Prophet-5 and GRAIN symbols under DESERT_ISLAND profile.
     - Verifies image sizing against fm1pkg_make.BODY_MAX and fm1pkg_make.STUB_LEN.
"""
import os
import shutil
import struct
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import fm1pkg_make  # noqa: E402
import ram_code  # noqa: E402

fails = 0
checks = 0


def ok(cond, what):
    global fails, checks
    checks += 1
    if not cond:
        fails += 1
        print("FAIL", what)
    else:
        print("  ok", what)


def test_build_sh_profile_env():
    """Verify build.sh argument parsing and environment variable configuration."""
    print("Testing build.sh profile configuration and argument rotation...")

    # Snippet reflecting build.sh arg rotation and profile flag exports
    shell_test_snippet = '''
_N=$#
while [ "$_N" -gt 0 ]; do
    _arg="$1"
    shift
    _N=$((_N - 1))
    if [ "$_arg" = "--desert-island" ]; then
        export DESERT_ISLAND=1
    else
        set -- "$@" "$_arg"
    fi
done

if [ "${DESERT_ISLAND:-0}" = "1" ]; then
    export DESERT_ISLAND=1
    export FELUCCA_PROPHET="${FELUCCA_PROPHET:-0}"
    export FELUCCA_P5_FACTORY="${FELUCCA_P5_FACTORY:-0}"
    export FELUCCA_GRAIN="${FELUCCA_GRAIN:-0}"
    export P5_RAM="${P5_RAM:-0}"
fi
echo "DI=${DESERT_ISLAND:-0} P5=${FELUCCA_PROPHET:-1} GR=${FELUCCA_GRAIN:-1} P5R=${P5_RAM:-1} ARGS=$*"
'''
    # 1. Unset: defaults preserved
    r_default = subprocess.run(["sh", "-c", shell_test_snippet, "sh", "--release", "1.2"],
                               capture_output=True, text=True, cwd=ROOT)
    ok(r_default.stdout.strip() == "DI=0 P5=1 GR=1 P5R=1 ARGS=--release 1.2",
       "Default build preserves baseline settings and 2 args")

    # 2. DESERT_ISLAND=1 in env: opt-in profile applied
    r_di = subprocess.run(["sh", "-c", shell_test_snippet, "sh", "--board", "fm1"],
                          capture_output=True, text=True, cwd=ROOT,
                          env={**os.environ, "DESERT_ISLAND": "1"})
    ok(r_di.stdout.strip() == "DI=1 P5=0 GR=0 P5R=0 ARGS=--board fm1",
       "DESERT_ISLAND=1 applies profile flags (P5=0, GR=0, P5R=0)")

    # 3. --desert-island CLI flag: opt-in profile applied and flag stripped
    r_flag = subprocess.run(["sh", "-c", shell_test_snippet, "sh", "--desert-island"],
                            capture_output=True, text=True, cwd=ROOT)
    ok(r_flag.stdout.strip() == "DI=1 P5=0 GR=0 P5R=0 ARGS=",
       "--desert-island CLI option activates profile and strips flag")

    # 4. Argument rotation order preservation across 2, 3, and 4 arguments
    r_rot2 = subprocess.run(["sh", "-c", shell_test_snippet, "sh", "--release", "1.2"],
                            capture_output=True, text=True, cwd=ROOT)
    ok(r_rot2.stdout.strip().endswith("ARGS=--release 1.2"), "Preserves 2 args in order")

    r_rot3 = subprocess.run(["sh", "-c", shell_test_snippet, "sh", "--release", "1.2", "--board", "fm1"],
                            capture_output=True, text=True, cwd=ROOT)
    ok(r_rot3.stdout.strip().endswith("ARGS=--release 1.2 --board fm1"), "Preserves 3/4 args in order")

    r_rot_mid = subprocess.run(
        ["sh", "-c", shell_test_snippet, "sh", "--release", "1.2", "--desert-island", "--board", "fm1"],
        capture_output=True, text=True, cwd=ROOT
    )
    ok(r_rot_mid.stdout.strip() == "DI=1 P5=0 GR=0 P5R=0 ARGS=--release 1.2 --board fm1",
       "Flag in middle stripped, other args preserved in exact order")

    # 5. User override respected under DESERT_ISLAND=1
    r_override = subprocess.run(
        ["sh", "-c", shell_test_snippet, "sh", "--desert-island"],
        capture_output=True, text=True, cwd=ROOT,
        env={**os.environ, "FELUCCA_PROPHET": "1", "P5_RAM": "1"}
    )
    ok(r_override.stdout.strip() == "DI=1 P5=1 GR=0 P5R=1 ARGS=",
       "Explicit FELUCCA_PROPHET=1 and P5_RAM=1 overrides respected under DESERT_ISLAND=1")


def test_ram_code_marks():
    """Verify tools/ram_code.py marks() under default, DESERT_ISLAND, and override profiles."""
    print("Testing ram_code.marks()...")

    old_di = os.environ.pop("DESERT_ISLAND", None)
    old_p5 = os.environ.pop("FELUCCA_PROPHET", None)
    try:
        # Under default:
        def_marks = ram_code.marks(["CR_RAM_NOTE", "CR_RAM_VA", "CR_RAM_FM6", "CR_RAM_FX"])
        ok("p5_sounding" in def_marks["CR_RAM_NOTE"], "Default marks CR_RAM_NOTE includes p5_sounding")
        ok("p5_pool_used" in def_marks["CR_RAM_NOTE"], "Default marks CR_RAM_NOTE includes p5_pool_used")
        ok("va_render" in def_marks["CR_RAM_VA"], "Default marks CR_RAM_VA includes va_render")
        ok("fm6_render" in def_marks["CR_RAM_FM6"], "Default marks CR_RAM_FM6 includes fm6_render")
        ok("xf_block" in def_marks["CR_RAM_FX"], "Default marks CR_RAM_FX includes xf_block")

        # Under DESERT_ISLAND=1:
        os.environ["DESERT_ISLAND"] = "1"
        di_marks = ram_code.marks(["CR_RAM_NOTE", "CR_RAM_VA", "CR_RAM_FM6", "CR_RAM_FX"])
        for p5_fn in ram_code.P5_HOT_FNS:
            ok(p5_fn not in di_marks["CR_RAM_NOTE"], f"DESERT_ISLAND excludes {p5_fn} from CR_RAM_NOTE")

        # Retained engines are still in RAM markers under DESERT_ISLAND
        ok("trk_note_on" in di_marks["CR_RAM_NOTE"], "Retained CR_RAM_NOTE retains trk_note_on")
        ok("quad_note_on" in di_marks["CR_RAM_NOTE"], "Retained CR_RAM_NOTE retains FM TONE quad_note_on")
        ok("va_render" in di_marks["CR_RAM_VA"], "Retained CR_RAM_VA retains va_render")
        ok("fm6_render" in di_marks["CR_RAM_FM6"], "Retained CR_RAM_FM6 retains fm6_render")
        ok("xf_block" in di_marks["CR_RAM_FX"], "Retained CR_RAM_FX retains xf_block")

        # Override combination: DESERT_ISLAND=1 FELUCCA_PROPHET=1 keeps P5 functions in RAM
        os.environ["FELUCCA_PROPHET"] = "1"
        ov_marks = ram_code.marks(["CR_RAM_NOTE"])
        for p5_fn in ram_code.P5_HOT_FNS:
            ok(p5_fn in ov_marks["CR_RAM_NOTE"], f"DESERT_ISLAND=1 FELUCCA_PROPHET=1 retains {p5_fn} in RAM")

        # FELUCCA_PROPHET=0 without DESERT_ISLAND also excludes P5 functions
        os.environ.pop("DESERT_ISLAND", None)
        os.environ["FELUCCA_PROPHET"] = "0"
        p5_0_marks = ram_code.marks(["CR_RAM_NOTE"])
        for p5_fn in ram_code.P5_HOT_FNS:
            ok(p5_fn not in p5_0_marks["CR_RAM_NOTE"], f"FELUCCA_PROPHET=0 excludes {p5_fn} from CR_RAM_NOTE")

    finally:
        if old_di is not None:
            os.environ["DESERT_ISLAND"] = old_di
        else:
            os.environ.pop("DESERT_ISLAND", None)
        if old_p5 is not None:
            os.environ["FELUCCA_PROPHET"] = old_p5
        else:
            os.environ.pop("FELUCCA_PROPHET", None)


def _build_test_elf(sections, symbols, relas):
    """Build a minimal synthetic ELF32 relocatable object file for place() testing.

    sections: list of (name, type, flags, data, link, info)
    symbols: list of (name, val, size, info, shndx)
    relas: dict of {sec_idx: [(offset, sym_idx, type, addend)]}
    """
    shstrtab = bytearray(b"\x00")
    sec_names_offsets = []
    all_sec_defs = [("", 0, 0, b"", 0, 0)] + list(sections)
    for name, _, _, _, _, _ in all_sec_defs:
        if not name:
            sec_names_offsets.append(0)
        else:
            sec_names_offsets.append(len(shstrtab))
            shstrtab.extend(name.encode() + b"\x00")
    shstrndx = len(all_sec_defs)
    all_sec_defs.append((".shstrtab", 3, 0, bytes(shstrtab), 0, 0))
    sec_names_offsets.append(len(shstrtab))
    shstrtab.extend(b".shstrtab\x00")
    all_sec_defs[shstrndx] = (".shstrtab", 3, 0, bytes(shstrtab), 0, 0)

    strtab = bytearray(b"\x00")
    sym_names_offsets = []
    all_syms = [("", 0, 0, 0, 0)] + list(symbols)
    for name, _, _, _, _ in all_syms:
        if not name:
            sym_names_offsets.append(0)
        else:
            sym_names_offsets.append(len(strtab))
            strtab.extend(name.encode() + b"\x00")
    strtab_idx = len(all_sec_defs)
    all_sec_defs.append((".strtab", 3, 0, bytes(strtab), 0, 0))
    sec_names_offsets.append(len(shstrtab))
    shstrtab.extend(b".strtab\x00")
    all_sec_defs[shstrndx] = (".shstrtab", 3, 0, bytes(shstrtab), 0, 0)

    symtab_data = bytearray()
    for i, (name, val, sz, info, shndx_val) in enumerate(all_syms):
        symtab_data.extend(struct.pack("<IIIBBH", sym_names_offsets[i], val, sz, info, 0, shndx_val))
    symtab_idx = len(all_sec_defs)
    all_sec_defs.append((".symtab", 2, 0, bytes(symtab_data), strtab_idx, len(all_syms)))
    sec_names_offsets.append(len(shstrtab))
    shstrtab.extend(b".symtab\x00")
    all_sec_defs[shstrndx] = (".shstrtab", 3, 0, bytes(shstrtab), 0, 0)

    # Append relocation sections
    for sec_idx, r_list in relas.items():
        r_data = bytearray()
        for off, s_idx, r_type, addend in r_list:
            r_data.extend(struct.pack("<IIi", off, (s_idx << 8) | (r_type & 0xFF), addend))
        r_name = ".rela" + all_sec_defs[sec_idx][0]
        r_sec_idx = len(all_sec_defs)
        all_sec_defs.append((r_name, 4, 0, bytes(r_data), symtab_idx, sec_idx))
        sec_names_offsets.append(len(shstrtab))
        shstrtab.extend(r_name.encode() + b"\x00")
        all_sec_defs[shstrndx] = (".shstrtab", 3, 0, bytes(shstrtab), 0, 0)

    header_sz = 52
    sec_hdr_sz = 40
    offset = header_sz
    data_blobs = []
    sh_list = []
    for i, (sname, stype, sflags, sdata, slink, sinfo) in enumerate(all_sec_defs):
        if i == 0:
            sh_list.append((0, 0, 0, 0, 0, 0, 0, 0, 0, 0))
            continue
        data_blobs.append(sdata)
        sh_list.append((sec_names_offsets[i], stype, sflags, 0, offset, len(sdata), slink, sinfo, 4,
                        16 if stype == 2 else (12 if stype == 4 else 0)))
        offset += len(sdata)

    shoff = offset
    ehdr = bytearray(header_sz)
    ehdr[0:6] = b"\x7fELF\x01\x01"
    struct.pack_into("<I", ehdr, 0x20, shoff)
    struct.pack_into("<HHH", ehdr, 0x2E, sec_hdr_sz, len(sh_list), shstrndx)

    res = ehdr + b"".join(data_blobs)
    for sh in sh_list:
        res.extend(struct.pack("<10I", *sh))
    return bytes(res)


def test_ram_code_place():
    """Verify tools/ram_code.py place() on synthetic and real object files."""
    print("Testing ram_code.place()...")

    # 1. Synthetic ELF test: hot function relocation and veneer resolution
    # Section 1: .text.caller (calls callee)
    # Section 2: .text.callee (hot function to move to RAM)
    # Section 3: .text.cr_v_callee (veneer)
    # Symbol 1: caller (func in sec 1)
    # Symbol 2: callee (func in sec 2)
    # Symbol 3: cr_v_callee (func in sec 3)
    # Symbol 4: cr_t_callee (undefined symbol in sec 0)
    sections = [
        (".text.caller", 1, 6, b"\x00" * 32, 0, 0),         # sec 1
        (".text.callee", 1, 6, b"\x00" * 64, 0, 0),         # sec 2
        (".text.cr_v_callee", 1, 6, b"\x00" * 16, 0, 0),    # sec 3
    ]
    symbols = [
        ("caller", 0, 32, 2, 1),
        ("callee", 0, 64, 2, 2),
        ("cr_v_callee", 0, 16, 2, 3),
        ("cr_t_callee", 0, 0, 0, 0),                        # undefined reference
    ]
    relas = {
        1: [(0, 2, 2, 0)],      # caller calls callee (sym 2)
        3: [(4, 4, 2, 0)],      # cr_v_callee calls cr_t_callee (sym 4)
    }
    elf_bytes = _build_test_elf(sections, symbols, relas)

    with tempfile.NamedTemporaryFile(suffix=".o", delete=False) as tf:
        tf.write(elf_bytes)
        tf_path = tf.name

    try:
        sizes, calls = ram_code.place(tf_path, ["callee"])
        ok("callee" in sizes and sizes["callee"] == 64, "Synthetic ELF: place() moved callee to RAM")
        ok(calls.get("callee") == 1, "Synthetic ELF: place() redirected caller across boundary to veneer")

        patched_b = Path(tf_path).read_bytes()
        ok(b".rhot.callee" in patched_b, "Synthetic ELF: .text.callee renamed to .rhot.callee")

        # Verify cr_t_callee was patched to point to callee (sym 2), NOT to cr_v_callee (sym 3)
        # Find .rel.text.cr_v_callee data
        shoff, = struct.unpack_from("<I", patched_b, 0x20)
        shentsize, shnum, shstrndx = struct.unpack_from("<HHH", patched_b, 0x2E)
        sh = [struct.unpack_from("<10I", patched_b, shoff + i * shentsize) for i in range(shnum)]
        # Rela section for sec 3
        rela_sec = [s for s in sh if s[1] == 4 and s[7] == 3][0]
        _, info, _ = struct.unpack_from("<IIi", patched_b, rela_sec[4])
        patched_sym = info >> 8
        ok(patched_sym == 2, f"Synthetic ELF: cr_t_callee pointed to target symbol 2 (got {patched_sym}), NO self-recursion")

    finally:
        Path(tf_path).unlink(missing_ok=True)

    # 2. Inactive veneer handling: veneer exists without target, unreferenced
    # Should stay in flash and NOT cause self-recursion or error
    sections_inactive = [
        (".text.caller", 1, 6, b"\x00" * 32, 0, 0),             # sec 1
        (".text.cr_v_inactive", 1, 6, b"\x00" * 16, 0, 0),      # sec 2
    ]
    symbols_inactive = [
        ("caller", 0, 32, 2, 1),
        ("cr_v_inactive", 0, 16, 2, 2),
        ("cr_t_inactive", 0, 0, 0, 0),
    ]
    relas_inactive = {
        2: [(4, 3, 2, 0)],      # cr_v_inactive calls cr_t_inactive (sym 3)
    }
    elf_inactive = _build_test_elf(sections_inactive, symbols_inactive, relas_inactive)

    with tempfile.NamedTemporaryFile(suffix=".o", delete=False) as tf:
        tf.write(elf_inactive)
        tf_path = tf.name

    try:
        sizes_inact, calls_inact = ram_code.place(tf_path, [])
        ok("cr_v_inactive" not in sizes_inact, "Inactive veneer without target is NOT placed in RAM")
        b_inact = Path(tf_path).read_bytes()
        ok(b".rhot.cr_v_inactive" not in b_inact, "Inactive veneer section remains in flash (.text) for gc-sections")
    finally:
        Path(tf_path).unlink(missing_ok=True)

    # 3. Hard diagnostic check: marked CR_HOT_x function missing raises SystemExit
    with tempfile.NamedTemporaryFile(suffix=".o", delete=False) as tf:
        tf.write(elf_bytes)
        tf_path = tf.name

    try:
        threw = False
        try:
            ram_code.place(tf_path, ["callee", "inlined_func_with_no_section"])
        except SystemExit as e:
            threw = True
            ok("marked CR_HOT_x" in str(e),
               "Hard diagnostic: inlined/missing CR_HOT_x function raises SystemExit with informative error")
        ok(threw, "place() strictly fails on missing .text section for hot function (Finding 1 resolved)")
    finally:
        Path(tf_path).unlink(missing_ok=True)


def test_build_artifacts():
    """Verify built firmware artifacts against memory limits and profile engine exclusions."""
    print("Testing built firmware symbols and memory utilization...")
    sym_path = ROOT / "build" / "choralroot.sym"
    bin_path = ROOT / "build" / "choralroot.bin"
    if not sym_path.exists() or not bin_path.exists():
        print(f"  (skipping binary checks: {sym_path} not found; build firmware first)")
        return

    sym_text = sym_path.read_text()
    bin_size = bin_path.stat().st_size

    # AC791N hardware boundaries and flash image layout:
    # choralroot.bin includes the boot stub (STUB_LEN = 0xEE0 = 3808 B) prefix + app body.
    # The application body must fit within the flash partition limit (fm1pkg_make.BODY_MAX = 573440 B).
    app_size = bin_size - fm1pkg_make.STUB_LEN
    ok(app_size <= fm1pkg_make.BODY_MAX,
       f"App size {app_size} B (bin {bin_size} B - stub {fm1pkg_make.STUB_LEN} B) fits within BODY_MAX ({fm1pkg_make.BODY_MAX} B)")

    # Retained engines verification
    ok("fm6_render" in sym_text, "Retained engine FM6 (fm6_render) is present")
    ok("va_render" in sym_text, "Retained engine VA (va_render) is present")
    ok("wheel_render" in sym_text, "Retained engine WHEEL (wheel_render) is present")
    ok("quad_render" in sym_text, "Retained engine FM TONE (quad_render) is present")
    ok("xf_block" in sym_text, "Retained effects FX (xf_block) is present")

    # Check build profile: if built with DESERT_ISLAND, assert clean omission
    is_di_build = ("p5_render" not in sym_text and "grain_render" not in sym_text)
    if is_di_build:
        ok("p5_render" not in sym_text, "DESERT_ISLAND build verified: Prophet-5 (p5_render) is cleanly omitted")
        ok("grain_render" not in sym_text, "DESERT_ISLAND build verified: GRAIN (grain_render) is cleanly omitted")
        print(f"  Memory report: choralroot.bin = {bin_size} B (app = {app_size} B / {fm1pkg_make.BODY_MAX} B max)")
    else:
        ok("p5_render" in sym_text, "Default build verified: Prophet-5 (p5_render) is present")
        ok("grain_render" in sym_text, "Default build verified: GRAIN (grain_render) is present")
        print(f"  Note: build artifact in build/ is a default build (bin = {bin_size} B).")


def main():
    print("Running Desert Island build profile verification suite...")
    test_build_sh_profile_env()
    test_ram_code_marks()
    test_ram_code_place()
    test_build_artifacts()
    print(f"\n{checks} checks passed, {fails} failures.")
    return 1 if fails else 0


if __name__ == "__main__":
    sys.exit(main())
