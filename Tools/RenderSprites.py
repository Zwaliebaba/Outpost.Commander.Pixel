#!/usr/bin/env python3
"""Turns one Blender model into the sprites of one game object.

    blender --background Art/Wren.blend --python Tools/RenderSprites.py

Reads Art/<Object>.blend, Art/Palette.json and, when it exists, Art/<Object>.touch.png. Writes:

    OutpostCommander/Assets/Textures/<Object>.dds   the data the game loads, one array slice per picture
    OutpostCommander/Assets/Textures/Palette.dds    the colors, one row per material and one slice for each look
    Art/Preview/<Object>.png                        the same pictures in color, to look at and to touch up
    ... <Object>Fits.dds and .png                   what each "Fit ..." collection changes, to draw on top of the object

Needs Blender 5.2 LTS and nothing else. `pip install bpy==5.2.*` works as well, with the model as the argument.

In the model: the nose points along +X, up is +Z and one unit is one pixel of the X axis on screen. The name of a
material is a name in Palette.json. A collection called "Frame ..." is one row of pictures, in order of name;
everything else is in every row. Each row's facings are consecutive DDS slices. A collection called "Fit ..." is
something that can be put on the object: it is in no frame, and gives a row of pictures of its own that hold only
the pixels that differ. What is hidden from renders is left out. A scene property "facings" sets the number of
angles in a full turn from the default of 16: Rock uses 32, RadarDish 24, and the stationary Outpost, Beacon and Wreck use 1.
Ships have three engine poses with the secondary lamp off, then the same three with it lit. Wreck rows hold their debris poses,
then the same poses with sparks. The row order and facing counts are mirrored in GameApp/GameTextures.h and Art/MvpAssets.md.

The looks are in Art/PaletteLooks.json: what every object looks like when it is hit, belongs to a friend, and so on (Design/ADR/ADR-036).
Their order is that of Look in GameApp/GameCanvas.h.

The four channels of a texel (Design/ADR/ADR-008): material, light from the left, and the normal to the right and up.
"""
import json
import sys
import zlib
from pathlib import Path

import bpy
import numpy as np
from mathutils import Vector
from mathutils.bvhtree import BVHTree

ROOT = Path(__file__).resolve().parent.parent
FACINGS, SAMPLES, LEVELS = 16, 3, 5  # Unless the scene says otherwise; samples along each side of a pixel.
COVERED = 4  # Of the nine samples. Less than half, so that a thin wing does not fall apart.
OUTLINE = 1

# Axes as the game has them: +X to the lower right of the screen, +Y to the lower left, +Z up. One pixel is one unit here.
RIGHT = np.array([1, -1, 0]) / np.sqrt(2)
UP = np.array([-1, -1, np.sqrt(6)]) / np.sqrt(8)
VIEWER = np.array([np.sqrt(3), np.sqrt(3), np.sqrt(2)]) / np.sqrt(8)
UNITS_PER_PIXEL = 1 / np.sqrt(2)
LIGHT = np.array([1, -0.45, -0.75]) / np.linalg.norm([1, -0.45, -0.75])


def read_palette():
    rows = json.loads((ROOT / "Art" / "Palette.json").read_text(encoding="utf-8"))
    colors = np.array([[[int(c[i : i + 2], 16) for i in (1, 3, 5)] for c in row["colors"]] for row in rows], np.uint8)
    index = {row["name"]: i + 1 for i, row in enumerate(rows)}  # Material 0 is empty space.
    return index, np.array([False] + [row["glow"] for row in rows]), np.concatenate([np.zeros((1, LEVELS, 3), np.uint8), colors])


def looks(palette, glows, index):
    """The palette as it is, and then one for each look of Art/PaletteLooks.json. What glows stays as it is in all of them."""
    rgb = lambda text: [int(text[i : i + 2], 16) for i in (1, 3, 5)]
    result = [palette]
    for look in json.loads((ROOT / "Art" / "PaletteLooks.json").read_text(encoding="utf-8")):
        changed = palette.copy()
        solid = ~glows & (np.arange(len(palette)) > 0)
        if "brighter" in look:
            steps = np.minimum(np.arange(LEVELS) + look["brighter"], LEVELS - 1)
            changed[solid] = palette[solid][:, steps]
            changed[solid, -1] = rgb(look["top"])
        if "all" in look:
            changed[solid] = [rgb(color) for color in look["all"]]
        for name, colors in look.get("rows", {}).items():
            changed[index[name]] = [rgb(color) for color in colors]
        result.append(changed)
    return np.array(result, np.uint8)


def rows_named(prefix):
    return sorted((c.name for c in bpy.data.collections if c.name.startswith(prefix)), key=lambda n: (len(n.split()[1]), n))


def read_model(shown, material_index):
    """All triangles of the shown collections, with modifiers applied: a tree to shoot rays at, and what each triangle is made of."""
    graph = bpy.context.evaluated_depsgraph_get()
    corners, normals, materials = [], [], []
    for item in graph.object_instances:
        thing = item.object
        rows = {c.name for c in thing.original.users_collection if c.name.startswith(("Frame ", "Fit "))}
        if thing.type not in {"MESH", "CURVE", "SURFACE", "FONT", "META"} or thing.hide_render or (rows and not rows & shown):
            continue
        mesh = thing.to_mesh()
        mesh.calc_loop_triangles()
        count = len(mesh.loop_triangles)
        if count:
            used = [slot.material.name if slot.material else "(none)" for slot in thing.material_slots] or ["(none)"]
            unknown = sorted(set(used) - material_index.keys())
            if unknown:
                raise SystemExit(f"{thing.name} uses {', '.join(unknown)}, which Art/Palette.json does not have.")

            def read(source, name, kind, shape):
                values = np.zeros(int(np.prod(shape)), kind)
                source.foreach_get(name, values)
                return values.reshape(shape)

            matrix = np.array(item.matrix_world)
            points = read(mesh.vertices, "co", np.float32, (len(mesh.vertices), 3))
            points = points @ matrix[:3, :3].T + matrix[:3, 3]
            corner_normals = read(mesh.corner_normals, "vector", np.float32, (len(mesh.loops), 3)) @ np.linalg.inv(matrix[:3, :3])
            corners.append(points[read(mesh.loop_triangles, "vertices", np.int32, (count, 3))])
            normals.append(corner_normals[read(mesh.loop_triangles, "loops", np.int32, (count, 3))])
            slots = np.minimum(read(mesh.loop_triangles, "material_index", np.int32, (count,)), len(used) - 1)
            materials.append(np.array([material_index[name] for name in used])[slots])
        thing.to_mesh_clear()
    if not corners:
        raise SystemExit("The model has nothing to draw.")
    corners, normals, materials = np.concatenate(corners), np.concatenate(normals), np.concatenate(materials)
    mirror = [1, -1, 1]  # Blender is right-handed, the game is not.
    corners, normals = corners * mirror, normals * mirror
    tree = BVHTree.FromPolygons(corners.reshape(-1, 3).tolist(), np.arange(len(corners) * 3).reshape(-1, 3).tolist(), all_triangles=True)
    return tree, corners, normals, materials


def smooth_normals(corners, normals, points):
    """The normal inside each triangle, blended from its three corners."""
    a, b, c = corners[:, 0], corners[:, 1], corners[:, 2]
    area = np.cross(b - a, c - a)
    size = np.maximum((area**2).sum(1), 1e-12)
    v = np.clip((np.cross(points - a, c - a) * area).sum(1) / size, 0, 1)
    w = np.clip((np.cross(b - a, points - a) * area).sum(1) / size, 0, 1)
    blended = normals[:, 0] * (1 - v - w)[:, None] + normals[:, 1] * v[:, None] + normals[:, 2] * w[:, None]
    return blended / np.maximum(np.linalg.norm(blended, axis=1), 1e-9)[:, None]


def render(model, facing, facings, width, height, glows):
    """One picture: material, light and normal of every pixel."""
    tree, corners, normals, materials = model
    angle = facing * 2 * np.pi / facings
    turn = np.array([[np.cos(angle), -np.sin(angle), 0], [np.sin(angle), np.cos(angle), 0], [0, 0, 1]])
    # The rays turn, not the model. A row vector times `turn` goes from the screen's axes to the model's.
    right, up, viewer, light = RIGHT @ turn, UP @ turn, VIEWER @ turn, LIGHT @ turn

    flat = corners.reshape(-1, 3)
    low_x, high_x = (flat @ right).min() / UNITS_PER_PIXEL, (flat @ right).max() / UNITS_PER_PIXEL
    low_y, high_y = (-flat @ up).min() / UNITS_PER_PIXEL, (-flat @ up).max() / UNITS_PER_PIXEL
    if min(low_x + width / 2, width / 2 - high_x, low_y + height / 2, height / 2 - high_y) < 1:
        raise SystemExit(f"The model does not fit in {width} by {height} pixels at facing {facing}.")
    ys = np.arange(int(low_y + height / 2), int(high_y + height / 2) + 1)
    xs = np.arange(int(low_x + width / 2), int(high_x + width / 2) + 1)

    step = (np.arange(SAMPLES) + 0.5) / SAMPLES
    py, px, sy, sx = [g.ravel() for g in np.meshgrid(ys, xs, step, step, indexing="ij")]
    far = np.linalg.norm(flat, axis=1).max() + 10
    across, down = (px + sx - width / 2) * UNITS_PER_PIXEL, (py + sy - height / 2) * UNITS_PER_PIXEL
    origins = across[:, None] * right - down[:, None] * up + far * viewer
    toward, back = Vector(-viewer), Vector(-light)
    hits = [(i, *hit) for i, hit in enumerate(map(lambda o: tree.ray_cast(o, toward), origins.tolist())) if hit[2] is not None]
    ray = np.array([h[0] for h in hits])
    points = np.array([h[1] for h in hits])
    triangle = np.array([h[3] for h in hits])
    normal = smooth_normals(corners[triangle], normals[triangle], points)
    normal[(normal @ viewer) < 0] *= -1  # A face that is seen from behind still faces the viewer.
    start = points + 0.05 * normal + 0.6 * -light
    hidden = np.array([tree.ray_cast(p, back)[2] is not None for p in start.tolist()])
    height_up = np.clip(normal[:, 2], 0, 1)
    shade = np.where(hidden, 0.12 + 0.24 * height_up, 0.24 + 0.78 * np.clip(-(normal @ light), 0, 1) + 0.10 * height_up)

    # Every pixel takes the material most of its samples hit, and the average light and normal of only those samples.
    pixel = py[ray] * width + px[ray]
    material = materials[triangle]
    votes = np.zeros((height * width, len(glows)), int)
    np.add.at(votes, (pixel, material), 1)
    winner = votes.argmax(1)
    winner[votes.sum(1) < COVERED] = 0
    counts = np.where(material == winner[pixel])[0]
    total = np.maximum(np.bincount(pixel[counts], minlength=height * width), 1)
    average = lambda values: np.bincount(pixel[counts], values[counts], height * width) / total
    lit = np.where(glows[winner], 0.7, average(shade))
    out = np.stack([winner, lit, average(normal @ right), average(normal @ up)], -1).reshape(height, width, 4)

    solid = out[..., 0] > 0
    edge = np.zeros_like(solid)
    for axis, direction in ((0, 1), (0, -1), (1, 1), (1, -1)):
        edge |= ~solid & np.roll(solid, direction, axis)
    out[~solid] = 0
    out[edge] = (OUTLINE, 0.7, 0, 0)
    return encode(out)


def encode(picture):
    result = np.zeros(picture.shape, np.uint8)
    result[..., 0] = picture[..., 0]
    result[..., 1] = np.round(np.clip(picture[..., 1], 0, 1) * 255)
    result[..., 2:] = np.round(np.clip(picture[..., 2:], -1, 1) * 127) + 128
    return result


def levels(light):
    """The step on the ramp. The sprite shader does the same."""
    return np.minimum(light.astype(int) * LEVELS // 255, LEVELS - 1)


def colorize(data, palette):
    color = palette[data[..., 0], levels(data[..., 1])]
    return np.concatenate([color, np.where(data[..., :1] > 0, 255, 0).astype(np.uint8)], -1)


def touch_up(sheet, path, palette):
    """Lays the hand-made pixels over the rendered ones. Every one of them must be a color of the palette."""
    image = bpy.data.images.load(str(path))
    image.alpha_mode = "CHANNEL_PACKED"
    if tuple(image.size) != (sheet.shape[1], sheet.shape[0]):
        raise SystemExit(f"{path.name} is {tuple(image.size)}, the preview is {(sheet.shape[1], sheet.shape[0])}.")
    pixels = np.zeros(sheet.shape[0] * sheet.shape[1] * 4, np.float32)
    image.pixels.foreach_get(pixels)
    pixels = np.round(pixels.reshape(sheet.shape)[::-1] * 255).astype(int)
    known = {}
    for material in range(1, len(palette)):
        for level in range(LEVELS):
            known.setdefault(tuple(int(v) for v in palette[material, level]), (material, level))
    changed = np.argwhere(pixels[..., 3] > 127)
    for y, x in changed:
        color = tuple(int(v) for v in pixels[y, x, :3])
        if color not in known:
            raise SystemExit(f"{path.name} has the color #{'%02X%02X%02X' % color} at {x}, {y}, which is not in the palette.")
        material, level = known[color]
        sheet[y, x, :2] = material, round((level + 0.5) / LEVELS * 255)
        if sheet[y, x, 2] == 0:
            sheet[y, x, 2:] = 128  # It was empty: the new pixel faces the viewer.
    print(f"{len(changed)} pixels touched up by hand")


def write_dds(path, slices):
    """An array of uncompressed R8G8B8A8_UNORM textures with a DX10 header."""
    count, height, width = slices.shape[:3]
    words = np.zeros(37, "<u4")
    words[0:6] = 0x20534444, 124, 0x100F, height, width, width * 4  # Magic, size, flags, height, width, pitch.
    words[7] = 1  # One mip level.
    words[19:22] = 32, 4, 0x30315844  # Pixel format: size, "look at the four letters", "DX10".
    words[27] = 0x1000  # It is a texture.
    words[32:36] = 28, 3, 0, count  # DXGI_FORMAT_R8G8B8A8_UNORM, two dimensions, no flags, the number of slices.
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(words.tobytes() + slices.tobytes())


def write_png(path, pixels):
    height, width = pixels.shape[:2]
    rows = b"".join(b"\0" + row.tobytes() for row in pixels)
    chunk = lambda kind, data: len(data).to_bytes(4, "big") + kind + data + zlib.crc32(kind + data).to_bytes(4, "big")
    header = width.to_bytes(4, "big") + height.to_bytes(4, "big") + bytes([8, 6, 0, 0, 0])
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", header) + chunk(b"IDAT", zlib.compress(rows, 9)) + chunk(b"IEND", b""))


def main():
    if not bpy.data.filepath:
        bpy.ops.wm.open_mainfile(filepath=str(Path(sys.argv[-1]).resolve()))
    name = Path(bpy.data.filepath).stem
    scene = bpy.context.scene
    width, height = scene.render.resolution_x, scene.render.resolution_y
    facings = int(scene.get("facings", FACINGS))
    material_index, glows, palette = read_palette()

    def draw(shown):
        model = read_model(shown, material_index)
        print(f"{name}: {', '.join(sorted(shown)) or 'one frame'}, {len(model[3])} triangles")
        return [render(model, facing, facings, width, height, glows) for facing in range(facings)]

    frames = rows_named("Frame ")
    rows = [draw({frame}) for frame in frames] or [draw(set())]
    sheet = np.concatenate([np.concatenate(row, axis=1) for row in rows], axis=0)
    touched = ROOT / "Art" / f"{name}.touch.png"
    if touched.exists():
        touch_up(sheet, touched, palette)
    to_slices = lambda sheet: sheet.reshape(-1, height, facings, width, 4).swapaxes(1, 2).reshape(-1, height, width, 4)
    textures = ROOT / "OutpostCommander" / "Assets" / "Textures"
    write_dds(textures / f"{name}.dds", to_slices(sheet))
    alpha = np.where(glows, 128, 255)  # What glows takes no light from explosions.
    alpha[0] = 0  # The empty material is the transparent one.
    colors = looks(palette, glows, material_index)
    opacity = np.broadcast_to(alpha[None, :, None, None], (len(colors), len(palette), LEVELS, 1)).astype(np.uint8)
    write_dds(textures / "Palette.dds", np.concatenate([colors, opacity], -1))
    write_png(ROOT / "Art" / "Preview" / f"{name}.png", colorize(sheet, palette))

    fits = [draw(set(frames[:1]) | {fit}) for fit in rows_named("Fit ")]
    if fits:
        # Against the picture before it was touched up, or every touched pixel would come along.
        for row in fits:
            for picture, bare in zip(row, rows[0]):
                picture[(picture == bare).all(-1)] = 0
        fit_sheet = np.concatenate([np.concatenate(row, axis=1) for row in fits], axis=0)
        write_dds(textures / f"{name}Fits.dds", to_slices(fit_sheet))
        write_png(ROOT / "Art" / "Preview" / f"{name}Fits.png", colorize(fit_sheet, palette))


if __name__ == "__main__":
    main()
