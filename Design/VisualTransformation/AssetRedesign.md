# Asset redesign

Status: 2 January 2027. Sizes *now* are **measured** in the DDS files at `d67d640`, as width by height of the drawn pixels over all facings, without exhaust. Sizes *proposed* come from the concept sprites or are targets.

## What exists

31 textures and the palette, together **74.17 MB** uncompressed. The renderer has 64 places and uses 31. The largest: Rock 10.62, Freighter 8.20, FirstEvening 6.45, WrenWreck 4.59, RamWreck 4.26, WrenFits 4.01 MB.

## Sprites in flight

| Object | Now | Proposed | Cell | What changes | Stage |
|---|---|---|---|---|---|
| **Outpost** | 166x135 | **197x150** *(concept)* | 256x208, same | New model, see below | 2 |
| **RadarDish** | separate, at offset (56, -40) | same size, new offset | same | Stands behind the habitat on a mast. The offset is tested, so the test moves with it | 2 |
| **Wren** | 66–72 x 38–45 | **62–70 x 36–46** *(concept)*, target 66–72 long | 112x80, same | Ivory ramp, guns at the tips, darker canopy, tapered flames | 2 |
| **WrenFits** | follows the Wren | same rule: small, in ship colors (decided) | same | Baked again with the new model, or the differences no longer fit | 2 |
| **Ram** | 56–68 x 38–44 | **56–67 x 41–45** *(concept)* | 104x80, same | Three prow plates, slate body, vents, red engines, a charge row | 2 |
| **OwnRam, DisguisedRam** | from the Ram | same | same | `Tools/PaintOwnShips.py` must run after every change of the Ram | 2 |
| **Wreck** (Farshield) | 137x56 | 137–150 x 56–70 | 208x144, same | A broken spine, one dark corridor that you look into, a torn name plate | 2 |
| **Rock** | radius 26, 17, 9 units | **same radii.** 74, 51, 29 wide *(concept)* | 96x96, same | Broken faces with large planes where pieces came off | 2 |
| **Beacon** | 27x41 | same | same | New ramp only | 2 |
| **Lurker** | 34–57 x 21–34 | 40–60 x 20–32 | 96x80, same | Narrower, a hooked nose, darker, red slit along the spine | 3 |
| **Freighter, Courier** | 48–141 x 42–85 | same | 184x116, same | New ramp, containers in two muted colors | 3 |
| **Scout** | 31–47 x 19–28 | same | same | New ramp, clearer wings | 3 |
| **EscapePod** | 18–32 x 17–23 | same | same | Ivory, one amber window: somebody is in it | 3 |
| **WrenWreck, RamWreck, LurkerWreck, ScoutWreck** | follow the ships | same | same | After the ships, from the same models | 3 |
| **CargoCrate, Finds, Mine, AccessCard** | small | same | same | New ramp, one clear shape each | 3 |

**No cell grows.** So no texture coordinate, no frame count and no memory changes in Stage 2, apart from the additions below. That is a rule, not an accident: it keeps the risk in the pictures.

**Collision does not change.** Radii live in `GameCommon` and belong to the server. A rock sprite must cover its radius: the concept rocks of 74, 51 and 29 pixels stand for 52, 34 and 18 units across, which are 73.5, 48 and 25.5 pixels on the long axis. Each rock is checked against that before it goes in. The outpost has no collision, and gets none.

## The station in detail

![Now above, proposed below](Images/NativeResolution/compare-station-states.png)

| Part | Concept size | Job |
|---|---|---|
| Habitat with cupola and keel | 88 wide, 12 sides | The center. The belt of windows shows power |
| Hangar | 90 wide, mouth **79 wide**, with 13 pixels of lit wall above a deck that is visible | Wider than the Wren. Lit from inside. Guide lamps on the floor |
| Two arms | 9 wide, 18 long | Red lamp on the left, green on the right, as on a ship |
| Workshop with tanks | 42 wide | Left, on a corridor of 7 pixels |
| Power module with two radiators | 48 wide | Right, on a corridor of 6 pixels |
| Mast and dish | 40 high | The dish stays a sprite of its own, because it turns |

**One hangar, not several.** The brief says *entrances*. At 200 pixels one believable mouth for a ship of 70 fits, two do not.

**Docking stays as it is.** The dock lies 75 pixels below the middle of the station and the arms end at 66. So a docked Wren stands with its nose between the arms, without any change in `GameLogic`. Flying in to the back wall would be a new maneuver and is not proposed.

**The ten frames keep their order.** `GameApp/GameTextures.h` and the code that picks them do not change, except for D6.

| Frame | Shows | Chosen by |
|---|---|---|
| Abandoned | No light. Shutter in pieces, mast short, dish fallen, one radiator half gone | No power |
| Emergency first lamp, Emergency hangar | Two red lamps, then the hangar behind in dim red. **The hull stays slate** | Power is Emergency or BreakerAboard |
| Full power first lamp, hangar lights, window | Arms, hangar, belt of windows, one after the other | The seconds after full power |
| Restored, and with the beacon dark | Belt and cupola lit, two windows in the workshop, green ring back | Power is Full |
| Supplied, and with the beacon dark | Every window, all guide lamps, power module lit, crates on the left arm | **D6.** Never chosen today |

A repaired part is shown by the frame, never by an extra sprite on top. Nothing is shown that the game does not know.

## Background and effects

| Asset | Now | Proposed | Stage |
|---|---|---|---|
| **Planet** | 440x440, one, full dither | 440x440, two tones of ground and clouds in flat bands, a thin lit air. One row more for the night side of the Belt | 2 |
| **Stars** | 390 dots from code | Three baked layers that repeat, 640x360 each: far, middle, and a few crosses | 2 |
| **MvpEffects** | 48 frames, **never drawn** | Use them: shield hit, scan pulse, pickup, repair, docking cue. Recolor first | 2 and 3 |
| **Impact, muzzle, explosion** | Squares from code | Two small sheets of hard shapes, 6 and 8 frames | 2 |
| **Rock of the Warren** | The same as elsewhere | Not a new texture: another slice of the palette ([RenderingArchitecture.md](RenderingArchitecture.md)) | 3 |

## Interface and rooms

`Interface`, `MvpUi`, `FindIcons` and the alphabets stay. New cells: a frame for the scanner, its five marks, the corners of a selection. `Rooms` and `FirstEvening` get the new ramps and amber light in Stage 3. The faces of the crew stay, Stefan likes them.

## Pipeline

Blender stays the source. Every model stays in `Art/<Object>.blend`, is drawn by `Tools/RenderSprites.py`, and may have a layer of hand-made pixels in `Art/<Object>.touch.png`.

1. **The palette first,** in one commit, and **all** objects baked with it. A mix of two palettes in one picture looks broken.
2. Then one object per commit: model, preview, DDS, text in `Art/MvpAssets.md`.
3. The concept script holds the shapes of the station, the Wren and the Ram as numbers. Stage 2 opens them in Blender, details them and saves them under `Art/`. From then on the `.blend` is the source and the script is history.
4. `Art/Outpost.touch.png` holds hand-made pixels on the old station. They cannot fit the new model, so the file goes, git keeps it, and a new layer starts where the new model needs one.
5. Every bake runs twice and the files are compared byte by byte.

`MvpAtlases.json`, `GenerateMvpAtlases.py` and `BakeMvpAtlases.py` write all three atlases at once. Commit only those that were meant to change.
