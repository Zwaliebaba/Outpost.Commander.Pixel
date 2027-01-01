# ADR-010: Two alphabets

31 December 2026. Accepted. One size of 640×360 with two alphabets is Stefan's choice. How they are made is chosen by Claude. Where each one is used, and the alternatives, are in [15-Look-and-Interface.md](../15-Look-and-Interface.md).

## Context

The interface needs room for lists and descriptions, and the game stays at 640×360.

## Decision

- **Two alphabets, upper and lower case.** The large one has capitals of seven rows, the small one of five.
- **A width per letter**, with one empty column behind it. `MeasureAlphabet` reads the widths from `Interface.dds` when the game starts, so the picture is the only place that knows them.
- **One texture.** `Tools/BakeSprites.py` holds both alphabets as rows of dots and draws each letter in a cell of 6 by 8, ASCII 32 to 126.
- **A dark shadow of one pixel** behind every letter, because names lie over rocks and the planet.
- **A panel is as wide as its text**, measured, not counted in letters.

## Consequences

- An average character is 5.3 pixels wide in the large letters and 3.5 in the small ones, measured on a paragraph of crew talk.
- Every letter costs two sprites because of the shadow, out of the 8192 of a frame ([ADR-002](ADR-002-rendering-and-scaling.md)).
- Letters outside ASCII are drawn as a space. Accents need rows above the capitals, and so higher cells: the first translation has to change the texture.
