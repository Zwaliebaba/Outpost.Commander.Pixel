# The visual transformation: The Lonely Frontier

Status: 2 January 2027, **Stage 2 of 3 is built and waits for Stefan to play it**. Stage 3 is not approved, and nothing is in `main`. The documents say what was proposed. [What was built](#what-stage-2-built) says where the game differs from them.

> An abandoned outpost. A missing crew. A hostile frontier. Every expedition brings you closer to discovering what happened and rebuilding what was lost.

![The game after Stage 2: the workshop runs](Images/After/station-supplied.png)

*The game, at 640x360. The concept that it follows is [concept-home.png](Images/After/concept-home.png).*

## The documents

| Document | What it answers |
|---|---|
| [ArtDirection.md](ArtDirection.md) | What is wrong with the picture now, and what it must look like |
| [AssetRedesign.md](AssetRedesign.md) | Every sprite: size now, size proposed, what changes, what depends on it |
| [RenderingArchitecture.md](RenderingArchitecture.md) | What the renderer already does, the two changes it needs, budgets |
| [UIUXDesign.md](UIUXDesign.md) | The flight display, the scanner and the other screens |
| [AnimationDesign.md](AnimationDesign.md) | What moves, how long, and who can turn it off |
| [ImplementationRoadmap.md](ImplementationRoadmap.md) | The backlog with effort and order, risks, how to go back |
| [AcceptanceCriteria.md](AcceptanceCriteria.md) | The measured baseline and the numbers that decide whether a stage is done |
| [AgentExecutionGuide.md](AgentExecutionGuide.md) | How another session or several agents carry this on |

Pictures: [Before](Images/Before) is the game as it is on `main` at `d67d640`, [After](Images/After) holds the game after Stage 2 under the same names, and the concepts, [NativeResolution](Images/NativeResolution) the sprites one to one, [Reference](Images/Reference) the two studies that were decided on 30 December. The concept art that the brief mentions does not exist, so nothing here refers to it.

## What the analysis found

1. **The engine is not the problem.** The renderer already has palette materials, normals, up to 32 lights in whole steps and exact integer scaling. Two small changes are enough ([RenderingArchitecture.md](RenderingArchitecture.md)).
2. **The station is the weakest picture, and it is the heart of the game.** It reads as a building on the ground with green landing pads. Its hangar is a slot 8 pixels high, in front of which a ship of 66 pixels stops. Restoring full power lights one window.
3. **The best station picture is never shown.** The frames for *Supplied* have been in the game since the first art, and no code chooses them.
4. **Colors leave the palette.** A hit, a friend and the red emergency light multiply over the sprite. In the frames that were measured, 4 to 48 percent of the pixels that are not background have a color of the object palette.
5. **Places look alike.** The Warren, the Belt and home use the same beige rocks, the same even stars and the same planet in the same corner.
6. **The flight display grew by additions.** Its panels cover 11 percent of the picture in a fight (median), against the 7 percent of the brief, and the scanner of the decided reference was never built.
7. **The Wren, the Ram and the Lurker are sound.** They need more contrast and a better front, not a new idea. The brief asks for a redesign. The concept changes them least of all.

## Where the brief is weak

These points argue against parts of the brief. They are open for Stefan to overrule.

- **"AAA" is not the gap between this game and a good one.** A sparse picture with few exact pixels is. The largest gain comes from one sprite (the station), one palette and taking panels away. Most of the 16 tasks of Stage 3 add less than any of those three.
- **The brief asks for shield, hull and heat in the lower left.** They stood in a corner before and were moved to the ship, because nobody looks at a corner in a fight.
- **It asks for three states of the station that reflect real game state.** The game has state for two and a half. *Supplied* needs a trigger, and Stefan has to choose which.
- **Three stages in one branch** mean weeks in which `main` moves. This conflicts with "one change per PR" in `AGENTS.md`, and the risk is real: eighty-two pull requests were merged in four days.

## What Stage 2 built

| | In the game |
|---|---|
| Station | 197 pixels wide, in eleven pictures: dark, emergency, the lamps one by one, the mast and the radiators that come out, full power, and *Supplied* when the workshop runs. Lit pixels: 0, 1,191 and 1,571 |
| Ships | The Wren with all its fitted parts, the Ram, and the two ships that are painted from it. Sixteen facings each, as before |
| Places | The wreck of the Farshield, nine rocks, the ice, the planet, and stars in drifts |
| Colors | A hit, a friend, the Warren, something wanted and something of theirs are sets of the palette ([ADR-036](../ADR/ADR-036-palette-looks.md)) |
| Flight display | The layout of the concept, which Stefan chose after he had seen both. Name, hull, odds and the attack stand at the Raider, and C opens the rest beside it. Shield, hull, heat and level are in the lower left corner, and shield, hull and heat move to the ship while there is danger. And the scanner |
| Effects | Star and sparks along the shot, a fireball of three tones, the shield on the side of the hit, a muzzle flash |
| Camera | Gets under way and stops softly. Shakes by 2 pixels at most |
| Less motion | Follows *Animation effects* of Windows, also when it changes while the game runs |

**Where it differs from the plan:**

- **The flight display keeps some of what was on `main`:** the symbols and warnings at the bars, what the crew says in the upper middle, and the arrows at the edge, of which there can be more than three. *Another one would hear it call* stands at a selected Raider without C, because that must be known before the first shot.
- **`BattleView.cpp` was not split** (2.2). His work on the same file came in on the same day, and moving thousands of lines would have cost him conflicts. New parts are in files of their own: `Starfield`, `Scanner` and `Effects` in `GameApp`.
- **Effects are drawn by code,** not from two new sheets and not from `MvpEffects`. They need no texture, and each explosion can differ in size.
- **With less motion the camera still looks toward the target,** because without that the target can be outside the picture.
- **A Raider that prepares an attack has no colors of its own.** The word and the bar say it. This belongs to 3.13.
- **Not redrawn, because they are in Stage 3:** the Lurker, crates, finds, wrecks of ships, the inside of the station and the hangar. Beside the new things they look older.

## Decided

Stefan chose *All of Stage 2* on 2 January 2027, with the recommended answer to D1 to D9.

| | Question | Recommended, and chosen | If not |
|---|---|---|---|
| **D1** | Is the concept station the direction? | Yes: a round habitat with modules on corridors, a hangar with an open mouth and two arms, 197 pixels wide | Another drawing before any code |
| **D2** | Ivory hulls in place of blue-white ones, for ships and station alike? | Yes. One ramp of five colors changes all of them at once | Keep the ramp, redraw only shapes |
| **D3** | Where do shield, hull and heat stand? | At the ship in a fight, in the lower left otherwise. Never both | Only in the corner, as the brief says, or only at the ship, as now |
| **D4** | May the scanner be built? It is a **new function**, not a new look | Yes, drawn only from what the player's own snapshot already holds | The lower right stays empty |
| **D5** | May the window of the target in the upper right go? Name, hull, odds and attack move to the target itself, the rest appears after C | Yes. It is the largest panel in a fight | It stays, and a fight stays above 7 percent |
| **D6** | What makes the station *Supplied*? | The workshop runs: the ice is brought in (`RamSection::Fuel`) | The second ship is whole, or the state stays unused |
| **D7** | The ring of lamps around the dock and the grid: both lie flat and hint at a floor | Ring: give its work to the lamps on the hangar arms, keep a faint ring only while you dock. Grid: only in a fight | Both stay as they are |
| **D8** | Less motion for who needs it. There is no settings screen | Follow the Windows setting *Animation effects*. No new screen | A screen of its own, later |
| **D9** | How do stages reach `main`? | One feature branch as the brief says, small pull requests into it, and `main` merged in every week | One pull request per stage directly into `main` |

**Conflicts that are already solved,** unless Stefan says otherwise: the first brief of the game asked for "isometric with shadows", and a decision of 30 December removed shadows on a ground plane. This brief agrees with that decision, so there are none. Ordinary hits stay deliberately quiet, so that the E that matters stands out: effects become clearer in direction and color, not stronger.

## The three stages

| Stage | Holds | Ends with |
|---|---|---|
| **1** *(this one)* | Analysis, baseline, concept, design, backlog | Approval of D1 to D9 |
| **2** | The home scene as a vertical slice: station, Wren, Ram, Farshield wreck, rocks, planet, stars, flight display, light and motion | Stefan plays it on his own computers |
| **3** | Everything else, one group at a time | `ImplementationReport.md` and his decision to merge |

Nothing of this is merged into `main` without his explicit approval. He gave it for Stage 2 on 2 January 2027, and also said that Stage 3 may be built. Stage 3 waits for his word again before it goes into `main`.
