#!/usr/bin/env python3
"""Bakes OutpostCommander/Assets/Textures/Sprites.dds, the first test's sprite sheet.

Every ship and rock is a small voxel model, rendered at 2:1 isometric with the light from the left
(Design/06-Art-Direction.md). Needs numpy and scipy; neither of them ships with the game.

The layout is fixed and GameApp/SpriteSheet.h repeats it. Change one, change the other.

    python Tools/BakeSprites.py
"""
from pathlib import Path

import numpy as np
from scipy.ndimage import gaussian_filter, uniform_filter

SHEET_WIDTH, SHEET_HEIGHT = 1536, 1120
WREN_WIDTH, WREN_HEIGHT, FACINGS = 96, 80, 16
RAM_Y, LURKER_Y = 800, 960  # Two rows each: engines off and on.
ROCK_CELL, ROCK_TOP = 96, 240
ROCK_SIZES = (32, 21, 12)
ROCK_VARIANTS = 3
GRID_X, GRID_Y = 960, 240
MINE_X, MINE_Y, MINE_WIDTH, MINE_HEIGHT = 1024, 240, 32, 40
ARROW_X, ARROW_Y, ARROW_CELL = 960, 288, 12
FONT_X, FONT_Y = 0, 336
PLANET_X, PLANET_Y, PLANET_SIZE = 0, 352, 440

LIGHT = np.array([1, -0.45, -0.75])
OUTLINE = (8, 7, 20)
HULL, GREEN, DARK, GLASS, ENGINE, ROCK, LAMP, IRON, RED = range(1, 10)
RAMPS = {
    HULL: [(34, 32, 58), (70, 70, 104), (120, 122, 154), (174, 178, 202), (228, 232, 242)],
    GREEN: [(10, 40, 44), (18, 78, 66), (34, 124, 84), (78, 178, 104), (160, 224, 140)],
    DARK: [(20, 18, 36), (36, 34, 54), (56, 56, 80), (82, 82, 110), (116, 118, 146)],
    GLASS: [(14, 20, 60), (26, 44, 110), (44, 84, 170), (96, 160, 226), (214, 240, 255)],
    ENGINE: [(70, 150, 255)] * 2 + [(130, 205, 255)] * 2 + [(235, 250, 255)],
    ROCK: [(30, 26, 38), (66, 58, 72), (108, 96, 104), (150, 136, 136), (200, 186, 178)],
    LAMP: [(255, 206, 84)] * 5,
    IRON: [(26, 22, 36), (48, 44, 62), (78, 74, 94), (112, 108, 128), (152, 148, 164)],
    RED: [(60, 12, 26), (108, 22, 36), (166, 38, 44), (222, 70, 60), (255, 136, 108)],
}
EMISSIVE = (ENGINE, LAMP)
FLAME = [(235, 250, 255), (120, 200, 255), (50, 130, 240), (30, 60, 160)]


def wren(x, y_signed, z):
    """The Wren: nose at +X, symmetric, origin in the middle of the hull."""
    y = abs(y_signed)
    a = np.zeros(x.shape, np.uint8)
    trailing, leading, wing = -17 + 0.18 * y, 9 - 0.75 * y, -1.2 - 0.06 * y
    a[(x > trailing) & (x < leading) & (y < 23) & (abs(z - wing) < 1.5)] = HULL
    a[(x > trailing) & (x < leading) & (y > 14.5) & (y < 18.5) & (abs(z - wing) < 1.7)] = GREEN
    a[(x > trailing - 3) & (x < trailing + 11) & (abs(y - 22.5) < 1.6) & (abs(z - wing - 0.5) < 2.4)] = DARK
    r = 1 - np.clip((x - 2) / 22, 0, 1) ** 1.8 * 0.86
    body = (y / (6.3 * r + 0.01)) ** 2 + ((z - 0.6) / (4.8 * r + 0.01)) ** 2 < 1
    a[body & (x > -17) & (x < 24.5)] = HULL
    a[body & (x > 17.5) & (x < 20.5)] = GREEN
    canopy = ((x - 5) / 7.5) ** 2 + (y / 3.3) ** 2 + ((z - 3.6) / 3.6) ** 2 < 1
    a[canopy] = GLASS
    a[canopy & (x < -0.2)] = DARK
    nacelle = np.hypot(y - 8, z - 0.6)
    a[(nacelle < 3.9) & (x > -20) & (x < -2)] = HULL
    a[(nacelle < 4.1) & (x > -15) & (x < -12)] = DARK
    a[(nacelle < 2.9) & (x < -18.2) & (x > -21)] = ENGINE
    a[(y < 1.1) & (x > -17) & (x < -6) & (z > 3) & (z < 11 + 0.27 * (-6 - x)) & (z < 3 + (-4 - x) * 1.1)] = GREEN
    return a


def ram(x, y_signed, z):
    """The Ram: a broad armored wedge in front of two heavy engines."""
    y = abs(y_signed)
    a = np.zeros(x.shape, np.uint8)
    a[(x > -18) & (x < 8) & (y < 9) & (abs(z) < 5.5 - 0.2 * y)] = IRON
    a[(x > -20) & (x < -2) & (np.hypot(y - 11, z) < 4.6)] = IRON
    a[(x > -22) & (x < -18) & (np.hypot(y - 11, z) < 3.2)] = ENGINE
    front = 21 - 0.034 * y**2
    a[(x < front) & (x > front - 6) & (y < 19) & (abs(z) < 6.6 - 0.1 * y)] = IRON
    a[(x < front) & (x > front - 3) & (y < 19) & (abs(z) < 2.2)] = RED
    a[(y < 2.2) & (x > -14) & (x < 4) & (z > 4) & (z < 7)] = RED
    a[(abs(y - 11) < 1.5) & (x > -15) & (x < -6) & (z > 3.5) & (z < 6)] = RED
    return a


def lurker(x, y_signed, z):
    """The Lurker: a thin body between two long blades that point forward."""
    y = abs(y_signed)
    a = np.zeros(x.shape, np.uint8)
    a[((x + 3) / 13) ** 2 + (y / 5.2) ** 2 + (z / 4.2) ** 2 < 1] = IRON
    a[(abs(y - 9 + 0.012 * (x + 4) ** 2) < 2.4) & (x > -14) & (x < 21) & (abs(z + 0.5) < 1.8)] = IRON
    a[(abs(y - 9 + 0.012 * (x + 4) ** 2) < 1.2) & (x > 6) & (x < 21) & (abs(z - 1) < 1.3)] = RED
    a[(y < 9) & (x > -11) & (x < -4) & (abs(z) < 1.4)] = IRON
    a[((x - 3) / 4) ** 2 + (y / 2.4) ** 2 + ((z - 3) / 2.4) ** 2 < 1] = RED
    a[(x < -14) & (x > -17.5) & (np.hypot(y, z) < 2.6)] = ENGINE
    return a


def rock(size, seed):
    rng = np.random.default_rng(seed)
    n = int(size * 2.6)
    axis = [np.linspace(-1.3, 1.3, n)] * 3
    x, y, z = np.meshgrid(*axis, indexing="ij")
    coarse = gaussian_filter(rng.normal(size=(n,) * 3), n * 0.13)
    fine = gaussian_filter(rng.normal(size=(n,) * 3), n * 0.045)
    limit = 0.75 + 0.2 * coarse / coarse.std() + 0.07 * fine / fine.std()
    return np.where(x**2 + (y * 1.15) ** 2 + (z * 1.3) ** 2 < limit, ROCK, 0).astype(np.uint8)


def mine():
    """A small ball with spikes and a lamp on top."""
    x, y, z = np.meshgrid(*[np.arange(-14, 14) + 0.5] * 3, indexing="ij")
    r = np.sqrt(x**2 + y**2 + z**2)
    a = np.zeros(x.shape, np.uint8)
    a[(r < 9) & ((abs(x) < 1.2) & (abs(y) < 1.2) | (abs(x) < 1.2) & (abs(z) < 1.2) | (abs(y) < 1.2) & (abs(z) < 1.2))] = GREEN
    a[r < 6] = DARK
    a[(r < 6.6) & (abs(z) < 1)] = GREEN
    a[x**2 + y**2 + (z - 7) ** 2 < 6] = LAMP
    return a


def draw(volume, width, height, flame=0, degrees=0.0, engines=(-8, 8), stern=-21):
    """Renders one volume, centered in a transparent cell."""
    volume = np.pad(volume, 2)
    solid = (volume > 0).astype(float)
    inner = uniform_filter(solid, 3) > 0.999
    cells = np.argwhere((volume > 0) & ~inner)
    normals = -np.stack(np.gradient(gaussian_filter(solid, 1.25)), -1)[tuple(cells.T)]
    normals /= np.linalg.norm(normals, axis=1)[:, None] + 1e-6
    materials = volume[tuple(cells.T)]
    points = cells - np.array(volume.shape) / 2

    # Shadow of the object on itself: project along the light, keep what is nearest to it.
    shift = -points[:, 2] / LIGHT[2]
    flat = np.round(points[:, :2] + LIGHT[:2] * shift[:, None]).astype(int) + 250
    nearest = np.full((502, 502), -1e9)
    for dx in (0, 1):
        for dy in (0, 1):
            np.maximum.at(nearest, (flat[:, 0] + dx, flat[:, 1] + dy), points[:, 2])
    hidden = nearest[flat[:, 0], flat[:, 1]] > points[:, 2] + 3
    up = np.clip(normals[:, 2], 0, 1)
    diffuse = np.clip(-(normals @ (LIGHT / np.linalg.norm(LIGHT))), 0, 1)
    shade = np.where(hidden, 0.12 + 0.14 * up, 0.24 + 0.78 * diffuse) + 0.10 * up
    level = np.clip(np.floor(shade * 5), 0, 4).astype(int)
    level[np.isin(materials, EMISSIVE)] = 3
    table = np.zeros((10, 5, 3))
    for material, ramp in RAMPS.items():
        table[material] = ramp
    colors = table[materials, level]

    image = np.zeros((height, width, 4))
    depth = np.full((height, width), -1e9)
    near = points.sum(1)
    order = np.argsort(near, kind="stable")
    px = np.floor(points[:, 0] - points[:, 1] + width / 2).astype(int)[order]
    py = np.floor((points[:, 0] + points[:, 1]) / 2 - points[:, 2] + height / 2).astype(int)[order]
    for dx, dy in ((0, 0), (1, 0), (0, 1), (1, 1)):
        x, y = px + dx, py + dy
        inside = (x >= 0) & (x < width) & (y >= 0) & (y < height)
        layer = np.full((height, width), -1e9)
        paint = np.zeros((height, width, 3))
        layer[y[inside], x[inside]] = near[order][inside]
        paint[y[inside], x[inside]] = colors[order][inside]
        front = layer > depth
        depth[front] = layer[front]
        image[front, :3] = paint[front]
        image[front, 3] = 255
    solid2 = image[..., 3] > 0
    edge = np.zeros_like(solid2)
    for axis, step in ((0, 1), (0, -1), (1, 1), (1, -1)):
        edge |= ~solid2 & np.roll(solid2, step, axis)
    image[edge] = (*OUTLINE, 255)

    angle = np.radians(degrees)
    for i in reversed(range(flame)):
        for side in engines:
            back = stern - i
            wx = np.cos(angle) * back - np.sin(angle) * side
            wy = np.sin(angle) * back + np.cos(angle) * side
            x, y = int(width / 2 + wx - wy), int(height / 2 + (wx + wy) / 2 - 0.6)
            radius = 1 if i < flame * 0.6 else 0
            for ox in range(-radius, radius + 1):
                for oy in range(-radius, radius + 1):
                    u, v = x + ox, y + oy
                    if 0 <= u < width and 0 <= v < height and depth[v, u] < wx + wy:
                        image[v, u] = (*FLAME[min(3, i * 4 // flame)], 255)
    return image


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
    sheet = np.zeros((SHEET_HEIGHT, SHEET_WIDTH, 4))

    def place(cell, x, y):
        sheet[y : y + cell.shape[0], x : x + cell.shape[1]] = cell

    span = np.arange(-38, 38.0)
    x, y, z = np.meshgrid(span, span, np.arange(-16, 16.0), indexing="ij")
    for facing in range(FACINGS):
        degrees = facing * 360 / FACINGS
        t = np.radians(degrees)
        volume = wren(x * np.cos(t) + y * np.sin(t), -x * np.sin(t) + y * np.cos(t), z)
        for row, flame in enumerate((0, 7, 14)):
            place(draw(volume, WREN_WIDTH, WREN_HEIGHT, flame, degrees), facing * WREN_WIDTH, row * WREN_HEIGHT)
        for shape, top, engines, stern in ((ram, RAM_Y, (-11, 11), -22), (lurker, LURKER_Y, (0,), -17)):
            volume = shape(x * np.cos(t) + y * np.sin(t), -x * np.sin(t) + y * np.cos(t), z)
            for row, flame in enumerate((0, 10)):
                cell = draw(volume, WREN_WIDTH, WREN_HEIGHT, flame, degrees, engines, stern)
                place(cell, facing * WREN_WIDTH, top + row * WREN_HEIGHT)
    for i, size in enumerate(ROCK_SIZES):
        for variant in range(ROCK_VARIANTS):
            cell = draw(rock(size, 3 + i * ROCK_VARIANTS + variant), ROCK_CELL, ROCK_CELL)
            place(cell, (i * ROCK_VARIANTS + variant) * ROCK_CELL, ROCK_TOP)
    place(draw(mine(), MINE_WIDTH, MINE_HEIGHT), MINE_X, MINE_Y)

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

    place(planet(), PLANET_X, PLANET_Y)
    target = Path(__file__).resolve().parent.parent / "OutpostCommander" / "Assets" / "Textures" / "Sprites.dds"
    target.parent.mkdir(parents=True, exist_ok=True)
    write_dds(target, sheet.clip(0, 255).astype(np.uint8))
    for i in range(len(ROCK_SIZES) * ROCK_VARIANTS):
        alpha = sheet[ROCK_TOP : ROCK_TOP + ROCK_CELL, i * ROCK_CELL : (i + 1) * ROCK_CELL, 3] > 0
        print("rock", i, "width", np.ptp(np.where(alpha)[1]) + 1, "height", np.ptp(np.where(alpha)[0]) + 1)


if __name__ == "__main__":
    main()
