# ADR-016: Levels and skills belong to the ship, and the player keeps them in a file

31 December 2026. Accepted. Stefan chose levels and limits ([23-Levels-and-Skills.md](../23-Levels-and-Skills.md)) and to build the first step.

## Decision

- **`Progress` is part of `CombatShip`.** The client predicts its own ship with the rules of the server, and both need the hull, the shield and the damage that go with the skills. So it travels with the ship in every message.
- **Only the server adds to it.** `Battle` decides what counts as practice, from a table with a limit for each Raider. The client compares two pictures and tells what is new, so no message about it can get lost.
- **The client introduces itself.** It sends its progress until the server says that it knows it, about ten times a second, and no command before that. The server takes one introduction from each connection, before the first command, and refuses what cannot be: a level above the highest, a skill above its limit. Then a new commander plays.
- **Raiders have a level, and the difference counts at the hit.** `DifferenceFactor` is applied where damage is done, not in the Raider, because each commander stands at another distance from the same Raider.
- **The file is `commander.json`, beside the log of the fight.** The client writes it after each new point or new experience, first to a second file that then takes its name. So a crash leaves one whole file.
- **A file that cannot be read is kept as `commander-broken.json`,** and a new commander begins. No file ever stops the game.
- The version of the messages is 9. Both computers need the same build, as before.

## Consequences

**A changed file is a stronger ship.** The server can only see that it is possible, not that it is true. That is good enough for friends who type an address. With accounts the server has to keep the progress itself, and everybody starts again at level 1.

Two copies of the game on one computer share the file. The last one that writes wins.

A new skill or a higher last level needs no new file, as long as the reader fills in what is missing. It does not do that yet: it refuses a file without one of the skills. Whoever adds the seventh skill has to change that.
