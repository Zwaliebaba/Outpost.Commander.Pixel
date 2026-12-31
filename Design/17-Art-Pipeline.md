# From Blender to the game

Status: in the game since 30 December 2026, light from shots and explosions included. What a sprite file contains is decided by Stefan. How it is built is in [ADR-008](ADR/ADR-008-surface-sprites.md).

Stefan asked three things: one DDS per object instead of one for everything, a tool that turns a Blender model into pixel art, and a start on normal maps. The short answers: yes, with all pictures of an object in that one file; yes, and it works; and yes, but a normal map beside a finished color picture is the wrong form for pixel art.

## 1. One DDS per object

`Tools/BakeSprites.py` and `GameApp/SpriteSheet.h` both stated where every sprite lies in one sheet of 1536 by 1120. Every new object moves things in both, and two people cannot work on two ships at once. One file per object solves that.

- **An object is a ship with all its facings and engine states**, not one picture. The Wren is one file with 48 pictures.
- **The file is a texture array**, one slice per picture. The size and the number of pictures are in the DDS header, so there is no table to keep up for objects. The cell can differ per ship. That is needed: in the old 96 by 80 cell the full flame of the Wren runs into the edge in five of the sixteen facings, unnoticed until this tool refused to draw it.
- **What it costs is in the renderer.** All sprites are drawn in one call, in order of depth. With one texture bound at a time, every change of object would break that call. Direct3D 12 can bind all textures as one array, with a texture number per sprite, and then it remains one call. This is one change in `SpriteRenderer` and its shaders, which then need shader model 5.1.
- Small things that belong together stay together: the font, the arrows and the other signs in one `Interface.dds`.

## 2. The tool

```powershell
blender --background Art\Wren.blend --python Tools\RenderSprites.py
```

`Art/Wren.blend` is the source from now on, `Art/Palette.json` holds the colors all objects share, and `Art/Preview/Wren.png` shows the result, also on GitHub. The model follows four rules:

| In Blender | In the game |
|---|---|
| Nose along +X, up is +Z, 1 unit | 1 pixel along the X axis on screen |
| Name of a material | A row of five colors in `Palette.json`. Any other name is refused |
| A collection called "Frame ..." | One row of pictures, such as engines off, small flame, full flame |
| A collection called "Fit ..." | One row in a second file, `WrenFits.dds`, with only the pixels that this item changes. The game draws it on top of the ship |
| Resolution of the render | Size of one picture |

The scene has a camera that shows roughly what the game will show. The tool does not use Blender's own renderer. It reads the geometry, modifiers included, and shoots nine rays per pixel, so there is no smoothing to switch off and the same model always gives the same bytes. **It ignores image textures and shader nodes.** At 60 pixels a material per face is enough; for the large outpost that may turn out too little.

![Upper rows today, lower rows from Blender](Images/study-wren-blender.png)

Rows one and three are today's sprites, rows two and four come from the Blender model. All 48 pictures take 4 seconds.

**The weak point is touching up by hand.** That was decided in Q7, but a model that changes afterwards makes every touched pixel wrong, and there are sixteen facings of each. Proposal: solve it in the model first, and use hand work only at the end. *Dead Cells* works this way: corrections are made in the 3D model, and stray pixels are accepted because speed is the point ([article](https://www.gamedeveloper.com/production/art-design-deep-dive-using-a-3d-pipeline-for-2d-animation-in-i-dead-cells-i-)). For what remains, paint in `Art/Wren.touch.png`, the same size as the preview and empty elsewhere. The tool lays it on top each time, so a new render never destroys it, and refuses colors outside the palette. It cannot see that the model below has moved.

## 3. The normal map

**Today it would change nothing.** Light always comes from the left and light is for the looks only, both by decision. A normal map earns its place when something else gives light: shots, explosions, engines. Those exist in the fight, so it is worth having. It has to be decided before many ships are made, because it determines what the files contain.

**The usual form is wrong here.** A color picture with a normal map beside it multiplies the two, and the result leaves the palette. In the picture below the ship goes from 19 colors to 467, with soft gradients. Working in palette steps gives 47, and it still looks drawn.

![What is in the file, and what it makes possible](Images/study-art-pipeline.png)

So a sprite file stores no color at all (decided). The four channels of a pixel are:

| Channel | Holds |
|---|---|
| Red | Material, a row in the palette. 0 is empty |
| Green | Light from the left, with the ship's shadow on itself |
| Blue, alpha | The normal, to the right and up. The third part follows from these two |

The shader adds the light of nearby explosions to the green channel and only then picks the color. This has three more advantages. It is one file per object instead of two. Shade, heat and a player's own color scheme ([05-Ships.md](05-Ships.md)) become another palette instead of another set of sprites, as the bottom row shows. And the normals come from the model, so nobody ever paints them.

It costs this: every color must be in the palette, a DDS opened in Visual Studio looks strange, and the shader does more work per pixel. The planet is a smooth picture that no explosion lights, so it stays an ordinary color texture.

## What was considered and not chosen

**Drawing the 3D models live** at 640 by 360, with the same palette in the shader. It would give smooth turning instead of sixteen facings, and no sprite files. It loses the hand work and a fixed picture per facing, so edges crawl when a ship turns slowly. If ten visible weapons times sixteen facings become too much, this is the way out, and the Blender models would be used unchanged.

## Measured

On the Wren, on a cloud machine with Blender 5.2.6 LTS as a Python module:

- 48 pictures of 112 by 80: 4.1 seconds, 1.72 MB, 165 KB compressed by gzip. Two runs give identical files.
- `Wren.blend` is about 0.1 MB. Git cannot merge a `.blend`, so only one person at a time works on a ship.

**Not tested yet:** the command above in the Blender application on Windows. The explosion in the study picture of section 3 is a calculation, the ones below come from the game.

## In the game

![Above the old sheet, below the new files](Images/study-sprites-in-game.png)

The same two moments drawn by the game, above with the old sheet and below with the new files. The Wren, the Ram, the Lurker, the mine and the nine rocks are Blender models now. The rocks kept their shapes, at most three pixels smaller, so what you see still fits what you collide with. The mine has a model but no DDS, because nothing in the game shows it.

## Light in the game

![An explosion below the Wren, a hit on a rock, and a heavy shot that reaches the Ram](Images/study-explosion-light.png)

Drawn by the game at twice the size. The hit on the rock lights the hull of the Lurker as well, and the heavy shot turns the side of the Ram blue. How strong and how far each light reaches is a first guess, in `BattleView::AddLights`.
