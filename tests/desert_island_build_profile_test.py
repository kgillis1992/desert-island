#!/usr/bin/env python3
"""Host regressions; --hardware also runs real links (build only, no device access).

Artifact expectations come from the requested build, never from missing symbols.
The synthetic ELF fixtures exercise placement without the vendor toolchain.
"""
import argparse
import os
import struct
import subprocess
import sys
import tempfile
from pathlib import Path
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import build
import fm1pkg_make
import ram_code

fails = checks = 0

def ok(cond, what):
    global fails, checks
    checks += 1
    if not cond:
        fails += 1
    print(("  ok " if cond else "FAIL ") + what)


def test_profile():
    for enabled, env, di in ((None, {}, True), (None, {"DESERT_ISLAND": "0"}, False),
                             (None, {"DESERT_ISLAND": "1"}, True), (False, {}, False),
                             (False, {"DESERT_ISLAND": "1"}, False), (True, {"DESERT_ISLAND": "0"}, True)):
        with patch.dict(os.environ, env, clear=True):
            ok(build.desert_island_selected(enabled) is di, "profile selection matches the argument and environment")
            ok(build.configure_profile(enabled) is di, "configured profile matches selection")
            ok(os.environ["DESERT_ISLAND"] == str(int(di)), "configuration exports the selected profile")
            if not di:
                ok(dict(os.environ) == dict(env, DESERT_ISLAND="0", FELUCCA_P5_FACTORY="0"), "standard defaults to INIT for P5")
            else:
                for name in ("FELUCCA_PROPHET", "FELUCCA_P5_FACTORY", "FELUCCA_GRAIN",
                             "FELUCCA_SLICER", "FELUCCA_FM6", "FELUCCA_QUAD", "P5_RAM", "CR_RAM_VA"):
                    ok(os.environ.get(name) == "0", f"profile disables {name}")
                ok(os.environ.get("FELUCCA_SAMPLE") == "1", "profile enables the sampler")
            # Capture the actual compiler command issued by build_app, before
            # invoking any toolchain binary or creating output artifacts.
            captured = []
            class Captured(Exception):
                pass
            def capture(*cmds):
                captured.extend(cmds)
                raise Captured
            with patch.object(build, "tc_all", capture):
                try:
                    build.build_app(b"")
                except Captured:
                    pass
            flags = captured[-1]
            ok(("-DCR_DESERT_ISLAND=1" in flags) == di, "actual compiler profile define matches selection")
            for define in ("FELUCCA_PROPHET=0", "FELUCCA_GRAIN=0", "FELUCCA_FM6=0",
                           "FELUCCA_QUAD=0", "FELUCCA_SAMPLE=1"):
                ok((f"-D{define}" in flags) == di, f"actual compiler {define} matches selection")
            host_flags = build.host_profile_flags().split()
            for define in ("CR_DESERT_ISLAND=1", "FELUCCA_FM6=0", "FELUCCA_QUAD=0", "FELUCCA_SAMPLE=1"):
                ok((f"-D{define}" in host_flags) == di, f"emulator compiler {define} matches selection")
            ok(("-DCR_RAM_VA=1" in flags) != di, "VA stays in flash for profile, baseline RAM placement unchanged")
    with patch.dict(os.environ, {"DESERT_ISLAND": "1", "FELUCCA_PROPHET": "1", "P5_RAM": "1"}, clear=True):
        build.configure_profile()
        ok(os.environ["FELUCCA_PROPHET"] == "1" and os.environ["P5_RAM"] == "1", "explicit overrides preserved")
    # Exercise the real parser and its ordering, stopping before any SDK reads.
    class Parsed(Exception):
        pass
    for args, expected in ((["--board", "fm1", "--desert-island", "--release", "1.2"], True),
                           (["--release", "1.2", "--board", "fm1"], None),
                           (["--release", "1.2", "--standard", "--board", "fm1"], False)):
        with patch.dict(os.environ, {}, clear=True), patch.object(sys, "argv", ["build.py", *args]):
            with patch.object(build, "configure_profile", side_effect=Parsed) as configure:
                try:
                    build.main()
                except Parsed:
                    pass
                ok(configure.call_args.args == (expected,), "real CLI parser routes profile with surrounding arguments")


def test_marks_and_guards():
    marks = ram_code.marks(build.RAM_SWITCHES)
    ok("p5_sounding" in marks["CR_RAM_NOTE"], "marker discovery includes P5 candidate")
    ok("mix_loop_u" in marks["CR_RAM_FX"], "marker discovery includes guarded UAC candidate")
    ok("c1_fx_job" in marks["CR_RAM_CORE"], "marker discovery includes guarded split-FX candidate")
    # Arbitrary guard and function names: no feature-specific name lists.
    with tempfile.TemporaryDirectory() as td:
        src = Path(td)
        (src / "guard.c").write_text("#if FEATURE_UNKNOWN\nCR_HOT_FX static void guarded(void) {}\n#endif\nCR_HOT_FX static void live(void) {}\n")
        names = ram_code.marks(["CR_RAM_FX"], src)["CR_RAM_FX"]
        ok(names == ["guarded", "live"], "all source candidates discovered independent of guards")
        for active in (False, True):
            sections = [(".text.live", 1, 6, bytes(4), 0, 0)]
            symbols = [("live", 0, 4, 2, 1)]
            if active:
                sections.append((".text.guarded", 1, 6, bytes(8), 0, 0))
                symbols.append(("guarded", 0, 8, 2, 2))
            obj = src / "guard.o"
            obj.write_bytes(_build_test_elf(sections, symbols, {}))
            sizes, _ = ram_code.place(obj, names)
            ok(set(sizes) == ({"live", "guarded"} if active else {"live"}), "compiled object determines arbitrary guard placement")

    # Actual marker sets implicated by the independent review. Simulate their
    # compiled-out sections, leaving all the other selected functions emitted.
    for switch, omitted in (("CR_RAM_FX", {"mix_loop_u", "mix_loop_fu", "mix_loop_su", "mix_loop_sfu"}),
                            ("CR_RAM_CORE", {"c1_fx_job"})):
        names = marks[switch]
        ok(omitted <= set(names), f"{switch}: reproduction exercises actual guarded markers")
        live = [name for name in names if name not in omitted]
        sections = [(".text." + name, 1, 6, bytes(4), 0, 0) for name in live]
        symbols = [(name, 0, 4, 2, i + 1) for i, name in enumerate(live)]
        with tempfile.TemporaryDirectory() as td:
            obj = Path(td) / "repro.o"
            obj.write_bytes(_build_test_elf(sections, symbols, {}))
            sizes, _ = ram_code.place(obj, names)
            ok(list(sizes) == live, f"{switch}: guarded-out functions skipped, emitted functions placed in order")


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

    # 3. A surviving function symbol in a shared section must fail.
    with tempfile.NamedTemporaryFile(suffix=".o", delete=False) as tf:
        shared = [(".text", *sections[0][1:]), *sections[1:]]
        tf.write(_build_test_elf(shared, symbols, relas))
        tf_path = tf.name

    try:
        threw = False
        try:
            ram_code.place(tf_path, ["callee", "caller"])
        except SystemExit as e:
            threw = True
            ok("marked CR_HOT_x" in str(e),
               "Hard diagnostic: inlined/missing CR_HOT_x function raises SystemExit with informative error")
        ok(threw, "present marked symbol without its own section fails")
    finally:
        Path(tf_path).unlink(missing_ok=True)


def test_artifacts(di):
    sym = (ROOT / "build/desert-island.sym").read_text()
    names = {line.split()[-1] for line in sym.splitlines() if line.split()}
    for name in ("va_render", "wheel_render", "xf_block"):
        ok(name in names, f"retained {name}")
    for name in ("fm6_render", "quad_render", "p5_render", "grain_render"):
        ok((name in names) != di, f"{name} matches explicitly requested profile")
    ok(("sample_render" in names) == di, "sampler matches explicitly requested profile")
    size = (ROOT / "build/desert-island.bin").stat().st_size - fm1pkg_make.STUB_LEN
    ok(0 < size <= fm1pkg_make.BODY_MAX, "app fits real flash slot")


def hardware():
    configs = ({}, {"CR_RAM_FX": "1", "FELUCCA_UAC": "0"},
               {"CR_RAM_CORE": "1", "CR_FX_DELAY_DS": "2", "CR_FX_REVERB_DS": "1"},
               {"DESERT_ISLAND": "1"}, {"DESERT_ISLAND": "0"})
    for config in configs:
        env = {k: v for k, v in os.environ.items() if not k.startswith(("CR_RAM_", "CR_FX_", "FELUCCA_", "DESERT_ISLAND", "P5_RAM"))}
        env.update(config)
        with patch.dict(os.environ, env, clear=True):
            di = build.desert_island_selected()
        # Both entry points must build the profile and meet build.py's region checks.
        commands = [["./build.sh"], [sys.executable, "tools/build.py"]] if "DESERT_ISLAND" in config else [["./build.sh"]]
        for command in commands:
            print("BUILD", config, command, flush=True)
            subprocess.run(command, cwd=ROOT, env=env, check=True)
            test_artifacts(di)


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--hardware", action="store_true")
    ap.add_argument("--artifacts", choices=("default", "desert-island"))
    args = ap.parse_args()
    test_profile()
    test_marks_and_guards()
    test_ram_code_place()
    if args.hardware:
        hardware()
    if args.artifacts:
        test_artifacts(args.artifacts == "desert-island")
    print(f"{checks - fails}/{checks} checks passed; {fails} failures")
    return bool(fails)


if __name__ == "__main__":
    sys.exit(main())
