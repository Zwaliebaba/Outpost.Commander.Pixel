"""Runs one of the picture studies of the design, and leaves what it draws in a folder of its own.

    python Tools/Studies/Draw.py <study> [folder]

<study> is the name of a script in this folder without ".py", for example study4. The folder is out/studies when none is given.
Needs numpy, Pillow and scipy. The studies build on each other by reading each other's source, so they are kept as they were written and
they all run in one folder, next to the few pictures of the repository that they need. README.md says what each of them draws.
"""

import shutil
import subprocess
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent.parent
INPUTS = (
    "Art/Preview/Finds.png",
    "Art/Preview/Wren.png",
    "Design/Images/fight-lurker-test.png",
)
# The one atlas that study-fight draws with has left the repository. This is the last commit that it was in.
OLD_ATLAS = "ff2ace7:OutpostCommander/Assets/Textures/Sprites.dds"


def main():
    studies = sorted(path.stem for path in HERE.glob("*.py") if path != Path(__file__).resolve())
    if len(sys.argv) not in (2, 3) or sys.argv[1] not in studies:
        sys.exit("usage: python Tools/Studies/Draw.py <study> [folder], with one of: " + ", ".join(studies))
    folder = Path(sys.argv[2] if len(sys.argv) == 3 else ROOT / "out" / "studies").resolve()
    if folder == HERE:
        sys.exit("choose another folder: this one holds the scripts")
    folder.mkdir(parents=True, exist_ok=True)
    for name in studies:
        shutil.copy(HERE / f"{name}.py", folder)
    shutil.copy(HERE / "font5x7.txt", folder)
    for name in INPUTS:
        shutil.copy(ROOT / name, folder)
    if sys.argv[1] == "study-fight":
        (folder / "Sprites.dds").write_bytes(subprocess.run(["git", "show", OLD_ATLAS], cwd=ROOT, check=True, capture_output=True).stdout)
    print("drawing in", folder)
    sys.exit(subprocess.run([sys.executable, f"{sys.argv[1]}.py"], cwd=folder).returncode)


if __name__ == "__main__":
    main()
