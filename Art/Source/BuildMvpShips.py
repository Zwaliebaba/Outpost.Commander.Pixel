"""Build the three first-hour spacecraft and the scout wreck from editable geometry.

Run with Blender 5.2, passing the Art directory after `--`. The existing
RenderSprites.py bakes the models using the game's shared palette and camera.
"""

import json
import math
import sys
from pathlib import Path

import bpy


ART = Path(sys.argv[sys.argv.index("--") + 1]).resolve() if "--" in sys.argv else Path(__file__).resolve().parent.parent
PALETTE = json.loads((ART / "Palette.json").read_text(encoding="utf-8"))


def collection(name):
    result = bpy.data.collections.new(name)
    bpy.context.scene.collection.children.link(result)
    return result


def model(width, height):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.save_version = 0
    colors = {}
    for row in PALETTE:
        material = bpy.data.materials.new(row["name"])
        color = row["colors"][2]
        material.diffuse_color = tuple(int(color[i:i + 2], 16) / 255.0 for i in (1, 3, 5)) + (1.0,)
        colors[material.name] = material
    scene = bpy.context.scene
    scene["facings"] = 16
    scene.render.resolution_x = width
    scene.render.resolution_y = height
    scene.render.resolution_percentage = 100
    scene.render.film_transparent = True

    camera = bpy.data.objects.new("Isometric reference", bpy.data.cameras.new("Isometric reference"))
    scene.collection.objects.link(camera)
    camera.location = (180, -180, 147)
    camera.rotation_euler = (-camera.location).to_track_quat("-Z", "Y").to_euler()
    camera.data.type = "ORTHO"
    camera.data.ortho_scale = width / math.sqrt(2)
    scene.camera = camera
    return colors


def mesh(name, vertices, faces, face_materials, target, colors):
    data = bpy.data.meshes.new(name)
    data.from_pydata(vertices, [], faces)
    data.update()
    part = bpy.data.objects.new(name, data)
    target.objects.link(part)
    used = list(dict.fromkeys(face_materials))
    for material in used:
        data.materials.append(colors[material])
    for polygon, material in zip(data.polygons, face_materials):
        polygon.material_index = used.index(material)
    return part


def rectangular_ring(x, y, width, bottom, top, bevel):
    """An eight-corner cross section, counter-clockwise looking down +X."""
    corner = min(bevel, width * 0.5, (top - bottom) / 2.0)
    return [
        (x, y + width - corner, top), (x, y - width + corner, top),
        (x, y - width, top - corner), (x, y - width, bottom + corner),
        (x, y - width + corner, bottom), (x, y + width - corner, bottom),
        (x, y + width, bottom + corner), (x, y + width, top - corner),
    ]


def loft(name, sections, surface, target, colors, ends=None):
    vertices = [point for section in sections for point in rectangular_ring(*section)]
    faces = [tuple(range(7, -1, -1))]
    materials = [(ends or (surface[3], surface[3]))[0]]
    for row in range(len(sections) - 1):
        for side in range(8):
            a = row * 8 + side
            b = row * 8 + (side + 1) % 8
            faces.append((a, b, b + 8, a + 8))
            # top, bevel shoulders, vertical sides and belly
            category = 0 if side == 0 else 1 if side in (1, 7) else 2 if side in (2, 6) else 3
            materials.append(surface[category])
    start = (len(sections) - 1) * 8
    faces.append(tuple(range(start, start + 8)))
    materials.append((ends or (surface[3], surface[3]))[1])
    return mesh(name, vertices, faces, materials, target, colors)


def block(name, x0, x1, y, width, bottom, top, bevel, surface, target, colors):
    bevel_x = min(bevel, (x1 - x0) / 3)
    end_width = max(width - bevel_x, width * 0.65)
    end_top = top - min(bevel_x, (top - bottom) / 3)
    sections = [
        (x0, y, end_width, bottom, end_top, bevel),
        (x0 + bevel_x, y, width, bottom, top, bevel),
        (x1 - bevel_x, y, width, bottom, top, bevel),
        (x1, y, end_width, bottom, end_top, bevel),
    ]
    return loft(name, sections, surface, target, colors)


def solid(name, x0, x1, y, width, bottom, top, material, target, colors, bevel=0.25):
    return block(name, x0, x1, y, width, bottom, top, bevel, (material,) * 4, target, colors)


def radial(name, sections, sections_material, caps, target, colors, sides=8):
    vertices = []
    for x, cy, cz, radius in sections:
        for step in range(sides):
            theta = math.tau * (step + 0.5) / sides
            vertices.append((x, cy + radius * math.cos(theta), cz + radius * math.sin(theta)))
    faces = [tuple(range(sides - 1, -1, -1))]
    materials = [caps[0]]
    for row, material in enumerate(sections_material):
        for side in range(sides):
            a = row * sides + side
            b = row * sides + (side + 1) % sides
            faces.append((a, b, b + sides, a + sides))
            materials.append(material)
    start = (len(sections) - 1) * sides
    faces.append(tuple(range(start, start + sides)))
    materials.append(caps[1])
    return mesh(name, vertices, faces, materials, target, colors)


def engine(name, stern, y, z, radius, length, base, thrust, colors, flame_length):
    radial(name + " housing", [(stern, y, z, radius), (stern + length * .35, y, z, radius * 1.15),
                               (stern + length, y, z, radius * .85)],
           ("Iron", "Hull"), ("Dark", "Dark"), base, colors)
    radial(name + " glow", [(stern - 0.5, y, z, radius * .68), (stern + 0.25, y, z, radius * .72)],
           ("Engine",), ("Engine", "Engine"), base, colors)
    radial(name + " exhaust", [(stern - flame_length, y, z, .30),
                                (stern - flame_length * .60, y, z, radius * .43),
                                (stern - .5, y, z, radius * .68)],
           ("FlameEdge", "FlameCore"), ("FlameEdge", "FlameCore"), thrust, colors)


def prism(name, points, bottom, top, top_material, sides_material, target, colors):
    """Extrude a low-profile armor plate or airfoil with a distinct plan shape."""
    count = len(points)
    vertices = [(x, y, z) for z in (bottom, top) for x, y in points]
    faces = [tuple(range(count - 1, -1, -1)), tuple(range(count, 2 * count))]
    materials = [sides_material, top_material]
    for i in range(count):
        j = (i + 1) % count
        faces.append((i, j, count + j, count + i))
        materials.append(sides_material)
    return mesh(name, vertices, faces, materials, target, colors)


METAL = ("Hull", "Hull", "Iron", "Dark")
STRUCTURE = ("Iron", "Hull", "Dark", "Dark")
GREEN_BAND = ("Green", "Green", "Iron", "Dark")
RAIDER = ("Iron", "Iron", "Dark", "Dark")


def make_freighter():
    colors = model(184, 116)
    base = collection("Mule hull and freight")
    idle, thrust = collection("Frame 0 Idle"), collection("Frame 1 Thrust")

    # A long narrow keel and a pair of solid structural rails distinguish the cargo
    # barge from fighter wings. The center of mass remains at the model origin.
    loft("Reinforced keel", [(-45, 0, 9, -5, 2, 2), (-38, 0, 15, -7, 3, 2),
                             (29, 0, 15, -6, 3, 2), (43, 0, 11, -5, 3, 2),
                             (49, 0, 6, -3, 0, 1)], METAL, base, colors)
    for side in (-1, 1):
        block("Cargo rail", -32, 27, side * 13.2, 1.8, 1.8, 4.8, .8, GREEN_BAND, base, colors)
        block("Rear pylon", -44, -33, side * 11.8, 4.5, -4.5, 5.0, 1.6, METAL, base, colors)
        block("Bow buttress", 27, 38, side * 9.2, 4.1, -4.8, 4.0, 1.4, METAL, base, colors)
        solid("Dock bumper", -29, -24, side * 15.0, 1.4, -2.0, 2.2, "Dark", base, colors, .5)
        solid("Dock bumper", 20, 25, side * 15.0, 1.4, -2.0, 2.2, "Dark", base, colors, .5)
        solid("Navigation lamp", 40, 43, side * 8.4, 1.0, 2.0, 4.0, "Lamp", base, colors)
        engine("Port drive" if side < 0 else "Starboard drive", -49, side * 9.6, -0.5, 4.0, 10.0,
               base, thrust, colors, 9.0)

    # Three visibly independent cargo pods; the gaps and raised bands remain clear
    # at gameplay scale. No unreadably small text or markings are used.
    for center, top, band in [(-24, "Iron", "Green"), (-5, "Hull", "Dark"), (14, "Iron", "Green")]:
        block("Freight pallet", center - 8.4, center + 8.4, 0, 11.5, 2.5, 9.7, 1.4,
              (top, "Hull", "Iron", "Dark"), base, colors)
        for edge in (-1, 1):
            solid("Pallet retention band", center + edge * 5.3 - 0.6, center + edge * 5.3 + .6, 0,
                  11.65, 3.8, 10.25, band, base, colors, .4)
        for side in (-1, 1):
            solid("Amber cargo lock", center - 1.2, center + 1.0, side * 11.0, .7, 6.3, 8.0, "Lamp", base, colors)

    # Distinct forward white command hull, its sloped blue bridge reads as the
    # front from either a broadside or a rear isometric angle.
    loft("Command cabin", [(24.5, 0, 8, 2.5, 8, 1.2), (30, 0, 11, 1.2, 12, 2),
                           (41, 0, 9.5, -.8, 11.5, 2), (47.5, 0, 6.4, -1, 5.4, 1.2)],
         ("Hull", "Hull", "Iron", "Dark"), base, colors)
    loft("Forward bridge glazing", [(35.5, 0, 7.5, 8, 12.35, 1.3), (40.5, 0, 7.4, 7.2, 11.85, 1.2),
                                  (46.0, 0, 5.8, 5.3, 7.5, 1.0)],
         ("Glass", "Glass", "Glass", "Dark"), base, colors)
    solid("Bridge paint stripe", 26.5, 30, 0, 7.0, 9.6, 12.7, "Green", base, colors, .5)
    block("Engineering cabin", -42, -33, 0, 8.9, 2.4, 9.0, 1.5, METAL, base, colors)
    solid("Engineering vent", -39, -35, 0, 5.4, 8.5, 9.45, "Dark", base, colors, .3)
    for side in (-1, 1):
        solid("Bridge rear beacon", 27, 29, side * 7.5, .85, 11, 13.5, "Lamp", base, colors, .25)


def scout_body(base, colors, wreck=False):
    # Small reconnaissance dart: a narrow pointed sensor nose, red dorsal
    # stripe and two outward kicking fins, with no external weapon barrels.
    loft("Scout sensor body", [(-13, 0, 3.8, -2.9, 1.9, 1.0), (-8, 0, 5.4, -3.4, 3.7, 1.2),
                                (0, 0, 5.8, -2.6, 4.9, 1.1), (12, 0, 3.6, -1.5, 2.8, .9),
                                (16, 0, 1.0, -.5, .8, .35)], RAIDER if not wreck else STRUCTURE,
         base, colors)
    loft("Observation blister", [(-4, 0, 2.4, 3.1, 5.0, .65), (0, 0, 3.4, 3.4, 6.3, .7),
                                 (5, 0, 2.6, 3.1, 4.5, .5)],
         ("Glass", "Glass", "Dark", "Dark") if not wreck else ("Dark", "Iron", "Dark", "Dark"),
         base, colors)
    solid("Raider dorsal slash", 6.0, 11.0, 0, 1.4, 2.25, 4.1, "Red", base, colors, .4)

    # Fins both sweep forward from the tail onto a small diamond plan, an
    # identifying silhouette unlike the Lurker's heavy ring-shaped haunch.
    for side in (-1, 1):
        if wreck and side == 1:
            continue
        points = [(-12, side * 3.0), (-12, side * 7.4), (-7, side * 10.5),
                  (2, side * 4.0), (3.5, side * 2.5)]
        if side > 0:
            points.reverse()
        prism("Swept survey fin", points, -0.6, 1.3, "Iron", "Dark", base, colors)
        stripe = [(-10.7, side * 7.0), (-7, side * 9.1), (-4.2, side * 6.7), (-7.8, side * 6.0)]
        if side > 0:
            stripe.reverse()
        prism("Raider fin slash", stripe, 1.25, 1.9, "Red", "Red", base, colors)


def make_scout():
    colors = model(72, 54)
    base = collection("Scout hull and sensors")
    idle, thrust = collection("Frame 0 Idle"), collection("Frame 1 Thrust")
    scout_body(base, colors)
    for side in (-1, 1):
        engine("Twin fast drive", -15.0, side * 2.5, 0.1, 1.8, 5.0, base, thrust, colors, 5.0)


def make_escape_pod():
    colors = model(56, 44)
    base = collection("Farshield lifeboat")
    idle, thrust = collection("Frame 0 Idle"), collection("Frame 1 Thrust")
    # A short, rounded human lifeboat, contrasting with the broad fighters.
    loft("Emergency capsule", [(-8.6, 0, 2.6, -1.9, 1.4, .55), (-5.1, 0, 5.0, -3.7, 3.4, 1.6),
                                (4.4, 0, 5.0, -3.7, 4.6, 1.7), (8.5, 0, 2.9, -2.1, 2.3, 1.0),
                                (10.4, 0, 1.0, -.6, .6, .3)], METAL, base, colors)
    block("Pressure canopy", .6, 6.7, 0, 3.3, 2.3, 5.5, .9, ("Glass", "Glass", "Dark", "Dark"), base, colors)
    solid("Farshield collar", -5.0, -3.6, 0, 4.55, .4, 4.0, "Green", base, colors, .65)
    for side in (-1, 1):
        solid("Emergency beacon light", -1.7, .0, side * 4.2, .8, .2, 2.9, "Lamp", base, colors)
        solid("Built-in maneuvering unit", -5.6, -2.3, side * 5.0, .85, -1.6, 1.6, "Dark", base, colors, .35)
    engine("Emergency drive", -10.0, 0, -0.1, 2.75, 4.6, base, thrust, colors, 4.5)


def make_scout_wreck():
    colors = model(72, 54)
    base = collection("Scout wreck")
    scout_body(base, colors, wreck=True)
    # Torn drive, exposed innards and a detached fragment instead of glowing
    # propulsion. The wreck preserves its original orientation and pivot.
    block("Broken rear thrust manifold", -13.1, -7.5, -1.9, 1.5, -1.8, 2.1, .6, STRUCTURE, base, colors)
    solid("Exposed conduit", -8, -4, 2.6, .7, 2.5, 4.2, "Dark", base, colors, .35)
    prism("Ripped hull fragment", [(-13.5, 8.0), (-9.0, 9.8), (-7.2, 10.7), (-9.7, 12.4), (-12.5, 11.2)],
          -0.2, 1.4, "Iron", "Dark", base, colors)
    prism("Loose red shard", [(-13.3, -9.0), (-10.0, -9.9), (-11.6, -7.5)], .0, .8, "Red", "Dark", base, colors)
    block("Armor tear", 6.4, 10.5, 1.7, 1.15, 2.1, 3.6, .5, ("Dark", "Iron", "Dark", "Dark"), base, colors)


for name, build in (("Freighter", make_freighter), ("Scout", make_scout), ("EscapePod", make_escape_pod),
                    ("ScoutWreck", make_scout_wreck)):
    build()
    bpy.ops.wm.save_as_mainfile(filepath=str(ART / f"{name}.blend"), compress=True)
