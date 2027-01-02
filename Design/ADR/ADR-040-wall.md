# ADR-040: A wall that stands for one commander and not for another

2 January 2027. That a wall which only the heavy ship breaks stands before the key is Stefan's choice. How it works is chosen by Claude while building [29-Five-Hours.md](../29-Five-Hours.md#the-wall-as-built), not confirmed by Stefan.

## Context

The rock field is one fixed list that server and client both build ([ADR-030](ADR-030-warren.md)), and everything in it stops everybody. The wall has to be gone for whoever broke it and to stand for a friend beside them, and the client predicts its own ship, so both sides have to agree about it in every step.

## Decision

- **The wall is part of the story and not of the region.** `Trail` has two new values, `WallSeen` and `WallBroken`, and `HasWall(story)` is the only question anybody asks. The client knows its own story already, so no message carries the wall.
- **Two lists of solid things,** with the wall and without it. Server and client choose one for each ship from its story. Nothing is added or removed while playing.
- **Only the Wren and the pod are stopped by it.** The Ram flies through, and touching a rock of the wall breaks all of it. So the client never predicts a stop that the server does not know about.
- **For Raiders there is no wall.** The guards stay on the near side by where they stand. Otherwise a Raider would need to know whose wall it is.
- **A friend sees their own wall,** also when they fly beside somebody who broke theirs. Then a ship seems to fly through rock.
- **The repair of the Ram hangs on the step and not on the courier.** `HasWreckAtHome` holds from the wall on. Losing the Ram never closes the wall again.
- **`story.json` is at version 9.** A trail that had the key moves two values on. The messages are at version 28, because the values of `Trail` moved.
- **The guards have fixed levels,** and do not follow that of the commander. While somebody is at the wall, the third Raider near home is at most two levels above them, because they need its parts.

## Consequences

- **More walls** for other ships cost one list for each combination, so beyond two or three this needs another way.
- **A wall that everybody shares,** for a camp that a group opens together, is something else and has to live in the region.
