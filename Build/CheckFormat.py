#!/usr/bin/env python3
"""clang-format over the whole tree (AGENTS.md §4). --fix rewrites the offenders."""
import argparse
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
PINNED = "18."
SKIPPED = {"CompiledShader", "x64", ".vs", ".git"}


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--clang-format", default="clang-format")
    parser.add_argument("--fix", action="store_true")
    options = parser.parse_args()

    version = subprocess.run([options.clang_format, "--version"], capture_output=True, text=True, check=True).stdout.strip()
    print(version)
    if f"version {PINNED}" not in version:
        print(f"note: CI formats with clang-format {PINNED}x; another version breaks some lines differently.")

    files = sorted(p for s in ("*.cpp", "*.h") for p in ROOT.rglob(s) if not SKIPPED & set(p.relative_to(ROOT).parts))
    if not files:
        print("No C++ files found.")
        return 1
    mode = ["-i"] if options.fix else ["--dry-run", "--Werror"]
    result = subprocess.run([options.clang_format, *mode, *map(str, files)], check=False)
    print(f"{len(files)} files {'formatted' if options.fix else 'checked'}.")
    return result.returncode


if __name__ == "__main__":
    sys.exit(main())
