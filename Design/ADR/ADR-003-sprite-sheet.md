# ADR-003: Sprites come from one PNG inside the executable

30 December 2026. Accepted with the flying test.

## Context

Sprites are rendered from 3D models and then touched up by hand (Q7). The file format must suit a paint program, and the game may only depend on the Windows SDK (R14).

## Decision

`Tools/BakeSprites.py` renders the models into `Art/Sprites.png`. The resource script embeds that file in the executable, and the Windows Imaging Component decodes it at the start.

The layout of the sheet is fixed. `GameApp/SpriteSheet.h` and the script both state it.

## Consequences

The executable is one file. A changed sprite needs a rebuild.

**Running the script again overwrites touch-up work.** Before the first sprite is touched up by hand, the script has to write its result somewhere else. That is a new decision for then.
