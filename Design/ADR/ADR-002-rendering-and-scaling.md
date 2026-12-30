# ADR-002: Rendering and scaling

30 December 2026. Accepted with the flying test. Answers what AGENTS.md R12 left open, except text and sound.

## Context

The game is drawn at 640×360 and is pixel art. A pixel must stay a sharp square on every display.

## Decision

- **Two passes.** Sprites are drawn into a 640×360 texture. A second pass enlarges it into the window.
- **Whole numbers only.** The scene is enlarged by the largest whole number that fits, centered, with black around it. Nothing is ever filtered: both shaders read texels with `Load`.
- **Whole positions.** A sprite's position is an integer. Smooth movement comes from the simulation, never from half pixels.
- **One instanced draw** for all sprites, in the order given, from all textures at once ([ADR-008](ADR-008-surface-sprites.md)). No depth buffer: the game sorts by distance to the viewer.
- **Full screen** is a borderless window over the whole display, and the game starts that way (Stefan's choice). F11 switches to a window with a frame and back. There is no exclusive mode.
- **Frames follow the display** (vertical sync), two in flight. The simulation runs in fixed steps of 1/120 second.
- **WARP** when there is no Direct3D 12 adapter, which is also how the tests draw.

## Consequences

A window that is not a whole multiple shows black borders. That is the price of sharp pixels.

At most 8192 sprites per frame and 64 textures. Both are one constant away from more.
