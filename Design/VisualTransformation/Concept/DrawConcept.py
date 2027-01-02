#!/usr/bin/env python3
"""Draws the concept sprites of Design/VisualTransformation. A study: the game does not use it, and it writes nothing into Art/ or Assets/.

    pip install "bpy==5.2.*" pillow
    python Design/VisualTransformation/Concept/DrawConcept.py

It models the proposed station, the Wren, the Ram and three rocks in Blender, and draws them with the functions of
Tools/RenderSprites.py: the same camera, light and pixel rules as the game. Only the color ramps differ (PROPOSED).
Then it composes the frames of Images/After at 640x360. Every position in those frames is made up.
"""
import math
import random
import sys
from pathlib import Path

import bpy
import bmesh  # After bpy, which brings it.
import numpy as np
from mathutils import Vector, noise
from PIL import Image

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
sys.path.insert(0, str(ROOT / "Tools"))
import BakeSprites  # noqa: E402
import RenderSprites as Rs  # noqa: E402

OUT = HERE.parent / "Images" / "After"
NAMES, GLOWS, PALETTE = Rs.read_palette()

# The proposed ramps. Materials that are not in here keep their colors of today.
PROPOSED = {
    "Hull": ("#25233C", "#4C4E68", "#8B8C98", "#C8C5BA", "#F5EFDD"),
    "Dark": ("#12121F", "#20222F", "#353948", "#50566A", "#737B90"),
    "Iron": ("#17161F", "#2A2A38", "#474957", "#6A6D7C", "#9698A3"),
    "Rock": ("#191722", "#332F3D", "#57505A", "#827670", "#B5A596"),
    "Red": ("#330A18", "#64121F", "#A32228", "#DB4034", "#FF8A68"),
    "Green": ("#08242A", "#0E4740", "#1F7A54", "#49B06A", "#9CDD90"),
}
ADDED = {  # New materials, at the end: the number of a material is in every sprite.
    "Amber": (True, ("#F2A23C",) * 5),  # A lit room seen through a window or a hangar mouth.
    "AmberDim": (True, ("#8A4A26",) * 5),  # The same room further in, or on half power.
}


def rgb(text):
    return [int(text[i : i + 2], 16) for i in (1, 3, 5)]


for name, ramp in PROPOSED.items():
    PALETTE[NAMES[name]] = [rgb(c) for c in ramp]
for name, (glow, ramp) in ADDED.items():
    NAMES[name] = len(PALETTE)
    GLOWS = np.append(GLOWS, glow)
    PALETTE = np.concatenate([PALETTE, np.array([[rgb(c) for c in ramp]], np.uint8)])


# --- Modelling. u is to the right on the screen, v toward the viewer, z up, for things that never turn. ---

def clear():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    for name in NAMES:
        bpy.data.materials.new(name)


def add(vertices, faces, material):
    mesh = bpy.data.meshes.new("part")
    mesh.from_pydata(vertices, [], faces)
    box = bmesh.new()
    box.from_mesh(mesh)
    bmesh.ops.recalc_face_normals(box, faces=box.faces)
    box.to_mesh(mesh)
    box.free()
    mesh.materials.append(bpy.data.materials[material])
    bpy.context.scene.collection.objects.link(bpy.data.objects.new("part", mesh))


def uv(u, v, z):
    return ((u + v) / math.sqrt(2), (u - v) / math.sqrt(2), z)


def prism(outline, low, high, material, place=uv, top=1.0):
    """An outline in two axes pulled up from low to high. `top` scales the upper outline around its middle."""
    n = len(outline)
    mu, mv = sum(p[0] for p in outline) / n, sum(p[1] for p in outline) / n
    upper = [(mu + (u - mu) * top, mv + (v - mv) * top) for u, v in outline]
    add([place(u, v, low) for u, v in outline] + [place(u, v, high) for u, v in upper],
        [tuple(range(n))[::-1], tuple(range(n, 2 * n))] + [(i, (i + 1) % n, n + (i + 1) % n, n + i) for i in range(n)], material)


def box(u0, u1, v0, v1, z0, z1, material, place=uv, top=1.0):
    prism([(u0, v0), (u1, v0), (u1, v1), (u0, v1)], z0, z1, material, place, top)


def ring(u, v, radius, sides, turn=0.5):
    return [(u + radius * math.cos(2 * math.pi * (i + turn) / sides), v + radius * math.sin(2 * math.pi * (i + turn) / sides))
            for i in range(sides)]


def drum(u, v, radius, z0, z1, material, sides=12, top=1.0, place=uv):
    prism(ring(u, v, radius, sides), z0, z1, material, place, top)


def tube(a, b, radius, material, sides=8, place=uv, end=1.0):
    """A pipe from a to b."""
    a, b = np.array(a, float), np.array(b, float)
    along = (b - a) / np.linalg.norm(b - a)
    side = np.cross(along, (0, 0, 1) if abs(along[2]) < 0.9 else (1, 0, 0))
    side /= np.linalg.norm(side)
    over = np.cross(along, side)
    around = [math.cos(2 * math.pi * (i + 0.5) / sides) * side + math.sin(2 * math.pi * (i + 0.5) / sides) * over for i in range(sides)]
    add([place(*(a + radius * r)) for r in around] + [place(*(b + radius * end * r)) for r in around],
        [tuple(range(sides))[::-1], tuple(range(sides, 2 * sides))]
        + [(i, (i + 1) % sides, sides + (i + 1) % sides, sides + i) for i in range(sides)], material)


# --- The station. ---

def station(state):
    """state: 0 abandoned, 1 restored, 2 supplied. What is lit and what is whole follows from it, never the other way round."""
    clear()
    lit = state > 0
    full = state == 2
    window = lambda on: "Amber" if on else "Dark"

    # The habitation drum: two decks, a belt of windows, a cupola. The keel under it says that nothing stands on ground.
    drum(0, -14, 15, -30, -14, "Dark", top=1.6)
    drum(0, -14, 29, -14, -7, "Iron")
    drum(0, -14, 31, -7, 2, "Hull")
    drum(0, -14, 29.6, 2, 6, "Dark")
    for i in range(24):
        angle = 2 * math.pi * (i + 0.5) / 24
        u, v = 29.5 * math.cos(angle), -14 + 29.5 * math.sin(angle)
        on = full or (lit and i % 4 != 1)
        if math.sin(angle) > -0.2:
            tube((u * 0.97, -14 + (v + 14) * 0.97, 4), (u * 1.005, -14 + (v + 14) * 1.005, 4), 1.9, window(on), 4)
    drum(0, -14, 31, 6, 9, "Hull", top=0.93)
    drum(0, -14, 23, 9, 11, "Green" if state else "Iron")
    drum(0, -14, 21.5, 11, 16, "Hull", top=0.86)
    drum(0, -14, 11, 16, 21, "Dark", 8)
    for i in range(8):
        angle = 2 * math.pi * i / 8
        if math.sin(angle) > -0.2:
            u, v = 10.6 * math.cos(angle), 10.6 * math.sin(angle)
            tube((u * 0.9, -14 + v * 0.9, 18.6), (u, -14 + v, 18.6), 1.5, window(lit), 4)
    drum(0, -14, 11.5, 21, 24, "Hull", 8, top=0.6)

    # The hangar hangs under the front of the drum: a hall with an open mouth, lit from inside, and two arms a ship slides in between.
    wide, mouth = 32, 28  # Half widths. The mouth is 2 * 28 * 1.41 = 79 pixels wide, and the Wren 66 to 72.
    box(-wide, wide, 6, 12, -27, -6, "Hull")
    box(-wide, wide, 8, 33, -28, -25, "Iron")
    for side in (-1, 1):
        box(*sorted((side * mouth, side * wide)), 8, 31, -25, -6, "Hull")
    box(-wide, wide, 8, 28, -9, -5, "Hull")
    box(-wide, wide, 27.9, 28.6, -7.4, -6.2, "Green" if state else "Iron")
    box(-mouth, mouth, 11, 13, -25, -9, "Dark")
    if lit:
        box(-mouth, mouth, 13, 13.5, -25, -11, "AmberDim")
        for u in (-21, -10.5, 0, 10.5, 21):
            box(u - 3.6, u + 3.6, 13.5, 14, -22, -13, "Amber")
        box(-mouth, mouth, 14, 19, -25, -24.6, "AmberDim")
        for v in (22, 27, 32):
            box(-1, 1, v - 1.2, v + 1.2, -25, -24.4, "Lamp")
            for u in (-22, 22):
                box(u - 1, u + 1, v - 1.2, v + 1.2, -25, -24.4, "Lamp" if full else "Dark")
    else:
        for u, drop in ((-27, 9), (-9, 4), (9, 13)):  # The shutter hangs half down, in pieces.
            box(u, u + 17, 27, 28.4, -9 - drop, -9, "Iron")
        box(8, 14, 28.3, 28.6, -19, -13, "Dark")
    for side in (-1, 1):
        box(*sorted((side * (mouth + 0.5), side * (wide + 1))), 31, 55, -22.5, -21, "Dark")
        box(*sorted((side * (mouth + 0.5), side * (wide + 1))), 31, 54, -21, -19, "Hull")
        for i, v in enumerate((36, 43, 50)):
            box(*sorted((side * (mouth + 0.3), side * (mouth + 3))), v - 1.2, v + 1.2, -19, -16.6, ("Lamp" if full or i != 1 else "Dark") if lit else "Dark")
        box(*sorted((side * (mouth + 0.5), side * (wide + 1))), 54, 56, -21.5, -18, "NavGreen" if lit and side > 0 else "NavRed" if lit else "Dark")
    for u in (-19, 19):
        box(u - 7, u + 7, 14, 24, -5, -3.6, "Iron", top=0.85)
    drum(0, 17, 6, -5, -3, "Green" if state else "Iron", 8)
    drum(0, 17, 4, -3, -2.2, "Hull", 8)

    # Left: the workshop, an eight-sided module behind a short corridor, with its tanks.
    tube((-26, -16, -2), (-44, -16, -2), 5, "Iron")
    tube((-35, -16, -2), (-38, -16, -2), 6.6, "Hull")
    drum(-53, -16, 15, -14, -9, "Dark", 8)
    drum(-53, -16, 16, -9, 6, "Hull", 8)
    drum(-53, -16, 13.5, 6, 9, "Iron", 8)
    drum(-53, -16, 12, 9, 12, "Hull", 8, top=0.8)
    for i, u in enumerate((-60, -55, -50)):
        box(u - 1.5, u + 1.5, -2, -0.4, -2, 3, window(full or (lit and i < 2)))
    box(-58.5, -47.5, -1.5, -0.6, -6.5, -4.5, "Green" if state else "Iron")
    for i, v in enumerate((-37, -44)):
        tube((-62, v, -2), (-40, v, -2), 5.4, "Iron" if i or not full else "Hull", 10)
        tube((-56, v, -2), (-53, v, -2), 5.8, "Dark", 10)

    # Right: power. A smaller module, and two radiators at an angle to each other. One of them is broken until it is supplied.
    tube((26, -16, -2), (44, -16, -2), 4, "Iron")
    tube((33, -16, -2), (36, -16, -2), 5.6, "Hull")
    drum(50, -16, 11, -12, 5, "Hull", 6)
    drum(50, -16, 8, 5, 10, "Dark", 6)
    box(46, 54, -7.2, -6, -1, 2, window(full))
    for index, v in enumerate((-27, -5)):  # Dark plates with a pale frame. Two long shapes, not a raster of small ones.
        broken = state == 0 and index == 1
        tube((54, -16, 0), (60, v, 0), 1.5, "Iron", 6)
        for part in range(2):
            u, drop = 57 + part * 7, (7 if broken and part else 0)
            if broken and part == 0:
                continue
            plate = lambda a, b, c, d, low: [uv(a, c, low + 9 - drop), uv(b, c, low + 9 - drop), uv(b, d, low - drop), uv(a, d, low - drop)]
            sides = [(0, 1, 2, 3), (7, 6, 5, 4), (0, 4, 5, 1), (1, 5, 6, 2), (2, 6, 7, 3), (3, 7, 4, 0)]
            add(plate(u, u + 6, v - 8, v + 8, 0) + plate(u, u + 6, v - 8, v + 8, -1), sides, "Hull")
            add(plate(u + 1.3, u + 4.7, v - 6.4, v + 6.4, 0.9) + plate(u + 1.3, u + 4.7, v - 6.4, v + 6.4, 0), sides, "Dark")

    # Behind: the mast and the dish of the long range radio.
    tube((-9, -32, 9), (-9, -32, 44 if state else 33), 1.3, "Iron", 6)
    tube((-15, -32, 30), (-3, -32, 30), 0.9, "Iron", 6)
    if state:
        tube((-14, -32, 37), (-4, -32, 37), 0.9, "Iron", 6)
        drum(-9, -32, 1.8, 44, 47, "NavRed" if lit else "Dark", 6)
    tube((19, -36, 8), (19, -36, 20), 2.2, "Iron", 6)
    tilt = np.array((0.35, 0.75, 0.55)) if state else np.array((0.5, 0.2, -0.3))
    tilt = tilt / np.linalg.norm(tilt)
    at = np.array((19, -36, 24))
    tube(at, at + tilt * 4, 3, "Hull", 10, end=3.6)
    tube(at + tilt * 4.05, at + tilt * 4.4, 9.2, "Iron", 10)
    tube(at + tilt * 4, at + tilt * 10, 0.9, "Dark", 6)
    if full:  # Supplied means: there are goods. They hang on the left arm, where a freighter left them.
        for i, (v, material) in enumerate(((34, "Green"), (41, "Hull"), (48, "Green"))):
            box(-wide - 9, -wide - 2, v - 3, v + 3, -25, -19, material)
            box(-wide - 6.3, -wide - 4.7, v - 3.3, v + 3.3, -25.2, -18.6, "Dark")


# --- The ships. The nose is along +X, +Y is the left wing. ---

SCALE = 1.0


def body(x, y, z):
    return (x * SCALE, y * SCALE, z * SCALE)


def both(make):
    for side in (-1, 1):
        make(side)


def slab(points, z0, z1, material, top=1.0):
    prism(points, z0, z1, material, body, top)


def wren(flame):
    global SCALE
    SCALE = 0.89
    clear()
    spine = [(25, 2, 0.4, 2.2), (15, 4.2, -1.2, 4.6), (2, 6, -2.2, 7), (-12, 6, -2.2, 7), (-19, 4, -1.5, 5.5)]
    vertices, faces = [], []
    for x, w, low, high in spine:
        vertices += [(x, -w, low + 1), (x, -w * 0.9, high - 2), (x, -w * 0.45, high), (x, w * 0.45, high), (x, w * 0.9, high - 2), (x, w, low + 1), (x, 0, low)]
    for i in range(len(spine) - 1):
        for k in range(7):
            a, b = i * 7 + k, i * 7 + (k + 1) % 7
            faces.append((a, b, b + 7, a + 7))
    add(vertices, faces + [tuple(range(7)), tuple(range(28, 35))[::-1]], "Hull")
    tube((25, 0, 1.3), (30, 0, 1), 1.7, "Green", 6, body, 0.3)
    slab([(14, -2), (14, 2), (5, 2.8), (1, 2), (1, -2), (5, -2.8)], 4.6, 8.6, "Glass", 0.55)
    both(lambda s: slab([(13, s * 5), (-8, s * 23), (-16, s * 23), (-15, s * 5)], -0.8, 1.2, "Hull"))
    both(lambda s: slab([(3.5, s * 12), (-3.5, s * 18.5), (-16, s * 18.5), (-16, s * 12)][::1], 1.2, 1.7, "Green"))
    both(lambda s: slab([(-13, s * 14), (-13, s * 17), (-16, s * 17), (-16, s * 14)], 1.7, 2.1, "Hull"))
    both(lambda s: tube((-15, s * 22, 0.4), (-1, s * 22, 0.4), 1.9, "Iron", 6, body))  # The guns, at the tips.
    both(lambda s: tube((-1, s * 22, 0.4), (6, s * 22, 0.4), 1, "Dark", 6, body))
    both(lambda s: tube((-20, s * 8.2, 2.2), (-4, s * 8.2, 2.2), 4, "Hull", 8, body, 0.8))  # The engines.
    both(lambda s: tube((-23, s * 8.2, 2.2), (-20, s * 8.2, 2.2), 3.4, "Dark", 8, body))
    both(lambda s: tube((-23.6, s * 8.2, 2.2), (-22.8, s * 8.2, 2.2), 2.6, "Engine" if flame else "Dark", 8, body))
    both(lambda s: slab([(-9, s * 7.6), (-9, s * 8.8), (-21, s * 9.6), (-21, s * 8.6)], 5.5, 13, "Green", 0.6))
    if flame:
        both(lambda s: tube((-24 - 9 * flame, s * 8.2, 2.2), (-23.4, s * 8.2, 2.2), 0.6, "FlameEdge", 6, body, 4))
        both(lambda s: tube((-24 - 4 * flame, s * 8.2, 2.8), (-23.2, s * 8.2, 2.8), 0.5, "FlameCore", 6, body, 3.6))


def ram(charge):
    global SCALE
    SCALE = 0.8
    clear()
    slab([(12, -14), (12, 14), (-4, 18), (-18, 15), (-22, 9), (-22, -9), (-18, -15), (-4, -18)], -6, 3, "Dark")
    slab([(10, -10), (10, 10), (-14, 11), (-19, 7), (-19, -7), (-14, -11)], 3, 8, "Iron", 0.82)
    # The prow: three plates, each of them a hammer. Red edge, so that the front cannot be mistaken.
    slab([(23, -11), (23, 11), (11, 15), (11, -15)], -8, 7, "Iron", 0.9)
    slab([(26, -9), (26, 9), (22, 11), (22, -11)], -6, 3, "Lamp" if charge else "Red")
    both(lambda s: slab([(20, s * 12), (15, s * 23), (2, s * 24), (6, s * 14)], -8, 5, "Iron", 0.92))
    both(lambda s: slab([(22.5, s * 12.5), (17.5, s * 23), (14.5, s * 23), (19.5, s * 12)], -6, 2.5, "Red"))
    both(lambda s: slab([(13, s * 15), (10, s * 21), (4, s * 21.5), (6.5, s * 15.5)], 4.6, 5.6, "Red"))
    both(lambda s: slab([(-2, s * 16), (-4, s * 22), (-15, s * 20), (-14, s * 14)], -5, 4, "Dark", 0.9))
    slab([(7, -3), (7, 3), (-3, 3.5), (-3, -3.5)], 8, 11, "Red", 0.8)
    slab([(5.5, -2), (5.5, 2), (3.4, 2), (3.4, -2)], 9, 11.6, "Lamp", 0.8)
    for x in (-7, -11, -15):
        slab([(x, -6), (x, 6), (x - 2, 6), (x - 2, -6)], 7, 9.4, "Dark")
    both(lambda s: tube((-26, s * 10, 0), (-14, s * 10, 0), 5.4, "Iron", 8, body, 0.9))
    both(lambda s: tube((-26.6, s * 10, 0), (-25.9, s * 10, 0), 3.8, "NavRed", 8, body))


def rock(seed, radius, material="Rock"):
    """Broken, not rolled: a lumpy ball with flat faces, and a few large planes where pieces came off."""
    clear()
    dice = random.Random(seed)
    shape = bmesh.new()
    bmesh.ops.create_icosphere(shape, subdivisions=3, radius=1)
    for vertex in shape.verts:
        at = vertex.co.normalized()
        lump = noise.noise(at * 1.3 + Vector((seed, 0, 0))) * 0.34 + noise.noise(at * 3.1 + Vector((0, seed, 0))) * 0.17
        vertex.co = at * radius * (1.0 + lump)
    for bite in range(9):
        z = dice.uniform(-0.8, 1)
        angle = dice.uniform(0, 2 * math.pi)
        flat = math.sqrt(1 - z * z)
        normal = (flat * math.cos(angle), flat * math.sin(angle), z)
        far = radius * dice.uniform(0.74, 0.92)
        parts = shape.verts[:] + shape.edges[:] + shape.faces[:]
        cut = bmesh.ops.bisect_plane(shape, geom=parts, plane_co=[n * far for n in normal], plane_no=normal, clear_outer=True)
        edges = [e for e in cut["geom_cut"] if isinstance(e, bmesh.types.BMEdge)]
        if edges:
            bmesh.ops.contextual_create(shape, geom=edges)
    bmesh.ops.triangulate(shape, faces=[f for f in shape.faces if len(f.verts) > 4])
    mesh = bpy.data.meshes.new("rock")
    shape.to_mesh(mesh)
    mesh.materials.append(bpy.data.materials[material])
    bpy.context.scene.collection.objects.link(bpy.data.objects.new("rock", mesh))


def draw(width, height, facing=0, facings=16):
    bpy.context.view_layer.update()
    return Rs.render(Rs.read_model(set(), NAMES), facing, facings, width, height, GLOWS)


# --- The frames. Everything below stands at a made-up place: these are pictures, not the game. ---

SPACE = (6, 8, 18)
PALE, DIM, CYAN, YELLOW, RED, GREEN, ORANGE = (232, 228, 214), (122, 128, 150), (96, 208, 232), (255, 206, 84), (240, 78, 66), (94, 214, 120), (242, 162, 60)
PANEL = (10, 13, 26)
SCANNER = (540, 302, 92, 50)  # Left, top, width, height.


def put(frame, data, x, y):
    """A sprite with its middle at x, y."""
    color = Rs.colorize(data, PALETTE)
    h, w = data.shape[:2]
    picture = Image.fromarray(color)
    frame.paste(picture, (x - w // 2, y - h // 2), picture)


def rect(frame, x0, y0, x1, y1, color):
    frame.paste(color, (x0, y0, x1, y1))


def write(frame, x, y, text, color, glyphs=BakeSprites.SMALL):
    for letter in text:
        if letter == " ":
            x += 3
            continue
        shape = BakeSprites.dots(glyphs[letter])
        for dy, dx in np.argwhere(shape):
            if 0 <= x + dx < 640 and 0 <= y + dy < 360:
                frame.putpixel((int(x + dx), int(y + dy)), color)
        x += shape.shape[1] + 1
    return x


def smooth(seed, cell, size=(360, 640)):
    return BakeSprites.gaussian_filter(np.random.default_rng(seed).normal(size=size), cell)


def sky(seed):
    """Stars in drifts with empty space between them, not an even sprinkle. Three tones, and one in a hundred is a small cross."""
    frame = Image.new("RGB", (640, 360), SPACE)
    drift = smooth(seed, (38, 70))
    drift = (drift - drift.min()) / np.ptp(drift)
    dice = np.random.default_rng(seed + 1)
    for _ in range(1500):
        x, y = int(dice.integers(1, 639)), int(dice.integers(1, 359))
        if dice.random() > drift[y, x] ** 3.2:
            continue
        depth = dice.random()
        color = (44, 50, 72) if depth < 0.62 else (92, 98, 120) if depth < 0.9 else (190, 188, 180)
        frame.putpixel((x, y), color)
        if depth > 0.985:
            for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                frame.putpixel((x + dx, y + dy), (70, 76, 100))
    return frame


def planet(frame, cx, cy, radius, seed=12):
    """Flat tones with a border of two pixels of dither between them. Rust and mauve: nobody may take it for Earth."""
    yy, xx = np.mgrid[0:360, 0:640]
    u, v = (xx - cx) / radius, (yy - cy) / radius
    q = u * u + v * v
    up = np.sqrt(np.clip(1 - q, 0, 1))
    light = -0.78 * u - 0.42 * v + 0.30 * up
    tone = np.clip((light + 0.12) * 3.9, 0, 3.99)
    near = tone - np.floor(tone)
    tone = np.where((near > 0.93) & ((xx + yy) % 2 == 0), tone + 0.08, tone).astype(int).clip(0, 3)
    land = smooth(seed, (11, 20)) + 0.6 * smooth(seed + 1, (4, 6)) * 0.4
    cloud = smooth(seed + 2, (2.5, 17))
    sea = np.array([(12, 10, 20), (38, 22, 38), (70, 38, 52), (104, 60, 66)])
    dry = np.array([(14, 11, 18), (50, 30, 34), (92, 58, 48), (136, 94, 66)])
    high = np.array([(18, 15, 26), (62, 48, 62), (112, 90, 98), (164, 138, 132)])
    color = np.where((land / land.std() > 0.35)[..., None], dry[tone], sea[tone])
    color = np.where((cloud / cloud.std() > 1.25)[..., None], high[tone], color)
    image = np.array(frame)
    image[q < 1] = color[q < 1]
    for outer, tint in ((1.0, (176, 112, 110)), (1.009, (74, 46, 62))):  # A thin air, only where the light falls.
        air = (q >= outer) & (q < outer + 2.4 / radius) & (light > -0.05)
        image[air] = tint
    return Image.fromarray(image)


def grid(frame, x, y):
    image = np.array(frame)
    yy, xx = np.mgrid[0:360, 0:640]
    far = np.hypot(xx - x, (yy - y) * 1.6)
    for side in (1, -1):
        line = (xx * side + 2 * yy) % 80 < 2
        image[line & (far < 170) & (xx % 2 == 0)] = (18, 32, 46)
    return Image.fromarray(image)


def brackets(frame, x0, y0, x1, y1, color, long=6):
    for x, y, dx, dy in ((x0, y0, 1, 1), (x1, y0, -1, 1), (x0, y1, 1, -1), (x1, y1, -1, -1)):
        for i in range(long):
            frame.putpixel((x + dx * i, y), color)
            frame.putpixel((x, y + dy * i), color)


def scanner(frame, blips):
    """A flat ellipse, as the grid lies. It shows only what the server has already told this player."""
    left, top, w, h = SCANNER
    yy, xx = np.mgrid[0:360, 0:640]
    u, v = (xx - left - w / 2 + 0.5) / (w / 2), (yy - top - h / 2 + 0.5) / (h / 2)
    q = u * u + v * v
    image = np.array(frame)
    image[q < 1] = (8, 18, 30)
    image[(q < 1) & (q > 0.90)] = (44, 104, 124)
    image[(np.abs(q - 0.30) < 0.035) & ((xx + yy) % 2 == 0)] = (24, 56, 72)
    frame = Image.fromarray(image)
    cx, cy = left + w // 2, top + h // 2
    rect(frame, cx, cy, cx + 1, cy + 1, PALE)
    rect(frame, cx - 1, cy + 1, cx + 2, cy + 2, PALE)
    shapes = {"foe": ["1.1", ".1.", "1.1"], "rock": ["1"], "home": ["111", "1.1", "111"], "goal": [".1.", "1.1", ".1."], "unknown": ["1"]}
    colors = {"foe": RED, "rock": (70, 82, 98), "home": GREEN, "goal": YELLOW, "unknown": CYAN}
    for kind, dx, dy in blips:
        for j, row in enumerate(shapes[kind]):
            for i, dot in enumerate(row):
                if dot == "1":
                    frame.putpixel((cx + dx + i - len(row) // 2, cy + dy + j - len(shapes[kind]) // 2), colors[kind])
    return frame


def bar(frame, x, y, width, part, color, height=3):
    rect(frame, x, y, x + width, y + height, (30, 34, 54))
    rect(frame, x, y, x + round(width * part), y + height, color)


def condition(frame, x, y, shield, hull, heat):
    """Lower left: words beside the bars, so that color is never the only sign."""
    rect(frame, x, y, x + 100, y + 32, PANEL)
    for i, (word, part, color) in enumerate((("Shield", shield, CYAN), ("Hull", hull, GREEN), ("Heat", heat, ORANGE))):
        write(frame, x + 5, y + 4 + i * 9, word, PALE)
        bar(frame, x + 34, y + 5 + i * 9, 60, part, color)


def abilities(frame, active=0, ready=(1, 1, 1, 1, 1)):
    """Five places of 24 pixels, with the icons of today. The line under a place fills while it cools down."""
    x, y = 250, 322
    icons = [np.array([[dot != "." for dot in row] for row in rows.split()]) for rows in BakeSprites.ABILITIES]
    for i, (key, word) in enumerate((("1", "Attack"), ("2", "Lance"), ("3", "Burner"), ("4", "Vent"), ("E", "Jam"))):
        left = x + i * 28 + (6 if i == 4 else 0)
        rect(frame, left, y, left + 24, y + 24, PANEL)
        edge = YELLOW if i == active else (58, 66, 92) if ready[i] >= 1 else (34, 38, 58)
        for a in range(24):
            for px, py in ((left + a, y), (left + a, y + 23), (left, y + a), (left + 23, y + a)):
                frame.putpixel((px, py), edge)
        icon = icons[i]
        for dy, dx in np.argwhere(icon):
            frame.putpixel((int(left + 4 + dx), int(y + 4 + dy)), PALE if ready[i] >= 1 else (70, 76, 100))
        write(frame, left + 2, y + 2, key, YELLOW)
        if ready[i] < 1:
            bar(frame, left + 2, y + 20, 20, ready[i], PALE, 2)
        write(frame, left + 1, y + 27, word, DIM)


def flash(frame, x, y, radius, seed):
    """An impact: a hard star of two tones and sparks that fly off in one direction. No soft edge."""
    dice = random.Random(seed)
    for i in range(-radius, radius + 1):
        for px, py in ((x + i, y), (x, y + i // 2), (x + i // 2, y + i // 2), (x + i // 2, y - i // 2)):
            frame.putpixel((px, py), (255, 236, 190) if abs(i) < radius * 0.6 else ORANGE)
    rect(frame, x - 2, y - 1, x + 3, y + 2, (255, 250, 236))
    for _ in range(14):
        far, turn = dice.uniform(radius, radius * 2.6), dice.uniform(2.2, 4.1)
        px, py = round(x + far * math.cos(turn)), round(y - far * math.sin(turn) * 0.6)
        rect(frame, px, py, px + 2, py + 1, ORANGE if far < radius * 1.8 else (150, 70, 46))


def tracer(frame, a, b, color, core):
    steps = max(abs(b[0] - a[0]), abs(b[1] - a[1]))
    for i in range(steps):
        x, y = a[0] + (b[0] - a[0]) * i // steps, a[1] + (b[1] - a[1]) * i // steps
        frame.putpixel((x, y), core)
        frame.putpixel((x, y + 1), color)


def main():
    OUT.mkdir(parents=True, exist_ok=True)
    stations = []
    for state in range(3):
        station(state)
        stations.append(draw(256, 208, 0, 1))
    wrens, rams = {}, {}
    for flame in (0, 1, 2):
        wren(flame)
        wrens[flame] = [draw(112, 80, f) for f in range(16)]
    for charge in (0, 1):
        ram(charge)
        rams[charge] = [draw(104, 80, f) for f in range(16)]
    rocks = []
    for seed, size in ((3, 26), (8, 26), (11, 17), (5, 17), (21, 9), (14, 9)):
        rock(seed, size)
        rocks.append(draw(96, 96, 0, 1))

    # Home.
    frame = planet(sky(31), 628, 424, 214)
    put(frame, rocks[2], 78, 92)
    put(frame, rocks[4], 118, 128)
    put(frame, rocks[5], 560, 66)
    clean = frame.copy()
    put(clean, stations[2], 320, 128)
    put(clean, wrens[2][10], 318, 236)
    clean.save(OUT / "concept-home-clean.png")
    hud = clean.copy()
    write(hud, 8, 8, "Bring the parts home", YELLOW, BakeSprites.LARGE)
    write(hud, 8, 20, "Slow down and hold F in the hangar mouth", PALE)
    condition(hud, 6, 322, 1, 0.86, 0.1)
    abilities(hud)
    hud = scanner(hud, [("home", 0, -9), ("rock", -24, -12), ("rock", -20, -8), ("rock", 22, -14), ("unknown", 30, 6)])
    hud.save(OUT / "concept-home.png")

    # A fight in the belt.
    frame = sky(77)
    frame = planet(frame, 48, 452, 190, 40)
    frame = grid(frame, 300, 200)
    for index, x, y in ((0, 452, 92), (1, 566, 232), (2, 150, 118), (3, 236, 62), (4, 190, 160), (5, 402, 276), (4, 520, 40)):
        put(frame, rocks[index], x, y)
    tracer(frame, (326, 178), (408, 146), (36, 120, 170), (150, 232, 250))
    put(frame, wrens[2][14], 290, 196)
    put(frame, rams[1][3], 428, 148)
    flash(frame, 408, 150, 6, 4)
    brackets(frame, 392, 120, 466, 174, RED)
    write(frame, 396, 110, "Ram 7", PALE)
    bar(frame, 396, 117, 66, 0.55, RED, 2)
    write(frame, 396, 178, "Charges", ORANGE)
    bar(frame, 430, 179, 32, 0.7, ORANGE)
    write(frame, 8, 8, "Destroy the Raiders 1/3", YELLOW, BakeSprites.LARGE)
    frame = scanner(frame, [("foe", 20, -10), ("foe", 30, 8), ("rock", 22, -14), ("rock", -18, -9), ("rock", 34, 4), ("home", -30, 12)])
    abilities(frame, 0, (1, 0.6, 1, 1, 1))
    corner = frame.copy()
    condition(corner, 6, 322, 0.7, 0.9, 0.45)
    corner.save(OUT / "concept-fight-bars-in-corner.png")
    for i, (part, color) in enumerate(((0.7, CYAN), (0.9, GREEN), (0.45, ORANGE))):
        bar(frame, 270, 226 + i * 4, 40, part, color, 2)
    frame.save(OUT / "concept-fight-bars-at-ship.png")

    # The sheets.
    sheet = Image.new("RGB", (640, 190), SPACE)
    for state, name in enumerate(("Abandoned", "Restored", "Supplied")):
        put(sheet, stations[state], 107 + state * 213, 92)
        write(sheet, 90 + state * 213, 178, name, PALE)
    sheet.save(OUT / "concept-station-states.png")
    sheet = Image.new("RGB", (900, 340), SPACE)
    for row, (pictures, width) in enumerate(((wrens[0], 112), (wrens[2], 112), (rams[0], 112), (rams[1], 112))):
        for f in range(8):
            put(sheet, pictures[f * 2], 56 + f * width, 42 + row * 84)
    sheet.save(OUT / "concept-ships.png")
    for name, pictures in (("station", stations), ("wren", wrens[0]), ("ram", rams[0]), ("rock", rocks)):
        size = [(int(np.ptp(np.where(p[..., 0] > 0)[1]) + 1), int(np.ptp(np.where(p[..., 0] > 0)[0]) + 1)) for p in pictures]
        print(name, size)


if __name__ == "__main__":
    main()
