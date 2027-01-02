# ADR-036: A look is a set of colors, not a tint

2 January 2027. Accepted. That all hulls become ivory, and that the home scene gets a new look, is Stefan's choice. How the colors are stored and chosen is Claude's.

## Context

Pixel art lives from few colors that fit together. The game has one palette for all objects ([ADR-008](ADR-008-surface-sprites.md)), and still most pixels on the screen were outside it. Four things caused that: a hit multiplied an orange over the ship, the ship of another commander was multiplied with blue, two crates were multiplied with yellow and red, and the light of the emergency lamps mixed up to half of its red into the hull. Multiplying also makes everything darker, so a hit took light away from the ship where it should flash.

## Decision

- **`Palette.dds` is a texture array with one slice for each look.** `Normal`, `Hit`, `Friend`, `Warren`, `Wanted` and `Theirs`, in the order of `Look` in `GameApp/GameCanvas.h`. `Art/PaletteLooks.json` says what differs from `Art/Palette.json`, and `Tools/RenderSprites.py` writes all of them.
- **A sprite carries the number of its palette.** It took the place of the flag `isSurface`: 0 is a texture with its own colors, 1 and up is a slice. The sprite is as large as before, and everything is still one instanced draw.
- **An object never gets a tint.** Letters, bars and effects still do.
- **What glows is the same in every look.** The lamp of a Raider stays red and yours stays green, whatever happens to the hull.
- **A light leans the color of the hull towards its own by at most 24 percent,** and that was 51. It still lifts the hull up to three steps of its ramp. A pale hull in a red light is a pale hull.

## Consequences

- A hit is the same ship, two steps brighter, for 0.06 seconds.
- The rocks of the Warren are darker and colder than those of the Belt, for the price of 720 bytes.
- Another region can have other rocks with a slice more and no new texture.
- `LoadGameTextures` refuses a palette with another number of slices than `Look` has names.
- Not done: a ramp for each Raider captain, and light with more than one color at a time.
