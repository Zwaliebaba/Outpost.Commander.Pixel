#!/usr/bin/env python3
"""Paints the scout of the Raiders in the colors of Farshield: Courier.dds and CourierWreck.dds.

Both are ours (Design/26-The-Courier.md). The shape, the light and the frames are those of Scout.dds and ScoutWreck.dds, which
Tools/RenderSprites.py makes. Only the materials change, so run this again whenever one of those two changes.

    python Tools/PaintCourier.py
"""
from pathlib import Path

import numpy as np

HEADER_BYTES = 148
# From a material of the Raiders to one of ours, by their rows in Palette.dds.
NEW_MATERIALS = {7: 2, 8: 3, 14: 13}


def main():
    textures = Path(__file__).resolve().parent.parent / "OutpostCommander" / "Assets" / "Textures"
    for source, target in (("Scout", "Courier"), ("ScoutWreck", "CourierWreck")):
        data = (textures / f"{source}.dds").read_bytes()
        pixels = np.frombuffer(data[HEADER_BYTES:], np.uint8).reshape(-1, 4).copy()
        old = pixels[:, 0].copy()  # The first channel of a surface names its material.
        for before, after in NEW_MATERIALS.items():
            pixels[old == before, 0] = after
        (textures / f"{target}.dds").write_bytes(data[:HEADER_BYTES] + pixels.tobytes())


if __name__ == "__main__":
    main()
