# Report on Stage 3

Status: 2 January 2027. Stage 3 is built on `feature/visual-transformation`. It waits for Stefan to play it, and for his word before it goes into `main`. What the earlier stages built is in [README.md](README.md#what-stage-2-built).

## What was built

| # | Task | Result |
|---|---|---|
| 3.1 | Lurker, Scout, escape pod | New models. The Lurker is two hooked claws around a narrow body, with space between them. The Scout is a dart with wings that stand off. The pod is ivory with one amber window |
| 3.2 | Freighter and courier | The containers have two muted colors. The courier follows the Scout |
| 3.3 | Four wrecks | Made from the models of the ships themselves: the same hull, torn, rolled over, burnt and without light. A change of a ship reaches its wreck by running one script |
| 3.4 | Crates, finds, key | They have the colors of Stage 2 since then, and are clear at their size. No new shapes |
| 3.5 | The Warren | Dust hides most of the stars for who is inside. The Raiders put a red lamp on each thing they stole, and that light falls on ships and rock |
| 3.6 | The Belt and the ice | **Nothing new.** They share the rocks and the planet of Stage 2. A look of their own needs a region of their own |
| 3.7 | Rooms of the station | Amber where there is power, cold slate where not, red in an emergency, and plates on walls and floors. The same places for everything that can be clicked |
| 3.8 | Hangar, choice of ship, workshop | The ship stands in the real hangar, three times as large. Only the ship that flies has a lamp. The Ram gets lighter with each section that is done |
| 3.9 | Inventory and skills | The skill that grew last is marked. The inventory is as it was |
| 3.10 | Map | The same drifts of stars as in flight. No small pictures of station and wreck: they cannot be made smaller without breaking their pixels |
| 3.11 | Dialog, account, help | One set of colors for every screen. The frame of a dialog is yellow only when something is asked. The help is still one page |
| 3.12 | *Well done* | A find flies from your ship into its place in the hold, in 0.4 seconds |
| 3.13 | Signs of enemies | The slit on the back of a Lurker lights from stern to nose while it aims. On a Ram the three ribs light one after the other. Abilities are as they were: the fight is settled |
| 3.14 | Clean-up | Nothing was removed. `Mine.blend` has no picture in the game, and `MvpEffects` is not drawn by it |

## Measured

Linux build of the views, 14,400 simulated frames of fights. The time differs from run to run by about a fifth on this computer.

| | Stage 3 | Limit |
|---|---|---|
| Sprites per frame, open fight | 1,444 in the middle, 2,625 at most | 8,192 |
| Sprites per frame, Warren | 1,206 and 2,181 | 8,192 |
| Map of a whole known region | below 4,096, as the test asks | 8,192 |
| Lights | 7 at most in a fight | 32 |
| Text and panels in a fight, 95th percentile | 7.2 % in the open, 7.7 % in the Warren | 7 % as the goal, so **nearly met** |
| Textures | 74.4 MB, as in Stage 2 | |

The program was built with mingw and played under Wine with real key presses: the first evening, a fight, the Farshield, the hangar, the workshop, the choice of ship, the map and the skills. It played on a server inside the program, because that container has no MsQuic.

**Not done:** graphics time with PIX, a Release build, ARM64, and two players over the network by hand. Only Stefan can do these.

## Pictures

[Fight](Images/After/fight.png), [hangar](Images/After/hangar.png), [choice of ship](Images/After/choose-ship.png), [workshop](Images/After/workshop.png), [beds](Images/After/room-beds.png), [Warren](Images/After/warren.png), [ships and wrecks](Images/After/raiders-and-wrecks.png), [map](Images/After/map.png), [skills](Images/After/skills.png).

## What to look at while playing

- Is a Lurker still found in time? It is darker than before.
- Does the light on the back of a Raider help, or does the bar below it say enough?
- Is the station a warmer place to come back to?
