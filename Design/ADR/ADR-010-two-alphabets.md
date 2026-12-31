# ADR-010: Two alphabets

31 December 2026. Accepted. Answers the question about text that ADR-002 and AGENTS.md R12 left open.

## Context

The interface needs more room, and the game stays at 640×360 ([18-Interface-Room.md](../18-Interface-Room.md)). Until now it had capitals only, each six pixels wide whatever the letter.

## Decision

- **Two alphabets, upper and lower case.** The large one has capitals of seven rows, the small one of five. Large is for the task, warnings, the crew and story; small for names beside things, lists, values and descriptions.
- **A width per letter**, with one empty column behind it. `MeasureAlphabet` reads the widths from `Interface.dds` when the game starts, so the picture is the only place that knows them.
- **One texture.** `Tools/BakeSprites.py` holds both alphabets as rows of dots and draws each letter in a cell of 6 by 8, ASCII 32 to 126.
- **A dark shadow of one pixel** behind every letter, because names lie over rocks and the planet.
- **A panel is as wide as its text**, measured, not counted in letters.

## Consequences

The same text takes less room: in the large letters an average character is 5.3 pixels wide instead of 6, in the small ones 3.5. Measured on a paragraph of crew talk.

Every letter costs two sprites because of the shadow. The start screen, the one with the most text, needs about 1300 of the 8192 sprites.

Letters outside ASCII are drawn as a space. Accents need rows above the capitals, and so higher cells: the first translation has to change the texture.
