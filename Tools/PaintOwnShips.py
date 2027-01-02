#!/usr/bin/env python3
"""Paints what the Raiders and the rocks look like in other colors: the courier, the Ram that we repair, and the ice.

The shape, the light and the frames are those of the pictures that Tools/RenderSprites.py makes. Only the materials change, so run this
again whenever one of those changes. Courier and CourierWreck: Design/26-The-Courier.md. The rest: Design/27-A-Ship-From-Scrap.md.

    python Tools/PaintOwnShips.py
"""
from pathlib import Path

import numpy as np

HEADER_BYTES = 148
SLICE_COUNT_WORD = 35  # Of the header.
# From a material of theirs to one of ours, by their rows in Palette.dds.
OURS = {7: 2, 8: 3, 14: 13}  # Iron to Hull, Red to Green, and the lamps are green.
PICTURES = (
    # Source, target, materials, and its slices when not all.
    ("Scout", "Courier", OURS, None),
    ("ScoutWreck", "CourierWreck", OURS, None),
    ("Ram", "OwnRam", OURS | {6: 2}, None),  # Its plates are Rock, and ours are Hull.
    ("Ram", "DisguisedRam", {14: 13}, None),  # Theirs in every way, but for the lamps. So its commander knows it from the others.
    ("Rock", "Ice", {6: 15}, (64, 96)),  # One full turn of the third large rock.
)


def main():
    textures = Path(__file__).resolve().parent.parent / "OutpostCommander" / "Assets" / "Textures"
    for source, target, materials, slices in PICTURES:
        data = (textures / f"{source}.dds").read_bytes()
        words = np.frombuffer(data[:HEADER_BYTES], "<u4").copy()
        pixels = np.frombuffer(data[HEADER_BYTES:], np.uint8).reshape(words[SLICE_COUNT_WORD], -1, 4).copy()
        if slices is not None:
            pixels = pixels[slices[0] : slices[1]]
            words[SLICE_COUNT_WORD] = len(pixels)
        old = pixels[..., 0].copy()  # The first channel of a surface names its material.
        for before, after in materials.items():
            pixels[old == before, 0] = after
        (textures / f"{target}.dds").write_bytes(words.tobytes() + pixels.tobytes())


if __name__ == "__main__":
    main()
