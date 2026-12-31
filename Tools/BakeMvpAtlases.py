#!/usr/bin/env python3
"""Bake the authored plain-color MVP atlases in Art/MvpAtlases.json to the game's DDS format.

Needs Pillow and the development dependencies of BakeSprites.py. The source PNGs
keep conventional RGBA transparency; these are not material/normal textures.

    python Tools/BakeMvpAtlases.py
"""
import json
from pathlib import Path

import numpy as np
from PIL import Image

from BakeSprites import write_dds


def bake_atlas(root, textures, atlas):
    source = (root / atlas["source"]).resolve()
    name = Path(atlas["texture"])
    if not source.is_relative_to(root / "Art") or name.name != str(name) or name.suffix.lower() != ".dds":
        raise ValueError(f"Invalid atlas source or output: {source}, {name}")
    width, height = atlas["width"], atlas["height"]
    with Image.open(source) as image:
        if image.size != (width, height):
            raise ValueError(f"{source.name}: expected {width}x{height}, found {image.size}")
        pixels = np.array(image.convert("RGBA"), dtype=np.uint8)

    names = set()
    for entry in atlas["entries"]:
        label = entry["name"]
        x, y, w, h = (entry[key] for key in ("x", "y", "width", "height"))
        if label in names or min(x, y) < 0 or min(w, h) <= 0 or x + w > width or y + h > height:
            raise ValueError(f"{source.name}: duplicate name or invalid rectangle for {label}")
        names.add(label)
    write_dds(textures / name, pixels)
    print(f"{name}: {width}x{height}, one RGBA slice, {len(names)} named rectangles")


def main():
    root = Path(__file__).resolve().parent.parent
    textures = root / "OutpostCommander" / "Assets" / "Textures"
    manifest = json.loads((root / "Art" / "MvpAtlases.json").read_text(encoding="utf-8-sig"))
    outputs = set()
    for atlas in manifest["atlases"]:
        name = atlas["texture"]
        if name in outputs:
            raise ValueError(f"Duplicate atlas output {name}")
        outputs.add(name)
        bake_atlas(root, textures, atlas)


if __name__ == "__main__":
    main()
