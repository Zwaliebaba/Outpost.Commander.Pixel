#!/usr/bin/env python3
"""Editable, original native-pixel art for the first playable Outpost MVP.

Run with a Python environment containing Pillow:
    python Art/Source/GenerateMvpAtlases.py

It writes only the source PNG atlases, their layout JSON and inspection PNGs.
The game's texture baker handles the plain-RGBA DDS export.
"""
import json
import math
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont


ART = Path(__file__).resolve().parent.parent
PREVIEW = ART / "Preview"
PREVIEW.mkdir(parents=True, exist_ok=True)

# World palette ramps and existing interface semantic colors. Portrait skin
# and hair ramps are additional color art for the plain-color interface.
INK = "#080714"
PANEL = "#0A0C1C"
NIGHT = "#141224"
DARK = "#242236"
STEEL_DARK = "#383850"
STEEL = "#52526E"
STEEL_LIGHT = "#787A9A"
PALE = "#AEB2CA"
WHITE = "#E8ECF8"
HULL_DARK = "#22203A"
HULL_MID = "#464668"
BLUE_DARK = "#1A2C6E"
BLUE = "#2C54AA"
BLUE_LIGHT = "#60A0E2"
CYAN = "#60D2EC"
ICY = "#D6F0FF"
ALLY = "#8CBEFF"
GREEN_DARK = "#124E42"
GREEN = "#227C54"
GREEN_LIGHT = "#4EB268"
GREEN_BRIGHT = "#5ED678"
GREEN_PALE = "#A0E08C"
AMBER = "#FFCE54"
AMBER_DARK = "#8B662F"
ORANGE = "#FF7030"
RED_DARK = "#6C1624"
RED_MID = "#A6262C"
RED = "#F04E42"
RED_LIGHT = "#FF886C"
MUTED = "#929AB8"
ALPHA_CLEAR = (0, 0, 0, 0)


def new(size):
    return Image.new("RGBA", size, ALPHA_CLEAR)


def ddraw(image):
    return ImageDraw.Draw(image)


def poly(draw, points, fill, outline=None):
    draw.polygon(points, fill=fill, outline=outline)


def box(draw, bounds, fill, outline=None):
    draw.rectangle(bounds, fill=fill, outline=outline)


def line(draw, points, fill, width=1):
    draw.line(points, fill=fill, width=width)


def ellipse(draw, bounds, fill=None, outline=None, width=1):
    draw.ellipse(bounds, fill=fill, outline=outline, width=width)


def point(draw, xy, fill):
    draw.point(xy, fill=fill)


def outline_pixels(image, color=INK):
    result = new(image.size)
    draw = ddraw(result)
    width, height = image.size
    alpha = image.getchannel("A")
    for y in range(height):
        for x in range(width):
            if alpha.getpixel((x, y)):
                for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                    at = x + dx, y + dy
                    if 0 <= at[0] < width and 0 <= at[1] < height:
                        point(draw, at, color)
    result.alpha_composite(image)
    return result


def icon(name):
    image = new((16, 16))
    draw = ddraw(image)

    def p(points, color, outline=None):
        poly(draw, points, color, outline)

    def b(x, y, x1, y1, color, outline=None):
        box(draw, (x, y, x1, y1), color, outline)

    def l(points, color, width=1):
        line(draw, points, color, width)

    def e(bounds, fill=None, outline=None, width=1):
        ellipse(draw, bounds, fill, outline, width)

    def pt(x, y, color):
        point(draw, (x, y), color)

    def crosshair(color, solid=False):
        e((3, 3, 12, 12), None, color)
        l([(7, 0), (7, 4)], color)
        l([(7, 11), (7, 15)], color)
        l([(0, 7), (4, 7)], color)
        l([(11, 7), (15, 7)], color)
        if solid:
            b(6, 6, 8, 8, color)

    def ship_chevron(color, bright, double=False):
        p([(7, 2), (13, 11), (10, 10), (7, 7), (4, 10), (2, 11)], color)
        l([(3, 9), (7, 3), (12, 9)], bright)
        if double:
            l([(4, 13), (7, 10), (10, 13)], bright)

    def eye(color, hidden=False):
        p([(1, 7), (4, 4), (7, 3), (11, 4), (14, 7), (11, 10), (7, 11), (4, 10)], DARK, color)
        e((5, 5, 9, 9), color)
        b(7, 6, 8, 8, INK)
        if hidden:
            l([(3, 12), (12, 3)], INK, 3)
            l([(3, 12), (12, 3)], MUTED)

    if name == "LightCannon":
        p([(1, 11), (3, 7), (5, 7), (10, 2), (14, 3), (14, 6), (8, 11), (7, 14), (3, 14)], STEEL, INK)
        p([(4, 8), (11, 2), (13, 3), (6, 10)], PALE)
        p([(6, 12), (12, 5), (14, 6), (8, 12), (7, 14)], HULL_DARK)
        b(12, 3, 13, 5, INK)
        l([(2, 11), (5, 8), (5, 12)], GREEN_LIGHT)
    elif name == "SmallShield":
        p([(7, 1), (12, 3), (13, 6), (11, 10), (7, 14), (3, 10), (2, 6), (3, 3)], BLUE_DARK, INK)
        p([(7, 2), (11, 4), (12, 6), (10, 10), (7, 12), (4, 9), (3, 5)], BLUE, CYAN)
        p([(7, 3), (8, 4), (8, 7), (5, 10), (4, 7), (4, 5)], BLUE_LIGHT)
        l([(4, 5), (5, 4), (7, 4)], ICY)
        p([(7, 8), (9, 5), (10, 6), (10, 9), (7, 11)], HULL_DARK)
    elif name == "FocusedScanner":
        p([(2, 10), (5, 8), (7, 8), (11, 10), (13, 12), (10, 14), (5, 14), (2, 12)], GREEN_DARK, INK)
        p([(3, 11), (5, 9), (10, 9), (12, 11), (9, 12), (6, 12)], GREEN_LIGHT)
        l([(4, 10), (4, 6), (6, 3), (10, 2), (12, 4), (12, 8)], STEEL, 2)
        l([(4, 6), (6, 3), (10, 3), (11, 4)], PALE)
        l([(7, 5), (8, 9)], CYAN, 2)
        b(7, 5, 8, 6, ICY)
    elif name == "HeatRadiator":
        p([(1, 10), (6, 8), (14, 11), (11, 14), (4, 14)], GREEN_DARK, INK)
        p([(2, 10), (6, 9), (12, 11), (10, 12), (5, 12)], GREEN)
        for x, y in ((4, 7), (7, 5), (10, 3)):
            p([(x - 1, y), (x + 1, y - 2), (x + 3, y - 1), (x + 3, y + 6), (x, y + 7)], RED_DARK, INK)
            l([(x, y), (x + 1, y - 1), (x + 2, y)], ORANGE)
            l([(x + 1, y + 1), (x + 1, y + 5)], RED)
    elif name == "ProwPlate":
        p([(3, 2), (9, 1), (12, 4), (13, 8), (12, 12), (9, 14), (3, 13), (6, 8)], STEEL, INK)
        p([(4, 3), (8, 2), (11, 5), (11, 7), (7, 7)], PALE)
        l([(5, 3), (8, 2), (11, 5)], WHITE)
        p([(7, 9), (11, 9), (11, 11), (9, 13), (5, 12)], HULL_MID)
        l([(8, 8), (12, 8)], AMBER)
        pt(8, 5, HULL_DARK)
        pt(8, 11, HULL_DARK)
    elif name == "Afterburner":
        p([(1, 9), (5, 7), (5, 11)], ORANGE)
        l([(2, 9), (6, 9)], AMBER, 2)
        p([(5, 5), (8, 4), (8, 14), (5, 13)], HULL_MID, INK)
        l([(6, 6), (6, 12)], RED_LIGHT)
        p([(8, 4), (12, 4), (14, 7), (14, 11), (12, 14), (8, 14)], STEEL, INK)
        l([(9, 6), (12, 6), (13, 8)], PALE)
        b(9, 8, 10, 12, RED)
        l([(7, 14), (14, 14)], GREEN_LIGHT, 2)
    elif name == "Blueprint":
        p([(2, 1), (11, 1), (13, 3), (13, 14), (2, 14)], BLUE_DARK, CYAN)
        p([(10, 1), (13, 4), (10, 4)], BLUE_LIGHT)
        l([(4, 6), (7, 4), (10, 6), (8, 9), (5, 9), (4, 6)], ICY)
        l([(4, 11), (11, 11)], STEEL_LIGHT)
        l([(4, 12), (8, 12)], CYAN)
    elif name == "Metal":
        p([(1, 9), (6, 3), (12, 3), (14, 7), (9, 13), (2, 13)], STEEL, INK)
        p([(2, 9), (6, 4), (12, 4), (9, 8)], PALE)
        p([(2, 10), (8, 10), (8, 13), (2, 12)], HULL_MID)
        p([(9, 9), (13, 5), (13, 7), (9, 12)], STEEL_DARK)
        l([(5, 7), (10, 5)], WHITE)
    elif name == "Ice":
        p([(7, 1), (12, 3), (14, 8), (10, 13), (5, 14), (1, 9), (3, 4)], BLUE, INK)
        p([(7, 2), (8, 6), (4, 9), (2, 8), (4, 4)], ICY)
        p([(8, 6), (11, 4), (13, 8), (10, 11), (5, 13), (5, 10)], CYAN)
        p([(8, 7), (10, 11), (8, 13), (6, 11)], BLUE_DARK)
    elif name == "Cell":
        p([(4, 2), (9, 2), (9, 4), (12, 4), (12, 12), (10, 14), (3, 14), (2, 12), (2, 5), (4, 4)], STEEL, INK)
        b(5, 3, 8, 4, PALE)
        b(4, 6, 10, 11, BLUE_DARK)
        b(5, 6, 6, 10, BLUE_LIGHT)
        p([(8, 5), (6, 8), (8, 8), (7, 12), (10, 8), (8, 8)], AMBER)
        b(4, 12, 10, 12, PALE)
    elif name == "HaldenCard":
        p([(2, 3), (12, 3), (14, 5), (14, 11), (2, 11)], HULL_MID, INK)
        b(3, 4, 5, 10, GREEN)
        b(6, 5, 9, 7, AMBER)
        l([(10, 5), (12, 5)], PALE)
        pt(11, 7, WHITE)
        l([(6, 9), (12, 9)], STEEL_LIGHT)
        l([(3, 3), (12, 3)], PALE)
    elif name == "Cargo":
        p([(1, 5), (7, 2), (14, 5), (14, 11), (8, 14), (1, 11)], AMBER_DARK, INK)
        p([(2, 5), (7, 3), (13, 5), (8, 8)], AMBER)
        p([(8, 8), (13, 6), (13, 10), (8, 13)], "#61442B")
        p([(2, 6), (7, 9), (7, 13), (2, 10)], "#BD8133")
        l([(4, 4), (10, 7), (10, 12)], STEEL)
    elif name == "Docking":
        l([(2, 12), (2, 3), (13, 3), (13, 12)], PALE, 2)
        b(3, 5, 4, 10, AMBER)
        b(11, 5, 12, 10, AMBER)
        p([(7, 5), (11, 9), (9, 9), (9, 13), (6, 13), (6, 9), (4, 9)], CYAN)
    elif name == "Repair":
        p([(2, 12), (7, 7), (6, 4), (7, 2), (10, 1), (10, 4), (12, 5), (14, 3), (14, 6), (12, 8), (9, 8), (5, 14), (3, 14)], PALE, INK)
        l([(3, 12), (7, 8)], GREEN_LIGHT)
        pt(4, 12, DARK)
        l([(8, 3), (9, 2)], WHITE)
    elif name == "Beacon":
        p([(3, 12), (7, 9), (12, 12), (12, 13), (7, 15), (3, 13)], STEEL, INK)
        l([(7, 4), (7, 12)], PALE, 2)
        b(6, 3, 8, 5, AMBER)
        l([(4, 2), (3, 4), (3, 6)], CYAN)
        l([(10, 2), (12, 4), (12, 6)], CYAN)
        pt(7, 2, WHITE)
    elif name == "Quest":
        p([(7, 1), (13, 7), (7, 14), (1, 7)], AMBER_DARK, AMBER)
        p([(7, 3), (11, 7), (7, 12), (3, 7)], AMBER)
        b(7, 5, 7, 8, INK)
        pt(7, 10, INK)
    elif name == "Wreck":
        p([(1, 5), (5, 2), (8, 4), (7, 6), (11, 4), (14, 6), (11, 10), (13, 12), (8, 12), (7, 9), (4, 12), (2, 10)], STEEL, INK)
        l([(2, 5), (5, 3), (7, 4)], PALE)
        l([(9, 6), (12, 5), (13, 6)], PALE)
        l([(6, 7), (8, 8), (6, 9)], RED_MID)
        pt(10, 14, MUTED)
    elif name == "OwnTrace":
        e((2, 2, 13, 13), None, ALLY)
        e((4, 4, 11, 11), None, BLUE)
        p([(7, 4), (10, 10), (7, 8), (4, 10)], ICY)
        pt(7, 1, WHITE)
    elif name == "PlayerMarker":
        crosshair(WHITE)
        p([(7, 3), (11, 11), (7, 8), (3, 11)], GREEN_BRIGHT)
        pt(7, 5, WHITE)
    elif name == "FriendMarker":
        ship_chevron(BLUE, ALLY, True)
    elif name == "EnemyMarker":
        p([(2, 3), (13, 3), (7, 13)], RED_DARK, RED)
        l([(4, 4), (7, 9), (11, 4)], RED_LIGHT)
        pt(7, 11, WHITE)
    elif name == "UnknownMarker":
        p([(7, 1), (13, 7), (7, 14), (1, 7)], PANEL, MUTED)
        l([(5, 4), (8, 4), (9, 5), (9, 6), (7, 8), (7, 9)], WHITE)
        pt(7, 11, WHITE)
    elif name == "SelectedMarker":
        for x, y, dx, dy in ((2, 2, 1, 1), (13, 2, -1, 1), (2, 13, 1, -1), (13, 13, -1, -1)):
            l([(x + dx * 3, y), (x, y), (x, y + dy * 3)], WHITE)
        pt(7, 7, CYAN)
    elif name == "Consider":
        e((1, 3, 14, 12), PANEL, CYAN)
        e((4, 4, 10, 10), BLUE_DARK, BLUE_LIGHT)
        e((6, 5, 9, 8), CYAN)
        pt(7, 6, WHITE)
        l([(10, 10), (13, 13)], PALE, 2)
    elif name == "Hail":
        p([(1, 3), (13, 3), (13, 10), (8, 10), (5, 14), (5, 10), (1, 10)], DARK, ALLY)
        for x in (4, 7, 10):
            b(x, 6, x + 1, 7, WHITE)
    elif name == "Use":
        p([(4, 2), (6, 2), (10, 7), (12, 6), (14, 8), (14, 11), (11, 14), (7, 14), (3, 11), (1, 8), (2, 6), (4, 8), (5, 8)], PALE, INK)
        p([(6, 4), (11, 9), (11, 11), (8, 12), (6, 9)], STEEL_LIGHT)
        l([(2, 7), (3, 9), (5, 9)], WHITE)
    elif name == "GunsSafeCursor":
        p([(1, 1), (1, 12), (4, 9), (7, 14), (10, 13), (7, 8), (12, 8)], WHITE, INK)
        p([(2, 3), (2, 9), (4, 7), (8, 7)], ALLY)
    elif name == "GunsLiveCursor":
        crosshair(RED_LIGHT)
        e((5, 5, 10, 10), None, AMBER)
        pt(7, 7, WHITE)
    elif name == "HeatCold":
        e((2, 2, 13, 13), PANEL, BLUE_LIGHT)
        l([(7, 4), (7, 11)], ICY)
        l([(4, 5), (10, 10)], CYAN)
        l([(4, 10), (10, 5)], CYAN)
        pt(7, 7, WHITE)
    elif name == "HeatWarm":
        e((2, 2, 13, 13), PANEL, AMBER)
        p([(6, 12), (4, 9), (7, 5), (8, 2), (9, 7), (11, 9), (9, 12)], AMBER)
        p([(6, 11), (7, 8), (8, 10), (9, 12)], WHITE)
    elif name == "HeatHot":
        e((2, 2, 13, 13), PANEL, ORANGE)
        p([(5, 12), (3, 9), (6, 5), (7, 7), (9, 2), (10, 7), (12, 9), (10, 12)], ORANGE)
        p([(6, 11), (6, 9), (8, 6), (10, 10), (8, 12)], AMBER)
        pt(8, 10, WHITE)
    elif name == "Overheated":
        p([(7, 1), (14, 13), (1, 13)], RED_DARK, ORANGE)
        b(6, 5, 8, 8, AMBER)
        b(7, 10, 7, 11, WHITE)
        l([(1, 1), (3, 3)], RED)
        l([(12, 3), (14, 1)], RED)
    elif name == "TraitMetallic":
        p([(3, 5), (8, 2), (13, 5), (12, 11), (7, 14), (2, 10)], STEEL, PALE)
        p([(3, 5), (8, 3), (12, 5), (7, 7)], WHITE)
        p([(7, 8), (12, 6), (11, 10), (7, 13)], HULL_DARK)
        l([(3, 8), (6, 10)], MUTED)
    elif name == "TraitStill":
        e((2, 2, 13, 13), None, MUTED)
        b(5, 5, 10, 10, BLUE_DARK, WHITE)
        pt(6, 6, CYAN)
    elif name == "TraitCold":
        l([(7, 2), (7, 13)], ICY)
        l([(2, 5), (12, 10)], CYAN)
        l([(2, 10), (12, 5)], CYAN)
        l([(5, 4), (7, 6), (9, 4)], BLUE_LIGHT)
        l([(5, 11), (7, 9), (9, 11)], BLUE_LIGHT)
    elif name == "SignalLive":
        e((2, 2, 13, 13), None, CYAN)
        e((5, 5, 10, 10), BLUE, CYAN)
        b(7, 7, 8, 8, WHITE)
    elif name == "SignalCharted":
        e((2, 2, 13, 13), None, MUTED)
        p([(7, 4), (10, 7), (7, 10), (4, 7)], PANEL, MUTED)
        pt(7, 7, WHITE)
    elif name in ("ScannerNoise", "NeutralNoReading", "ScannerJammed"):
        e((1, 3, 14, 12), BLUE_DARK, STEEL_LIGHT)
        for y in range(4, 12):
            for x in range(2, 14):
                inside = ((x - 7.5) / 5.8) ** 2 + ((y - 7.5) / 3.6) ** 2 <= 1
                middle = ((x - 7.5) / 2.4) ** 2 + ((y - 7.5) / 1.8) ** 2 <= 1
                # Stable integer hash rather than a repeating diagonal pattern:
                # a true quiet patch is a lack of otherwise random dot noise.
                value = ((x + 1) * 73856093 ^ (y + 1) * 19349663 ^ (x + 3) * (y + 5) * 83492791) & 0xFFFFFFFF
                value = ((value ^ (value >> 13)) * 1274126177) & 0xFFFFFFFF
                n = (value ^ (value >> 16)) % 19
                if inside and name == "NeutralNoReading" and middle:
                    pt(x, y, BLUE_DARK)
                elif inside and name == "ScannerJammed":
                    pt(x, y, (DARK, CYAN, WHITE, MUTED)[n % 4])
                elif inside and n < 10:
                    pt(x, y, BLUE_LIGHT if n < 8 else CYAN)
        if name == "ScannerJammed":
            l([(3, 7), (5, 9), (7, 5), (9, 10), (12, 6)], WHITE)
    elif name == "ScannerOff":
        e((2, 2, 13, 13), PANEL, MUTED)
        l([(7, 2), (7, 7)], WHITE, 2)
        l([(3, 12), (12, 3)], INK, 3)
        l([(3, 12), (12, 3)], MUTED)
    elif name == "ScannerPulse":
        e((2, 3, 13, 12), None, BLUE_LIGHT)
        e((5, 5, 10, 10), None, CYAN)
        b(7, 7, 8, 8, WHITE)
        l([(7, 7), (12, 4)], CYAN)
    elif name.startswith("Slot"):
        states = {
            "SlotWorking": (GREEN_DARK, GREEN_BRIGHT),
            "SlotDamaged": (AMBER_DARK, AMBER),
            "SlotOff": (DARK, RED),
            "SlotEmpty": (PANEL, MUTED),
        }
        bg, rim = states[name]
        p([(4, 2), (11, 2), (13, 4), (13, 11), (11, 13), (4, 13), (2, 11), (2, 4)], bg, rim)
        if name == "SlotWorking":
            l([(4, 7), (7, 10), (11, 5)], GREEN_PALE, 2)
        elif name == "SlotDamaged":
            l([(8, 4), (5, 8), (9, 8), (6, 12)], AMBER, 2)
        elif name == "SlotOff":
            l([(5, 5), (10, 10)], RED, 2)
            l([(10, 5), (5, 10)], RED, 2)
        else:
            b(5, 5, 10, 10, None, STEEL_LIGHT)
    elif name == "PanelCorner":
        b(0, 0, 15, 15, (10, 12, 28, 230))
        l([(0, 15), (0, 0), (15, 0)], HULL_MID)
        l([(1, 7), (1, 1), (7, 1)], STEEL_LIGHT)
        l([(2, 3), (2, 2), (3, 2)], CYAN)
    elif name == "PanelEdge":
        b(0, 0, 15, 15, (10, 12, 28, 230))
        l([(0, 0), (15, 0)], HULL_MID)
        l([(0, 1), (15, 1)], STEEL_DARK)
    elif name == "PanelFill":
        b(0, 0, 15, 15, (10, 12, 28, 230))
    elif name == "PanelDivider":
        l([(0, 7), (15, 7)], HULL_MID)
        l([(0, 8), (15, 8)], NIGHT)
    elif name == "Dialogue":
        p([(1, 2), (14, 2), (14, 10), (7, 10), (3, 14), (3, 10), (1, 10)], PANEL, CYAN)
        l([(3, 5), (12, 5)], WHITE)
        l([(3, 7), (9, 7)], PALE)
    elif name == "Loot":
        p([(1, 6), (5, 2), (11, 2), (14, 6), (13, 12), (7, 14), (2, 11)], AMBER_DARK, INK)
        p([(2, 6), (5, 3), (10, 3), (13, 6), (8, 8)], AMBER)
        p([(1, 7), (7, 9), (13, 7), (13, 12), (7, 14), (2, 12)], STEEL)
        b(6, 8, 8, 10, WHITE, AMBER_DARK)
    elif name == "Hangar":
        p([(1, 13), (1, 5), (4, 2), (11, 2), (14, 5), (14, 13)], STEEL, INK)
        p([(3, 12), (3, 6), (5, 4), (10, 4), (12, 6), (12, 12)], PANEL, PALE)
        b(2, 10, 3, 13, AMBER)
        b(12, 10, 13, 13, AMBER)
        l([(6, 11), (7, 9), (8, 11)], GREEN_BRIGHT)
    elif name == "Rescue":
        e((1, 1, 14, 14), PANEL, ALLY)
        p([(6, 3), (9, 3), (11, 5), (11, 10), (9, 12), (6, 12), (4, 10), (4, 5)], PALE, INK)
        b(6, 5, 9, 9, BLUE_LIGHT)
        b(7, 6, 8, 10, WHITE)
        l([(6, 8), (9, 8)], WHITE)
        pt(7, 13, CYAN)
    elif name == "Keyword":
        p([(1, 3), (12, 3), (14, 5), (14, 11), (1, 11)], PANEL, STEEL_LIGHT)
        l([(3, 5), (11, 5)], AMBER)
        l([(3, 7), (9, 7)], AMBER)
        l([(3, 9), (11, 9)], AMBER)
    elif name == "OwnCargo":
        p([(2, 6), (7, 3), (13, 6), (13, 11), (8, 14), (2, 11)], BLUE_DARK, ALLY)
        p([(3, 6), (7, 4), (12, 6), (8, 8)], BLUE_LIGHT)
        p([(7, 8), (9, 8), (11, 5), (12, 6), (9, 11)], WHITE)
    elif name == "Route":
        l([(2, 12), (4, 10), (5, 8), (8, 8), (9, 5)], CYAN, 2)
        p([(7, 3), (13, 2), (12, 8)], ALLY)
        b(1, 12, 3, 14, WHITE)
    elif name == "ClearRoute":
        l([(2, 11), (5, 8), (8, 8), (11, 4)], GREEN_BRIGHT, 2)
        p([(8, 3), (14, 2), (13, 8)], GREEN_PALE)
        l([(5, 12), (7, 14), (11, 10)], WHITE)
    elif name == "Visible":
        eye(AMBER)
    elif name == "Unseen":
        eye(ALLY, True)
    elif name.startswith("Threat"):
        count = int(name[-1])
        for i in range(5):
            x = 1 + i * 3
            height = 3 + i * 2
            b(x, 13 - height, x + 1, 13, PANEL, MUTED)
            if i < count:
                b(x, 13 - height, x + 1, 13, (ALLY, CYAN, AMBER, ORANGE, RED)[i])
    elif name == "PanelButton":
        b(1, 4, 14, 12, DARK, HULL_MID)
        l([(2, 5), (13, 5)], BLUE_LIGHT)
        l([(2, 11), (13, 11)], NIGHT)
        l([(5, 8), (10, 8)], AMBER)
    else:
        raise ValueError(f"No authored icon named {name}")

    if name in {"PlayerMarker", "FriendMarker", "EnemyMarker", "SelectedMarker", "GunsLiveCursor"}:
        return outline_pixels(image)
    return image


ICON_ROWS = [
    ["LightCannon", "SmallShield", "FocusedScanner", "HeatRadiator", "Blueprint", "Metal", "Ice", "Cell"],
    ["HaldenCard", "Cargo", "Docking", "Repair", "Beacon", "Quest", "Wreck", "OwnTrace"],
    ["PlayerMarker", "FriendMarker", "EnemyMarker", "UnknownMarker", "SelectedMarker", "Consider", "Hail", "Use"],
    ["GunsSafeCursor", "GunsLiveCursor", "HeatCold", "HeatWarm", "HeatHot", "Overheated", "TraitMetallic", "TraitStill"],
    ["TraitCold", "SignalLive", "SignalCharted", "ScannerNoise", "NeutralNoReading", "ScannerJammed", "ScannerOff", "ScannerPulse"],
    ["SlotWorking", "SlotDamaged", "SlotOff", "SlotEmpty", "PanelCorner", "PanelEdge", "PanelFill", "PanelDivider"],
    ["Dialogue", "Loot", "Hangar", "Rescue", "Keyword", "OwnCargo", "Route", "ClearRoute"],
    ["Visible", "Unseen", "Threat1", "Threat2", "Threat3", "Threat4", "Threat5", "PanelButton"],
    ["ProwPlate", "Afterburner"],
]


# Skin tones are separate from the world surface shader. Each tuple is a
# stepped left-lit ramp from deep shade to the small bright highlight.
SKIN_RAMPS = {
    "deep": ("#422633", "#714139", "#A76548", "#CF9264", "#E6B988"),
    "medium": ("#57313B", "#895446", "#C08760", "#E4AF83", "#F5D0A2"),
    "light": ("#633D44", "#9E655C", "#D29776", "#F0C1A0", "#FBE0BA"),
    "olive": ("#493338", "#7E584A", "#AF8A60", "#DCB47E", "#EFD09B"),
    "old": ("#5B4245", "#9A6D62", "#CCA182", "#E4BA97", "#F4D6B2"),
}

HAIR_RAMPS = {
    "natural": ("#161223", "#372A3B", "#594048"),
    "dark": ("#161321", "#322636", "#5F4446"),
    "brown": ("#33232C", "#633D34", "#946342"),
    "auburn": ("#402736", "#884936", "#CA8050"),
    "gray": ("#383850", "#73758A", "#B6BECA"),
    "silver": ("#55566A", "#9DA4B9", "#D9DDE9"),
}


PORTRAITS = [
    dict(name="Ines", skin="deep", hair="natural", cut="curls", face="oval", clothes="engineering", brows="calm", detail="comms"),
    dict(name="Renn", skin="medium", hair="dark", cut="cropped", face="square", clothes="gunnery", brows="stern", detail="stubble"),
    dict(name="Suri", skin="olive", hair="dark", cut="bob", face="slim", clothes="scanner", brows="calm", detail="headset"),
    dict(name="Marrow", skin="old", hair="gray", cut="retired", face="broad", clothes="cargo", brows="weary", detail="beard"),
    dict(name="Pim", skin="light", hair="auburn", cut="tuft", face="youth", clothes="cadet", brows="hope", detail="freckles"),
    dict(name="CommanderA", skin="medium", hair="brown", cut="swept", face="oval", clothes="command", brows="calm", detail="none"),
    dict(name="CommanderB", skin="deep", hair="natural", cut="buzz", face="broad", clothes="command", brows="stern", detail="goatee"),
    dict(name="CommanderC", skin="light", hair="silver", cut="sidepart", face="slim", clothes="command", brows="weary", detail="none"),
]


def portrait(spec):
    """48x48 face built from authored, hard-edged pixel clusters.

    All figures share the same camera, body crop and left light. The silhouettes,
    facial proportions and role details are deliberately different.
    """
    im = new((48, 48))
    dr = ddraw(im)
    sd, ss, sm, sl, sh = SKIN_RAMPS[spec["skin"]]
    hd, hm, hl = HAIR_RAMPS[spec["hair"]]

    # Uniforms. Every officer has Farshield's understated green affiliation
    # accent and practical clothing, with differences for individual stations.
    uniforms = {
        "engineering": (GREEN_DARK, "#276C61", "#49948A", AMBER, "tool"),
        "gunnery": (DARK, "#414A64", "#798097", GREEN_BRIGHT, "plate"),
        "scanner": (BLUE_DARK, "#34496D", "#657996", CYAN, "comms"),
        "cargo": ("#373737", "#535644", "#85866D", GREEN_LIGHT, "pocket"),
        "cadet": ("#263653", "#496481", "#7999AE", GREEN_PALE, "cadet"),
        "command": (DARK, HULL_MID, PALE, GREEN_BRIGHT, "rank"),
    }
    ud, um, ul, accent, uniform_detail = uniforms[spec["clothes"]]

    poly(dr, [(3, 47), (3, 44), (6, 39), (10, 36), (16, 34), (19, 31), (28, 31),
              (32, 34), (38, 36), (43, 40), (45, 44), (45, 47)], INK)
    poly(dr, [(4, 47), (6, 42), (10, 39), (16, 35), (22, 33), (28, 33), (34, 36),
              (39, 38), (43, 43), (44, 47)], um)
    poly(dr, [(5, 44), (10, 39), (16, 36), (20, 36), (18, 40), (13, 41), (9, 47),
              (5, 47)], ul)
    poly(dr, [(29, 34), (35, 36), (41, 40), (44, 45), (44, 47), (32, 47),
              (31, 41), (27, 38)], ud)
    poly(dr, [(17, 30), (29, 29), (29, 34), (32, 36), (24, 42), (16, 36)], sd, INK)
    poly(dr, [(19, 30), (26, 30), (26, 35), (23, 38), (18, 35)], sm)
    poly(dr, [(20, 31), (23, 31), (22, 35), (19, 34)], sl)
    p = lambda a, c, o=None: poly(dr, a, c, o)
    l = lambda a, c, w=1: line(dr, a, c, w)
    b = lambda a, c, o=None: box(dr, a, c, o)
    p([(15, 33), (19, 34), (24, 40), (21, 43), (15, 38), (14, 35)], ud, INK)
    p([(29, 32), (33, 35), (30, 39), (25, 43), (24, 40), (28, 35)], ud, INK)
    l([(15, 35), (19, 36), (21, 39)], accent)
    l([(30, 35), (31, 36), (27, 40)], GREEN)
    l([(24, 42), (24, 47)], NIGHT)
    l([(11, 43), (10, 47)], ud)
    l([(37, 43), (37, 47)], NIGHT)
    if uniform_detail == "tool":
        b((9, 42, 15, 46), GREEN_DARK, INK)
        l([(11, 45), (14, 42)], PALE)
        b((13, 42, 14, 43), AMBER)
    elif uniform_detail == "plate":
        p([(5, 42), (9, 39), (14, 39), (13, 43), (9, 45), (5, 45)], STEEL_DARK, INK)
        l([(6, 42), (9, 40), (12, 40)], PALE)
    elif uniform_detail == "comms":
        b((9, 42, 14, 45), PANEL)
        b((10, 43, 11, 44), CYAN)
        b((12, 43, 12, 43), WHITE)
    elif uniform_detail == "pocket":
        b((9, 42, 15, 46), ud)
        l([(9, 42), (15, 42), (15, 45)], ul)
        b((11, 43, 12, 44), AMBER_DARK)
    elif uniform_detail == "cadet":
        l([(8, 41), (13, 41), (13, 42), (8, 42)], PALE)
        b((11, 43, 12, 44), GREEN_BRIGHT)
    else:
        l([(8, 41), (13, 41)], PALE)
        l([(8, 43), (13, 43)], AMBER)
        pt = lambda x, y, c: point(dr, (x, y), c)
        pt(9, 45, AMBER)
        pt(11, 45, AMBER)
    # Shared insignia: a small original double chevron on the right chest.
    l([(32, 43), (35, 40), (38, 43)], GREEN_BRIGHT)
    l([(34, 45), (35, 44), (36, 45)], GREEN_PALE)

    # Face outlines differ in width, jaw and crown. Features sit left of
    # center to give the bust a consistent, slight three-quarter angle.
    face_shapes = {
        "oval": [(14, 10), (20, 6), (28, 6), (33, 10), (35, 16), (34, 24), (30, 29), (26, 32), (21, 32), (16, 29), (13, 24), (12, 18)],
        "square": [(13, 10), (20, 6), (30, 7), (34, 11), (36, 17), (35, 25), (30, 31), (20, 32), (15, 28), (12, 22), (12, 16)],
        "slim": [(15, 11), (20, 6), (28, 7), (33, 11), (34, 18), (32, 25), (28, 30), (24, 33), (20, 31), (16, 27), (13, 21)],
        "broad": [(12, 12), (18, 7), (29, 6), (35, 11), (37, 18), (35, 25), (31, 30), (24, 33), (17, 30), (13, 26), (11, 20)],
        "youth": [(13, 12), (18, 7), (28, 6), (33, 10), (35, 16), (35, 22), (32, 28), (26, 32), (20, 31), (16, 28), (12, 22)],
    }
    shape = face_shapes[spec["face"]]
    p(shape, sm, INK)
    # Ear and jaw plane.
    p([(32, 19), (35, 17), (37, 18), (37, 22), (35, 25), (33, 25)], ss, INK)
    p([(34, 19), (36, 19), (36, 22), (34, 23)], sm)
    l([(35, 20), (34, 21), (35, 22)], sd)
    # Face shadow: temples, eye socket, and sculpted lower right cheek.
    p([(27, 8), (32, 11), (34, 16), (33, 20), (32, 25), (29, 29), (25, 31),
       (22, 31), (24, 29), (25, 25), (26, 21), (25, 15)], ss)
    p([(30, 12), (33, 15), (33, 18), (30, 20), (28, 19), (29, 16)], sd)
    p([(15, 12), (19, 9), (25, 10), (26, 14), (23, 16), (19, 16), (15, 18), (14, 17)], sl)
    p([(15, 19), (19, 20), (20, 22), (18, 25), (15, 24), (13, 21)], sl)
    p([(19, 10), (22, 10), (23, 11), (22, 13), (17, 13), (17, 12)], sh)
    l([(15, 22), (16, 23), (17, 23)], sh)
    # Brow shapes convey personality using only a few deliberate pixels.
    if spec["brows"] == "stern":
        l([(15, 15), (18, 15), (20, 17)], hd)
        l([(24, 17), (26, 15), (29, 15)], hd)
    elif spec["brows"] == "hope":
        l([(15, 15), (17, 14), (19, 15)], hm)
        l([(24, 15), (26, 14), (28, 15)], hm)
    elif spec["brows"] == "weary":
        l([(15, 15), (18, 15), (20, 16)], hm)
        l([(24, 16), (27, 15), (29, 16)], hm)
        l([(15, 20), (18, 21)], ss)
        l([(25, 21), (28, 20)], sd)
    else:
        l([(15, 15), (17, 15), (20, 16)], hm)
        l([(24, 16), (26, 15), (28, 15)], hm)
    # Eyes. A single warm light pixel within the smaller far eye reads at 1x.
    l([(15, 18), (18, 17), (20, 18)], sd)
    b((16, 18, 19, 19), sh)
    b((17, 18, 18, 19), INK)
    l([(24, 18), (26, 17), (29, 18)], sd)
    b((25, 18, 28, 19), sl)
    b((26, 18, 27, 19), INK)
    point(dr, (17, 18), WHITE)
    point(dr, (26, 18), WHITE)
    # Nose bridge and cheek structure.
    p([(21, 17), (22, 18), (22, 21), (20, 23), (18, 23), (19, 21)], sl)
    l([(21, 18), (21, 21), (19, 22)], sh)
    l([(19, 23), (21, 24), (23, 23)], ss)
    point(dr, (22, 23), sd)
    p([(16, 26), (20, 25), (24, 25), (26, 27), (23, 30), (19, 29)], sm)
    if spec["brows"] == "hope":
        l([(18, 26), (20, 27), (23, 26)], sd)
        l([(20, 27), (22, 27)], sh)
    else:
        l([(18, 26), (21, 26), (24, 27)], sd)
        l([(20, 28), (22, 28)], sl)
    l([(20, 30), (23, 30), (25, 29)], sl)

    # Authored hair silhouettes and left-lit clusters.
    cut = spec["cut"]
    if cut == "curls":
        p([(10, 18), (10, 11), (12, 7), (14, 7), (15, 4), (20, 3), (23, 2),
           (27, 3), (30, 4), (32, 4), (35, 7), (36, 11), (37, 14), (35, 18),
           (33, 17), (31, 13), (29, 12), (27, 13), (25, 11), (22, 12),
           (19, 11), (17, 13), (14, 12), (13, 17), (12, 19)], hd, INK)
        for x, y in ((13, 8), (16, 6), (19, 4), (23, 5), (25, 8), (17, 10), (29, 5), (31, 8)):
            p([(x, y), (x + 2, y - 1), (x + 4, y + 1), (x + 3, y + 3), (x + 1, y + 3)], hm)
            l([(x + 1, y), (x + 2, y)], hl)
    elif cut == "cropped":
        p([(11, 17), (12, 10), (16, 6), (21, 4), (30, 5), (34, 9), (36, 14),
           (35, 19), (32, 18), (31, 13), (29, 12), (24, 11), (19, 12),
           (15, 13), (13, 17)], hd, INK)
        p([(14, 10), (18, 6), (23, 6), (28, 7), (29, 9), (23, 9), (17, 11)], hm)
        l([(17, 8), (22, 7), (24, 7)], hl)
    elif cut == "bob":
        p([(11, 22), (10, 15), (12, 9), (16, 5), (22, 3), (29, 4), (34, 7),
           (36, 12), (37, 22), (34, 26), (31, 26), (33, 22), (33, 16),
           (30, 12), (27, 11), (24, 10), (19, 12), (16, 14), (15, 20),
           (13, 24)], hd, INK)
        p([(13, 12), (16, 8), (21, 5), (27, 6), (31, 8), (24, 8),
           (18, 11), (15, 16)], hm)
        l([(17, 9), (21, 7), (24, 7)], hl)
        l([(12, 18), (13, 21)], hm)
    elif cut == "retired":
        p([(11, 18), (11, 13), (14, 8), (19, 6), (22, 6), (23, 8), (26, 7),
           (31, 7), (35, 12), (36, 19), (33, 21), (32, 16), (31, 12),
           (26, 11), (22, 11), (18, 12), (15, 15), (13, 20)], hm, INK)
        p([(13, 13), (16, 9), (20, 7), (22, 8), (22, 10), (18, 11),
           (16, 14), (15, 17)], hl)
        l([(27, 8), (31, 10), (33, 14)], hd)
    elif cut == "tuft":
        p([(11, 18), (12, 11), (16, 7), (17, 4), (21, 5), (24, 2), (26, 5),
           (32, 5), (35, 9), (36, 14), (35, 19), (33, 18), (32, 14),
           (29, 12), (27, 14), (23, 11), (20, 13), (15, 13), (13, 17)], hm, INK)
        p([(14, 11), (18, 7), (20, 7), (23, 5), (24, 7), (28, 6),
           (31, 8), (27, 9), (23, 8), (18, 11)], hl)
        l([(30, 10), (33, 12), (34, 16)], hd)
    elif cut == "swept":
        p([(10, 22), (10, 13), (13, 8), (17, 4), (23, 3), (30, 4), (35, 8),
           (36, 14), (35, 20), (32, 20), (32, 15), (28, 12), (24, 13),
           (19, 11), (16, 14), (14, 19), (13, 23)], hd, INK)
        p([(12, 12), (16, 7), (21, 5), (26, 5), (30, 6), (26, 8),
           (21, 8), (17, 12), (15, 16)], hm)
        l([(16, 8), (20, 7), (24, 7)], hl)
        l([(13, 15), (13, 19)], hm)
    elif cut == "buzz":
        p([(12, 16), (13, 10), (17, 7), (23, 5), (30, 6), (34, 10), (36, 16),
           (34, 18), (32, 13), (28, 11), (20, 10), (15, 13), (14, 16)], hd, INK)
        for x, y in ((16, 10), (18, 8), (21, 8), (24, 7), (26, 8), (29, 9), (31, 10), (15, 12)):
            point(dr, (x, y), hm)
    else:  # Side part, silver swept-back.
        p([(11, 19), (11, 12), (14, 7), (20, 4), (26, 4), (28, 3), (33, 6),
           (35, 11), (35, 18), (32, 20), (31, 15), (28, 12), (23, 9),
           (19, 12), (15, 14), (13, 19)], hm, INK)
        p([(13, 12), (16, 8), (22, 6), (25, 6), (23, 8), (20, 10),
           (16, 13), (14, 16)], hl)
        l([(27, 5), (26, 7), (29, 10), (31, 11)], hd)
        l([(29, 6), (32, 8), (33, 10)], hl)

    # Station-specific and character-specific details.
    detail = spec["detail"]
    if detail == "comms":
        p([(32, 18), (35, 17), (36, 19), (35, 23), (33, 24), (32, 22)], DARK, INK)
        b((33, 19, 34, 21), CYAN)
        l([(33, 23), (30, 27), (27, 27)], STEEL_LIGHT)
        pt = lambda x, y, c: point(dr, (x, y), c)
        pt(27, 27, AMBER)
    elif detail == "headset":
        l([(33, 13), (35, 15), (36, 18), (35, 23)], BLUE_LIGHT, 2)
        b((33, 19, 36, 23), DARK, INK)
        b((34, 19, 35, 20), CYAN)
        l([(33, 23), (30, 26), (27, 26)], CYAN)
        point(dr, (27, 26), WHITE)
    elif detail == "stubble":
        for xy in ((17, 27), (19, 29), (22, 30), (24, 29), (26, 28), (28, 26), (29, 24), (30, 23)):
            point(dr, xy, hm)
        l([(15, 25), (16, 27), (17, 28)], ss)
    elif detail == "beard":
        p([(15, 23), (18, 25), (20, 24), (24, 25), (27, 24), (31, 23),
           (30, 28), (26, 32), (22, 33), (18, 30), (16, 27)], hm, INK)
        p([(16, 25), (18, 26), (20, 26), (19, 28), (22, 30), (20, 31), (18, 29)], hl)
        l([(20, 26), (23, 27), (25, 26)], hd)
        l([(25, 30), (27, 28)], hl)
        l([(13, 22), (15, 24)], ss)
        l([(17, 21), (19, 22)], ss)
    elif detail == "freckles":
        for xy in ((15, 22), (17, 21), (18, 22), (24, 21), (27, 21), (29, 22)):
            point(dr, xy, ss)
    elif detail == "goatee":
        l([(19, 25), (22, 24), (24, 26)], hm)
        p([(19, 29), (22, 28), (25, 29), (24, 32), (21, 32)], hd)
        point(dr, (21, 30), hm)
    return im


EFFECT_NAMES = ["ShieldImpact", "ScanPulse", "PickupPulse", "RepairPulse", "BoostSpark", "DockingCue"]


def effect(name, frame):
    im = new((32, 32))
    dr = ddraw(im)
    t = frame / 7.0
    alpha = round(255 * (1 - 0.75 * t))

    def color(value, opacity=alpha):
        if value.startswith("#"):
            return tuple(int(value[i:i + 2], 16) for i in (1, 3, 5)) + (opacity,)
        raise ValueError(value)

    def dot(x, y, fill, size=1, opacity=alpha):
        dr.rectangle((int(x), int(y), int(x) + size - 1, int(y) + size - 1), fill=color(fill, opacity))

    def orbital(cx, cy, radius_x, radius_y, rotation, count, fill, skip=0):
        for i in range(count):
            if skip and (i + frame) % skip == 0:
                continue
            theta = math.tau * i / count + rotation
            dot(round(cx + math.cos(theta) * radius_x), round(cy + math.sin(theta) * radius_y), fill)

    if name == "ShieldImpact":
        # A local deflector ripple. Impact direction is authored toward
        # screen-right; place or rotate the presentation on the impacted side.
        radius = 8 + frame
        for i in range(19):
            theta = -1.05 + i * 2.1 / 18
            x = 15 + round(math.cos(theta) * radius)
            y = 16 + round(math.sin(theta) * radius)
            if 1 <= x <= 30 and 1 <= y <= 30:
                dot(x, y, BLUE_LIGHT, 1, alpha)
                if i % 3 != 0 and frame < 5:
                    dot(x - 1, y, CYAN, 1, alpha)
                if frame < 3 and i % 4 == 0:
                    dot(x + 1, y, WHITE, 1, alpha)
        if frame <= 3:
            dot(23, 15, ICY, 2 if frame < 2 else 1)
            dot(25 + frame, 14 - frame, WHITE)
            dot(25 + frame, 18 + frame, CYAN)
    elif name == "ScanPulse":
        radius = 3 + frame * 1.72
        orbital(15, 16, radius, radius * 0.5, 0.0, 55, CYAN, 3)
        if frame >= 2:
            orbital(15, 16, radius - 2, (radius - 2) * 0.5, 0.08, 32, BLUE_LIGHT, 4)
        if frame < 5:
            dot(15, 16, WHITE, 1, 255 - 30 * frame)
    elif name == "PickupPulse":
        # Squared fragments converge, then resolve into a small gold flash.
        radius = 12 - frame * 1.6
        for i in range(8):
            angle = i * math.tau / 8 + t * 1.2
            x = round(15 + math.cos(angle) * radius)
            y = round(16 + math.sin(angle) * radius * 0.72)
            dot(x, y, AMBER if i % 3 else WHITE, 2 if frame < 3 else 1)
            if frame < 5:
                dot(x - int(math.cos(angle) * 2), y - int(math.sin(angle) * 2), AMBER_DARK)
        if frame >= 5:
            dot(15, 16, WHITE, 2 if frame == 6 else 1)
    elif name == "RepairPulse":
        cy = 17 - round(t * 7)
        # No words in art: an original plus, with a rising particle pair.
        dr.rectangle((14, cy - 4, 16, cy + 4), fill=color(GREEN_BRIGHT))
        dr.rectangle((11, cy - 1, 19, cy + 1), fill=color(GREEN_BRIGHT))
        dr.line((15, cy - 3, 15, cy + 1), fill=color(WHITE), width=1)
        for i in range(4):
            dot(5 + i * 7, 22 - frame - (i % 2) * 4, GREEN_PALE)
    elif name == "BoostSpark":
        # Directional blue-white exhaust/speed streak, screen-right travel.
        fade = 1 - t
        p = [
            (26 - frame, 16),
            (19 - frame, 12),
            (7 + frame // 2, 13),
            (10 + frame // 2, 16),
            (5 + frame // 2, 18),
            (19 - frame, 19),
        ]
        poly(dr, p, color(BLUE_LIGHT, round(215 * fade)))
        poly(dr, [(25 - frame, 16), (18 - frame, 14), (12 + frame // 2, 16),
                  (18 - frame, 17)], color(WHITE, round(245 * fade)))
        for i in range(3):
            dot(5 + i * 4 - frame // 2, 12 + i * 4, CYAN, 1)
    elif name == "DockingCue":
        # Small sequenced amber landing lights, native pixels and safe shape.
        for i in range(4):
            x = 5 + i * 6
            pulse = 255 if i == frame // 2 else 95
            dr.line((x, 7, x, 12), fill=color(AMBER_DARK, max(50, pulse - 25)))
            dot(x, 7, AMBER, 2, pulse)
            dr.line((x, 21, x, 25), fill=color(AMBER_DARK, max(50, pulse - 25)))
            dot(x, 24, AMBER, 2, pulse)
        if frame % 2 == 0:
            dr.line((13, 14, 15, 17, 18, 14), fill=color(WHITE, 200))
    else:
        raise ValueError(name)
    return im


def compose(cells, cell_w, cell_h, columns, rows):
    if not columns * (rows - 1) < len(cells) <= columns * rows:  # Only the last row may have empty cells.
        raise ValueError("atlas grid and cells disagree")
    atlas = new((cell_w * columns, cell_h * rows))
    for i, image in enumerate(cells):
        if image.size != (cell_w, cell_h):
            raise ValueError(f"cell {i}: {image.size}")
        atlas.paste(image, ((i % columns) * cell_w, (i // columns) * cell_h))
    return atlas


def rect(index, columns, cell_w, cell_h):
    return [index % columns * cell_w, index // columns * cell_h, cell_w, cell_h]


def grid_metadata(image_name, columns, rows, cell_w, cell_h, names):
    return {
        "source": f"Art/{image_name}.png",
        "texture": f"{image_name}.dds",
        "format": "plain RGBA",
        "width": columns * cell_w,
        "height": rows * cell_h,
        "columns": columns,
        "rows": rows,
        "cellWidth": cell_w,
        "cellHeight": cell_h,
        "slices": 1,
        "entries": [
            {"name": name, **dict(zip(("x", "y", "width", "height"), rect(i, columns, cell_w, cell_h)))}
            for i, name in enumerate(names)
        ],
    }


def labeled_preview(atlas, names, columns, rows, cell_w, cell_h, zoom, path):
    # Labels and swatches are inspection helpers only, not runtime pixels.
    font = ImageFont.load_default()
    tile_w = max(cell_w * zoom + 12, 126 if cell_w == 16 else cell_w * zoom + 12)
    tile_h = cell_h * zoom + 25
    preview = Image.new("RGBA", (tile_w * columns, tile_h * rows), PANEL)
    draw = ddraw(preview)
    for i, name in enumerate(names):
        cx, cy = i % columns * tile_w, i // columns * tile_h
        x, y, w, h = rect(i, columns, cell_w, cell_h)
        cell = atlas.crop((x, y, x + w, y + h)).resize((w * zoom, h * zoom), Image.Resampling.NEAREST)
        left = cx + (tile_w - cell.width) // 2
        draw.rectangle((left - 1, cy + 2, left + cell.width, cy + 3 + cell.height), outline=STEEL_DARK)
        preview.alpha_composite(cell, (left, cy + 3))
        width = draw.textlength(name, font=font)
        draw.text((cx + max(2, int((tile_w - width) / 2)), cy + cell.height + 8), name, fill=PALE, font=font)
    preview.save(path)


def main():
    icon_names = [name for row in ICON_ROWS for name in row]
    crew_names = [person["name"] for person in PORTRAITS]
    effect_frame_names = [f"{family}{frame}" for family in EFFECT_NAMES for frame in range(8)]

    ui = compose([icon(name) for name in icon_names], 16, 16, 8, 9)
    crew = compose([portrait(person) for person in PORTRAITS], 48, 48, 4, 2)
    effects = compose([effect(name, frame) for name in EFFECT_NAMES for frame in range(8)], 32, 32, 8, 6)
    ui.save(ART / "MvpUi.png")
    crew.save(ART / "CrewPortraits.png")
    effects.save(ART / "MvpEffects.png")

    ui_data = grid_metadata("MvpUi", 8, 9, 16, 16, icon_names)
    ui_data["pageLabels"] = [
        "Equipment and materials", "World and mission objects", "Affiliation and interaction",
        "Combat and traits", "Scanner and chart states", "Slots and panels",
        "Noncombat panels and routes", "Visibility, threat and controls",
    ]
    ui_data["notes"] = {
        "PanelCorner": "Top-left nine-slice corner, rotate/mirror for other corners if desired.",
        "PanelEdge": "Top nine-slice edge, tile or rotate. PanelFill is the center.",
        "PanelDivider": "Two-pixel rule centered in its tile.",
        "GunsSafeCursor": "Cursor hotspot at (1, 1), selection and interaction.",
        "GunsLiveCursor": "Cursor hotspot at (7, 7), aim/fire mode.",
        "Threat1--Threat5": "Count/height cues remain meaningful without color.",
        "NeutralNoReading": "Ordinary scanner noise surrounding an empty spot; no pre-reveal identifier.",
    }
    crew_data = grid_metadata("CrewPortraits", 4, 2, 48, 48, crew_names)
    crew_data["pageLabels"] = ["Crew members and selectable commander portraits"]
    crew_data["notes"] = {"backing": "All portraits have alpha around their silhouettes. A dark panel backing can be supplied by the UI."}
    fx_data = grid_metadata("MvpEffects", 8, 6, 32, 32, effect_frame_names)
    fx_data["pageLabels"] = EFFECT_NAMES
    fx_data["sequences"] = [
        {"name": name, "frames": [f"{name}{frame}" for frame in range(8)], "anchor": [15, 16]}
        for name in EFFECT_NAMES
    ]
    fx_data["notes"] = {
        "ShieldImpact": "Local right-side shield ripple; orient to the impact event.",
        "ScanPulse": "Expanding 2:1 ellipse independent of the authoritative scan radius.",
        "BoostSpark": "Decorative exhaust toward screen-right; orient to ship heading or movement.",
        "gameplay": "Timing, damage boundaries and scan ranges remain authoritative in game state."
    }
    metadata = {
        "version": 1,
        "sourceGenerator": "Art/Source/GenerateMvpAtlases.py",
        "atlases": [ui_data, crew_data, fx_data],
    }
    (ART / "MvpAtlases.json").write_text(json.dumps(metadata, indent=2) + "\n", encoding="utf-8")

    labeled_preview(ui, icon_names, 8, 9, 16, 16, 5, PREVIEW / "MvpUi.png")
    labeled_preview(crew, crew_names, 4, 2, 48, 48, 4, PREVIEW / "CrewPortraits.png")
    labeled_preview(effects, effect_frame_names, 8, 6, 32, 32, 3, PREVIEW / "MvpEffects.png")
    print(f"Produced {len(icon_names)} UI tiles, {len(crew_names)} portraits and {len(effect_frame_names)} FX frames.")


if __name__ == "__main__":
    main()
