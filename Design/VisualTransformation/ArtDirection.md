# Art direction

Status: 2 January 2027. **Proposed.** What was decided before stands in [../15-Look-and-Interface.md](../15-Look-and-Interface.md) and is kept.

## The feeling

The frontier is empty, dark and quiet. Home is small, warm and yours. **Every picture is built on that one contrast:** cold navy and slate everywhere, and warm light only where people are or were. A lit window therefore means something, and a second one means progress.

| Feeling | What carries it |
|---|---|
| Isolation | Empty space that stays empty. Stars in drifts with dark between them |
| Curiosity | A shape that is clearly made by somebody, with one thing wrong about it |
| Relief at home | Amber. Nothing else in space has it |
| Ownership | The station and the hull show what you brought back |
| Excitement at a mystery | Yellow marks at a distance, cyan when the scanner answers |

## What is wrong now

| | Seen in | Why it hurts |
|---|---|---|
| The station looks planetary | [station-restored](Images/Before/station-restored.png) | Flat green roofs read as landing pads, the box below as a garage. Nothing hangs below it |
| The hangar cannot take a ship | the same | An opening of about 54 by 8 pixels for a ship 66 to 72 pixels long. The ship stops in front and overlaps it |
| Progress is invisible | [compare-station-states](Images/NativeResolution/compare-station-states.png) | Dark against Restored differs by one window and two lamps |
| Emergency turns the station pink | [station-emergency](Images/Before/station-emergency.png) | A light of strength 1.3 lifts the hull by three steps and mixes its color in |
| A hit washes the ship out | [fight](Images/Before/fight.png) | The whole sprite is multiplied with one color, so its shape disappears for that moment |
| Rocks are soft | [belt](Images/Before/belt.png), [warren](Images/Before/warren.png) | Rounded, all one beige, the same in each region |
| The planet shouts | [flight-free](Images/Before/flight-free.png) | Checkered dither over its whole face, always in the same corner, up to a quarter of the picture |
| Stars are noise | each picture | 390 dots, spread evenly, tinted blue. No drift, no dark |

What is right and stays: real black around the objects, the light from the left, the outline of one pixel, silhouettes that differ per ship, the interface with its two alphabets, the faces of the crew.

## Rules for every picture

1. **Judge at 640x360, one to one.** An enlarged view finds mistakes and never approves a picture.
2. **Silhouette first.** Filled with one color, each object must still be told from every other one at its size.
3. **Planes, not noise.** A surface is one tone. A change of tone means a change of direction, of material or of light. No single pixel stands alone unless it is a lamp, a star or a spark.
4. **Three values at a glance:** a light side, a body, a shadow. The five steps of a ramp serve those three, they do not form a gradient.
5. **Light from the left of the screen,** as now. Shadows go to cold violet blue, never to black and never to gray.
6. **Dither only on the planet,** as a border of at most three pixels between two tones.
7. **One pixel size.** No sprite is scaled, turned or moved by less than a pixel.
8. **It hangs in space.** An object that stays in place shows something below its deck: a keel, tanks, an arm. No pads, no roads, no chimneys, no ground.
9. **Warm is earned.** Amber stands only for a room with air, and yellow only for what the player is after.

## Color

Each ramp has five steps, dark to light. Space changes from `#080712` to `#060812`: nearly as dark, blue in place of violet.

| Use | Now | Proposed |
|---|---|---|
| **Hull** of Farshield, ivory | `22203A 464668 787A9A AEB2CA E4E8F2` | `25233C 4C4E68 8B8C98 C8C5BA F5EFDD` |
| **Dark,** slate parts | `141224 242236 383850 52526E 747692` | `12121F 20222F 353948 50566A 737B90` |
| **Iron,** bare metal and Raiders | `1A1624 302C3E 4E4A5E 706C80 9894A4` | `17161F 2A2A38 474957 6A6D7C 9698A3` |
| **Rock** | `1E1A26 423A48 6C6068 968888 C8BAB2` | `191722 332F3D 57505A 827670 B5A596` |
| **Red** of the Raiders | `3C0C1A 6C1624 A6262C DE463C FF886C` | `330A18 64121F A32228 DB4034 FF8A68` |
| **Green** of Farshield | `0A282C 124E42 227C54 4EB268 A0E08C` | `08242A 0E4740 1F7A54 49B06A 9CDD90` |
| **Amber,** a lit room *(new, glows)* | none | `F2A23C` |
| **AmberDim,** the same room further in *(new, glows)* | none | `8A4A26` |

Glass, Engine, Lamp, the two flames, the two navigation lamps and Ice stay. New materials go at the end of `Art/Palette.json`, because a sprite stores the number of its material.

**What a color means, for world and interface alike:**

| Color | Means | Also shown by |
|---|---|---|
| Ivory with green | Ours | Round and tapered shapes, a green lamp |
| Slate with red | Raiders | Blunt or hooked shapes, a triangle as mark |
| Amber | People live here | Windows in a row |
| Yellow `#FFCE54` | What you are after, and a prepared attack at its last moment | A diamond, a word |
| Cyan `#60D0E8` | Scanner, shield, our engines | Rings, thin lines |
| Orange `#F2A23C` | Heat, a prepared attack | A bar that fills, a word |
| Violet | **The Quiet, and nothing else.** Not before the device is found (decided) | |

Amber and orange are neighbors. That is acceptable because one is only a lit room and the other only a bar or a burst, never side by side on one object.

**Weapons** keep one color each: cannon cyan-white, lance white with a cyan edge, burner orange, jam cyan rings. Raiders fire red, and their volley orange.

## Regions

A region is recognized by rock, light, stars and planet together, and never by a colored fog. A region that the player has not found keeps its look to itself: the map and the texts do not show it.

| Place | Rock | Sky |
|---|---|---|
| Home | Few, pale, large | The planet low on the right, lit. Most stars |
| The Belt | Broken, sharp, warm gray | The planet small and low, mostly night side |
| The Warren | The darkest, iron in it, close together | No planet. Nearly no stars. Red lamps of the Raiders are the only light |
| The ice | The one pale blue rock | As the Belt |

These four are the ones that the game has. Later regions get their row when their story part is built.

## The three looks that decide most

**The station.** A round habitat in the middle with a belt of windows, a cupola and a keel. Workshop and power modules to its sides, each on a short pressurized corridor. In front a hangar with an open mouth, lit from inside, with two arms that a ship slides in between. Mast and dish behind, radiators at the far right. At 197 by 150 pixels it stays within the 166 to 200 of the brief.

![The station in its three states](Images/After/concept-station-states.png)

**The Wren.** The same triangle, ivory, with a dark canopy, guns at the wing tips, green on wings and fins, and two blue flames that grow with thrust.

**The Ram.** Wider and lower. Its prow is three armored plates with a red edge that turns yellow when it charges, so the danger is on the part that hits you.

![Both ships at eight of their sixteen facings](Images/After/concept-ships.png)

*Rows: Wren with engines off, Wren at full thrust, Ram, Ram charging.*

## What the concept does not prove

It was composed by hand and never moved. It says nothing about readability in motion, about the Lurker or about the other screens. The hangar is still a little flat, and the front of the Ram hides its charge when it flies away from you. Restored and Supplied are still too close: 1,297 lit pixels against 1,457, where the game now has 57 and 365. All three are work for Stage 2.
