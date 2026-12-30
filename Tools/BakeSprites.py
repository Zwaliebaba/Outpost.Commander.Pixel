#!/usr/bin/env python3
"""Bakes the two textures that no Blender model makes: Interface.dds (letters, arrows, grid) and Planet.dds.

Both hold plain colors. The layout of the interface is fixed and GameApp/GameTextures.h repeats it. Change one, change the
other. Needs numpy and scipy; neither of them ships with the game.

    python Tools/BakeSprites.py
"""
from pathlib import Path

import numpy as np
from scipy.ndimage import gaussian_filter

INTERFACE_WIDTH, INTERFACE_HEIGHT = 384, 24
FONT_X, FONT_Y = 0, 0
ARROW_X, ARROW_Y, ARROW_CELL = 0, 8, 12
GRID_X, GRID_Y = 96, 8
PLANET_SIZE = 440


def planet():
    size = PLANET_SIZE
    radius = size / 2 - 5
    yy, xx = np.mgrid[0:size, 0:size]
    u, v = (xx - size / 2) / radius, (yy - size / 2) / radius
    q = u * u + v * v
    height = np.sqrt(np.clip(1 - q, 0, 1))
    noise = gaussian_filter(np.random.default_rng(12).normal(size=(size, size)), (9, 15))
    cloud = gaussian_filter(np.random.default_rng(5).normal(size=(size, size)), (3, 10))
    light = np.clip(0.15 + 0.9 * (-0.75 * u - 0.45 * v + 0.45 * height), 0, 1)
    bayer = np.array([[0, 8, 2, 10], [12, 4, 14, 6], [3, 11, 1, 9], [15, 7, 13, 5]]) / 16.0
    level = np.clip(np.floor(light * 4 + bayer[yy % 4, xx % 4] * 0.9), 0, 4).astype(int)
    sea = np.array([(8, 10, 30), (14, 26, 66), (22, 48, 108), (34, 78, 150), (60, 112, 184)])
    land = np.array([(10, 14, 26), (24, 40, 46), (48, 72, 60), (86, 104, 70), (124, 128, 88)])
    white = np.array([(16, 18, 40), (54, 62, 100), (104, 116, 156), (156, 168, 200), (196, 206, 226)])
    color = np.where((noise / noise.std() > 0.55)[..., None], land[level], sea[level])
    color = np.where((cloud / cloud.std() > 1.0)[..., None], white[level], color) * 0.8
    image = np.zeros((size, size, 4))
    image[q < 1, :3] = color[q < 1]
    rim = (q >= 1) & (q < 1.022)
    image[rim, :3] = (48, 84, 160)
    image[(q < 1) | rim, 3] = 255
    return image


# Drawn for this game: capitals, digits and the few signs the test needs, 5 by 7 pixels.
GLYPHS = {
    "A": "01110 10001 10001 11111 10001 10001 10001", "B": "11110 10001 10001 11110 10001 10001 11110",
    "C": "01111 10000 10000 10000 10000 10000 01111", "D": "11110 10001 10001 10001 10001 10001 11110",
    "E": "11111 10000 10000 11110 10000 10000 11111", "F": "11111 10000 10000 11110 10000 10000 10000",
    "G": "01111 10000 10000 10011 10001 10001 01111", "H": "10001 10001 10001 11111 10001 10001 10001",
    "I": "11111 00100 00100 00100 00100 00100 11111", "J": "00111 00001 00001 00001 00001 10001 01110",
    "K": "10001 10010 10100 11000 10100 10010 10001", "L": "10000 10000 10000 10000 10000 10000 11111",
    "M": "10001 11011 10101 10101 10001 10001 10001", "N": "10001 11001 11001 10101 10011 10011 10001",
    "O": "01110 10001 10001 10001 10001 10001 01110", "P": "11110 10001 10001 11110 10000 10000 10000",
    "Q": "01110 10001 10001 10001 10101 10010 01101", "R": "11110 10001 10001 11110 10100 10010 10001",
    "S": "01111 10000 10000 01110 00001 00001 11110", "T": "11111 00100 00100 00100 00100 00100 00100",
    "U": "10001 10001 10001 10001 10001 10001 01110", "V": "10001 10001 10001 10001 01010 01010 00100",
    "W": "10001 10001 10001 10101 10101 11011 10001", "X": "10001 10001 01010 00100 01010 10001 10001",
    "Y": "10001 10001 01010 00100 00100 00100 00100", "Z": "11111 00001 00010 00100 01000 10000 11111",
    "0": "01110 10001 10001 10101 10001 10001 01110", "1": "00100 01100 00100 00100 00100 00100 01110",
    "2": "11110 00001 00001 01110 10000 10000 11111", "3": "11110 00001 00001 01110 00001 00001 11110",
    "4": "10010 10010 10010 11111 00010 00010 00010", "5": "11111 10000 11110 00001 00001 00001 11110",
    "6": "01110 10000 10000 11110 10001 10001 01110", "7": "11111 00001 00010 00010 00100 00100 00100",
    "8": "01110 10001 10001 01110 10001 10001 01110", "9": "01110 10001 10001 01111 00001 00001 01110",
    "?": "01110 10001 00001 00110 00100 00000 00100", "!": "00100 00100 00100 00100 00100 00000 00100",
    ".": "00000 00000 00000 00000 00000 00100 00100", ",": "00000 00000 00000 00000 00100 00100 01000",
    ":": "00000 00100 00100 00000 00100 00100 00000", "-": "00000 00000 00000 01110 00000 00000 00000",
    "/": "00001 00001 00010 00100 01000 10000 10000", "+": "00000 00100 00100 11111 00100 00100 00000",
}


def write_dds(path, pixels):
    """One uncompressed R8G8B8A8_UNORM texture with a DX10 header, the only kind the game reads (ADR-003)."""
    height, width = pixels.shape[:2]
    words = np.zeros(37, "<u4")
    words[0:6] = 0x20534444, 124, 0x100F, height, width, width * 4  # Magic, size, flags, height, width, pitch.
    words[7] = 1  # One mip level.
    words[19:22] = 32, 4, 0x30315844  # Pixel format: size, "look at the four letters", "DX10".
    words[27] = 0x1000  # It is a texture.
    words[32:36] = 28, 3, 0, 1  # DXGI_FORMAT_R8G8B8A8_UNORM, two dimensions, no flags, one texture.
    path.write_bytes(words.tobytes() + pixels.tobytes())


def main():
    sheet = np.zeros((INTERFACE_HEIGHT, INTERFACE_WIDTH, 4))

    # One grid cell: only its two upper edges, so that neighbouring cells never draw a line twice.
    for i in range(32):
        sheet[GRID_Y + i // 2, GRID_X + 32 + i] = (255, 255, 255, 255)
        sheet[GRID_Y + i // 2, GRID_X + 31 - i] = (255, 255, 255, 255)

    # Arrows in eight directions, clockwise from the right of the screen.
    yy, xx = np.mgrid[0:ARROW_CELL, 0:ARROW_CELL] - (ARROW_CELL - 1) / 2
    for i in range(8):
        t = np.radians(i * 45)
        along, across = xx * np.cos(t) + yy * np.sin(t), -xx * np.sin(t) + yy * np.cos(t)
        shape = (along > -3.6) & (abs(across) < (4.6 - along) * 0.62)
        sheet[ARROW_Y : ARROW_Y + ARROW_CELL, ARROW_X + i * ARROW_CELL : ARROW_X + (i + 1) * ARROW_CELL][shape] = 255

    # ASCII 32 to 95, six by eight pixels each. The cell of the space is solid white: bars use it.
    for character, rows in GLYPHS.items():
        left = FONT_X + (ord(character) - 32) * 6
        for row, bits in enumerate(rows.split()):
            for column, bit in enumerate(bits):
                if bit == "1":
                    sheet[FONT_Y + row, left + column] = 255
    sheet[FONT_Y : FONT_Y + 8, FONT_X : FONT_X + 6] = 255

    textures = Path(__file__).resolve().parent.parent / "OutpostCommander" / "Assets" / "Textures"
    write_dds(textures / "Interface.dds", sheet.clip(0, 255).astype(np.uint8))
    write_dds(textures / "Planet.dds", planet().clip(0, 255).astype(np.uint8))


if __name__ == "__main__":
    main()
