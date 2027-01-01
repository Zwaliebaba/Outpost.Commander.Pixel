# ADR-018: Finds have one place each, the hangar only asks, and what is fitted is drawn on top

31 December 2026. Accepted. Carrying four finds and using three is Stefan's choice ([06-Finds-and-Fitting.md](../06-Finds-and-Fitting.md)). How it is made is chosen by Claude.

## Context

A commander collects finds, keeps them at home and changes what is on the ship. None may get lost or exist twice, and every combination must be visible on the hull.

## Decision

- **A find has one state:** unknown, floating, carried, stored or fitted. There is one list of six for each commander, in `SalvageRun`, and no second list of what is in the hold or in storage. So a find cannot exist twice or disappear, whatever happens to the ship.
- **`CombatShip` holds only what changes the ship:** how many finds are in the hold, and which are fitted. The client predicts its own ship with these two, as it does with the skills.
- **The place on the ship follows from the kind of find** (`FitPlaceOf`). Two at one place cannot be asked for, and what was there goes back into storage.
- **The hangar is a screen of the client, and belongs to the station** ([ADR-017](ADR-017-story-of-one-commander.md)). A ship that is inside puts its hold into storage at once. The server counts how often something was brought home (`hangarVisits`). When the number changes, the screen opens, and it also opens from the hangar room. To change something, the client sends the number of the find in `BattleCommand::changedFind`. The server does it only for a ship that is in the station.
- **The finds travel with the introduction** ([ADR-016](ADR-016-levels-and-skills.md)) and are kept in `commander.json` in a section "finds", as words: *in storage* or *on the ship*. A file without that section is read as one without finds. The server refuses two finds at one place or one find twice, and then a new commander plays.
- **What floats or is in the hold is not in the file.** It lies in the wreck again the next time.
- **What is fitted is a picture on top of the ship.** `RenderSprites.py` renders the ship with and without each item and keeps only the pixels that differ, in `WrenFits.dds`. The places on the hull are so far apart that two items never want the same pixels in a way that shows.

## Consequences

- Six finds cost 3.4 MB of pictures (size of `WrenFits.dds`) and every combination is possible. A full set of pictures for each combination would be 1.7 MB times 64, with three places and three finds for each. The other side: an item cannot make a hole in the hull or change the shape of another item.
- The place of a find is part of its kind. The idea in [07-Ships.md](../07-Ships.md) that the same item in another place is another tactic needs a new decision.
- Somebody who closes the game with four finds in the hold does not have them the next time. They are not lost, but the trip was for nothing. The other way round, closing the game would be a way to escape with everything.
- A seventh find adds a line in five tables: the kind, its place, its place in the wreck, its texts and what it is worth in the odds. The bits of `FindSet` are full after eight.
