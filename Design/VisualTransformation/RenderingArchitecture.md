# Rendering architecture

Status: 2 January 2027. The first part is **built** and was read in the code at `d67d640`. The rest is **proposed**.

## What is there, and stays

- Direct3D 12 and one pass: sprites into a target of 640x360, then whole-number scaling with `Load` to the window. No filter anywhere, no depth buffer, no smoothing.
- One instanced draw for everything, up to 8,192 sprites, 64 textures and 32 lights. A sprite is 48 bytes with whole positions.
- Surface textures hold material, light and normal. The pixel shader reads the color from `Palette.dds` ([ADR-008](../ADR/ADR-008-surface-sprites.md)). Lights add zero to three whole steps.
- Order on the screen is the order in the list, sorted by x plus y.
- Shaders are compiled into the program.

**None of this needs to be replaced.** No new library, no new pass, no larger target, no blur.

![The picture at 1920x1080](Images/NativeResolution/before-1920x1080.png)

*The real program at 1920x1080. Every block of 3x3 pixels in it has one color: 230,400 blocks checked, none differs.*

## Where colors leave the palette

| Cause | Where | Effect |
|---|---|---|
| A hit multiplies the sprite with one color | `BattleView::AddObjects`, `HOT_COLOR` | Shape and materials disappear |
| Friends are multiplied as well | the same | A third set of hull colors |
| A light mixes its color in, 17 percent per step | end of `SpritePS.hlsl` | Three steps of red give pink on a pale hull |
| Fading by alpha over the picture | flames, sparks, rings | Tones in between, acceptable for what is gone within a second |

## Change 1: several palettes

`Palette.dds` already is a texture **array**, and the shader reads slice 0 of it. `Sprite::isSurface` is a whole 32-bit number that only ever holds 0 or 1. So:

- `isSurface` becomes `paletteSlice`: 0 for a plain picture, 1 for the normal palette, 2 and up for others. **The sprite stays 48 bytes.**
- The shader reads `palette.Load(int4(step, material, picture.z - 1, 0))`.
- `RenderSprites.py` writes the slices from `Palette.json`.

| Slice | Replaces | Look |
|---|---|---|
| 1 Normal | | The ramps of [ArtDirection.md](ArtDirection.md) |
| 2 Hit | the multiplication on a hit | Every ramp moved up two steps, top step ivory-white. The shape stays readable |
| 3 Friend | the multiplication on friends | Hull slightly blue, green kept |
| 4 Hot | the glow when heat is high | Iron and Dark turn to dull orange, hull stays |
| 5 Warren | | Rock and Iron darker and colder |

Five slices of 5x17 colors cost 1,700 bytes. One texture read per pixel, as now. This needs an ADR (the next number is 036) in the commit that builds it, and replaces the color of `Tint` on surfaces. The alpha of `Tint` stays.

**Alternative, rejected:** repainted copies of each sprite. It needs no shader change, and costs about 3.4 MB more for every look of a ship.

## Change 2: lights that keep the material

- The mix at the end of the shader falls from 17 to **at most 8 percent per step**, and the emergency lamps from a strength of 1.3 to about 0.6. Both are tuned on the picture and then written down.
- The hangar, the arms and the windows become lights in `BattleView::AddLights`: a warm one in the mouth that grows as the power returns, and one per arm. At most 4 in a place, and 32 remain the limit. The most that was measured in a fight is 7.
- **Shadows cool down in the ramp, not in the shader.** The dark steps are violet blue already.

## Background

Three star layers as textures that repeat, drawn as four sprites per layer in place of 390 sprites of one pixel. The offset is whole pixels, and the three speeds stay as they are. Textures: three times 640x360, 2.8 MB. The planet stays one sprite, and its place is set per region in the code of `GameApp`.

## Motion

Nothing of it changes the simulation. Smooth movement comes from the camera and from the frames of the art ([AnimationDesign.md](AnimationDesign.md)). The camera rounds to whole pixels **after** smoothing. Ships do so as well, and relative to the camera, or a ship that the camera follows shakes by one pixel.

## Budgets

| | Now, measured | Limit for Stage 2 | Limit for Stage 3 |
|---|---|---|---|
| Texture data on disk | 74.17 MB | 82 MB | 96 MB |
| Textures | 31 of 64 | 36 | 44 |
| Sprites in a fight | mean 1,109, most 2,174 | most 2,500 | most 3,000 |
| Sprites in the Warren | mean 1,195, most 2,283 | most 2,500 | most 3,000 |
| Lights at once | 7 | 16 | 24 |
| Processor time of `BattleView::Build` with `Follow` | median 25 to 28 µs, 99th percentile 40 to 44 µs | 1.5 times the baseline, same computer | the same |
| Graphics time per frame | **not measured** | 1.25 times the baseline that Stefan measures | the same |

The processor times come from a container with `g++ -O2`, not from MSVC and not from Stefan's computer. They compare versions with each other and say nothing else. The graphics time could not be measured: the container has no graphics card, and a software renderer under Wine gives no meaningful time. How to measure it is in [AcceptanceCriteria.md](AcceptanceCriteria.md#what-only-stefan-can-check).

## Files that change

| File | Change | Stage |
|---|---|---|
| `NeuronClient/Sprite.h`, `Shader/SpriteVS.hlsl`, `Shader/SpritePS.hlsl`, `SpriteRenderer.*` | Palette slices, weaker mix | 2 |
| `Tools/RenderSprites.py`, `Art/Palette.json` | Slices and ramps | 2 |
| `GameApp/BattleView.*` | Background, lights, hits, display in flight | 2 |
| `GameApp/GameTextures.*`, `Art/MvpAssets.md` | New textures | 2 |
| `GameApp/Scanner.*`, `GameApp/FlightDisplay.*` *(new)* | Taken out of `BattleView.cpp`, which has 2,502 lines | 2 |
| `GameApp` views of the rooms and lists | Stage 3 |  3 |

`NeuronCore`, `NeuronServer`, `GameCommon`, `GameLogic` and `OutpostServer` are **not touched** at any stage.

## Risks in the renderer

- **The palette is shared by every object.** One wrong index changes all pictures. The existing test `EveryMaterialOfASurfaceTextureIsInThePalette` gets a second one for the number of slices.
- **The order of materials is stored in each DDS.** Only append.
- **`BattleView` is one class with 2,502 lines.** Splitting it is needed for parallel work, and it is the first code commit of Stage 2: it moves code and changes no picture, which a comparison of frames proves.
