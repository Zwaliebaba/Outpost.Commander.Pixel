# ADR-027: The client remembers what the commander flew past

1 January 2027. Accepted. Stefan chose the map and its drawing ([25-Universe-Map.md](../25-Universe-Map.md)). How it is made is chosen by Claude.

## Context

The map shows what a commander has flown past. Nothing in the game kept that. The server decides everything that matters, and the files are written by the client from what the server showed it.

## Decision

- **`ExploredRegion` in `GameApp` is a grid of 144 by 144 bits.** A cell is 36 by 18 pixels of the picture in flight, so that the grid follows the screen and not the axes of the region. Each frame lights the cells within about half a screen of the ship.
- **Only the client has it.** It is a memory of what was on the screen, nothing in the game depends on it, and no message carries it. A player who changes the file sees rocks, which every client knows anyway.
- **It is kept in `map.json`,** beside `story.json` and in the same way. In flight it changes several times a second, so it is written at most every 10 seconds, and at the end. The file is about 6 KB.
- **What has a name comes from the snapshot,** and not from the grid. So the map can never know a place that the server has not told about.
- **`MapView` is a screen of its own,** drawn instead of the flight. It stays below half of the sprites that the renderer can draw, also when the whole region is known; a test holds that.
- **The marks for home, task and place moved from `BattleView` to `GameCanvas`,** because both screens use them.

## Consequences

- There is one grid, because there is one region. With a second one the file needs the sector of each, and a new version.
- When accounts come and the server saves, this file either moves there or stays on one computer.
- Two commanders on one computer share the map, as they share the other files.
- `MapFile` is the third class that reads, puts aside and writes a file in the same way as `CommanderFile` and `StoryFile`. What they share could become one class. That was left out of this change.
