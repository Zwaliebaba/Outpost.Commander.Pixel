# ADR-033: The courier, and what hangs on a cable

1 January 2027, changed on 2 January. Accepted by Claude while building [26-The-Courier.md](../26-The-Courier.md), not confirmed by Stefan.

## Context

The story needs a thing that a commander finds, tows home, leaves behind in a fight, and sends away. Until now everything that moves was a ship, a Raider or a shot, and everything that is brought home went into the hold.

## Decision

- **Each commander has their own courier.** It belongs to the story (`StoryRun`), as the breaker and the key do. So two friends never pull at the same one.
- **The server moves it, and the picture carries it.** Its state, place and heading travel with every picture, because they change all the time. The steps of the story travel in the record ([ADR-029](ADR-029-reliable-stream.md)).
- **The cable is a longest distance, and no rope with forces.** Whoever is further away than 85 units is pulled up to it, and slides along rocks. `Tow` in `GameCommon/Courier` does this.
- **`CombatShip::isTowing` makes the ship slow.** The client knows it too, so its own ship is predicted right.
- **Towing makes heat on both sides too.** `StepShipFlight` adds it up to a limit below hot, and nothing cools while the engine pulls. From how far a ship is seen is a question to the ship now (`CombatShip::SeenFromUnits`), because the Raiders decide with it and the client draws it as a ring.
- **The two Raiders on the way are ordinary ones with a patrol.** `Raider::Patrol` gives a place to fly to and back, also to a Lurker, and nothing tells them where the commander is.
- **Which page is read and who was sent home for the Heat store stays in the client.** It is advice, and the server lets everybody tow at any time. After a restart the letter opens again.
- **The three wrecks are not things on the server.** They are fixed places that only the client draws. `ClearWrecks` keeps rocks away from them, in the same field that both sides build.
- **The place of the courier is not stored.** `story.json` is at version 7 and has only the step, so after a restart it lies where it was found. The messages are at version 24.

## Consequences

- **A tap on `F` counts now,** also one that is shorter than a picture. Until now every use of `F` was a long press, so nobody noticed that a tap could be missed.
- **Two Raiders come for the courier once for each commander,** and take the places of the Raiders that were there. Nobody else may have a Raider in sight then.
- **A second thing on a cable** needs its own list of things to tow, and then it should no longer be part of the story.
