# Roadmap and backlog

Status: 2 January 2027. **Stage 2 is built**, except for what only Stefan can do: 2.1 (graphics time) and his verdict in 2.15. 2.2 was left out ([why](README.md#what-stage-2-built)). Stefan approved Stage 2 for `main` on 2 January 2027, and building Stage 3 on the branch. It is built since the same day ([ImplementationReport.md](ImplementationReport.md)), and does not go into `main` without his word.

**Effort** is relative: S = 1, M = 3, L = 8, XL = 20. It compares tasks and promises no dates. Hours per hull have never been measured here, so the first ship of Stage 2 is timed and the rest is corrected by it.

## Stage 2: the home scene

Each task is one pull request into `feature/visual-transformation`, in this order. *After* names what has to be finished first.

| # | Task | Effort | After | Done when |
|---|---|---|---|---|
| **2.1** | Baseline by Stefan: graphics time and a short film of one trip, on both computers | S | D1–D9 | The numbers stand in [AcceptanceCriteria.md](AcceptanceCriteria.md) |
| **2.2** | Split `BattleView.cpp`: background, objects, effects, flight display in files of their own. No change in the picture | M | | 20 frames are equal to those of before, pixel by pixel |
| **2.3** | Palette slices: `Sprite`, both shaders, `RenderSprites.py`, ADR-037, tests | M | 2.2 | A hit keeps the shape, and no sprite leaves the palette except through lights |
| **2.4** | The new ramps, and every object baked with them | S | 2.3 | All previews new, twice baked and equal |
| **2.5** | Station: model in `Art/Outpost.blend`, ten frames, place of the dish | L | 2.4 | The three states are told apart at one look |
| **2.6** | Wren, its fitted parts, then the Ram and the two ships painted from it | L | 2.4 | 16 facings, tests for the fitted parts pass |
| **2.7** | Farshield wreck and the three sizes of rock | M | 2.4 | Each rock covers its radius |
| **2.8** | Planet and the three star layers, place per region | M | 2.2 | At most 12 percent of the picture is planet |
| **2.9** | Lights: weaker mix, emergency, hangar, arms, windows | M | 2.3, 2.5 | The hull stays slate in red light |
| **2.10** | Flight display: bars, objective, abilities, target (D3, D5) | L | 2.2 | Under 7 percent in flight and in a fight |
| **2.11** | Scanner (D4) | M | 2.10 | It never shows a contact that the snapshot does not hold |
| **2.12** | Engines, lamps, impacts, explosions, shield arc | M | 2.3, 2.6 | Times of [AnimationDesign.md](AnimationDesign.md) |
| **2.13** | Camera: easing, limits, less motion (D8) | M | 2.2 | The camera test passes |
| **2.14** | All suites, all checkers, one trip with real key presses, pictures at five sizes | M | all | [AcceptanceCriteria.md](AcceptanceCriteria.md), Stage 2 |
| **2.15** | Documents corrected to what was built, pictures *After*, playtest by Stefan | S | 2.14 | His verdict |

Sum: 3 S, 9 M, 3 L, so 54 points.

**If it has to be smaller:** 2.2 to 2.5 and 2.9 alone (18 points) give most of what a player sees at home. This is the cut that I advise when time runs out, and not a bit of everything.

## Stage 3: everything else

| # | Task | Effort | After |
|---|---|---|---|
| **3.1** | Lurker, Scout, EscapePod | L | Stage 2 |
| **3.2** | Freighter and courier | M | Stage 2 |
| **3.3** | The four ship wrecks | M | 3.1 |
| **3.4** | Crates, finds, mine, key | M | |
| **3.5** | The Warren: palette slice, sky, red lamps | M | 2.3, 2.8 |
| **3.6** | The Belt and the ice: sky, planet, one rock of their own | M | 2.8 |
| **3.7** | Rooms of the station and the first evening | XL | 2.4 |
| **3.8** | Hangar, choice of ship, workshop | L | 3.7 |
| **3.9** | Inventory and skills | M | |
| **3.10** | Universe map | M | 3.6 |
| **3.11** | Dialog, account, help | S | |
| **3.12** | Every place where loot, skills and power say *well done* | M | 3.8 |
| **3.13** | Abilities and enemies: one own sign each | L | 2.12 |
| **3.14** | Memory and sprites: remove what nobody uses, check the budgets | S | all |
| **3.15** | Full regression, two players over the network, ARM64 and Release by Stefan | M | all |
| **3.16** | `ImplementationReport.md`, all documents, all pictures | S | all |

Sum: 3 S, 9 M, 3 L, 1 XL, so 74 points.

**Tasks I would question** when Stage 3 begins: 3.7 is the most expensive one and its pictures already work, and 3.13 touches a fight that Stefan called settled. Both need his look at Stage 2 first.

## What depends on what

- The ramps come before every model, or each model is baked twice.
- The split of `BattleView` comes before all work on the display, or nobody can work side by side.
- The Ram comes before its two painted versions and its wreck, the Wren before its fitted parts and its wreck.
- Stage 3 needs nothing from the server. The quiet patches on the scanner do, and they are a task of the story, not of this work.

## Risks

| Risk | How likely | What it costs | Answer |
|---|---|---|---|
| `main` moves on while this branch lives, and both change `BattleView.cpp` | High | Merges with conflicts | Merge `main` in every week. 2.2 early. Tell the other threads which files are ours |
| The new ships look worse in motion than in the picture | Medium | One model again | Judge a film of 16 facings at one to one before the fitted parts are made |
| Stefan dislikes the look when he plays | Medium | The palette is cheap, models are not | He sees the station in flight after 2.5, before anything else is modeled |
| The scanner draws the eyes from space | Medium | A new function goes again | It is a file of its own with one call |
| A fight is harder to read because something decided was taken away | Medium | His favorite part | 2.10 and 2.12 are played by the clumsy simulated players, with real keys, and by him, before they go in |
| Touched-up pixels no longer fit after a change of the model | High | Hours | Touch up last, and only what is wrong at one to one |
| Blender gives other pixels in another version | Low | All files change | 5.2 is fixed, and the double bake shows it |
| ARM64 or Release breaks | Low | Seen late, because CI builds neither | Stefan builds both at the end of each stage |
| Text in other languages is longer than the new places | Medium | Labels cut off | The tests for text widths get the new places |

## How to go back

- Each task is one merge commit on the feature branch, and `git revert -m 1` removes it.
- Art and code of one object are in the same commit, so that frame counts never disagree with the files.
- The palette can go back alone: `Art/Palette.json`, and one run of the tool over all objects.
- `main` stays as it is until Stefan merges. The worst case is a branch that is thrown away.
- Saved games, accounts and the protocol do not change, so a player can go from one version to the other and back.
