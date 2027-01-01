# ADR-016: Levels and skills belong to the ship, and the player keeps them in a file

31 December 2026. Accepted. Levels, skills and limits are Stefan's choice ([05-Levels-and-Skills.md](../05-Levels-and-Skills.md)). How they are kept and sent is chosen by Claude.

## Context

What a commander has learned changes the hull, the shield and the damage of the ship. The client predicts that ship, the server decides, and there are no accounts yet to keep anything in.

## Decision

- **`Progress` is part of `CombatShip`.** The client predicts with the rules of the server, and both need the strength that goes with the skills. So it travels with the ship in every snapshot.
- **Only the server adds to it.** `Battle` decides what counts as practice, from a table with a limit for each Raider. The client compares two pictures and tells what is new, so no message about it can get lost.
- **The client introduces itself.** It says its progress once, over the stream ([ADR-029](ADR-029-reliable-stream.md)), and sends no command before the server has answered. The server takes one introduction from each connection, before the first command, and refuses what cannot be: a level above the highest, a skill above its limit. Then a new commander plays. The finds ([ADR-018](ADR-018-finds-storage-and-hangar.md)) and the story ([ADR-017](ADR-017-story-of-one-commander.md)) go in the same message, and when one of the three is refused, all are.
- **Raiders have a level, and the difference counts at the hit.** `DifferenceFactor` is applied where damage is done, not in the Raider, because each commander stands at another distance from the same Raider.
- **The server keeps it** ([ADR-032](ADR-032-server-memory.md)). The client has a copy for when its server does not start.
- **The file is `commander.json`, beside the log of the fight** ([ADR-015](ADR-015-fight-log.md)). The client writes it after each new point, new experience or change in the finds, first to a second file that then takes its name. So a crash leaves one whole file.
- **A file that cannot be read is kept as `commander-broken.json`,** and a new commander begins. No file ever stops the game.

## Consequences

- **A changed file is a stronger ship.** The server can only see that it is possible, not that it is true. That is good enough for friends who type an address. With accounts the server has to keep the progress itself, and everybody starts again at level 1.
- Two copies of the game on one computer share the file. The last one that writes wins.
- **The reader refuses a file without one of the skills.** Whoever adds the seventh skill has to let it fill in what is missing, or every commander starts over. A higher last level needs no change to the file.
