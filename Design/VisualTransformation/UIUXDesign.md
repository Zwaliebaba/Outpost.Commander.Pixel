# Interface design

Status: 2 January 2027. **Proposed.** Kept from earlier decisions: the two alphabets ([ADR-010](../ADR/ADR-010-two-alphabets.md)), an icon only where it replaces words, no meaning by color alone, Ines speaks at the bottom, no command pause.

## The flight display now

![Before, in a fight](Images/Before/fight.png)

| Panel | Share of the picture |
|---|---|
| Panels together in a fight, **measured** over 14,400 simulated frames | least 8.7, median 10.7 to 11.1, 95th percentile 12.2 to 12.7 percent |
| With the help for the keys open | 42.6 percent |
| The dialog of Ines, 400x58 | 10.1 percent |

The median of 10.7 belongs to a fight in the open and 11.1 to one in the Warren. The measurement adds up every panel that has a ground of its own, and leaves out text that stands free on space. So the true share is somewhat higher.

Problems: three places speak at the same moment (upper left, upper right, the crew line), names of two near Raiders lie on top of each other, and the lower right is empty while arrows do the work of a scanner.

## The flight display proposed

![Proposed, in a fight, with the bars at the ship](Images/After/concept-fight-bars-at-ship.png)

| Place | Holds | Size |
|---|---|---|
| **Upper left** | What to do now: one line large, one line small. A find or a discovery appears there for four seconds | up to 160x24 |
| **Lower left** | Shield, hull, heat with words, and the level as a thin line below. **Outside a fight** (D3) | 100x36 |
| **At the ship** | The same three bars without words. **In a fight** | 40x10 |
| **Lower center** | Five places: 1, 2, 3, 4 and E, with a gap before the E | 142x34 |
| **Lower right** | The scanner (D4) | 92x50 |
| **At the target** | Brackets, name with level, hull, the odds as blocks, and the attack it prepares (D5) | the ship and 10 pixels above and below |
| **Edges** | Arrows, at most three: what you are after, home, the nearest danger | 12x12 each |
| **Upper right** | Empty. Only what the program itself has to say, for a few seconds | |

Calculated from the rectangles around everything in the two concept pictures, free text included, the calm display of the concept covers **6.4 percent** and the one in a fight **4.8 percent**. The limit for acceptance is 7. While Ines speaks, her box replaces the abilities and the lower left, and the limit is 15.

### D3: where the bars stand

| | For | Against |
|---|---|---|
| **Only in the corner** ([picture](Images/After/concept-fight-bars-in-corner.png)), the brief | Words fit, the ship stays free | Tried before: in a fight nobody looked there |
| **Only at the ship,** now | Where the eyes are | Always in the picture, also when nothing happens |
| **Recommended: at the ship in a fight, in the corner otherwise** | Each where it is useful | Something moves. It fades in over 0.2 seconds, and it never shows both |

### D4: the scanner

It does not exist. So this is a new function and needs Stefan's yes before it is built.

- **It draws only what the player's own snapshot holds:** `BattleSnapshot` with its contacts, the rocks that are known to both sides, home, the wreck, and the goal of the moment. The server already leaves out what this commander has not found. So nothing in the protocol, the server or the rules changes, and the scanner cannot show more than the arrows do.
- **It lies flat,** an ellipse of two to one like the grid. Up is up on the screen, and it never turns.
- **Reach:** about 900 units at the edge. What is farther away stands on the edge as a tick.

| Mark | Means |
|---|---|
| Small triangle, pale | You, pointing where the nose points |
| Red cross | A Raider that is known |
| One cyan dot that blinks slowly | Something, not known what |
| Green square, open | Home |
| Yellow diamond | What you are after |
| Gray dot | A large rock |

- **The Quiet.** It is decided that quiet patches are on the scanner from the first hour. They need data from the server that does not exist yet. The scanner leaves room for them, and **they are not part of this work**. Until then no noise is drawn, because noise without holes would teach the wrong thing.
- **What could go wrong:** players look at the scanner and no longer at space. That is why it shows no health, no names and no attacks. If Stefan notices that he flies by the scanner, it has to shrink.

### D5: the target

The window in the upper right is 136 pixels wide and up to 76 high, the largest panel of a fight and the farthest from the eyes. Name, level, hull, odds and the prepared attack go to the target. Traits, and the advice how to beat it, appear beside the target **after C**, which already means *look closer*. An eye at the name says whether it sees you, as now.

When two targets overlap, only the chosen one shows its name, and the others show a triangle.

### Abilities

Places of 24x24 with the icon, the key in the corner and the name below. Ready: pale frame. Running: yellow frame. Cooling down: dark icon and a line that fills. Not possible: the icon is struck out, and the reason appears in the crew line if the key is pressed anyway. The name goes away once the skill of that ability has grown, which the game already knows.

## The other screens

Stage 3. All of them keep their content and their keys.

| Screen | Now | Proposed |
|---|---|---|
| **Station** | One picture with people and light | New ramps. Amber where the power is back, cold slate where not. The window shows the region outside |
| **Hangar** ([now](Images/Before/hangar.png)) | Four columns, all equally loud | The ship large in the middle, in the station's own light. Stefan likes Gives, Costs, Good for and Bad for: they stay |
| **Choose a ship** ([now](Images/Before/choose-ship.png)) | Three columns | The chosen one lit, the other two dark, as if only one lamp burned |
| **Workshop** | Part of the hangar | The Ram on its stand, missing sections as outlines, each one that is done lit |
| **Inventory** | Locker with lists | Pictures from `FindIcons`, one row per thing, count on the right |
| **Skills** ([now](Images/Before/skills.png)) | Six equal rows | The row that grew last is bright for a moment. Nothing else |
| **Universe map** ([now](Images/Before/map.png)) | Lines and names | The real sprites of home and wreck at small size, drifts of stars that match the region |
| **Dialog** | Box at the bottom, 400x58 | The same box. The frame is yellow only when something is asked of you |
| **Account, help** ([now](Images/Before/account.png), [help](Images/Before/key-help.png)) | Text on dark | The same panels as the hangar. The help shows eight keys, the rest on a second page |

## Panels

One panel for everything, from `Controls.h` ([ADR-024](../ADR/ADR-024-canvas.md)): ground `#0A0D1A`, border of one pixel `#3A425C`, chosen `#FFCE54`, text `#E8E4D6`, quiet text `#7A8096`, 4 pixels inside, rows of 9 (small) and 12 (large). No round corners, no gradient, no glass.

## Access

- Each color has a second sign: word, shape, place or length.
- Text on panels has a contrast of at least 7 to 1, quiet text 4.5 to 1.
- Nothing blinks faster than three times a second.
- All of it works without a mouse in a fight, as now.
- Less motion: see [AnimationDesign.md](AnimationDesign.md#less-motion).
