# ADR-008: One DDS per object, and the shader picks the color

30 December 2026. Accepted. Stefan chose the contents of the file; the rest follows from it. Replaces the fixed sheet of [ADR-003](ADR-003-sprite-sheet.md). The reasons and the alternatives are in [17-Art-Pipeline.md](../17-Art-Pipeline.md).

## Context

One sheet held every sprite, and a script and a header both stated its layout. Later, shots and explosions have to light the ships, and that has to stay pixel art.

## Decision

**An object is one DDS: a texture array with one slice per picture.** The size of a picture and their number come from the header of the file. `LoadGameTextures` in `GameApp` refuses a file with another number of pictures than the game shows. The rule of ADR-003 remains: uncompressed `R8G8B8A8_UNORM` with a DX10 header, no mipmaps.

**The four channels of an object are material, light, and the normal to the right and up.** `Palette.dds` has a row per material and a column for each of the five steps of light. The pixel shader turns light into a step and reads the color, so without other light nothing can leave the palette before the tint. Row 0 is empty space. Alpha in the palette says what a material does with light: 0 is empty, 128 glows by itself and takes none, 255 takes it.

**All textures are bound at once.** A sprite carries the number of its texture and its slice, so everything is still one instanced draw in the order given. The shader has room for 64 textures and uses shader model 5.1. Places without a texture get an empty view, because hardware of resource binding tier 1 needs every one filled.

**Explosions and shots light the surfaces near them.** `BattleView::Lights` gives at most 32 of them, biggest first. The pixel shader adds up how much light the normal catches, and turns the sum into zero to three whole steps: that many places up in the palette, and that many times 17% of the color of the strongest light. The light stands on the plane the ships fly in, so an explosion behind a ship lights only what is turned towards it. Rocks do not cast a shadow in this light.

**`Tools/RenderSprites.py` makes the objects from `Art/*.blend`.** `Tools/BakeSprites.py` still makes `Interface.dds` and `Planet.dds`, which hold plain colors. The generated DDS files are committed, so nobody needs Blender to build the game.

## Consequences

- The color of a light adds colors that are not in the palette, but at most three for each palette color and light.
- Adding an object is a model, a name in `TextureId`, a line in `LoadGameTextures` and an entry in two project files.
- Changing `Palette.json` means rendering an object again, which writes `Palette.dds`. Adding a material anywhere but at the end shifts the numbers in every object, so then all of them must be rendered again.
- The textures were 4.9 MB together, against 6.9 MB for the sheet. With the four ways to fit the Wren they are 10.4 MB, because each is a full set of pictures. That does not go on for every item: with more of them, what is fitted has to become a picture of its own on top of the hull.
- The tint still multiplies after the palette. The blue of other commanders and the flash of a hit are therefore outside the palette, as they were before.
