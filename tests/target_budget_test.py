#!/usr/bin/env python3
"""Exercise profile selection and inlined/out-of-line decoder accounting on the host."""
import subprocess
import sys
import tempfile
from pathlib import Path

import target_budget as tb


def main():
    with tempfile.TemporaryDirectory() as tmp:
        listing = Path(tmp) / "test.dis"
        budget = Path(tmp) / "budget"
        budget.write_text("sample_render 2\n")

        def run(markers, names, *args):
            decoder = "  12: 00 nop\n  14: 00 nop\n"
            listing.write_text(markers + "".join(f"{name}:\n  10: 00 nop\n" +
                                                 (decoder if name == "sample_next" else "") for name in names))
            return subprocess.run([sys.executable, tb.__file__, str(listing), str(budget), *args],
                                  capture_output=True, text=True)

        inline = [name for name in tb.FUNCS if name != "sample_next"]
        marker = "# build profile: desert-island\n"
        assert run(marker, inline).returncode == 0
        assert run("", inline, "--profile", "desert-island").returncode == 0
        assert run("", inline).returncode != 0
        assert run(marker, inline, "--profile", "standard").returncode != 0
        missing_sampler = run(marker, [name for name in inline if name != "sample_render"])
        assert "FAIL sample_render" in missing_sampler.stdout and missing_sampler.returncode == 1
        standard = run("# build profile: standard\n", [name for name in inline if name != "fm6_render"])
        assert "FAIL fm6_render" in standard.stdout and standard.returncode == 1
        outlined = run(marker, inline + ["sample_next"])
        assert outlined.returncode == 1 and "OVER BUDGET" in next(
            line for line in outlined.stdout.splitlines() if "sample_render" in line)


if __name__ == "__main__":
    main()
