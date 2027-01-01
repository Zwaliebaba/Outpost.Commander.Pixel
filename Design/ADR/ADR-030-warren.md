# ADR-030: The Warren, its guards and the trail to it

1 January 2027. Accepted by Claude while building [23-Where-To.md](../23-Where-To.md), not confirmed by Stefan.

## Context

The story needs a place that stays, with two ways in, two guards, and a Raider that leads to it. The server knew one region with three Raiders, rocks that stand apart, and a story that ends after the first evening.

## Decision

- **The Warren is part of the rock field.** `AddWarren` in `GameCommon/Warren` clears the place and sets its rocks with the fixed random numbers of the field. So client and server build the same one, and nothing has to be sent.
- **No pockets.** After the large rocks, small ones close every gap that a ship could slip into and not leave. A ship has a radius of 13 units, and the check looks for room of 11.4.
- **A ship that does not fit between two rocks stays where it was.** `PushOutOfRocks` used to push it out of one rock into the next, and after some pushes it was through. Now it gets the place before the step as well. `ShoveTo` does the same for ships that push each other. Gaps elsewhere in the field are at least 34 units wide, so fights there are the same as before.
- **`NextOnWay` leads along the four points of a way.** Raiders that run home use it, and so does the simulated player in the tests. There is no search for a path.
- **The guards use the three places for Raiders that exist** (`RAIDER_COUNT`). A Raider that runs home becomes the guard of its way, and a free place gets the other guard, but only when nobody is near. So the messages keep their size.
- **The story grows by one number.** `Trail` only goes up, and `StepOf` adds it to `Open`. `story.json` is at version 6, and the messages are at version 22. The trail travels in the record, and not with every picture ([ADR-029](ADR-029-reliable-stream.md)).

## Consequences

- **A patrol and the guards cannot be there together.** While somebody looks for the Warren no patrol comes, and everybody who still hunts it learns the way then.
- **Whoever moves a way or a rock** has to run `RockFieldTests` and `TrailTests`: both ways free, no third one, and everybody gets the key.
- **There is one Warren.** A second place like it needs its own list of points, and then this should become data.
- The field has 234 rocks, where it had about 75. Each tick of the server looks at all of them, first with a cheap comparison that leaves nearly all out (`IsNearBox`). It changes no fight, and made a simulated fight 40% faster.
