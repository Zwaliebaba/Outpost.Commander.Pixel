# Outpost:Commander, the design

A space RPG in pixel art. You command for Farshield, bring an abandoned outpost back to life, and find out what happened to its people. This folder describes the game as it is decided and as it is built.

**Start with** [01-Vision.md](01-Vision.md) for what the game is, [03-Flying-and-Fighting.md](03-Flying-and-Fighting.md) for how it plays, and [18-Plan.md](18-Plan.md) for what is built and what comes next.

| Document | What it holds |
|---|---|
| [01-Vision.md](01-Vision.md) | What the game is, the three kinds of fun, the core loop, the regions |
| [02-Decisions.md](02-Decisions.md) | **What is settled,** why, and what was rejected |
| **Playing** | |
| [03-Flying-and-Fighting.md](03-Flying-and-Fighting.md) | The settled way of fighting: keys, abilities, how Raiders fight, what was tried before |
| [04-Raiders-and-Tactics.md](04-Raiders-and-Tactics.md) | Heat and cover, the scanner, the odds, whom to attack and when, all enemies |
| [05-Levels-and-Skills.md](05-Levels-and-Skills.md) | Levels, skills that improve through use, Raiders with levels |
| [06-Finds-and-Fitting.md](06-Finds-and-Fitting.md) | Carrying four finds and using three: the hold, storage, the hangar, every find |
| [07-Ships.md](07-Ships.md) | The Wren, the other hulls, places on a hull, escorts |
| [08-Expeditions-and-Loss.md](08-Expeditions-and-Loss.md) | A trip step by step, losing the ship, materials, how the outpost grows |
| [09-Shared-Universe.md](09-Shared-Universe.md) | Many players in one universe |
| **Story** *(full spoilers)* | |
| [10-Story.md](10-Story.md) | The whole plot, how it is told, the race, the Quiet, the crew |
| [11-Station.md](11-Station.md) | The station and the first evening, as built *(spoilers for question 1 only)* |
| [21-Clear-Start.md](21-Clear-Start.md) | The review of the first two starts: where a new player got lost, and the rules that follow from it *(spoilers for question 1 only)* |
| [22-Simple-Start.md](22-Simple-Start.md) | The start as built: eight screens, one person who talks, one action at a time *(spoilers for part 1)* |
| [23-Where-To.md](23-Where-To.md) | The next part of the story, in eight screens, and how it is built *(spoilers for part 1)* |
| [12-Part-1.md](12-Part-1.md) | The outpost: questions 1 to 5, the first hour, the device, what the game remembers |
| [13-Part-2.md](13-Part-2.md) | The wrong stars: questions 6 to 10 |
| [14-Part-3.md](14-Part-3.md) | Bringing them home: questions 11 to 13 |
| **Making it** | |
| [15-Look-and-Interface.md](15-Look-and-Interface.md) | Camera, light, color, the interface, the two alphabets, sound and response |
| [16-Art-Pipeline.md](16-Art-Pipeline.md) | From a Blender model to a sprite in the game |
| [17-Playing-and-Testing.md](17-Playing-and-Testing.md) | How to start it, every key, what was measured, how to change it, what to ask |
| [18-Plan.md](18-Plan.md) | What is built, what comes next, open questions, the backlog |
| [19-Servers.md](19-Servers.md) | How the servers could carry thousands of players, what that costs, in which order. Nothing of it is built |
| [20-Items-and-Trade.md](20-Items-and-Trade.md) | Everything that is not a find: the locker, containers, mass, selling, trading, and what makes trading safe. Nothing of it is built |
| [24-Client-and-Server.md](24-Client-and-Server.md) | Who decides what now, what a player could cheat with, and the steps to a server of its own. The plan is proposed |
| [25-Universe-Map.md](25-Universe-Map.md) | The map on M: what it shows, what it keeps to itself, and how it grows |
| [26-The-Courier.md](26-The-Courier.md) | The part after that, in eight screens: the ship that never came back *(spoilers for part 1)* |
| [27-A-Ship-From-Scrap.md](27-A-Ship-From-Scrap.md) | A use for loot: repair the wreck of a Ram with parts of Raiders, in eight screens *(spoilers for part 1)* |
| [28-Find-Our-Forty.md](28-Find-Our-Forty.md) | *Proposed:* the search for the crew, in eight screens *(spoilers for part 1)* |
| [29-Five-Hours.md](29-Five-Hours.md) | How the story until the courier takes about five hours: hour by hour, a larger region, a heavy ship before the key, mining and bots. The five hours are decided and the wall is built, the rest of the plan is *proposed* *(spoilers for part 1)* |
| [VisualTransformation/](VisualTransformation/README.md) | A new look for the whole game in three stages: analysis, concept pictures, backlog. Stage 1, **proposed**, nothing of it is built |
| [ADR/](ADR/README.md) | Engineering decisions, one file each |

## Three words for where you are

| Word | Means |
|---|---|
| **Universe** | Everything there is, shared by all players |
| **Region** | The place you fly in, with a name of its own, such as the Belt. Players see this word |
| **Sector** | The int64 address of a place ([ADR-020](ADR/ADR-020-sectors.md)). It stays in the code, and players never see it |

"World" is none of them. It remains only in graphics, where world space is the opposite of the screen.

## How to read it

| Word | Means |
|---|---|
| **Decided** | It stands in [02-Decisions.md](02-Decisions.md). Changing it is Stefan's choice |
| **Built** | It is in the game. That does not make it decided |
| **Proposed** | Everything else, also where nobody says so |

**Where two documents disagree,** the decisions come first, and then the document that a subject belongs to. For what is built, the code is right and the document has to be corrected.

## How to keep it

- **Describe the game as it is now.** What changed goes into [02-Decisions.md](02-Decisions.md), and what was built and dropped in one line where somebody might propose it again.
- **One home for each fact.** Other documents link to it.
- **A proposal that is built** gets rewritten to what it became, with its measurements.
- **Pictures** come from the game where they can. A study goes when the game shows the same thing.

## Old numbers

On 31 December 2026 the documents were rewritten and got new numbers. Pull requests, commits and older notes use the old ones. The old texts are in the history of the repository, in commit `0834ff6`.

| Old | Now in | Old | Now in |
|---|---|---|---|
| 01, 02 | 01 | 15 | 09 |
| 03 | 02 | 16, 19 | 03 |
| 04 | 03, 04 | 17 | 16 |
| 05 | 07 | 18 | 15 |
| 06 | 15, 16 | 20 | 03, 04, 10 |
| 07 | 10, 12 | 21, 25 | 18, 09, 12 |
| 08 | 12 | 22 | 03, 04, 17 |
| 09 | 08 | 23 | 05 |
| 10, 12 | 12 | 24 | 06 |
| 11 | 04, 07, 08 | 26, 28 | 10, 11 |
| 13 | 03, 17 | 27 | 13 |
| 14 | *Gone: the answers to an outside review, worked into the other documents* | 29 | 14 |
