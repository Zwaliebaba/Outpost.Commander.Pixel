# ADR-008: One DDS per object, and the shader picks the color

30 December 2026. Accepted. That all textures are DDS files, and what the file of an object contains, is Stefan's choice. The rest follows from it. The reasons and the alternatives are in [16-Art-Pipeline.md](../16-Art-Pipeline.md).

## Context

Sprites are rendered from 3D models. Shots and explosions have to light the ships, and that has to stay pixel art. Two people must be able to work on two objects at once.

## Decision

**Every texture the game loads is a DDS file, and only uncompressed `R8G8B8A8_UNORM` with a DX10 header is accepted.** The compressed formats (BC1 to BC7) work on blocks of 4 by 4 pixels and change colors inside them, which shows at once in pixel art that is enlarged three times. Mipmaps are refused too, because sprites are never drawn smaller than they are. `ReadDdsFile` in `NeuronClient` reads and checks the files when the game starts, from `Assets/Textures` beside the executable.

**An object is one DDS: a texture array with one slice per picture.** An object is a ship with all its facings and engine states, not one picture. The size of a picture and their number come from the header of the file. `LoadGameTextures` in `GameApp` refuses a file with another number of pictures than the game needs.

**The four channels of an object are material, light, and the normal to the right and up.** `Palette.dds` has a row per material, seventeen now, a column for each of the five steps of light, and a slice for each look ([ADR-036](ADR-036-palette-looks.md)). The pixel shader turns light into a step and reads the color, so without other light nothing can leave the palette before the tint. Row 0 is empty space. Alpha in the palette says what a material does with light: 0 is empty, 128 glows by itself and takes none, 255 takes it.

**Textures without light hold plain colors:** letters and signs, the planet, portraits, effects and the rooms of the station.

**All textures are bound at once.** A sprite carries the number of its texture and its slice, so everything is one instanced draw in the order given. The shader has room for 64 textures and uses shader model 5.1. Places without a texture get an empty view, because hardware of resource binding tier 1 needs every one filled.

**Explosions and shots light the surfaces near them.** `BattleView::Lights` lists them, explosions first and the farthest reaching of those in front, and the renderer takes the first 32. The pixel shader adds up how much light the normal catches, and turns the sum into zero to three whole steps: that many places up in the palette, and that many times 8% of the color of the strongest light. The light stands on the plane the ships fly in, so an explosion behind a ship lights only what is turned towards it. Rocks do not cast a shadow in this light.

**Who makes what:**

| Script in `Tools` | Makes |
|---|---|
| `RenderSprites.py` | The objects, from `Art/*.blend`, with `Palette.dds` and `WrenFits.dds` ([ADR-018](ADR-018-finds-storage-and-hangar.md)) |
| `BakeSprites.py` | `Interface.dds` and `Planet.dds` |
| `BakeMvpAtlases.py` | `CrewPortraits.dds`, `MvpUi.dds` and `MvpEffects.dds`, from the pictures in `Art` |
| `BakeRooms.py` | `Rooms.dds`, `FirstEvening.dds` |

The DDS files are committed, so nobody needs Blender or Python to build the game.

## Consequences

- The color of a light adds colors that are not in the palette, but at most three for each palette color and light.
- Adding an object is a model, a name in `TextureId`, a line in the table of `GameTextures.cpp` and an entry in the two project files of the executable and of `GameAppTests`, which loads them too.
- Changing `Palette.json` means rendering an object again, which writes `Palette.dds`. Adding a material anywhere but at the end shifts the numbers in every object, so then all of them must be rendered again.
- The files are the size of their pixels. The 24 textures and the palette are 15.7 MB together, of which the Wren and its finds take 5.2 MB (sizes on disk, 31 December 2026). Git compresses them well.
- GitHub does not show a DDS, and in Visual Studio an object looks strange because it holds no colors. `Art/Preview` has a picture of each object as you see it in the game.
- The tint multiplies after the palette, so objects do not get one. Friends and hits have their own colors since [ADR-036](ADR-036-palette-looks.md).
