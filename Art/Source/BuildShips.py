#!/usr/bin/env python3
"""Builds the other ships: the Lurker, the Scout, the escape pod, the colors of the freighter, and the four wrecks.

    python Art/Source/BuildShips.py [Lurker Scout EscapePod Freighter WrenWreck RamWreck LurkerWreck ScoutWreck]
    python Tools/RenderSprites.py Art/<Object>.blend      (for each of them, and after Scout or ScoutWreck also Tools/PaintOwnShips.py)

A wreck is made from the .blend of its ship, so build the ship first. What BuildHomeScene.py says about axes and about going on by hand in
Blender is true here as well.
"""
import math
import sys

import bpy
import bmesh  # After bpy, which brings it.
from mathutils import Matrix, Vector

import BuildHomeScene as Shapes
from BuildHomeScene import ART, add_materials, begin, body, both, collection, engines_and_lamps, only, save, slab, tube

GLOWS = {"NavRed", "NavGreen", "Lamp", "Engine", "FlameCore", "FlameEdge", "Amber", "AmberDim"}


def lurker():
    """Two claws around a narrow body, hooked at the tips. Space shows between them, so it is never taken for the Ram."""
    Shapes.scale = 1.0
    begin(96, 80, 16)
    slab([(13, -1.5), (13, 1.5), (3, 4.2), (-10, 4.2), (-17, 2.6), (-17, -2.6), (-10, -4.2), (3, -4.2)], -2.6, 2.2, "Dark", name="Body")
    slab([(11, -1.1), (11, 1.1), (2, 3), (-9, 3), (-14, 1.8), (-14, -1.8), (-9, -3), (2, -3)], 2.2, 4.8, "Iron", 0.72, "Back")
    slab([(8, -0.8), (8, 0.8), (-11, 0.9), (-11, -0.9)], 4.6, 5.5, "Red", name="Slit")
    both(lambda s: slab([(-4, s * 3), (-8, s * 3), (-13, s * 10.5), (-7, s * 11)], -1.4, 1, "Dark", name="Strut"))
    both(lambda s: slab([(-16, s * 7.5), (-16, s * 10.5), (-3, s * 13.5), (8, s * 12.5), (8, s * 8.8), (-3, s * 9.6)],
                         -2.2, 1.6, "Iron", 0.88, "Claw root"))
    both(lambda s: slab([(8, s * 8.8), (8, s * 12.5), (18, s * 8.8), (27, s * 2.2), (25, s * 1.4), (16, s * 5.8)],
                         -2.6, 1, "Iron", 0.9, "Claw"))
    both(lambda s: slab([(9, s * 11.2), (9, s * 12.9), (18.5, s * 9.3), (28, s * 2.3), (26.5, s * 1.7), (17.5, s * 8)],
                         0.4, 1.9, "Red", name="Claw edge"))
    both(lambda s: slab([(-16, s * 8), (-16, s * 10), (-21, s * 9.6), (-20, s * 8.4)], -1, 3.4, "Dark", 0.7, "Claw tail"))
    both(lambda s: slab([(-2, s * 10.8), (-2, s * 12.4), (-4, s * 12.4), (-4, s * 10.8)], 1.6, 2.6, "NavRed", name="Lamp"))
    tube((-19, 0, 0), (-15, 0, 0), 3.4, "Iron", 8, body, 1.0, "Nozzle")

    def engine(flame):
        tube((-19.6, 0, 0), (-18.9, 0, 0), 2.4, "Engine" if flame else "Dark", 8, body, name="Engine glow")
        if flame:
            tube((-24 - 3.5 * flame, 0, 0.4), (-19.4, 0, 0.4), 0.6, "FlameEdge", 6, body, 4, "Flame")
            tube((-22.5 - 2 * flame, 0, 1.2), (-19.2, 0, 1.2), 0.6, "FlameCore", 6, body, 2.8, "Flame")

    engines_and_lamps(engine, lambda m: both(
        lambda s: slab([(-8.2, s * 9.6), (-8.2, s * 11.4), (-10.4, s * 11), (-10.4, s * 9.2)], 1.5, 2.3, m, name="Position lamp")))
    save("Lurker")


def scout():
    """A dart with a glass nose and swept wings that stand off the body."""
    Shapes.scale = 1.0
    begin(72, 54, 16)
    slab([(20, -0.8), (20, 0.8), (9, 3.6), (-9, 3.8), (-14, 2.6), (-14, -2.6), (-9, -3.8), (9, -3.6)], -2, 1.8, "Iron", name="Body")
    slab([(13, -0.9), (13, 0.9), (4, 2.6), (-10, 2.4), (-10, -2.4), (4, -2.6)], 1.8, 4.6, "Iron", 0.7, "Back")
    slab([(13.5, -1), (13.5, 1), (8, 2.4), (3, 2.2), (3, -2.2), (8, -2.4)], 2, 5, "Glass", 0.62, "Canopy")
    slab([(0.5, -1), (0.5, 1), (-8, 1), (-8, -1)], 4.3, 5.1, "Red", name="Stripe")
    both(lambda s: slab([(3, s * 3), (-4, s * 3), (-14, s * 14.5), (-9.5, s * 14.5)], -1.2, 0.6, "Iron", name="Wing"))
    both(lambda s: slab([(-6.6, s * 11), (-9.9, s * 11), (-14.6, s * 15.4), (-10, s * 15.4)], -0.8, 1.3, "Red", name="Wing tip"))
    both(lambda s: slab([(-7, s * 2.2), (-7, s * 3.4), (-14.5, s * 4.6), (-14.5, s * 3.6)], 1.2, 7.4, "Dark", 0.6, "Fin"))
    both(lambda s: slab([(-10.5, s * 13), (-10.5, s * 14.6), (-12.3, s * 14.6), (-12.3, s * 13)], 1.3, 2.2, "NavRed", name="Lamp"))
    both(lambda s: tube((-16, s * 2.2, 0), (-11, s * 2.2, 0), 2, "Dark", 8, body, name="Nozzle"))

    def engine(flame):
        both(lambda s: tube((-16.6, s * 2.2, 0), (-15.9, s * 2.2, 0), 1.4, "Engine" if flame else "Dark", 6, body, name="Engine glow"))
        if flame:
            both(lambda s: tube((-19 - 2.5 * flame, s * 2.2, 0.3), (-16.4, s * 2.2, 0.3), 0.5, "FlameEdge", 6, body, 3, "Flame"))
            both(lambda s: tube((-18 - 1.5 * flame, s * 2.2, 0.9), (-16.2, s * 2.2, 0.9), 0.5, "FlameCore", 6, body, 2.2, "Flame"))

    engines_and_lamps(engine, lambda m: both(
        lambda s: slab([(-10.4, s * 2.6), (-10.4, s * 4.2), (-12.6, s * 4.4), (-12.6, s * 2.8)], 6.8, 8.2, m, name="Position lamp")))
    save("Scout")


def escape_pod():
    """Ivory, blunt, and one amber window: somebody is in it."""
    Shapes.scale = 1.0
    begin(56, 44, 16)
    tube((-6, 0, 0.4), (4, 0, 0.4), 4.9, "Hull", 10, body, name="Capsule")
    tube((4, 0, 0.4), (10, 0, -0.2), 4.9, "Hull", 10, body, 0.5, "Heat shield")
    tube((-3.6, 0, 0.4), (-1.8, 0, 0.4), 5.4, "Green", 10, body, name="Band")
    slab([(7.6, -2), (7.6, 2), (2, 2.8), (2, -2.8)], 3.2, 6.1, "Dark", 0.9, "Window frame")
    slab([(6.9, -1.5), (6.9, 1.5), (2.8, 2.1), (2.8, -2.1)], 4, 6.5, "Amber", 0.85, "Window")
    both(lambda s: tube((-6, s * 4.7, -1), (0, s * 4.7, -1), 1.5, "Dark", 6, body, name="Thruster"))
    tube((-9.4, 0, 0.2), (-6, 0, 0.4), 3, "Dark", 8, body, 1.3, "Drive")
    both(lambda s: slab([(-3.6, s * 2), (-3.6, s * 3.4), (-5.4, s * 3.4), (-5.4, s * 2)], 4, 5.3, "NavGreen", name="Lamp"))

    def engine(flame):
        tube((-10, 0, 0.2), (-9.3, 0, 0.2), 2, "Engine" if flame else "Dark", 8, body, name="Engine glow")
        if flame:
            tube((-11.5 - 2 * flame, 0, 0.3), (-9.8, 0, 0.3), 0.6, "FlameEdge", 6, body, 3, "Flame")
            tube((-11 - flame, 0, 1), (-9.6, 0, 1), 0.6, "FlameCore", 6, body, 2.2, "Flame")

    def lamp(material):  # It calls for help, so its lamp is larger than that of a ship.
        slab([(-4.6, -0.9), (-4.6, 0.9), (-6.6, 0.9), (-6.6, -0.9)], 4.8, 6.6, material, name="Position lamp")

    engines_and_lamps(engine, lamp)
    save("EscapePod")


def freighter():
    """Drawn by hand in Blender. This only gives its containers two muted colors, so that the load is not taken for the hull."""
    bpy.ops.wm.open_mainfile(filepath=str(ART / "Freighter.blend"))
    bpy.context.preferences.filepaths.save_version = 0
    add_materials()
    for pallet, paint in (("Freight pallet", "Rock"), ("Freight pallet.001", "Iron"), ("Freight pallet.002", "Rock")):
        for slot in bpy.data.objects[pallet].material_slots:
            if slot.material.name != "Dark":
                slot.material = bpy.data.materials[paint]
    save("Freighter")


# --- What is left of them. ---

def wreck_of(ship, gone, cuts, holes, pieces, roll, rise, cells):
    """Opens the ship, takes off the parts that start with a name in `gone`, and tears the others.

    cuts: name of a part, a point on the cut and its direction. What lies beyond it is gone. holes: where the hull is burnt, as
    x, y, z and size. pieces: what floats beside it, as place, size and material. roll and rise are how it hangs, in degrees.
    """
    bpy.ops.wm.open_mainfile(filepath=str(ART / f"{ship}.blend"))
    bpy.context.preferences.filepaths.save_version = 0
    add_materials()
    for old in [c for c in bpy.data.collections if c.name != "Hull"]:
        for part in list(old.objects):
            bpy.data.objects.remove(part)
        bpy.data.collections.remove(old)
    bpy.context.scene.render.resolution_x, bpy.context.scene.render.resolution_y = cells
    for part in list(collection("Hull").objects):
        if any(part.name.startswith(name) for name in gone):
            bpy.data.objects.remove(part)
            continue
        slot = part.data.materials[0].name
        if slot in GLOWS or slot == "Glass":  # Nothing in it works, and nobody cleans the window.
            part.data.materials[0] = bpy.data.materials["Dark"]
        for name, at, along in cuts:
            middle = sum((v.co for v in part.data.vertices), Vector()) / len(part.data.vertices)
            if part.name.startswith(name) and middle.y * at[1] >= 0:
                tear(part, Vector(at), Vector(along))
                if not part.data.vertices:  # All of it was beyond the cut.
                    bpy.data.objects.remove(part)
                    break
    hang = Matrix.Rotation(math.radians(roll), 4, "X") @ Matrix.Rotation(math.radians(-rise), 4, "Y")
    Shapes.scale = 1.0
    for x, y, z, size in holes:
        slab([(x + size, y - size * 0.5), (x + size * 0.3, y + size * 0.9), (x - size, y + size * 0.5), (x - size * 0.5, y - size * 0.9)],
             z - 0.6, z + 0.5, "Outline", name="Burn")
    for part in collection("Hull").objects:
        part.data.transform(hang)

    rows = [f"Frame {i + 1:02d} Debris {i % 4 + 1:02d} spark {'on' if i >= 4 else 'off'}" for i in range(8)]
    for name in rows:
        collection(name)
    for i in range(4):
        with only(rows[i], rows[i + 4]):
            for k, ((x, y, z), size, material) in enumerate(pieces):
                turn = math.radians(90 * i * (1 if k % 2 else -1) + 50 * k)
                spin = Matrix.Translation((x, y, z)) @ Matrix.Rotation(turn, 4, "Z") @ Matrix.Rotation(0.6 * math.sin(turn + k), 4, "X")
                flat = lambda u, v, w: tuple(spin @ Vector((u, v, w)))
                Shapes.prism([(-size, -size * 0.6), (size, -size * 0.4), (size * 0.6, size * 0.7), (-size * 0.5, size * 0.5)], -0.5, 0.7,
                             material, flat, name="Debris")
    x, y, z, size = holes[0]
    at = hang @ Vector((x, y, z + 1))
    with only(*rows[4:]):
        place = lambda u, v, w: (at.x + u, at.y + v, at.z + w)
        tube((-2.4, 1, 0), (-0.6, -0.4, 1.4), 0.6, "FlameCore", 4, place, name="Discharge")
        tube((-0.6, -0.4, 1.4), (1, 1, 1.8), 0.6, "Engine", 4, place, name="Discharge")
        tube((1, 1, 1.8), (2.8, -0.6, 3.4), 0.6, "FlameCore", 4, place, name="Discharge")
    save(f"{ship}Wreck")


def tear(part, at, along):
    """Cuts a part twice, so that the break has a corner, and shows what is inside."""
    dark = len(part.data.materials)
    part.data.materials.append(bpy.data.materials["Outline"])
    shape = bmesh.new()
    shape.from_mesh(part.data)
    for lean in (-0.55, 0.55):
        normal = Matrix.Rotation(lean, 3, "Z") @ along
        cut = bmesh.ops.bisect_plane(shape, geom=shape.verts[:] + shape.edges[:] + shape.faces[:], plane_co=at, plane_no=normal,
                                     clear_outer=True)
        edges = [e for e in cut["geom_cut"] if isinstance(e, bmesh.types.BMEdge)]
        if edges:
            for face in bmesh.ops.contextual_create(shape, geom=edges)["faces"]:
                face.material_index = dark
    bmesh.ops.recalc_face_normals(shape, faces=shape.faces)
    shape.to_mesh(part.data)
    shape.free()


def wren_wreck():
    wreck_of("Wren", ("Engine glow", "Wingtip lamp"),
             (("Wing", (-4, 10.5, 0), (0.25, 1, 0)), ("Gun", (30, 30, 0), (-1, 1, 0)), ("Nose", (23, 0, 0), (1, 0, 0)),
              ("Fin", (-13, -7, 9), (-0.5, 0, 1))),
             ((3, 2, 6.2, 3.4), (-10, -12, 1.4, 2.6)),
             (((-2, 22, 2), 3.6, "Hull"), ((6, 17, -3), 2, "Green"), ((27, -6, 4), 2.2, "Dark")), 14, -5, (112, 80))


def ram_wreck():
    wreck_of("Ram", ("Lamp", "Eye"),
             (("Side plate", (12, -15, 0), (0.6, -1, 0)), ("Side edge", (12, -15, 0), (0.6, -1, 0)), ("Engine", (-17, 10, 0), (-1, 0, 0))),
             ((-3, 4, 6.6, 4), (9, -7, 6.2, 2.6)),
             (((13, -25, 1), 3.8, "Iron"), ((3, -24, -3), 2.2, "Red"), ((-25, 15, 3), 2.6, "Dark")), -11, 6, (104, 80))


def lurker_wreck():
    wreck_of("Lurker", ("Lamp",),
             (("Claw", (12, 9, 0), (1, 0.4, 0)), ("Claw edge", (12, 9, 0), (1, 0.4, 0)), ("Back", (4, 0, 0), (1, 0, 0))),
             ((2, 0.4, 4.4, 2.6), (-7, 10, 1.6, 1.8)),
             (((20, 13, 1), 3.4, "Iron"), ((27, 7, -2), 2, "Red"), ((-20, -13, 2), 2, "Dark")), 16, 7, (96, 80))


def scout_wreck():
    wreck_of("Scout", ("Lamp",),
             (("Wing", (-4, -6, 0), (0.2, -1, 0)), ("Fin", (-11, 3.5, 4), (-0.4, 0, 1)), ("Canopy", (8, 0, 4), (1, 0, 0.4))),
             ((-3, 1, 4.6, 2.2), (4, -2, 2.2, 1.6)),
             (((-8, -15, 1), 2.6, "Iron"), ((-1, -12, -2), 1.6, "Red"), ((13, 9, 2), 1.5, "Dark")), -15, 6, (72, 54))


BUILDERS = {"Lurker": lurker, "Scout": scout, "EscapePod": escape_pod, "Freighter": freighter, "WrenWreck": wren_wreck,
            "RamWreck": ram_wreck, "LurkerWreck": lurker_wreck, "ScoutWreck": scout_wreck}

if __name__ == "__main__":
    for wanted in sys.argv[1:] or BUILDERS:
        BUILDERS[wanted]()
