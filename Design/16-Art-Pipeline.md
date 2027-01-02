# From Blender to the game

Status: 31 December 2026. **Decided:** sprites are rendered from 3D models and then touched up, all textures are DDS, and an object is one file with material, light and normal, from which the shader picks the color. **Built:** the tool, the files, and the light of shots and explosions. **Proposed:** how to touch up. The engineering is in [ADR-008](ADR/ADR-008-surface-sprites.md), what it should look like in [15-Look-and-Interface.md](15-Look-and-Interface.md), and the list of every model and atlas in [Art/MvpAssets.md](../Art/MvpAssets.md).

## The route

1. **Silhouette first.** A hull must be recognizable as a black shape at game size, in every facing.
2. **A simple model** in Blender with a few large shapes. Detail smaller than two pixels turns to noise.
3. **Render** it with one command. That limits the colors to the shared palette and draws the outline.
4. **Touch up by hand** at the very end, and only what the model cannot solve.

![The Wren: sixteen facings, with the engines off, a small flame and the full flame](../Art/Preview/Wren.png)

The Wren, not touched up by hand. The facings hold together as one ship while it turns.

## The tool

```powershell
blender --background Art\Wren.blend --python Tools\RenderSprites.py
```

It needs Blender 5.2 LTS and nothing else. `Art/<Object>.blend` is the source, and `Art/Palette.json` holds the colors all objects share. The tool writes `<Object>.dds` and `Palette.dds` to `OutpostCommander/Assets/Textures`, and `Art/Preview/<Object>.png` to look at, also on GitHub. The DDS files are committed, so nobody needs Blender to build the game.

The model follows these rules:

| In Blender | In the game |
|---|---|
| Nose along +X, up is +Z, 1 unit | 1 pixel along the X axis on screen |
| Name of a material | A row of five colors in `Palette.json`. Any other name is refused |
| A collection called "Frame ..." | One row of pictures, such as engines off, small flame, full flame |
| A collection called "Fit ..." | One row in a second file, such as `WrenFits.dds`, with only the pixels that this find changes. The game draws it on top of the ship |
| Resolution of the render | Size of one picture. The tool refuses a model that does not fit in it |
| Property "facings" on the scene | 1 for something that never turns, such as a rock. Otherwise sixteen |

The tool does not use Blender's own renderer. It reads the geometry, modifiers included, and shoots nine rays per pixel, so there is no smoothing to switch off and the same model always gives the same bytes. **It ignores image textures and shader nodes.** At 60 pixels a material per face is enough; for a large outpost that may turn out too little.

**Measured** on the Wren, on a cloud machine with Blender as a Python module: 48 pictures of 112 by 80 take 4.1 seconds and 1.72 MB, or 165 KB compressed by gzip. Two runs give identical files.

**Git cannot merge a `.blend`,** so only one person at a time works on a ship.

## What is in a file

**One DDS per object, a texture array with one slice per picture.** An object is a ship with all its facings and engine states. The size and the number of pictures are in the file itself, and the cell can differ per ship. So two people can work on two ships at once.

**No color is stored.** The four channels of a pixel are:

| Channel | Holds |
|---|---|
| Red | Material, a row in the palette. 0 is empty |
| Green | Light from the left, with the ship's shadow on itself |
| Blue, alpha | The normal, to the right and up. The third part follows from these two |

![What is in the file, and what it makes possible](Images/study-art-pipeline.png)

**Why no ordinary normal map.** A color picture with a normal map beside it multiplies the two, and the result leaves the palette. In the picture above the ship goes from 19 colors to 467, with soft gradients. Working in palette steps gives 47, and it still looks drawn. It has three more advantages:

- One file per object instead of two.
- Shade, heat and a player's own color scheme ([07-Ships.md](07-Ships.md)) can become another palette instead of another set of sprites. None of these is built.
- The normals come from the model, so nobody ever paints them.

**What it costs:** every color must be in the palette, a DDS opened in Visual Studio looks strange, and the shader does more work per pixel.

**What stays plain color** are the pictures that no explosion lights: the interface with both alphabets, the planet, the portraits, the rooms of the station.

| Made by | Gives |
|---|---|
| `Tools/RenderSprites.py` | Every object with a model that the game loads |
| `Tools/BakeSprites.py` | `Interface.dds`, `Planet.dds` |
| `Tools/BakeRooms.py` | `Rooms.dds`, the pictures of the station, and `FirstEvening.dds`, the two that fill the screen |
| `Tools/BakeMvpAtlases.py` | `CrewPortraits.dds`, `MvpUi.dds`, `MvpEffects.dds`, from the PNG files in `Art/` |
| `Tools/BakeSounds.py` | The placeholder sounds |
| `Tools/Studies/Draw.py` | The drawn pictures with which the design was worked out. [What each of them draws](../Tools/Studies/README.md) |

The outpost has a separately baked rotating radar dish that follows its full-power state. Farshield's wreck has rotating loose debris and brief sparks, and its distress signal is visible as a pulsing buoy nearby. The Wren and Raiders use six rows for engine and lamp states at each original facing. [Art/MvpAssets.md](../Art/MvpAssets.md) records the animation layouts.

**Made and loaded, but not in play:** the Freighter, Scout, access card, recoverable shipwrecks and the atlases for effects and interface. Their animated hulls and wrecks can be inspected with `--art-preview`. The cargo crate is in play as the caller. The mine has a model and no DDS.

## Light in the game

![An explosion below the Wren, a hit on a rock, and a heavy shot that reaches the Ram](Images/study-explosion-light.png)

The shader adds the light of nearby shots and explosions, in whole steps of the palette, and only then picks the color. In the picture, which is older than the present fight, the hit on the rock lights the hull of the Lurker as well, and a heavy blue shot, now the Lance, turns the side of the Ram blue. How strong and how far each light reaches is a first guess, in `BattleView::AddLights`.

## Touching up by hand

**This is the weak point.** The touch-up decides whether it looks like pixel art or like a small 3D picture. But a model that changes afterwards makes every touched pixel wrong, there are sixteen facings of each, and facings touched up one by one can flicker when the ship turns.

**The proposal:** solve it in the model first, and use hand work only at the end, for what can be repeated exactly in every facing: cockpit, emblem and engine. *Dead Cells* works this way: corrections are made in the 3D model, and stray pixels are accepted because speed is the point ([article](https://www.gamedeveloper.com/production/art-design-deep-dive-using-a-3d-pipeline-for-2d-animation-in-i-dead-cells-i-)).

**The tool is ready for it.** Paint in `Art/<Object>.touch.png`, the same size as the preview and empty elsewhere. The tool lays it on top each time, so a new render never destroys it, and refuses colors outside the palette. It cannot see that the model below has moved. No such file exists yet.

**To look at on the Wren:** the cockpit nearly vanishes when seen from behind, so nose and tail are told apart mainly by the engines. And the dark wing tips can run into the black of space, where a lighter upper edge would help.

**Not known yet:** how many hours sixteen facings take. That decides whether six hulls are realistic, so it should be measured on this ship before a second one is designed ([17-Playing-and-Testing.md](17-Playing-and-Testing.md)).

## Adding something

**An object:**

1. Make `Art/<Object>.blend` by the rules above, and render it.
2. Add its name to `TextureId` and `TEXTURE_COUNT` in `GameApp/GameTextures.h`, and at the same place in the list of `GameTextures.cpp`, with the number of pictures. The game refuses to start when that number is wrong.
3. Add the DDS to `OutpostCommander.vcxproj` and to `GameAppTests.vcxproj`, each with its `.filters`.
4. Look at it in the game: `OutpostCommander.exe --art-preview <Object>`. Up and down choose an object, left and right a picture, L switches a light on.

**A material** goes at the end of `Palette.json`. Anywhere else it shifts the numbers in every object, and then all of them must be rendered again. A changed color only needs one object to be rendered, which writes `Palette.dds`. The looks, such as hit and friend, are in `Art/PaletteLooks.json`, in the order of `Look` in `GameApp/GameCanvas.h` ([ADR-036](ADR/ADR-036-palette-looks.md)).

**A sound:** a `.wav` file, an entry in `OutpostCommander/Assets/Audio.json`, a name in `SoundId` and `SOUND_COUNT` in `GameApp/GameSounds.h` and in the list of `GameSounds.cpp`, and the file in the same project files. Replacing one is only the file. The settings are in [ADR-009](ADR/ADR-009-sound.md).

## Considered

- **One sheet for all sprites.** Every new object moved things in the script and in the code, and two people could not work on two ships. The flame of the Wren also ran into the edge of its cell unnoticed.
- **A color picture with a normal map,** and **color only.** The first leaves the palette, the second cannot be lit.
- **Drawing the 3D models live** at 640×360, with the same palette in the shader. It would give smooth turning instead of sixteen facings, and no sprite files. It loses the hand work and a fixed picture per facing, so edges crawl when a ship turns slowly. If visible weapons in sixteen facings become too much, this is the way out, and the Blender models would be used unchanged.
