# ADR-017: The story belongs to one commander, and the server decides it

31 December 2026. Accepted. Stefan asked to start building part 1. What it is for is in [28-First-Evening.md](../28-First-Evening.md).

## Decision

- **`Story` is one small value**: whether there is power, where the caller is, how many lines were heard, and a bit for each word known and each question asked. `StoryRun` in GameLogic is the only thing that changes it. The client asks with a `StoryCommand` and draws the `Story` of the snapshot, as it does with everything else.
- **Every commander has their own `StoryRun`, beside their `SalvageRun`.** Nothing in a snapshot tells about the story of somebody else.
- **The texts are in the client.** The server knows that somebody asked Marrow about the beds, not what he said. So a better sentence needs no other server.
- **A docked ship stays in the battle, with nobody at the controls.** `CommandInStation` leaves only the story of a command, on the server and in the prediction. Raiders skip the ship. That is simpler than taking it out and putting it back, and the round goes on for everybody else.
- **`Canvas` holds what every screen draws with**, and `StationView` is the second screen beside `BattleView`. `Main` shows one or the other.
- **The introduction carries the story too**, under the rules of [ADR-016](ADR-016-levels-and-skills.md): once, before the first command, and refused when nobody can have come that far.
- **The file is `story.json`, beside `commander.json`.** They change for different reasons, and starting the story over must not touch the level.
- **`Rooms.dds` comes out of `Tools/BakeRooms.py`**, a small ray caster in numpy. The pictures need no model that is used anywhere else, and a script shows exactly why there are forty beds.
- **With an outpost, a won round goes on.** `IsPlaying` says so in one place. Without that, whoever destroys the last Raider could never bring the caller home.
- The version of the messages is 11. Version 10 is kept free for the finds.

## Consequences

A word is a bit in a byte, so there is room for eight. Question 2 needs a wider field, a new version of the file, and a reader that takes the old one.

A changed file is a story that was not played. It gives nobody an advantage over somebody else.

`Tools/BakeRooms.py` and `GameApp/StationView.cpp` both know where the beds stand in the picture. Whoever moves one has to move the other.
