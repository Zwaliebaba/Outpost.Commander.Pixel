# ADR-034: A second ship, and who is fooled by it

2 January 2027. That the wreck of a Ram becomes a second ship, as in the eight screens, is Stefan's choice. How it works is chosen by Claude while building [27-A-Ship-From-Scrap.md](../27-A-Ship-From-Scrap.md), not confirmed by Stefan.

## Context

Until now every commander flew the same ship, so nothing in the messages said which one. Raiders saw a commander by heat and distance only. And a round of Raiders was replaced only when it was won, which ends the story for whoever needs more parts than one round carries.

## Decision

- **The repair is part of the story.** `SecondShip` is one value in `Story`: what is built in, whether ice is on board, and which ship flies. So it travels in the record ([ADR-029](ADR-029-reliable-stream.md)), and `story.json` is at version 8. An older file reads as a wreck that nobody has looked at.
- **`OwnShip` has three values and not two:** the Wren, the Ram with our shield, and the Ram with their call sign. A Ram with both, or with neither, cannot be written down.
- **The kind travels with every ship, also with that of a friend,** because speed and turning depend on it and the client predicts its own ship. The messages are at version 25.
- **Who is fooled is known for each Raider and each commander** (`Track::knowsShip`). A hit from a disguised ship tells the Raider that was hit, and everybody within the distance at which Raiders call each other. It is forgotten when that commander docks or loses the ship. So a friend in the Wren beside you is attacked, and you are not. The client gets one flag with each contact, and never works it out.
- **What a Raider carries comes from the server** with each contact ([ADR-021](ADR-021-small-parts.md)), because only the server knows who guards the Warren.
- **New Raiders come while somebody is docked,** as long as somebody collects, one Raider of the round is gone, and nobody outside has to do with those that are left. Guards come when somebody who needs lenses gets within 800 units of the Warren, before the places where they stand can be seen. Both stop when the ship is whole, so the quiet after the story stays as it was.
- **A section is built in on the server at the dock,** with all its parts at once. The client only sees that it is done, and shows the ship.
- **A pile within reach of the dock comes inside with the ship** (`PartsRun::TakeAt`). `F` means the door there, so nobody could ever have taken it. A simulated player found that.
- **The ice is a rock with a flag** in the field that both sides build, at a fixed place. Its picture is a row of its own in the palette.
- **The Ram has textures of its own,** painted from those of the Raider by `Tools/PaintOwnShips.py`. Finds are not drawn on it, and do not work on it.

## Consequences

- **A third ship of our own** needs a value in `OwnShip`, a texture and its numbers. A second wreck to repair needs a list of them, because `SecondShip` is exactly one.
- **The other step that lets Raiders leave something,** the caller, is unchanged.
- **The disguise costs the server one comparison** for each commander and Raider. It is not a rule about seeing: a fooled Raider still sees you, and the contact says so.
