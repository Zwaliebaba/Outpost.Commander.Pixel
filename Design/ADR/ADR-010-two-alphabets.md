# ADR-010: Two alphabets

31 December 2026. Accepted. One size of 640×360 with two alphabets is Stefan's choice. How they are made is chosen by Claude. Where each one is used, and the alternatives, are in [15-Look-and-Interface.md](../15-Look-and-Interface.md).

## Context

The interface needs room for lists and descriptions, and the game stays at 640×360.

## Decision

- **Two alphabets, upper and lower case.** The large one has capitals of seven rows, the small one of five.
- **A width per letter**, with one empty column behind it. `MeasureAlphabet` reads the widths from `Interface.dds` when the game starts, so the picture is the only place that knows them.
- **One texture.** `Tools/BakeSprites.py` holds both alphabets as rows of dots and draws each letter in a cell of 6 by 8, ASCII 32 to 126.
- **A second row for the letters of Western Europe** (added 1 January 2027), U+00A0 to U+00FF, such as é, ü, ñ and ß. Its cells are 6 by 12, with three rows above the capitals for the marks. The script puts most of them together from a letter and a mark. That covers Dutch, German, Spanish, Portuguese, Italian and the Scandinavian languages.
- **A dark shadow of one pixel** behind every letter, because names lie over rocks and the planet.
- **A panel is as wide as its text**, measured, not counted in letters.

## Consequences

- An average character is 5.3 pixels wide in the large letters and 3.5 in the small ones, measured on a paragraph of crew talk.
- Every letter costs two sprites because of the shadow, out of the 8192 of a frame ([ADR-002](ADR-002-rendering-and-scaling.md)).
- Any other character is drawn as a space, and the tests refuse a text that has one. French still needs œ. Polish, Czech, Turkish, Greek and Cyrillic need more letters, and a third row.
- A capital with an accent reaches three rows above its line. Nothing makes room for that, so it can touch a line of text right above it.
