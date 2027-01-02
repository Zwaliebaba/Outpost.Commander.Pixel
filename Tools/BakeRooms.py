"""Draws the rooms of the station for the screen of the station: Assets/Textures/Rooms.dds, and
FirstEvening.dds with two of them as large as the whole screen.

    python Tools/BakeRooms.py [preview.png]

Needs numpy, and Pillow for the preview. Every room is a handful of boxes with a few lamps, seen by a small ray caster at the size of the
screen. What makes it pixel art is the end: few colors for each material, and an ordered pattern where two of them meet.
GameApp/StationView.cpp knows where the things are that can be clicked: move one here, and move it there.
"""

import sys
from pathlib import Path

import numpy as np

ROOT = Path(__file__).resolve().parent.parent
WIDTH, HEIGHT = 320, 180
FOCAL_PIXELS = 178.0
SHADES = 7
BAYER = np.array([[0, 8, 2, 10], [12, 4, 14, 6], [3, 11, 1, 9], [15, 7, 13, 5]]) / 16.0 - 0.47

# From dark to light, for every material: the slate and the ivory of the station as seen from outside (Art/Palette.json).
RAMPS = {
    "wall": ((14, 14, 26), (116, 122, 140)),
    "floor": ((10, 10, 20), (88, 92, 106)),
    "frame": ((20, 20, 36), (200, 197, 186)),
    "blanket": ((10, 16, 44), (74, 124, 196)),
    "linen": ((26, 30, 56), (232, 236, 248)),
    "warm": ((40, 22, 20), (255, 206, 84)),
    "soot": ((5, 5, 10), (44, 38, 44)),
    "crate": ((22, 16, 20), (148, 108, 72)),
    "red": ((40, 8, 14), (240, 78, 66)),
    "sky": ((4, 5, 14), (6, 8, 20)),
    "paper": ((38, 38, 52), (240, 232, 204)),
    "green": ((10, 30, 26), (94, 214, 120)),
    "copper": ((40, 16, 16), (236, 148, 88)),
}
NAMES = list(RAMPS)
COLD, WARM = np.array([0.90, 0.97, 1.12]), np.array([1.28, 0.98, 0.62])  # What a lamp does to every color.
WARMTHS = 3  # So many steps between the two, for the same reason as SHADES.


class Scene:
    def __init__(self, eye, lamps, ambient, tilt=0.0):
        """Each lamp has a place, a power and, where it is amber and not cold, how warm it is from 0 to 1."""
        self.low, self.high, self.material, self.glow = [], [], [], []
        self.eye, self.lamps, self.ambient, self.tilt = np.array(eye, float), lamps, ambient, tilt

    def box(self, x, y, z, material, glow=0.0):
        """From one number to the other along every axis. X to the right, Y up, Z away from the viewer. In meters."""
        self.low.append((x[0], y[0], z[0]))
        self.high.append((x[1], y[1], z[1]))
        self.material.append(NAMES.index(material))
        self.glow.append(glow)

    def hit(self, origin, direction):
        """The nearest box along every ray: how far, which one and its normal."""
        low, high = np.array(self.low), np.array(self.high)
        best = np.full(len(direction), np.inf)
        which = np.full(len(direction), -1)
        axis = np.zeros(len(direction), int)
        inverse = 1.0 / np.where(abs(direction) < 1e-9, 1e-9, direction)
        for i in range(len(low)):
            a, b = (low[i] - origin) * inverse, (high[i] - origin) * inverse
            near, far = np.minimum(a, b), np.maximum(a, b)
            enter, leave = near.max(axis=1), far.min(axis=1)
            closer = (enter < leave) & (enter > 1e-4) & (enter < best)
            best[closer], which[closer], axis[closer] = enter[closer], i, near.argmax(axis=1)[closer]
        return best, which, axis

    def draw(self, burn=None):
        yy, xx = np.mgrid[0:HEIGHT, 0:WIDTH]
        ray = np.stack([(xx - WIDTH / 2 + 0.5) / FOCAL_PIXELS, (HEIGHT / 2 - yy - 0.5) / FOCAL_PIXELS + self.tilt, np.ones(xx.shape)], -1)
        ray = ray.reshape(-1, 3)
        distance, which, axis = self.hit(self.eye[None, :], ray)
        seen = which >= 0
        place = self.eye + ray * np.where(seen, distance, 0.0)[:, None]
        normal = np.zeros_like(ray)
        normal[np.arange(len(ray)), axis] = -np.sign(ray[np.arange(len(ray)), axis])
        light = np.full(len(ray), self.ambient)
        warm = np.zeros(len(ray))
        for lamp, power, *warmth in self.lamps:
            towards = np.array(lamp) - place
            reach = np.linalg.norm(towards, axis=1)
            facing = np.clip((towards * normal).sum(axis=1) / reach, 0.0, 1.0)
            start = place + normal * 0.004
            blocked, _, _ = self.hit(start, towards)
            given = np.where(blocked < 0.98, 0.0, 1.0) * facing * power / (1.0 + reach * reach)
            light += given
            warm += given * (warmth[0] if warmth else 0.0)
        warm /= np.maximum(light, 1e-6)
        material = np.where(seen, np.array(self.material)[which], NAMES.index("sky"))
        light = np.where(seen & (np.array(self.glow)[which] > 0.0), np.array(self.glow)[which], light)
        light = np.where(seams(place, normal, material) & (distance < 11.0), light * 0.62, light)
        if burn is not None:
            material, light = burn(place, material, light)
        light = np.where(seen, light, 0.0)

        shade = np.clip(light, 0.0, 1.0) * (SHADES - 1) + BAYER[yy % 4, xx % 4].reshape(-1)
        shade = np.clip(np.round(shade), 0, SHADES - 1) / (SHADES - 1)
        ramps = np.array([RAMPS[name] for name in NAMES], float)
        color = ramps[material, 0] + (ramps[material, 1] - ramps[material, 0]) * shade[:, None]
        steps = np.clip(np.round(warm * (WARMTHS - 1) + BAYER[yy % 4, xx % 4].reshape(-1)), 0, WARMTHS - 1) / (WARMTHS - 1)
        of_lamp = COLD + (WARM - COLD) * steps[:, None]
        color = np.where((seen & (np.array(self.glow)[which] > 0.0))[:, None], color, np.clip(color * of_lamp, 0.0, 255.0))
        # A dark line where one box ends in front of another, as in all the other pictures of the game.
        number = which.reshape(HEIGHT, WIDTH)
        depth = np.where(seen, distance, 99.0).reshape(HEIGHT, WIDTH)
        edge = np.zeros(number.shape, bool)
        for dx, dy in ((1, 0), (0, 1)):
            other, further = np.roll(number, -dy, 0), np.roll(depth, -dy, 0)
            other, further = np.roll(other, -dx, 1), np.roll(further, -dx, 1)
            edge |= (number != other) & (further > depth + 0.25)
        edge[-1, :], edge[:, -1] = False, False
        image = color.reshape(HEIGHT, WIDTH, 3)
        image[edge] *= 0.45
        pixels = np.dstack([image, np.full((HEIGHT, WIDTH), 255.0)])
        return pixels.round().astype(np.uint8)


def seams(place, normal, material):
    """Where the plates of walls and floors meet. They give the eye something to measure the room with."""
    def line(axis, every, wide=0.045):
        return place[:, axis] % every < wide

    up, side = abs(normal[:, 1]) > 0.5, abs(normal[:, 0]) > 0.5
    wall, floor = material == NAMES.index("wall"), material == NAMES.index("floor")
    along = np.where(side, line(2, 1.5), line(0, 1.5))
    return (floor & up & (line(0, 1.2) | line(2, 1.5))) | (wall & ~up & (along | line(1, 1.15))) | (wall & up & line(2, 1.5))


def noise(place, scale):
    """Smooth random numbers from -1 to 1 for places in space."""
    p = place * scale
    return (np.sin(p[:, 0] * 2.1 + np.sin(p[:, 1] * 1.7 + 1.0) * 1.4) + np.sin(p[:, 2] * 2.6 + np.sin(p[:, 0] * 2.3) * 1.6)
            + np.sin(p[:, 1] * 3.1 + p[:, 2] * 1.3)) / 3.0


def redden(picture):
    """Red lamps, and no other light."""
    picture[:, :, :3] = np.clip(picture[:, :, :3] * np.array([1.35, 0.5, 0.48]), 0, 255).astype(np.uint8)
    return picture


def quarters(is_lit=True, lamp_count=3):
    """Forty beds: ten rows, on both sides, two above each other. Without light only the doorway is there, from the hangar behind you. With
    fewer than three lamps it is the moment in which they come on, the furthest first."""
    ceiling = [((0.0, 3.3, 14.0), 3.6, 0.9), ((0.0, 3.3, 8.6), 3.6, 0.9), ((0.0, 3.3, 3.2), 4.6, 0.9)][:lamp_count]
    lamps = ceiling + [((0.0, 2.6, -0.4), 2.6 if lamp_count == 3 else 0.3)]
    scene = Scene((0.12, 1.9, -1.2), lamps if is_lit else [((0.0, 2.9, -1.0), 2.2)], 0.04 * lamp_count if is_lit else 0.0)
    length = 17.2
    scene.box((-9, 9), (-1, 0), (-3, length), "floor")
    scene.box((-9, 9), (3.6, 4), (-3, length), "wall")
    scene.box((-9, 9), (0, 4), (length, length + 1), "wall")
    for side in (-1, 1):
        wall = sorted((side * 3.5, side * 4.0))
        scene.box(wall, (0, 4), (2.2, length), "wall")
        # The posts of the doorway, right in front.
        scene.box(sorted((side * 1.85, side * 4.0)), (0, 4), (1.7, 2.1), "frame")
        for row in range(10):
            near = 2.9 + row * 1.42
            head, foot = side * 3.45, side * 1.45
            for floor in (0.35, 1.65):
                scene.box(sorted((head, foot)), (floor, floor + 0.12), (near, near + 0.95), "frame")
                scene.box(sorted((head, foot + side * 0.05)), (floor + 0.12, floor + 0.28), (near + 0.03, near + 0.92), "linen")
                scene.box(sorted((side * 2.85, foot + side * 0.03)), (floor + 0.13, floor + 0.31), (near + 0.01, near + 0.94), "blanket")
                scene.box(sorted((side * 3.4, side * 3.0)), (floor + 0.28, floor + 0.42), (near + 0.15, near + 0.8), "linen")
            for z in (near - 0.02, near + 0.93):
                scene.box(sorted((foot, foot + side * 0.07)), (0, 2.35), (z, z + 0.05), "frame")
    for z in (3.2, 8.6, 14.0):
        scene.box((-0.5, 0.5), (3.5, 3.58), (z - 0.12, z + 0.12), "warm", 1.0 if is_lit and z > 14.0 - 5.4 * lamp_count + 0.1 else 0.0)
    # The duty list, on the left post, and on the right one the light switch behind its pipe.
    scene.box((-2.36, -1.95), (1.45, 2.25), (1.66, 1.7), "paper", 0.95 if is_lit and lamp_count == 3 else 0.3)
    for line in range(9):
        y = 2.13 - line * 0.075
        scene.box((-2.31, -2.11 + 0.05 * (line * 7 % 3)), (y, y + 0.03), (1.64, 1.66), "wall", 0.1)
    scene.box((2.4, 2.5), (0, 4), (1.55, 1.68), "frame")
    scene.box((2.12, 2.32), (1.48, 1.8), (1.64, 1.7), "frame", 0.75 if is_lit and lamp_count == 3 else 0.3)
    scene.box((2.18, 2.26), (1.6, 1.72), (1.6, 1.64), "green" if is_lit and lamp_count == 3 else "soot", 1.0)
    if is_lit:
        return scene.draw()

    def swallow(place, material, light):
        return material, light * np.clip((3.6 - place[:, 2]) / 1.6, 0.0, 1.0)

    return redden(scene.draw(swallow))


def hangar(is_lit=True, has_still=False):
    """Empty, burnt, and the big door is open. Without the breaker there are only two red lamps, one of them over the switchboard. The
    still of Marrow stands behind the crates on the left, and runs."""
    lamps = [((2.5, 6.0, 5.0), 17.0, 0.9), ((-5.0, 5.4, 11.0), 14.0, 0.5), ((-3.0, 5.0, -2.0), 9.0)]
    if has_still:
        lamps.append(((-6.5, 2.1, 6.5), 1.3, 1.0))
    scene = Scene((-0.6, 2.4, -3.0), lamps if is_lit else [((-4.3, 4.6, 4.2), 8.0), ((6.0, 5.6, 3.0), 7.0)], 0.15 if is_lit else 0.07)
    length = 15.0
    scene.box((-20, 20), (-1, 0), (-5, length), "floor")
    scene.box((-20, 20), (7.0, 8), (-5, length), "wall")
    for side in (-1, 1):
        scene.box(sorted((side * 8.0, side * 9.0)), (0, 8), (-5, length), "wall")
        for z in (1.5, 6.0, 10.5):
            scene.box(sorted((side * 7.5, side * 8.0)), (0, 7), (z, z + 0.5), "frame")
        # Beside the opening, and the two halves of the door that slid away into the wall.
        scene.box(sorted((side * 4.2, side * 9.0)), (0, 8), (length, length + 0.6), "wall")
        scene.box(sorted((side * 3.6, side * 4.6)), (0, 5.2), (length - 0.5, length), "frame")
        scene.box((side * 3.7, side * 3.7 + 0.12), (0, 0.06), (-4, length), "warm", 0.45)
    scene.box((-5, 5), (5.2, 8), (length, length + 0.6), "wall")
    for z in (1.5, 6.0, 10.5):
        scene.box((-8, 8), (6.6, 7.0), (z, z + 0.5), "frame")
    # Clamps that hold no ship, and crates that nobody came back for.
    for x in (-1.9, 1.7):
        scene.box((x, x + 0.4), (0, 1.0), (7.0, 7.5), "frame")
        scene.box((x - 0.1, x + 0.5), (1.0, 1.2), (6.5, 8.0), "frame")
    scene.box((-6.4, -5.2), (0, 1.0), (4.0, 5.2), "crate")
    scene.box((-6.1, -5.3), (1.0, 1.7), (4.2, 5.0), "crate")
    scene.box((-7.2, -6.4), (0, 0.8), (6.0, 6.9), "crate")
    if has_still:
        # A kettle with a lid, a pipe that goes up and comes down again on the right, and a cup below it.
        scene.box((-7.45, -6.65), (0.75, 1.6), (7.1, 7.8), "copper")
        scene.box((-7.25, -6.85), (1.6, 1.9), (7.2, 7.6), "copper")
        scene.box((-7.1, -7.0), (1.9, 2.5), (7.3, 7.4), "copper")
        scene.box((-7.1, -6.1), (2.4, 2.5), (7.3, 7.4), "copper")
        scene.box((-6.2, -6.1), (1.3, 2.5), (7.3, 7.4), "copper")
        scene.box((-6.3, -6.0), (0.8, 1.1), (7.2, 7.5), "linen", 0.8)
        scene.box((-7.3, -6.8), (0.86, 1.0), (7.04, 7.1), "warm", 1.0)
    if is_lit:
        scene.box((2.2, 2.8), (6.4, 6.6), (4.8, 5.2), "warm", 1.0)
    # The switchboard: three breakers, and the middle one is the one that burnt through.
    scene.box((-5.3, -3.9), (0, 2.5), (6.0, 6.5), "frame")
    scene.box((-5.15, -4.05), (0.35, 2.3), (5.96, 6.0), "soot", 0.8)
    for bottom in (0.5, 1.1, 1.7):
        if is_lit or bottom != 1.1:
            scene.box((-4.98, -4.45), (bottom, bottom + 0.42), (5.85, 5.96), "linen", 0.72)
        scene.box((-4.34, -4.16), (bottom + 0.12, bottom + 0.3), (5.9, 5.96), "green" if is_lit else "red", 1.0)

    def burn(place, material, light):
        # From a place on the floor to the right, up along the wall. It comes from within.
        reach = np.linalg.norm((place - np.array([6.6, 0.2, 7.6])) * np.array([0.75, 0.62, 0.62]), axis=1)
        black = reach + noise(place, 1.3) * 0.7 + noise(place, 3.4) * 0.35 < 2.9
        near = reach + noise(place, 1.9) * 0.9 < 4.0
        flat = material != NAMES.index("sky")
        material = np.where(black & flat, NAMES.index("soot"), material)
        return material, np.where(near & flat & ~black, light * 0.55, light)

    picture = scene.draw(burn) if is_lit else redden(scene.draw(burn))
    stars = np.random.default_rng(12)
    scale = HEIGHT // 180
    dark = np.argwhere((picture[:, :, :3].sum(axis=2) < 40) & (np.mgrid[0:HEIGHT, 0:WIDTH][0] < 110 * scale))
    inside = dark[(abs(dark[:, 1] - 165 * scale) < 34 * scale) & (dark[:, 0] > 60 * scale)]
    for y, x in inside[stars.permutation(len(inside))[:46]]:
        picture[y, x, :3] = stars.choice([90, 150, 220]) * np.array([0.9, 0.92, 1.0])
    return picture


def shut_door():
    """The same door for all the rooms that stay shut. The game writes the name on it."""
    scene = Scene((0.0, 1.7, -2.4), [((-1.6, 3.2, 0.4), 4.4), ((1.9, 2.95, 2.4), 1.6)], 0.1)
    scene.box((-9, 9), (-1, 0), (-4, 4), "floor")
    scene.box((-9, 9), (3.5, 4), (-4, 4), "wall")
    scene.box((-9, 9), (0, 4), (3.4, 4), "wall")
    for side in (-1, 1):
        scene.box(sorted((side * 3.4, side * 9.0)), (0, 4), (-4, 4), "wall")
        scene.box(sorted((side * 1.45, side * 1.8)), (0, 3.0), (3.0, 3.4), "frame")
        scene.box(sorted((side * 0.02, side * 1.45)), (0, 2.75), (3.2, 3.4), "wall")
        scene.box(sorted((side * 0.25, side * 1.2)), (0.35, 1.15), (3.12, 3.2), "frame")
        for bottom in (0.4, 0.9, 2.3):
            scene.box(sorted((side * 0.12, side * 0.2)), (bottom, bottom + 0.3), (3.12, 3.2), "warm", 0.55)
    scene.box((-1.8, 1.8), (2.75, 3.1), (3.0, 3.4), "frame")
    scene.box((-1.05, 1.05), (1.6, 2.15), (3.14, 3.2), "soot", 0.5)  # Where the name goes.
    scene.box((2.05, 2.35), (1.2, 1.75), (3.3, 3.4), "frame")
    scene.box((2.12, 2.28), (1.55, 1.66), (3.26, 3.3), "red", 1.0)
    scene.box((2.12, 2.28), (1.36, 1.4), (3.26, 3.3), "soot", 0.0)
    scene.box((-1.9, -1.3), (3.4, 3.48), (0.2, 0.6), "linen", 1.0)
    scene.box((-3.4, -3.2), (2.4, 2.55), (-4, 3.4), "frame")
    scene.box((-3.4, -3.25), (2.1, 2.2), (-4, 3.4), "crate")
    return scene.draw()


def halden():
    """The room of the commander who wrote the log: a desk with the lamp still on, a bed that is made, and a window. Only as a whole screen."""
    scene = Scene((0.1, 1.75, -2.6), [((-0.9, 1.75, 1.55), 2.1, 1.0), ((1.6, 3.0, -0.6), 2.2)], 0.1)
    scene.box((-9, 9), (-1, 0), (-5, 4), "floor")
    scene.box((-9, 9), (3.2, 4), (-5, 4), "wall")
    scene.box((-9, 9), (0, 4), (3.2, 4), "wall")
    for side in (-1, 1):
        scene.box(sorted((side * 3.3, side * 9.0)), (0, 4), (-5, 4), "wall")
        scene.box(sorted((side * 3.1, side * 3.3)), (0, 3.2), (1.2, 1.5), "frame")
    scene.box((-1.5, 1.1), (0.92, 1.0), (1.1, 2.1), "crate")
    for x in (-1.45, 0.95):
        scene.box((x, x + 0.1), (0, 0.92), (1.15, 2.05), "frame")
    # The lamp, and the open log with its lines.
    scene.box((-1.1, -1.0), (1.0, 1.5), (1.75, 1.85), "frame")
    scene.box((-1.25, -0.75), (1.45, 1.62), (1.55, 1.95), "warm", 1.0)
    scene.box((-0.5, -0.06), (1.0, 1.03), (1.2, 1.65), "paper", 1.0)
    scene.box((-0.04, 0.4), (1.0, 1.03), (1.2, 1.65), "paper", 1.0)
    for line in range(6):
        z = 1.25 + line * 0.065
        scene.box((-0.46, -0.14 - 0.05 * (line % 3)), (1.03, 1.034), (z, z + 0.02), "soot", 0.3)
        if line > 1:
            scene.box((0.0, 0.3 - 0.06 * (line * 2 % 3)), (1.03, 1.034), (z, z + 0.02), "soot", 0.3)
    # The chair, the bed and a cupboard.
    scene.box((-0.3, 0.35), (0.5, 0.58), (0.35, 0.85), "frame")
    scene.box((0.3, 0.38), (0.58, 1.1), (0.35, 0.85), "frame")
    scene.box((1.7, 3.2), (0.3, 0.45), (1.7, 3.1), "frame")
    scene.box((1.72, 3.2), (0.45, 0.62), (1.72, 3.1), "linen")
    scene.box((1.7, 2.75), (0.46, 0.66), (1.7, 3.1), "blanket")
    scene.box((2.8, 3.15), (0.62, 0.78), (1.9, 2.9), "linen")
    scene.box((-3.0, -2.1), (0, 2.2), (2.5, 3.2), "frame")
    for y in (0.15, 0.85, 1.55):
        scene.box((-2.92, -2.18), (y, y + 0.55), (2.46, 2.5), "wall")
    scene.box((-0.9, 0.9), (1.75, 2.7), (3.12, 3.2), "frame")
    scene.box((-0.8, 0.8), (1.85, 2.6), (3.08, 3.12), "sky")
    picture = scene.draw()
    stars = np.random.default_rng(3)
    dark = np.argwhere(picture[60:200, 200:460, :3].sum(axis=2) < 30)
    for y, x in dark[stars.permutation(len(dark))[:50]]:
        picture[y + 60, x + 200, :3] = stars.choice([110, 160, 230])
    return picture


def stores():
    """The stores behind the door that Commander Halden's key opens: racks that somebody emptied, one box, and a list that says which ships
    flew in and out. Only as a whole screen."""
    scene = Scene((0.0, 1.75, -3.0), [((0.0, 3.0, 0.2), 3.2, 0.5), ((0.9, 2.3, 1.6), 1.1)], 0.1)
    scene.box((-9, 9), (-1, 0), (-6, 5), "floor")
    scene.box((-9, 9), (3.3, 4), (-6, 5), "wall")
    scene.box((-9, 9), (0, 4), (3.6, 5), "wall")
    for side in (-1, 1):
        scene.box(sorted((side * 3.4, side * 9)), (0, 4), (-6, 5), "wall")
    scene.box((-0.5, 0.5), (3.22, 3.3), (0, 0.5), "linen", 1.0)
    # Racks along the wall, all of them empty, and one in front of the wall to the right.
    for left in (-1.55, 0.05, 1.65):
        for x in (left, left + 1.38):
            scene.box((x, x + 0.08), (0, 2.6), (2.7, 2.78), "frame")
            scene.box((x, x + 0.08), (0, 2.6), (3.4, 3.48), "frame")
        for y in (0.35, 1.1, 1.85, 2.55):
            scene.box((left, left + 1.46), (y, y + 0.06), (2.7, 3.5), "frame")
    for y in (0.35, 1.1, 1.85):
        scene.box((2.9, 3.3), (y, y + 0.06), (-0.6, 2.1), "frame")
    for z in (-0.6, 0.7, 2.05):
        scene.box((2.9, 2.97), (0, 2.3), (z, z + 0.07), "frame")
    # The one box that is left, and two crates that nobody wanted.
    scene.box((0.45, 1.05), (1.16, 1.5), (2.8, 3.2), "green", 0.6)
    scene.box((0.58, 0.92), (1.5, 1.6), (2.85, 3.15), "linen", 0.4)
    scene.box((-2.5, -1.9), (0, 0.5), (1.3, 1.9), "crate")
    scene.box((1.5, 1.8), (0, 0.3), (1.2, 1.5), "crate")
    # The list on its stand.
    scene.box((-1.5, -0.9), (1.2, 2.15), (0.05, 0.1), "paper", 0.9)
    for line in range(7):
        scene.box((-1.43, -1.0 - 0.06 * (line % 3)), (2.02 - line * 0.11, 2.05 - line * 0.11), (0.03, 0.05), "soot", 0.2)
    scene.box((-1.56, -0.84), (1.15, 2.2), (0.1, 0.15), "frame")
    scene.box((-1.24, -1.16), (0, 1.15), (0.1, 0.16), "frame")
    return scene.draw()


def whole_screens():
    """What fills the whole screen: the forty beds, the room of Commander Halden, the beds while the lamps come on, the hangar, and the
    stores. In the order of ScenePicture in GameApp/GameTextures.h."""
    global WIDTH, HEIGHT, FOCAL_PIXELS
    before = WIDTH, HEIGHT, FOCAL_PIXELS
    WIDTH, HEIGHT, FOCAL_PIXELS = WIDTH * 2, HEIGHT * 2, 356.0
    screens = np.stack([quarters(), halden(), quarters(False), quarters(lamp_count=1), quarters(lamp_count=2), hangar(), stores()])
    WIDTH, HEIGHT, FOCAL_PIXELS = before
    return screens


def write_dds(path, slices):
    """As Tools/BakeSprites.py does, with one picture for each room."""
    count, height, width = slices.shape[:3]
    words = np.zeros(37, "<u4")
    words[0:6] = 0x20534444, 124, 0x100F, height, width, width * 4
    words[7] = 1
    words[19:22] = 32, 4, 0x30315844
    words[27] = 0x1000
    words[32:36] = 28, 3, 0, count
    path.write_bytes(words.tobytes() + slices.tobytes())


def main():
    rooms = np.stack([hangar(), quarters(), shut_door(), hangar(False), quarters(False), hangar(has_still=True)])
    write_dds(ROOT / "OutpostCommander" / "Assets" / "Textures" / "Rooms.dds", rooms)
    write_dds(ROOT / "OutpostCommander" / "Assets" / "Textures" / "FirstEvening.dds", whole_screens())
    if len(sys.argv) > 1:
        from PIL import Image

        sheet = np.concatenate(list(rooms), axis=0)
        Image.fromarray(sheet).resize((WIDTH * 2, HEIGHT * 2 * len(rooms)), Image.Resampling.NEAREST).save(sys.argv[1])


if __name__ == "__main__":
    main()
