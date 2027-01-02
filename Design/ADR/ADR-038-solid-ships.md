# ADR-038: What stops a ship

2 January 2027. That everything is solid, also other players, was chosen by Stefan. How it works was chosen by Claude and is not confirmed.

## Context

A ship stopped at rocks, and was pushed away by Raiders. It flew through the station, the wrecks and other commanders, and Raiders flew through each other. Stefan noticed it, and the new station makes it stand out. The fight is settled, so it has to stay as it is. Docking has to stay as easy as it was, and nobody may be able to harm another player by pushing, or keep others out by parking.

## Decision

- **What stands still is a list of circles.** `BuildSolids` in `GameCommon/Solids` takes the rocks and adds 27 circles for the station, the large wreck with its buoy, and two of the three wrecks near the courier. They follow the models in `Art/`, seen from above. Client and server build the same list, and the mark that they compare at the start covers all of it, so a client with another station is told that it has another version.
- **Movement asks that list, and sight asks the rocks.** Shots, the eyes of Raiders and the calls between them go past the station as before. Otherwise the fights beside it would change.
- **What moves is a `Body`,** and `KeepOff` stops a ship at it. A ship only ever corrects its own place, never that of the other. The server works through the ships one after the other, and the client does the same for its own ship, so the picture is right before the answer comes.
- **Whoever is inside another ship drifts out at 60 units a second.** This happens when two leave the hangar together. Nobody jumps.
- **At the dock a ship under power passes one that lies still,** and that one drifts aside. A `Body` says so itself (`isPushedAside`).
- **Raiders are never stopped by each other, they only drift apart,** and only when they fight or both lie still. An attack is not disturbed, because its mark has to stay true.
- **Raiders go around the station and the large wreck along one circle** (`NextAroundHulls`). Keeping away from each part alone left some of them in a corner.
- **The courier is solid for the commander whose courier it is,** as long as it lies still. The escape pod stops at what stands still, and at no ship.

## Consequences

- **Whoever changes the model of the station or a wreck changes its circles** in `Solids.cpp`. No check sees a difference.
- **Measured** with 1000 simulated fights in each of six settings, against the code before: the share that was won differs by at most 0.4 points. In 400 first evenings nobody was lost, before and after. Around the station and the wrecks no Raider got stuck in 738 flights, and the detour took up to 3.4 seconds.
- **Two ships that both hold W against each other at the dock do stop each other.** So somebody can still be a nuisance there, but only by steering all the time.
- **Every ship compares itself with every other one.** With four commanders that costs nothing. Hundreds in one place need neighbors only, as [19-Servers.md](../19-Servers.md) already says for Raiders.
- **The client does not predict the push of a Raider,** as before.
