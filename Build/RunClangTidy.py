#!/usr/bin/env python3
"""clang-tidy over every translation unit the projects name (AGENTS.md §1).

Needs a Developer PowerShell, because INCLUDE is what makes the Windows SDK visible, and a build before it, because the
shader headers are build output.
"""
import os
import subprocess
import sys
import xml.etree.ElementTree as ET
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
NAMESPACE = {"m": "http://schemas.microsoft.com/developer/msbuild/2003"}
SWITCHES = ["--driver-mode=cl", "/std:c++latest", "/permissive-", "/EHsc", "/W4", "/arch:AVX2", "/DUNICODE", "/D_UNICODE", "/D_DEBUG"]


def main() -> int:
    if "INCLUDE" not in os.environ:
        print("INCLUDE is not set. Run this from a Developer PowerShell.")
        return 1
    projects = sorted([*ROOT.glob("*/*.vcxproj"), *ROOT.glob("Tests/*/*.vcxproj")])
    includes = [f"/I{p.parent}" for p in projects]
    unit_test = Path(os.environ.get("VCINSTALLDIR", "")) / "Auxiliary" / "VS" / "UnitTest" / "include"
    includes.append(f"/I{unit_test}")
    # The headers of the NuGet packages (AGENTS.md R14) are not ours to correct.
    includes += [f"/imsvc{path}" for path in sorted((ROOT / "packages").glob("*/build/native/include"))]
    units = [p.parent / node.attrib["Include"] for p in projects for node in ET.parse(p).iterfind(".//m:ClCompile[@Include]", NAMESPACE)]
    if not units:
        print("No translation units found.")
        return 1

    def run(unit: Path) -> tuple[Path, subprocess.CompletedProcess]:
        command = ["clang-tidy", "--quiet", str(unit), "--", *SWITCHES, *includes]
        return unit, subprocess.run(command, cwd=ROOT, capture_output=True, text=True, check=False)

    failures = 0
    with ThreadPoolExecutor(os.cpu_count()) as pool:
        for unit, result in pool.map(run, units):
            if result.returncode != 0:
                failures += 1
                print(f"--- {unit.relative_to(ROOT)}\n{result.stdout}{result.stderr}")
    print(f"{len(units)} translation units, {failures} with findings.")
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main())
