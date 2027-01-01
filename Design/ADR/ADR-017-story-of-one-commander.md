# ADR-017: The story belongs to one commander, and the server decides it

31 December 2026. Accepted. That part 1 of the story is built, and that everybody has their own story, is Stefan's choice. How it works is chosen by Claude. What it is for is in [11-Station.md](../11-Station.md).

## Context

The station, the people and the words need something that remembers what a commander knows. Others fly in the same space, and their story is their own.

## Decision

- **`Story` is one small value**: how much runs in the station, where the caller is, how many lines were heard, and a bit for each word known and each question asked. `StoryRun` in `GameLogic` is the only thing that changes it. The client asks with a `StoryCommand` and draws the `Story` of the snapshot, as it does with everything else.
- **Every commander has their own `StoryRun`, beside their `SalvageRun`.** Nothing in a snapshot tells about the story of somebody else.
- **The texts are in the client,** in a file per language ([ADR-025](ADR-025-texts.md)). The server knows that somebody asked Marrow about the beds, not what he said. So a better sentence needs no other server.
- **A docked ship stays in the battle, with nobody at the controls.** `CommandInStation` leaves only the story and the change of a find in a command, on the server and in the prediction. Raiders skip the ship. That is simpler than taking it out and putting it back, and the round goes on for everybody else.
- **`GameCanvas` holds what every screen draws with** ([ADR-024](ADR-024-canvas.md)). `BattleView`, `StationView` and `HangarView` are the screens, and `Main` shows one of them.
- **The introduction carries the story too**, under the rules of [ADR-016](ADR-016-levels-and-skills.md): once, before the first command, and refused when nobody can have come that far.
- **The file is `story.json`, beside `commander.json`,** and is written and put aside in the same way. They are two files because starting the story over must not touch the level.
- **`Rooms.dds` comes out of `Tools/BakeRooms.py`**, a small ray caster in numpy. The pictures need no model that is used anywhere else, and a script shows exactly why there are forty beds.
- **With an outpost, a won round goes on.** `IsPlaying` says so in one place. Without that, whoever destroys the last Raider could never bring the caller home.

- **The breaker is a step of `Power`, not a thing of its own** (1 January 2027). The station goes from dark to emergency light, to a breaker on board, to all lamps, and never back. So no state exists in which the breaker is lost or there twice, and its place is a constant that no snapshot carries. The file has version 2. Version 1 is still read: whoever had started the generator has all lamps.
- **Who wants what follows from the story** (1 January 2027). `WantOf` says which parts somebody would like, from the words that are known and asked, so no list of errands exists that could disagree with it. `StoryAction::Pay` names only the person, and the server takes the price. The file has version 3, and 1 and 2 are still read.

## Consequences

- A word is a bit in a byte, so there is room for eight, and all are used. Question 2 of the story needs a wider field, a fourth version of the file, and a reader that takes the old ones.
- A changed file is a story that was not played. It gives nobody an advantage over somebody else.
- `Tools/BakeRooms.py` and `GameApp/StationView.cpp` both know where things such as the beds and the switchboard stand in the picture. Whoever moves one has to move the other.
