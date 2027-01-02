#!/usr/bin/env python3
"""Bakes the two textures that no Blender model makes: Interface.dds (letters, arrows, grid) and Planet.dds.

Both hold plain colors. The layout of the interface is fixed and GameApp/GameTextures.h repeats it. Change one, change the
other. Needs numpy and scipy; neither of them ships with the game.

    python Tools/BakeSprites.py

For the authored MVP UI, portrait and effect atlases, run Tools/BakeMvpAtlases.py.
"""
from pathlib import Path

import numpy as np
from scipy.ndimage import gaussian_filter

INTERFACE_WIDTH, INTERFACE_HEIGHT = 576, 56
GLYPH_WIDTH, GLYPH_HEIGHT = 6, 8
LARGE_Y, SMALL_Y = 0, 8
ACCENT_HEIGHT, ACCENT_RISE = 12, 3  # A cell of a letter with an accent, and how many of its rows are above a capital.
LARGE_ACCENT_Y, SMALL_ACCENT_Y = 32, 44
ARROW_X, ARROW_Y, ARROW_CELL = 0, 16, 12
GRID_X, GRID_Y = 96, 16
ABILITY_X, ABILITY_Y, ABILITY_CELL = 160, 16, 16
PLANET_SIZE = 440


def planet():
    """Flat tones, and between two of them a border of a few pixels of dither. A raster all over it would compete with the ships."""
    size = PLANET_SIZE
    radius = size / 2 - 6
    yy, xx = np.mgrid[0:size, 0:size]
    u, v = (xx - size / 2 + 0.5) / radius, (yy - size / 2 + 0.5) / radius
    q = u * u + v * v
    height = np.sqrt(np.clip(1 - q, 0, 1))
    smooth = lambda seed, cell: gaussian_filter(np.random.default_rng(seed).normal(size=(size, size)), cell)
    light = -0.78 * u - 0.42 * v + 0.30 * height
    tone = np.clip((light + 0.12) * 3.9, 0, 3.99)
    near = tone - np.floor(tone)
    level = np.where((near > 0.93) & ((xx + yy) % 2 == 0), tone + 0.08, tone).astype(int).clip(0, 3)
    land = smooth(12, (11, 20)) + 0.24 * smooth(13, (4, 6))
    cloud = smooth(14, (2.5, 17))
    # Not blue and green: Earth is four months away, and nobody may take this planet for it.
    sea = np.array([(12, 10, 20), (38, 22, 38), (70, 38, 52), (104, 60, 66)])
    dry = np.array([(14, 11, 18), (50, 30, 34), (92, 58, 48), (136, 94, 66)])
    high = np.array([(18, 15, 26), (62, 48, 62), (112, 90, 98), (164, 138, 132)])
    color = np.where((land / land.std() > 0.35)[..., None], dry[level], sea[level])
    color = np.where((cloud / cloud.std() > 1.25)[..., None], high[level], color) * 0.8  # Ships have to stand out before it.
    image = np.zeros((size, size, 4))
    image[q < 1, :3] = color[q < 1]
    image[q < 1, 3] = 255
    for outer, tint in ((1.0, (146, 92, 92)), (1.009, (62, 40, 54))):  # A thin air, only where the light falls.
        air = (q >= outer) & (q < outer + 2.4 / radius) & (light > -0.05)
        image[air] = (*tint, 255)
    return image


# Two alphabets, drawn for this game (ADR-010). Rows run from the top. A letter is as wide as its widest row, and GameApp measures
# that in the texture, so a letter can change here without a change there.
# For what is read at a glance and for story: capitals of 7 rows, at most 5 pixels wide, with one row below the line.
LARGE = {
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
    ":": "00000 00000 00100 00000 00000 00000 00100", "-": "00000 00000 00000 01110 00000 00000 00000",
    "/": "00001 00001 00010 00100 01000 10000 10000", "+": "00000 00100 00100 11111 00100 00100 00000",
    "%": "11001 11001 00010 00100 01000 10011 10011",
    "a": "000 000 01110 00001 01111 10001 01111", "b": "10000 10000 11110 10001 10001 10001 11110",
    "c": "0000 0000 0111 1000 1000 1000 0111", "d": "00001 00001 01111 10001 10001 10001 01111",
    "e": "00000 00000 01110 10001 11111 10000 01110", "f": "0011 0100 1111 0100 0100 0100 0100",
    "g": "00000 00000 01111 10001 10001 01111 00001 01110", "h": "10000 10000 11110 10001 10001 10001 10001",
    "i": "1 0 1 1 1 1 1", "j": "001 000 001 001 001 001 101 010", "k": "1000 1000 1001 1010 1100 1010 1001",
    "l": "10 10 10 10 10 10 01", "m": "00000 00000 11110 10101 10101 10101 10101",
    "n": "00000 00000 11110 10001 10001 10001 10001", "o": "00000 00000 01110 10001 10001 10001 01110",
    "p": "00000 00000 11110 10001 10001 11110 10000 10000", "q": "00000 00000 01111 10001 10001 01111 00001 00001",
    "r": "0000 0000 1011 1100 1000 1000 1000", "s": "0000 0000 0111 1000 0110 0001 1110",
    "t": "0100 0100 1111 0100 0100 0100 0011", "u": "00000 00000 10001 10001 10001 10001 01111",
    "v": "00000 00000 10001 10001 10001 01010 00100", "w": "00000 00000 10001 10101 10101 10101 01010",
    "x": "00000 00000 10001 01010 00100 01010 10001", "y": "00000 00000 10001 10001 10001 01111 00001 01110",
    "z": "00000 00000 11111 00010 00100 01000 11111", "'": "1 1 0 0 0 0 0", '"': "101 101 000 000 000 000 000",
    "(": "01 10 10 10 10 10 01", ")": "10 01 01 01 01 01 10", "_": "00000 00000 00000 00000 00000 00000 11111",
    "~": "00000 00000 00000 01001 10110 00000 00000",  # A letter of a word that Suri cannot make out.
}

# For lists, values and descriptions: capitals of 5 rows, with up to two rows below the line.
SMALL = {
    "A": "010 101 111 101 101", "B": "110 101 110 101 110", "C": "011 100 100 100 011", "D": "110 101 101 101 110",
    "E": "111 100 110 100 111", "F": "111 100 110 100 100", "G": "0111 1000 1011 1001 0111", "H": "101 101 111 101 101",
    "I": "1 1 1 1 1", "J": "001 001 001 101 010", "K": "101 101 110 101 101", "L": "100 100 100 100 111",
    "M": "10001 11011 10101 10001 10001", "N": "1001 1101 1011 1001 1001", "O": "0110 1001 1001 1001 0110",
    "P": "110 101 110 100 100", "Q": "0110 1001 1001 1010 0101", "R": "110 101 110 101 101", "S": "011 100 010 001 110",
    "T": "111 010 010 010 010", "U": "101 101 101 101 111", "V": "101 101 101 101 010", "W": "10001 10001 10101 11011 10001",
    "X": "101 101 010 101 101", "Y": "101 101 010 010 010", "Z": "111 001 010 100 111", "a": "000 011 101 101 011",
    "b": "100 110 101 101 110", "c": "00 01 10 10 01", "d": "001 011 101 101 011", "e": "000 010 101 110 011",
    "f": "01 10 11 10 10", "g": "000 011 101 011 001 110", "h": "100 110 101 101 101", "i": "1 0 1 1 1",
    "j": "01 00 01 01 01 10", "k": "100 101 110 110 101", "l": "1 1 1 1 1", "m": "00000 11110 10101 10101 10101",
    "n": "000 110 101 101 101", "o": "000 010 101 101 010", "p": "000 110 101 101 110 100", "q": "000 011 101 101 011 001",
    "r": "00 11 10 10 10", "s": "000 011 110 011 110", "t": "10 11 10 10 01", "u": "000 101 101 101 011",
    "v": "000 101 101 101 010", "w": "00000 10101 10101 10101 01010", "x": "000 101 010 010 101",
    "y": "000 101 101 011 001 110", "z": "000 111 011 110 111", "0": "111 101 101 101 111", "1": "01 11 01 01 01",
    "2": "110 001 010 100 111", "3": "110 001 010 001 110", "4": "101 101 111 001 001", "5": "111 100 110 001 110",
    "6": "011 100 111 101 111", "7": "111 001 010 010 010", "8": "111 101 111 101 111", "9": "111 101 111 001 110",
    ".": "0 0 0 0 1", ",": "0 0 0 0 1 1", ":": "0 1 0 1 0", "?": "110 001 010 000 010", "!": "1 1 1 0 1", "'": "1 1 0 0 0",
    "-": "00 00 11 00 00", "+": "000 010 111 010 000", "%": "11001 11010 00100 01011 10011", "/": "001 001 010 100 100", "(": "01 10 10 10 01",
    ")": "10 01 01 01 10", '"': "101 101 000 000 000", "_": "000 000 000 000 111",
}


# The letters of Western Europe, U+00A0 to U+00FF: a letter, and the mark above or below it. One row between them stays empty, except below the ring.
MARKS = {"`": "10 01", "'": "01 10", "^": "010 101", "~": "0101 1010", ":": "101", "o": "010 101 010", ",": "01 10"}
ACCENTED = {
    "`": ("AEIOUaeiou", "ÀÈÌÒÙàèìòù"), "'": ("AEIOUYaeiouy", "ÁÉÍÓÚÝáéíóúý"), "^": ("AEIOUaeiou", "ÂÊÎÔÛâêîôû"),
    "~": ("ANOano", "ÃÑÕãñõ"), ":": ("AEIOUaeiouy", "ÄËÏÖÜäëïöüÿ"), "o": ("Aa", "Åå"), ",": ("Cc", "Çç"),
}
LARGE_MORE = {
    "Æ": "01111 10100 10100 11111 10100 10100 10111", "æ": "00000 00000 11010 00101 01111 10100 01111",
    "Ø": "01110 10001 10011 10101 11001 10001 01110", "ø": "00000 00000 01110 10011 10101 11001 01110",
    "ß": "01100 10010 10010 10110 10001 10001 10110", "Ð": "01110 01001 01001 11101 01001 01001 01110",
    "ð": "01010 00100 01010 00001 01111 10001 01110", "Þ": "10000 11110 10001 10001 11110 10000 10000",
    "þ": "10000 10000 11110 10001 10001 11110 10000 10000", "¡": "1 0 1 1 1 1 1",
    "¿": "00100 00000 00100 01100 10000 10001 01110", "«": "00000 00000 00101 01010 10100 01010 00101",
    "»": "00000 00000 10100 01010 00101 01010 10100", "°": "010 101 010 000 000 000 000",
}
SMALL_MORE = {
    "Æ": "01111 10100 11110 10100 10111", "æ": "00000 11010 01111 10100 01111", "Ø": "01110 10011 10101 11001 01110",
    "ø": "00000 01110 10101 10101 01110", "ß": "010 101 110 101 110", "Ð": "0110 0101 1101 0101 0110",
    "ð": "110 011 101 101 010", "Þ": "100 110 101 110 100", "þ": "100 110 101 101 110 100", "¡": "1 0 1 1 1",
    "¿": "010 000 010 100 011", "«": "00000 01010 10100 01010 00000", "»": "00000 10100 01010 10100 00000",
    "°": "010 101 010 000 000",
}


def dots(rows):
    shape = np.array([[bit == "1" for bit in row.ljust(GLYPH_WIDTH, "0")] for row in rows.split()])
    columns = np.flatnonzero(shape.any(axis=0))
    return shape[:, columns[0] : columns[-1] + 1]


def with_mark(letter, mark, height):
    """The letter in a cell of its own, with the mark in the middle above it. A cedilla hangs below."""
    shape, sign = dots(letter), dots(MARKS[mark])
    first = ACCENT_RISE + np.argmax(shape.any(axis=1))  # The highest row of the letter.
    top = ACCENT_RISE + height if mark == "," else max(first - 1 - len(sign), 0)
    width = max(shape.shape[1], sign.shape[1])
    cell = np.zeros((ACCENT_HEIGHT, width), bool)
    left = (width - shape.shape[1]) // 2
    cell[ACCENT_RISE : ACCENT_RISE + len(shape), left : left + shape.shape[1]] = shape
    left = (width - sign.shape[1]) // 2
    cell[top : top + len(sign), left : left + sign.shape[1]] |= sign
    return cell


def accented_letters(glyphs, more, height):
    """Every letter of the second row as a cell of dots, by its character."""
    cells = {}
    dotless = {"i": "0 0 1 1 1 1 1" if height == 7 else "0 1 1 1 1"}
    for mark, (letters, results) in ACCENTED.items():
        for letter, result in zip(letters, results, strict=True):
            cells[result] = with_mark(dotless.get(letter, glyphs[letter]), mark, height)
    for character, rows in more.items():
        shape = dots(rows)
        cells[character] = np.zeros((ACCENT_HEIGHT, shape.shape[1]), bool)
        cells[character][ACCENT_RISE : ACCENT_RISE + len(shape)] = shape
    return cells


# What the action bar of a locked fight shows: cannon, lance, burner, vent and jam. "#" is full, "+" is half as bright.
ABILITIES = (
    '''
    ................
    ................
    ..........++##..
    .........++###..
    ........++###...
    .......++###....
    ................
    ................
    .....++##.......
    ....++###.......
    ...++###........
    ..++###.........
    ................
    ................
    ................
    ................''',
    '''
    ..............##
    .............###
    ............###.
    ...........###..
    ..........###...
    .........###....
    ........###.....
    .+..+..###......
    ..+.+.###.......
    ...+++##........
    .+++###+++......
    ...+##+.........
    ..+.+.+.........
    .+..+..+........
    ....+...........
    ................''',
    '''
    ................
    .......#........
    .......##.......
    ......###.......
    ......####......
    .....#####..#...
    ..#..######.#...
    ..##.#########..
    ..############..
    ..#####++#####..
    ..####++++####..
    ..###++..++###..
    ...##++..++##...
    ....##+..+##....
    .....##++##.....
    ................''',
    '''
    ................
    .......##.......
    ......####......
    .....##..##.....
    .......##.......
    .......##.......
    ..#...++++...#..
    .##..+....+..##.
    ##.##+....+##.##
    .##..+....+..##.
    ..#...++++...#..
    .......##.......
    .......##.......
    .....##..##.....
    ......####......
    .......##.......''',
    '''
    ................
    .....######.....
    ...##......##...
    ..#..........##.
    ..#.........###.
    .#.........##.#.
    .#..++....##..#.
    .#.+..+..##...#.
    .#....+.##+..+#.
    .#.....##..++.#.
    .#....##......#.
    ..#..##......#..
    ..###........#..
    ...###.....##...
    .....######.....
    ................''',
)


def write_dds(path, pixels):
    """One uncompressed R8G8B8A8_UNORM texture with a DX10 header, the only kind the game reads (ADR-008)."""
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

    # ASCII 32 to 126, every letter at the left of its cell. The cell of the space is solid white: bars use it.
    for top, glyphs in ((LARGE_Y, LARGE), (SMALL_Y, SMALL)):
        for character, rows in glyphs.items():
            shape = dots(rows)
            left = (ord(character) - 32) * GLYPH_WIDTH
            sheet[top : top + shape.shape[0], left : left + shape.shape[1]][shape] = 255
    sheet[LARGE_Y : LARGE_Y + GLYPH_HEIGHT, 0:GLYPH_WIDTH] = 255

    # U+00A0 to U+00FF, in higher cells. One that is not drawn stays empty.
    for top, cells in (
        (LARGE_ACCENT_Y, accented_letters(LARGE, LARGE_MORE, 7)),
        (SMALL_ACCENT_Y, accented_letters(SMALL, SMALL_MORE, 5)),
    ):
        for character, cell in cells.items():
            left = (ord(character) - 0xA0) * GLYPH_WIDTH
            sheet[top : top + ACCENT_HEIGHT, left : left + cell.shape[1]][cell] = 255

    for i, picture in enumerate(ABILITIES):
        for y, row in enumerate(picture.split()):
            for x, dot in enumerate(row):
                level = {".": 0, "+": 140, "#": 255}[dot]
                sheet[ABILITY_Y + y, ABILITY_X + i * ABILITY_CELL + x] = (level, level, level, 255 if level else 0)

    textures = Path(__file__).resolve().parent.parent / "OutpostCommander" / "Assets" / "Textures"
    write_dds(textures / "Interface.dds", sheet.clip(0, 255).astype(np.uint8))
    write_dds(textures / "Planet.dds", planet().clip(0, 255).astype(np.uint8))


if __name__ == "__main__":
    main()
