# Art direction

Status: rendering from 3D models with touch-up is decided (Q7). The details below are proposed, 30 December 2026.

![Grid study](Images/study-grid.png)

## Frame and camera

640×360, scaled by whole numbers only. The camera is fixed at the classic 2:1 isometric angle and never rotates or zooms. There is no horizon; planets and nebulae lie below the grid.

| Object | Size on screen, longest side |
|---|---|
| Fighter, starting ship | 60 to 70 pixels |
| Freighter | 140 to 150 pixels |
| Home Outpost | about 370 pixels |
| Asteroids | 20 to 75 pixels |

These sizes come from the study, where the outpost already fills more than half the width. Growing the outpost must therefore happen upwards and in detail, or on its own screen.

## One light for the whole game

Light always comes from the left of the screen and falls to the right. This is a production rule: with sprites rendered in advance, every new light direction doubles the number of sprites. Regions differ in the colour and strength of light, never in its direction.

This limits one idea in [02-Ideas.md](02-Ideas.md). In the Lens, with its two suns, only the shadows on the grid can double. The ships keep their normal lighting. If that looks wrong in a study, the region is dropped.

An object in shadow uses the same sprite with a darker, bluer palette. That makes the most important state in the game visible on the hull itself.

## From model to sprite

1. **Silhouette first.** A hull must be recognisable as a black shape at game size, in every facing.
2. **Simple model** with a few large shapes. Detail smaller than two pixels turns to noise.
3. **Render** in sixteen facings, together with the shadow on the grid for each facing.
4. **Limit the colours** to the shared palette, without smooth gradients.
5. **Touch up by hand:** clean the outline, strengthen the cockpit, add highlights.

The touch-up decides whether it looks like pixel art or like a small 3D picture. The weak point is consistency, since sixteen facings touched up by hand can flicker when the ship turns. So outline and palette are corrected in all facings, and handmade detail goes only where it can be repeated exactly: cockpit, emblem and engine.

## Colour has meaning

| Colour | Meaning |
|---|---|
| Cyan | Your grid, your scanner |
| Green | You and your fleet |
| Red | Enemy |
| Yellow | Quest or something to pick up |
| Warm orange light | People, safety, home |
| Violet | The unknown, and the other grid |

Meaning never depends on colour alone; markers also differ in shape, as they do in the mock-up. In the study the player's ship has red wing tips, which clashes with red as the enemy colour. The final starting ship needs another accent.

## First proof

Before more hulls are designed, one complete ship should go through all five steps: the Wren, sixteen facings, with shadow, in light and in shade, turning above the grid. That shows whether the look works and what a ship really costs in hours.
