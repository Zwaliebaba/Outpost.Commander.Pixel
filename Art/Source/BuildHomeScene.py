#!/usr/bin/env python3
"""Builds the models of the home scene: the station, the Wren with what can be fitted on it, the Ram, the rocks and the wreck.

    pip install "bpy==5.2.*"
    python Art/Source/BuildHomeScene.py [Outpost Wren Ram Rock Wreck]
    python Tools/RenderSprites.py Art/<Object>.blend      (for each of them, and after Ram or Rock also Tools/PaintOwnShips.py)

It writes Art/<Object>.blend over what is there. Whoever prefers to go on by hand in Blender can: then the .blend is the source, and this
file is how it began. The shapes are those of Design/VisualTransformation/Concept/DrawConcept.py, which Stefan approved.

Things that never turn are modelled as they are seen: u to the right on the screen, v toward the viewer, z up. One u is 1.41 pixels, one v
is 0.71 and one z is 1.22. Ships have their nose along +X and their left wing along +Y, and one unit is one pixel of the X axis.
"""
import json
import math
import random
import sys
from pathlib import Path

import bpy
import bmesh  # After bpy, which brings it.
import numpy as np
from mathutils import Vector, noise

ART = Path(__file__).resolve().parent.parent
PALETTE = json.loads((ART / "Palette.json").read_text(encoding="utf-8"))
frames = []  # The collections that new parts go into. Empty: the part is in every picture.


# --- The file. ---

def add_materials():
    """One for each row of the palette. Blender does not store the ones that nothing uses, so a file that is opened needs this too."""
    for row in PALETTE:
        if row["name"] in bpy.data.materials:
            continue
        material = bpy.data.materials.new(row["name"])
        color = row["colors"][3]
        material.diffuse_color = tuple(int(color[i : i + 2], 16) / 255 for i in (1, 3, 5)) + (1,)


def begin(width, height, facings):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.save_version = 0
    add_materials()
    scene = bpy.context.scene
    if facings != 16:
        scene["facings"] = facings
    scene.render.resolution_x, scene.render.resolution_y = width, height
    collection("Hull")


def collection(name):
    if name not in bpy.data.collections:
        bpy.context.scene.collection.children.link(bpy.data.collections.new(name))
    return bpy.data.collections[name]


class only:
    """Parts that are made inside this are in these rows of pictures alone."""

    def __init__(self, *names):
        self.names = names

    def __enter__(self):
        frames[:] = self.names

    def __exit__(self, *_):
        frames.clear()


def save(name):
    bpy.ops.wm.save_as_mainfile(filepath=str(ART / f"{name}.blend"), compress=True)


# --- Shapes. ---

def link(mesh, material, name):
    mesh.materials.append(bpy.data.materials[material])
    part = bpy.data.objects.new(name, mesh)
    for target in frames or ["Hull"]:
        collection(target).objects.link(part)


def add(vertices, faces, material, name="Part"):
    mesh = bpy.data.meshes.new(name)
    mesh.from_pydata(vertices, [], faces)
    shape = bmesh.new()
    shape.from_mesh(mesh)
    bmesh.ops.recalc_face_normals(shape, faces=shape.faces)
    shape.to_mesh(mesh)
    shape.free()
    link(mesh, material, name)


def uv(u, v, z):
    return ((u + v) / math.sqrt(2), (u - v) / math.sqrt(2), z)


def prism(outline, low, high, material, place=uv, top=1.0, name="Part"):
    """An outline in two axes pulled up from low to high. `top` scales the upper outline around its middle."""
    n = len(outline)
    mu, mv = sum(p[0] for p in outline) / n, sum(p[1] for p in outline) / n
    upper = [(mu + (u - mu) * top, mv + (v - mv) * top) for u, v in outline]
    add([place(u, v, low) for u, v in outline] + [place(u, v, high) for u, v in upper],
        [tuple(range(n))[::-1], tuple(range(n, 2 * n))] + [(i, (i + 1) % n, n + (i + 1) % n, n + i) for i in range(n)], material, name)


def box(u0, u1, v0, v1, z0, z1, material, place=uv, top=1.0, name="Part"):
    prism([(u0, v0), (u1, v0), (u1, v1), (u0, v1)], z0, z1, material, place, top, name)


def ring(u, v, radius, sides, turn=0.5):
    return [(u + radius * math.cos(2 * math.pi * (i + turn) / sides), v + radius * math.sin(2 * math.pi * (i + turn) / sides))
            for i in range(sides)]


def drum(u, v, radius, z0, z1, material, sides=12, top=1.0, place=uv, name="Part"):
    prism(ring(u, v, radius, sides), z0, z1, material, place, top, name)


def tube(a, b, radius, material, sides=8, place=uv, end=1.0, name="Part"):
    """A pipe from a to b."""
    a, b = np.array(a, float), np.array(b, float)
    along = (b - a) / np.linalg.norm(b - a)
    side = np.cross(along, (0, 0, 1) if abs(along[2]) < 0.9 else (1, 0, 0))
    side /= np.linalg.norm(side)
    over = np.cross(along, side)
    around = [math.cos(2 * math.pi * (i + 0.5) / sides) * side + math.sin(2 * math.pi * (i + 0.5) / sides) * over for i in range(sides)]
    add([place(*(a + radius * r)) for r in around] + [place(*(b + radius * end * r)) for r in around],
        [tuple(range(sides))[::-1], tuple(range(sides, 2 * sides))]
        + [(i, (i + 1) % sides, sides + (i + 1) % sides, sides + i) for i in range(sides)], material, name)


# --- The station. ---

RESTORED, ABANDONED, SUPPLIED, RESTORED_DARK, SUPPLIED_DARK, FIRST_LAMP, HANGAR, WINDOW, RED_LAMP, RED_HANGAR, UNFOLDING = STATION_FRAMES = [
    "Frame 01 Restored", "Frame 02 Abandoned", "Frame 03 Supplied", "Frame 04 Restored beacon dark", "Frame 05 Supplied beacon dark",
    "Frame 06 Full power first lamp", "Frame 07 Full power hangar lights", "Frame 08 Full power window", "Frame 09 Emergency first lamp",
    "Frame 10 Emergency hangar", "Frame 11 Unfolding"]  # In the order of OutpostFrame in GameApp/GameTextures.h.
AS_RESTORED = {RESTORED, RESTORED_DARK}
AS_SUPPLIED = {SUPPLIED, SUPPLIED_DARK}
WHOLE = AS_RESTORED | AS_SUPPLIED
FOLDED = {ABANDONED, RED_LAMP, RED_HANGAR, FIRST_LAMP, HANGAR, WINDOW}  # As the motors left it when the power went out.


def station():
    """What is lit and what has moved follows from the frame. The body is the same in all of them.

    The first ten frames are two outlines: folded and whole. The game goes from one to the other by way of the eleventh.
    """
    begin(256, 208, 1)
    for name in STATION_FRAMES:
        collection(name)

    def lamp(shown, make):
        """`shown` says for which frames which material. What is not named there is dark glass."""
        left = set(STATION_FRAMES)
        for names, material in shown:
            names = set(names) & left
            if not names:
                continue
            with only(*[name for name in STATION_FRAMES if name in names]):
                make(material)
            left -= names
        if left:
            with only(*[name for name in STATION_FRAMES if name in left]):
                make("Dark")

    # The habitation drum: two decks, a belt of windows, a cupola. The keel under it says that nothing stands on ground.
    drum(0, -14, 15, -30, -14, "Dark", top=1.6, name="Keel")
    drum(0, -14, 29, -14, -7, "Iron")
    drum(0, -14, 31, -7, 2, "Hull", name="Lower deck")
    drum(0, -14, 29.6, 2, 6, "Dark")
    for i in range(24):
        angle = 2 * math.pi * (i + 0.5) / 24
        if math.sin(angle) < -0.2:
            continue
        u, v = 29.5 * math.cos(angle), 29.5 * math.sin(angle)
        early = i % 5 == 2  # These come on first, when the power returns.
        home = i % 3 != 1 and i % 7 != 0  # Someone is at home, and not behind every window.
        shown = [(AS_SUPPLIED, "Amber"), (AS_RESTORED | ({WINDOW, UNFOLDING} if early else {UNFOLDING}) if home else set(), "Amber")]
        lamp(shown, lambda m: tube((u * 0.97, -14 + v * 0.97, 4), (u * 1.005, -14 + v * 1.005, 4), 1.9, m, 4, name="Window"))
    drum(0, -14, 31, 6, 9, "Hull", top=0.93, name="Upper deck")
    drum(0, -14, 23, 9, 11, "Green")
    drum(0, -14, 21.5, 11, 16, "Hull", top=0.86)
    drum(0, -14, 11, 16, 21, "Dark", 8)
    for i in range(8):
        angle = 2 * math.pi * i / 8
        if math.sin(angle) > -0.2:
            u, v = 10.6 * math.cos(angle), 10.6 * math.sin(angle)
            lamp([(WHOLE | {UNFOLDING, WINDOW}, "Amber")],
                 lambda m: tube((u * 0.9, -14 + v * 0.9, 18.6), (u, -14 + v, 18.6), 1.5, m, 4, name="Cupola window"))
    drum(0, -14, 11.5, 21, 24, "Hull", 8, top=0.6, name="Cupola")
    for u, v, turn in ((-22, 3, 0.2), (-16, 7, -0.3)):  # Plates that were patched in a hurry, and never painted.
        prism([(u - 3, v - 1.5 + turn), (u + 3, v - 1.5 - turn), (u + 3, v + 1.5), (u - 3, v + 1.5)], 7, 9.5, "Iron", name="Patch")

    # The hangar hangs under the front of the drum: a hall with an open mouth, and two arms a ship slides in between.
    wide, mouth = 32, 28  # Half widths. The mouth is 2 * 28 * 1.41 = 79 pixels wide, and the Wren 66 to 72.
    box(-wide, wide, 6, 12, -27, -6, "Hull", name="Hangar back")
    box(-wide, wide, 8, 33, -28, -25, "Iron", name="Hangar deck")
    for side in (-1, 1):
        box(*sorted((side * mouth, side * wide)), 8, 31, -25, -6, "Hull", name="Hangar wall")
    box(-wide, wide, 8, 28, -9, -5, "Hull", name="Hangar roof")
    box(-wide, wide, 27.9, 28.6, -7.4, -6.2, "Green")
    lit = WHOLE | {UNFOLDING, WINDOW, HANGAR}
    emergency = {RED_HANGAR, FIRST_LAMP}
    lamp([(lit, "AmberDim"), (emergency, "Red")], lambda m: box(-mouth, mouth, 11, 13.5, -25, -9, m, name="Hangar back wall"))
    lamp([(lit, "AmberDim"), (emergency, "Red")], lambda m: box(-mouth, mouth, 14, 19, -25, -24.6, m, name="Light on the deck"))
    for i, u in enumerate((-21, -10.5, 0, 10.5, 21)):
        names = AS_SUPPLIED | (lit if i in (1, 2, 3) else set())
        if i == 1:
            names = names | {FIRST_LAMP}
        lamp([(names, "Amber")], lambda m: box(u - 3.6, u + 3.6, 13.5, 14, -22, -13, m, name="Hangar window"))
    for v in (22, 27, 32):
        lamp([(lit, "Lamp")], lambda m: box(-1, 1, v - 1.2, v + 1.2, -25, -24.4, m, name="Deck lamp"))
        for u in (-22, 22):
            lamp([(AS_SUPPLIED, "Lamp")], lambda m: box(u - 1, u + 1, v - 1.2, v + 1.2, -25, -24.4, m, name="Deck lamp"))
    # Two lamps beside the mouth. Red is paint that takes light here, and nothing that glows: emergency lamps show that something is wrong.
    for side, red in ((-1, {RED_LAMP, RED_HANGAR}), (1, {RED_HANGAR, FIRST_LAMP})):
        lamp([(red, "Red"), (lit | ({FIRST_LAMP} if side < 0 else set()), "Lamp")],
             lambda m: box(*sorted((side * (mouth + 0.8), side * (wide - 0.8))), 31, 31.8, -17, -10, m, name="Hangar lamp"))
    with only(*[name for name in STATION_FRAMES if name in FOLDED]):  # The shutter hangs half down, in pieces.
        for u, drop in ((-27, 9), (-9, 4), (9, 13)):
            box(u, u + 17, 27, 27.8, -9 - drop, -9, "Iron", name="Shutter")
        box(8, 14, 27.6, 27.9, -19, -13, "Dark", name="Hole")
    for side in (-1, 1):
        arm = sorted((side * (mouth + 0.5), side * (wide + 1)))
        box(*arm, 31, 55, -22.5, -21, "Dark", name="Arm")
        box(*arm, 31, 54, -21, -19, "Hull", name="Arm")
        for i, v in enumerate((36, 43, 50)):
            lamp([(AS_SUPPLIED | (WHOLE if i != 1 else set()), "Lamp")],
                 lambda m: box(*sorted((side * (mouth + 0.3), side * (mouth + 3))), v - 1.2, v + 1.2, -19, -16.6, m, name="Arm lamp"))
        lamp([(WHOLE, "NavGreen" if side > 0 else "NavRed")], lambda m: box(*arm, 54, 56, -21.5, -18, m, name="Arm end"))
    for u in (-19, 19):
        box(u - 7, u + 7, 14, 24, -5, -3.6, "Iron", top=0.85)
    drum(0, 17, 6, -5, -3, "Green", 8)
    drum(0, 17, 4, -3, -2.2, "Hull", 8)

    # Left: the workshop, an eight-sided module behind a short corridor, with its tanks.
    tube((-26, -16, -2), (-44, -16, -2), 5, "Iron", name="Corridor")
    tube((-35, -16, -2), (-38, -16, -2), 6.6, "Hull", name="Collar")
    drum(-53, -16, 15, -14, -9, "Dark", 8)
    drum(-53, -16, 16, -9, 6, "Hull", 8, name="Workshop")
    drum(-53, -16, 13.5, 6, 9, "Iron", 8)
    drum(-53, -16, 12, 9, 12, "Hull", 8, top=0.8)
    for i, u in enumerate((-60, -55, -50)):
        lamp([(AS_SUPPLIED, "Amber"), (AS_RESTORED if i == 1 else set(), "AmberDim")],
             lambda m: box(u - 1.5, u + 1.5, -2, -0.4, -2, 3, m, name="Workshop window"))
    box(-58.5, -47.5, -1.5, -0.6, -6.5, -4.5, "Green")
    for i, v in enumerate((-37, -44)):
        tube((-62, v, -2), (-40, v, -2), 5.4, "Iron" if i else "Hull", 10, name="Tank")
        tube((-56, v, -2), (-53, v, -2), 5.8, "Dark", 10)
    lamp([(AS_SUPPLIED, "Amber")], lambda m: box(-57, -49, -19, -13, 11.5, 12.6, m, name="Workshop skylight"))

    # Right: power. A smaller module, and two radiators at an angle to each other that are folded away without power.
    tube((26, -16, -2), (44, -16, -2), 4, "Iron", name="Corridor")
    tube((33, -16, -2), (36, -16, -2), 5.6, "Hull", name="Collar")
    drum(50, -16, 11, -12, 5, "Hull", 6, name="Power")
    drum(50, -16, 8, 5, 10, "Dark", 6)
    lamp([(AS_SUPPLIED, "Amber")], lambda m: box(46, 54, -7.2, -6, -1, 2, m, name="Power window"))
    sides = [(0, 1, 2, 3), (7, 6, 5, 4), (0, 4, 5, 1), (1, 5, 6, 2), (2, 6, 7, 3), (3, 7, 4, 0)]

    def plates(v, count, drop):
        """Dark plates with a pale frame. Two long shapes, and not a raster of small ones."""
        for part in range(count):
            u, low = 57 + part * 7, -drop * part
            plate = lambda a, b, c, d, z: [uv(a, c, z + 9), uv(b, c, z + 9), uv(b, d, z), uv(a, d, z)]
            add(plate(u, u + 6, v - 8, v + 8, low) + plate(u, u + 6, v - 8, v + 8, low - 1), sides, "Hull", "Radiator frame")
            add(plate(u + 1.3, u + 4.7, v - 6.4, v + 6.4, low + 0.9) + plate(u + 1.3, u + 4.7, v - 6.4, v + 6.4, low), sides, "Dark", "Radiator")

    for v in (-27, -5):
        tube((54, -16, 0), (60, v, 0), 1.5, "Iron", 6)
    with only(*[name for name in STATION_FRAMES if name in WHOLE]):
        plates(-27, 2, 0)
        plates(-5, 2, 0)
    with only(UNFOLDING):
        plates(-27, 2, 2)
        plates(-5, 2, 5)
    with only(*[name for name in STATION_FRAMES if name in FOLDED]):
        plates(-27, 1, 0)
        plates(-5, 1, 0)

    # Behind: the mast. The dish of the long range radio is a picture of its own, because it turns (TextureId::RadarDish).
    for shown, height in ((FOLDED, 30), ({UNFOLDING}, 37), (WHOLE, 44)):
        with only(*[name for name in STATION_FRAMES if name in shown]):
            tube((-9, -32, 9), (-9, -32, height), 1.3, "Iron", 6, name="Mast")
            tube((-15, -32, 27), (-3, -32, 27), 0.9, "Iron", 6, name="Yard")
            if height > 30:
                tube((-14, -32, height - 7), (-4, -32, height - 7), 0.9, "Iron", 6, name="Yard")
    lamp_at = lambda height, m: drum(-9, -32, 1.8, height, height + 3, m, 6, name="Beacon")
    with only(RESTORED, SUPPLIED):
        lamp_at(44, "NavRed")
    with only(RESTORED_DARK, SUPPLIED_DARK):
        lamp_at(44, "Dark")
    with only(UNFOLDING):
        lamp_at(37, "Dark")
    drum(16, -31, 5, 8, 11, "Iron", 8, name="Mount of the dish")
    with only(SUPPLIED, SUPPLIED_DARK):  # There are goods. They hang on the left arm, where a freighter left them.
        for v, material in ((34, "Green"), (41, "Hull"), (48, "Green")):
            box(-wide - 9, -wide - 2, v - 3, v + 3, -25, -19, material, name="Crate")
            box(-wide - 6.3, -wide - 4.7, v - 3.3, v + 3.3, -25.2, -18.6, "Dark", name="Strap")
    save("Outpost")


# --- The ships. ---

SHIP_FRAMES = ["Frame 01 Idle", "Frame 02 Small flame", "Frame 03 Full flame", "Frame 04 Idle position lights",
               "Frame 05 Small flame position lights", "Frame 06 Full flame position lights"]
scale = 1.0


def body(x, y, z):
    return (x * scale, y * scale, z * scale)


def both(make):
    for side in (-1, 1):
        make(side)


def slab(points, z0, z1, material, top=1.0, name="Plate"):
    prism(points, z0, z1, material, body, top, name)


def engines_and_lamps(engine, lamp):
    """`engine(flame)` and `lamp(material)` for each of the six rows: three flames, and the lamps off and then on."""
    for name in SHIP_FRAMES:
        collection(name)
    for flame in range(3):
        with only(SHIP_FRAMES[flame], SHIP_FRAMES[flame + 3]):
            engine(flame)
    with only(*SHIP_FRAMES[:3]):
        lamp("Dark")
    with only(*SHIP_FRAMES[3:]):
        lamp("FlameCore")


def wren():
    global scale
    scale = 0.89
    begin(112, 80, 16)
    spine = [(25, 2, 0.4, 2.2), (15, 4.2, -1.2, 4.6), (2, 6, -2.2, 7), (-12, 6, -2.2, 7), (-19, 4, -1.5, 5.5)]
    vertices, faces = [], []
    for x, w, low, high in spine:
        vertices += [body(*p) for p in ((x, -w, low + 1), (x, -w * 0.9, high - 2), (x, -w * 0.45, high), (x, w * 0.45, high),
                                        (x, w * 0.9, high - 2), (x, w, low + 1), (x, 0, low))]
    for i in range(len(spine) - 1):
        for k in range(7):
            a, b = i * 7 + k, i * 7 + (k + 1) % 7
            faces.append((a, b, b + 7, a + 7))
    add(vertices, faces + [tuple(range(7)), tuple(range(28, 35))[::-1]], "Hull", "Body")
    tube((25, 0, 1.3), (30, 0, 1), 1.7, "Green", 6, body, 0.3, "Nose")
    slab([(14, -2), (14, 2), (5, 2.8), (1, 2), (1, -2), (5, -2.8)], 4.6, 8.6, "Glass", 0.55, "Canopy")
    both(lambda s: slab([(13, s * 5), (-8, s * 23), (-16, s * 23), (-15, s * 5)], -0.8, 1.2, "Hull", name="Wing"))
    both(lambda s: slab([(3.5, s * 12), (-3.5, s * 18.5), (-16, s * 18.5), (-16, s * 12)], 1.2, 1.7, "Green", name="Wing stripe"))
    both(lambda s: tube((-15, s * 22, 0.4), (-1, s * 22, 0.4), 1.9, "Iron", 6, body, name="Gun"))
    both(lambda s: tube((-1, s * 22, 0.4), (6, s * 22, 0.4), 1, "Dark", 6, body, name="Gun barrel"))
    both(lambda s: slab([(-9, s * 20.8), (-9, s * 23.4), (-12.6, s * 23.4), (-12.6, s * 20.8)], 1.6, 3.6, "NavGreen", name="Wingtip lamp"))
    both(lambda s: tube((-20, s * 8.2, 2.2), (-4, s * 8.2, 2.2), 4, "Hull", 8, body, 0.8, "Engine"))
    both(lambda s: tube((-23, s * 8.2, 2.2), (-20, s * 8.2, 2.2), 3.4, "Dark", 8, body, name="Nozzle"))
    both(lambda s: slab([(-9, s * 7.6), (-9, s * 8.8), (-21, s * 9.6), (-21, s * 8.6)], 5.5, 13, "Green", 0.6, "Fin"))

    def engine(flame):
        both(lambda s: tube((-23.6, s * 8.2, 2.2), (-22.8, s * 8.2, 2.2), 2.6, "Engine" if flame else "Glass", 8, body, name="Engine glow"))
        if flame:
            both(lambda s: tube((-29 - 4.5 * flame, s * 8.2, 2.2), (-23.4, s * 8.2, 2.2), 0.7, "FlameEdge", 6, body, 4, "Flame"))
            both(lambda s: tube((-27 - 3 * flame, s * 8.2, 3.4), (-23.2, s * 8.2, 3.4), 0.7, "FlameCore", 6, body, 3, "Flame"))

    engines_and_lamps(engine, lambda m: both(
        lambda s: slab([(-12.4, s * 14), (-12.4, s * 16.6), (-15.4, s * 16.6), (-15.4, s * 14)], 1.7, 2.3, m, name="Position lamp")))

    # What can be put on it. Small, and in the colors of the ship: Stefan, 1 January. In the order of FindKind.
    with only("Fit 1 Focused scanner"):
        tube((20, 0, 1.4), (21.4, 0, 1.4), 3.9, "Dark", 8, body, name="Scanner collar")
        tube((21.4, 0, 1.4), (26.5, 0, 1.3), 3.2, "Glass", 8, body, 0.7, "Scanner glass")
    with only("Fit 2 Prow plate"):
        slab([(25, -2.8), (25, 2.8), (13, 6.4), (13, -6.4)], -1.8, 5.6, "Iron", 0.84, "Prow plate")
        slab([(28.5, -1.4), (28.5, 1.4), (25, 2.9), (25, -2.9)], -0.9, 4, "Hull", 0.8, "Prow plate tip")
    with only("Fit 3 Short cannon"):
        both(lambda s: tube((8, s * 5.6, 1.8), (19, s * 5.6, 1.8), 2, "Dark", 8, body, name="Short cannon barrel"))
        both(lambda s: tube((19, s * 5.6, 1.8), (22.4, s * 5.6, 1.8), 2.7, "Iron", 8, body, name="Short cannon muzzle"))
    with only("Fit 4 Heat radiator"):
        for i, x in enumerate((-15.5, -11.6, -7.7)):
            both(lambda s: tube((x, s * 8.2, 2.2), (x + 1.5, s * 8.2, 2.2), 4.9, "Red" if i == 1 else "Dark", 8, body, name="Radiator slat"))
    with only("Fit 5 Deep shield"):
        both(lambda s: tube((-11, s * 8.2, 2.2), (-8, s * 8.2, 2.2), 5.2, "Glass", 10, body, name="Deep shield ring"))
    with only("Fit 6 Afterburner"):
        tube((-22.5, 0, 2), (-18, 0, 2), 3.4, "Dark", 8, body, name="Afterburner can")
        tube((-23.6, 0, 2), (-22.4, 0, 2), 2.3, "Engine", 8, body, name="Afterburner mouth")
    with only("Fit 7 Heat store"):
        both(lambda s: tube((-14, s * 8.2, 2.6), (-7, s * 8.2, 2.6), 4.8, "Hull", 8, body, name="Heat store tank"))
        both(lambda s: tube((-11.5, s * 8.2, 2.6), (-9.6, s * 8.2, 2.6), 5.2, "Dark", 8, body, name="Heat store strap"))
    save("Wren")


def ram():
    """Three plates at the front, each of them a hammer. Its plates are Iron, so that Tools/PaintOwnShips.py can make them ours."""
    global scale
    scale = 0.8
    begin(104, 80, 16)
    slab([(12, -14), (12, 14), (-4, 18), (-18, 15), (-22, 9), (-22, -9), (-18, -15), (-4, -18)], -6, 3, "Dark", name="Body")
    slab([(10, -10), (10, 10), (-14, 11), (-19, 7), (-19, -7), (-14, -11)], 3, 8, "Iron", 0.82, "Back")
    slab([(23, -11), (23, 11), (11, 15), (11, -15)], -8, 7, "Iron", 0.9, "Prow plate")
    slab([(26, -9), (26, 9), (22, 11), (22, -11)], -6, 3, "Red", name="Prow edge")
    both(lambda s: slab([(20, s * 12), (15, s * 23), (2, s * 24), (6, s * 14)], -8, 5, "Iron", 0.92, "Side plate"))
    both(lambda s: slab([(22.5, s * 12.5), (17.5, s * 23), (14.5, s * 23), (19.5, s * 12)], -6, 2.5, "Red", name="Side edge"))
    both(lambda s: slab([(13, s * 15), (10, s * 21), (4, s * 21.5), (6.5, s * 15.5)], 4.6, 5.6, "Red", name="Mark"))
    both(lambda s: slab([(-2, s * 16), (-4, s * 22), (-15, s * 20), (-14, s * 14)], -5, 4, "Dark", 0.9, "Tail plate"))
    both(lambda s: slab([(-8, s * 17), (-8, s * 19.5), (-11, s * 19.3), (-11, s * 16.8)], 4, 6, "NavRed", name="Lamp"))
    slab([(7, -3), (7, 3), (-3, 3.5), (-3, -3.5)], 8, 11, "Red", 0.8, "Head")
    slab([(5.5, -2), (5.5, 2), (3.4, 2), (3.4, -2)], 9, 11.6, "Lamp", 0.8, "Eye")
    for x in (-7, -11, -15):
        slab([(x, -6), (x, 6), (x - 2, 6), (x - 2, -6)], 7, 9.4, "Dark", name="Rib")
    both(lambda s: tube((-26, s * 10, 0), (-14, s * 10, 0), 5.4, "Iron", 8, body, 0.9, "Engine"))

    def engine(flame):
        both(lambda s: tube((-26.6, s * 10, 0), (-25.9, s * 10, 0), 3.8, "Engine" if flame else "Dark", 8, body, name="Engine glow"))
        if flame:
            both(lambda s: tube((-33 - 5 * flame, s * 10, 1), (-26.4, s * 10, 1), 0.7, "FlameEdge", 6, body, 5, "Flame"))
            both(lambda s: tube((-30 - 3 * flame, s * 10, 2), (-26.2, s * 10, 2), 0.7, "FlameCore", 6, body, 4.4, "Flame"))

    engines_and_lamps(engine, lambda m: both(
        lambda s: slab([(-13, s * 6.5), (-13, s * 9), (-16, s * 8.4), (-16, s * 6)], 7.6, 8.8, m, name="Position lamp")))
    save("Ram")


# --- The rocks. ---

def rock(seed, radius):
    """Broken, not rolled: a lumpy ball with flat faces, and a few large planes where pieces came off."""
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
    # A break is not as flat as a cut: small steps on it, so that no side of a large rock is one color.
    bmesh.ops.triangulate(shape, faces=shape.faces[:])
    for _ in range(3):
        long = [e for e in shape.edges if e.calc_length() > max(radius * 0.3, 5)]
        if long:
            bmesh.ops.subdivide_edges(shape, edges=long, cuts=1)
            bmesh.ops.triangulate(shape, faces=shape.faces[:])
    for vertex in shape.verts:
        at = vertex.co / radius
        vertex.co += vertex.co.normalized() * noise.noise(at * 3.4 + Vector((seed, seed, 0))) * radius * 0.11
    mesh = bpy.data.meshes.new("Rock")
    shape.to_mesh(mesh)
    shape.free()
    link(mesh, "Rock", "Rock")


def rocks():
    begin(96, 96, 32)
    # Three of each size, in the order of ROCK_RADIUS_UNITS in GameCommon/RockField.h. The third is also the ice.
    for i, (seed, radius) in enumerate(((3, 26), (8, 26), (29, 26), (11, 17), (5, 17), (34, 17), (21, 9), (14, 9), (40, 9))):
        with only(f"Frame {i + 1} Rock"):
            rock(seed, radius)
    save("Rock")


# --- What is left of the Farshield. ---

def part_at(origin, turn, rise, roll):
    """Places a part of a ship: x along it, y across, z up. It is turned in the plane, lifted at the nose and rolled, in degrees."""
    turn, rise, roll = (math.radians(a) for a in (turn, rise, roll))
    along = np.array((math.cos(turn) * math.cos(rise), math.sin(turn) * math.cos(rise), math.sin(rise)))
    side = np.array((-math.sin(turn), math.cos(turn), 0))
    up = np.cross(along, side)
    across = math.cos(roll) * side + math.sin(roll) * up
    above = np.cross(along, across)
    return lambda x, y, z: uv(*(np.array(origin) + x * along + y * across + z * above))


def wreck():
    """An exploration ship that broke in the middle. The cut shows a dark corridor, and the two halves no longer point the same way."""
    begin(208, 144, 1)
    rows = [f"Frame {i + 1:02d} Debris {i % 8 + 1:02d} spark {'on' if i >= 8 else 'off'}" for i in range(16)]
    for name in rows:
        collection(name)
    dice = random.Random(6)

    def torn(at, x0, out, radius):
        """Plates of the skin that stand out around the break, each of its own length, and the frames under them."""
        for i in range(8):
            angle = 2 * math.pi * (i + 0.5) / 8
            y, z = radius * math.cos(angle), radius * math.sin(angle)
            far = out * dice.uniform(0.15, 1.0)
            bend = 1 + 0.25 * dice.random()
            wide = 0.36 * radius
            dy, dz = -math.sin(angle) * wide, math.cos(angle) * wide
            add([at(x0, y - dy, z - dz), at(x0, y + dy, z + dz), at(x0 + far, y * bend + dy * 0.5, z * bend + dz * 0.5),
                 at(x0 + far * 0.7, y * bend - dy * 0.7, z * bend - dz * 0.7)]
                + [at(x0, (y - dy) * 0.9, (z - dz) * 0.9), at(x0, (y + dy) * 0.9, (z + dz) * 0.9),
                   at(x0 + far, y * bend * 0.9 + dy * 0.5, z * bend * 0.9 + dz * 0.5), at(x0 + far * 0.7, y * bend * 0.9 - dy * 0.7, z * bend * 0.9 - dz * 0.7)],
                [(0, 1, 2, 3), (7, 6, 5, 4), (0, 4, 5, 1), (1, 5, 6, 2), (2, 6, 7, 3), (3, 7, 4, 0)], "Hull" if i % 3 else "Dark", "Torn plate")

    def corridor(at, x0, out, radius):
        """Two decks seen from their open end. Outline is the one material that no light reaches."""
        tube((x0 - 0.3 * out, 0, 0), (x0 + 0.05 * out, 0, 0), radius * 0.9, "Outline", 8, at, name="Inside")
        for z in (-0.45, 0.2):
            box(*sorted((x0, x0 + 0.5 * out)), -0.75 * radius, 0.75 * radius, z * radius, z * radius + 0.8, "Iron", at, name="Deck")
        for y in (-0.5, 0.1, 0.55):
            box(*sorted((x0, x0 + 0.25 * out)), y * radius, y * radius + 1, -0.45 * radius, 0.2 * radius, "Iron", at, name="Bulkhead")

    # The front: bridge, name plate and a nose that is still whole.
    front = part_at((13, 8, 0), -27, 5, -12)
    tube((4, 0, 0), (33, 0, 0), 9, "Hull", 8, front, name="Front body")
    tube((33, 0, 0), (45, 0, -1), 9, "Hull", 8, front, 0.42, "Nose")
    tube((45, 0, -1), (47.5, 0, -1.2), 3.6, "Dark", 8, front, 0.7, "Sensor")
    tube((12, 0, 0), (14, 0, 0), 9.7, "Iron", 8, front, name="Frame")
    tube((24, 0, 0), (26, 0, 0), 9.7, "Iron", 8, front, name="Frame")
    box(27, 34, -3.4, 3.4, 7.4, 11, "Hull", front, 0.75, "Bridge")
    box(31.5, 34.2, -2.8, 2.8, 8.2, 10, "Glass", front, 0.9, "Bridge window")
    for x, long in ((15, 3.4), (19.4, 3)):  # FARS and the rest is gone.
        box(x, x + long, 3.5, 8.6, 5.6, 7.4, "Green", front, name="Name plate")
    box(6, 11, -4, 3, 8.2, 8.9, "Dark", front, name="Burn")
    torn(front, 4, -9, 9)
    corridor(front, 4, -9, 9)

    # The back: three engines, one wing for heat, and the other one gone.
    back = part_at((-13, 2, 2), 24, -6, 14)
    tube((-28, 0, 0), (-4, 0, 0), 10, "Hull", 8, back, name="Back body")
    tube((-32, 0, 0), (-28, 0, 0), 8, "Iron", 8, back, 1.2, "Engine block")
    tube((-20, 0, 0), (-18, 0, 0), 10.8, "Iron", 8, back, name="Frame")
    for y, z in ((-4.2, 3.4), (4.4, 3), (0, -4.4)):
        tube((-39, y, z), (-31, y, z), 3.9, "Dark", 8, back, 0.75, "Nozzle")
    box(-25, -9, -2.4, 2.4, 9, 10.2, "Green", back, name="Stripe")
    box(-14, -6, -7.4, -2.6, 7.6, 9.6, "Dark", back, name="Burn")
    prism([(-26, 9), (-10, 9), (-15, 27), (-25, 24)], -1.4, 0.4, "Dark", back, name="Radiator")
    prism([(-27, 8), (-9, 8), (-10.5, 11), (-26.5, 11)], -2, 1, "Hull", back, name="Radiator root")
    for x in (-23.5, -19, -14.5):
        box(x, x + 1.4, 11, 24, 0.3, 0.9, "Iron", back, name="Radiator pipe")
    prism([(-24, -9), (-14, -9), (-17, -14), (-22, -12.5)], -1, 1, "Dark", back, name="Stump")
    torn(back, -4, 9, 10)
    corridor(back, -4, 9, 10)
    # Half of the spine still holds the two together.
    for a, b, width in (((-15, 0, 9), (1, 2, 6), 1.2), ((1, 2, 6), (17, 5, 8), 1), ((-12, 5, -5), (-2, 9, -8), 0.9)):
        tube(a, b, width, "Iron", 6, name="Spine")
    tube((-10, 6, 3), (4, 11, -2), 0.7, "Green", 6, name="Cable")

    # Loose pieces turn where they are, and now and then something still discharges at the break.
    pieces = (((2, 15, -6), 4.0, "Hull"), ((-16, 21, 4), 2.6, "Iron"), ((26, -14, 8), 3.0, "Green"), ((3, -13, 12), 2.2, "Dark"), ((44, 21, -3), 2.4, "Hull"))
    for i in range(8):
        with only(rows[i], rows[i + 8]):
            for k, (place, size, material) in enumerate(pieces):
                turn = math.radians(45 * i + 70 * k)
                flat = part_at(place, math.degrees(turn), 30 * math.sin(turn + k), 45 * i * (1 if k % 2 else -1))
                prism([(-size, -size * 0.6), (size, -size * 0.4), (size * 0.7, size * 0.7), (-size * 0.5, size * 0.5)], -0.5, 0.6, material, flat, name="Debris")
    with only(*rows[8:]):
        tube((-3, 0, 6), (0, 1, 4), 0.9, "FlameCore", 4, name="Discharge")
        tube((0, 1, 4), (-0.5, 2, 1), 0.8, "FlameCore", 4, name="Discharge")
        tube((-0.5, 2, 1), (3, 3, 0), 0.8, "Engine", 4, name="Discharge")
    save("Wreck")


BUILDERS = {"Wreck": wreck, "Outpost": station, "Wren": wren, "Ram": ram, "Rock": rocks}

if __name__ == "__main__":
    for wanted in sys.argv[1:] or BUILDERS:
        BUILDERS[wanted]()
