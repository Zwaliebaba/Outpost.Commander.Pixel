# ADR-003: Sprites come from one DDS

30 December 2026. Accepted with the flying test, and changed the same day from PNG to DDS (Stefan's choice). **The fixed sheet is replaced by [ADR-008](ADR-008-surface-sprites.md)**; the rule for the DDS format still holds.

## Context

Sprites are rendered from 3D models and then touched up by hand (Q7). The game may only depend on the Windows SDK and on packages from Microsoft (R14).

## Decision

**Every texture the game loads is a DDS file.** `Tools/BakeSprites.py` renders the models into `OutpostCommander/Assets/Textures/Sprites.dds`. The build copies it beside the executable under `Assets/Textures`, and `ReadDdsFile` in `NeuronClient` reads and validates it at runtime. Resource scripts are not used for textures.

**Only uncompressed `R8G8B8A8_UNORM` with a DX10 header is accepted.** The compressed formats (BC1 to BC7) work on blocks of 4 by 4 pixels and change colors inside them, which shows at once in pixel art that is enlarged three times. Mipmaps are refused too, because sprites are never drawn smaller than they are.

The layout of the sheet is fixed. `GameApp/SpriteSheet.h` and the script both state it.

## Consequences

- The Windows Imaging Component and COM are no longer needed.
- The DDS remains a separate runtime asset, so it must be present at `Assets/Textures/Sprites.dds` beside the executable.
- The file is the size of its pixels: 6.9 MB for 1536 by 1120, where a PNG was a fraction of that. Compressed by gzip, as git does, it is 107 KB, so the repository hardly grows.
- GitHub does not show a DDS. Visual Studio does.
- Not every paint program opens a DDS. The touch-up by hand will need a source file in the program's own format, and a step that turns it into a DDS.
- **Running the script again overwrites touch-up work.** Before the first sprite is touched up, the script has to write its result somewhere else. That is a new decision for then.
