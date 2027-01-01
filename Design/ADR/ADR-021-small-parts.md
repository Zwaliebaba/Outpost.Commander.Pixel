# ADR-021: Small parts are numbers beside the finds

1 January 2027. Accepted. That Raiders leave small parts in a separate locker, for errands and later for making things, is Stefan's choice. How it works is chosen by Claude. What it is for is in [20-Items-and-Trade.md](../20-Items-and-Trade.md#what-is-built) and [11-Station.md](../11-Station.md#the-first-errand).

## Context

A find has one state, because each kind exists once for each commander ([ADR-018](ADR-018-finds-storage-and-hangar.md)). One coil is like the other, and there can be many. They need a count and not a state.

## Decision

- **`Parts` is one small value:** a number from 0 to 255 for each kind. The locker, storage, a pile in space and a price are all the same type, so adding, comparing and paying are written once.
- **`PartsRun` in `GameLogic` is the only thing that moves them,** one for each commander, beside `SalvageRun` and `StoryRun`. Nobody sees or takes what floats for somebody else.
- **`PartsLeftBy` says what a Raider leaves, by its number in the round.** No dice, and nothing about it in the snapshot: the client knows the same function, so the window of a selected Raider can say what it carries.
- **A pile floats in the sector of the region** ([ADR-020](ADR-020-sectors.md)), like the finds and the caller. At most four for each commander. It survives the round but not the game.
- **The cable works for parts and the caller at the same time,** and waits while the crew is busy with a find.
- **`commander.json` has a list of parts, and its version stays 1,** because a file without it is still whole: nobody had any. What is in the locker counts as at home there, so closing the game far from home loses nothing.
- **The messages have version 15.** The locker, storage and four piles take 51 bytes, and the fullest picture still fits in one message.

## Consequences

- Closing the game is a safe way home for the locker. That gives nothing that flying home does not, and it ends when a server keeps the belongings.
- A fourth kind makes every picture and the file longer, and that is all. About ten kinds need their own message for storage.
- Nothing limits the locker yet. Places, mass and putting something overboard come with step 2 of the items.
