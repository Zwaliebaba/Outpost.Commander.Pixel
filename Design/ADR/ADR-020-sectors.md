# ADR-020: Places in a universe of int64 sectors

1 January 2027. Accepted. That the universe is int64 by int64 in size, and that the sectors are built now and the servers not yet, is decided by Stefan. How it works is chosen by Claude and not confirmed.

## Context

Every position was a pair of floats, measured from the station. A float has 24 bits for its digits, so the steps between two places grow with the distance: a sixteenth of a unit at a million units, and a whole unit at 16 million. A slow ship then stands still, because what it flies in one tick is less than half a step. Thousands of players ([09-Shared-Universe.md](../09-Shared-Universe.md#when-there-are-thousands)) need far more room than that, and positions will soon be in messages and in storage, where they are expensive to change.

## Decision

**A place is a `Sector` and an `XMFLOAT2`.** The sector is two `int64`, and the float is measured from its middle (`GameCommon/Sector.h`). A sector is 65,536 units wide. In the worst place of it a step is 1/256 of a unit, and the Wren flies 1.4 units in a tick. The number is a power of two, so that crossing an edge loses nothing, and a multiple of the 32 units of the grid, so that the grid does not jump.

**A region lies in one sector, and everything in it is calculated in floats from the middle of that sector,** as before. `Battle` is told its sector and never calculates with it. Raiders, rocks, shots and finds have no sector of their own.

**Only a ship can leave.** `CombatShip` holds the sector, and `StepShipFlight` goes on in the next one at the edge, on the server and in the prediction of the client alike. Out there the ship is alone: no Raider sees it, no rock is in the way, and nothing can be taken or dropped. Friends still see each other. This is also the seam where a ship can go to another server later.

**In a snapshot, what stands still is told in the sector of the region, and what moves in the sector of the ship.** In the region both are the same. `PlaceFromShip` translates the first into the second, and gives back the very same number when there is nothing to translate. Something further than four million units away is only told by its direction.

**On the wire** the sector of the region is always sent, and that of the ship only when it is another one. That adds 17 bytes to a picture. Messages are version 14.

**A command names no sector.** The place to point at is always near the ship, so the nearest place with that name is meant. It has to be less than half a sector away. The game uses at most a thousand units.

**`Sector` is not a vector type** (R13). It can be compared and nothing else, and DirectXMath has no pair of `int64`. Differences are made in `Sector.cpp` only, without an overflow also from one end of the universe to the other. At the last sector the ship stops.

## What was measured

Before and after this change, 24 fights with one or two commanders and 6 whole evenings were played by simulated players, 402,136 ticks. Ship, Raiders, shots, flashes, finds and story were **the same to the last bit**, at home and in the sector 4,611,686,018,427,387,904 / -9,000,000,000,000,000,000. That was built with g++ on Linux. `RegionTests.cpp` repeats it at a smaller size with every build.

In 192,000 pictures of fights with four commanders, the largest was 593 of the 1,100 bytes that fit, and nothing was ever left out.

The real game was flown over an edge in that far sector, in Wine. The ship went on, the stars and the grid too, and the arrow pointed back to the outpost.

## Rejected

- **Double instead of float.** Exact enough for a very long way, though not for int64, and DirectXMath calculates with floats, and every fight would have to be rewritten.
- **An int64 for each coordinate, in small steps.** The same problem: everything that calculates needs floats first.
- **A sector for everything that moves.** Then every distance in the fight needs a translation, and one that is forgotten makes a station appear in every sector. Nothing in a fight is ever far from the rest of it.

## Consequences

- **A region fits in one sector,** so at most 32,768 units from its middle to the nearest edge. Now it is about 1,800 wide.
- **A Raider never follows over the edge.** In the game as it is, that is over three minutes of flying straight away from the station.
- **There is only one region.** Flying further finds empty space. That changes with [19-Servers.md](../19-Servers.md) at the latest.
- **Whoever writes down a place, writes down its sector.** Nothing that is saved today holds a place.
- Whoever adds something that stands still to the picture of the client has to pass it through `PlaceFromShip`, or draw it only while `IsInRegion` is true.
