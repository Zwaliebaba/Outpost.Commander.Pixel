# Animation and motion

Status: 2 January 2027. **Proposed.** Three rules come first.

1. **A key works in the frame in which it is pressed.** An animation follows the input, and never stands before it.
2. **The picture shows time, it does not make it.** Attacks, cooldowns and damage keep the times of the server. An animation reads `castFraction`, `sinceHitSeconds` and the like, and owns no clock that the game depends on.
3. **If everything moves, nothing is noticed.** At rest, at most three things move in the picture outside the ship.

## Ships

| What | Now | Proposed | Reads |
|---|---|---|---|
| Engine | Three pictures: off, on, strong | The same three, with a start of 2 and a stop of 4 frames at 60 a second | `isThrusting` |
| Flame | One length per picture | The length changes by 1 pixel, 12 times a second, and the light of the engine with it | the same |
| Navigation lamps | On and off | 0.1 s on, 1.4 s off, as on an aircraft. Ours green, theirs red | time |
| A hit | The whole sprite in one color | 0.07 s in the Hit palette, sparks away from the shot | `sinceHitSeconds` |
| Low hull | Nothing at the ship | Below a third: one spark per second at a fixed place on the hull | hull |
| Equipment | Small parts on the hull | The same, and each has one sign when it works: a blink at the radiator, a light in the scanner | ability |
| Ram charges | Mark on the ground plane, bar | The prow turns from red to yellow in three steps | `castFraction` |
| Lurker aims | Line, bar | The slit on its spine lights from stern to nose | `castFraction` |

## The station

| What | Proposed | Length |
|---|---|---|
| Power comes back | The steps that are built (0.6, 1.2 and 1.8 s, sound follows). The windows of the belt light from the hangar around both sides | as now |
| Dish | Turns, only on full power, as built | as now |
| Mast lamp | 0.2 s on, 1.8 s off | loop |
| Guide lamps | A light runs along the two arms toward the hangar, **only** while the ship is slow and inside the ring | 0.9 s loop |
| Hangar | The light in the mouth grows from AmberDim to Amber when the ship enters the ring | 0.3 s |
| Supplied | One crate is swung in, once, when the state begins | 1.5 s, once |

## A fight

| What | Proposed | Length |
|---|---|---|
| Muzzle | One star of 5 pixels at the gun that fires | 0.05 s |
| Cannon hit | Star of 7 pixels and 4 sparks **in the direction of the shot** | 0.1 s |
| Lance hit | Star of 13 pixels, 14 sparks, the picture shakes by 1 pixel | 0.25 s |
| Shield | An arc on the side of the hit, from `MvpEffects`, not a ring around the ship | 0.15 s |
| Shield falls | The arc breaks in four pieces. *Shield down* stays | 0.4 s |
| E stops a volley | The strongest moment of a fight, as decided: cyan ring, all lamps of the Raider go out, *Stopped!* | 0.5 s |
| Explosion | 8 frames of hard shapes in three tones, light as now, 6 to 10 pieces of its own hull | 0.6 s, pieces 4 s |

**Ordinary hits stay small.** Stefan agreed to that after his second round, because otherwise the E gets lost. The change is direction and color.

## Camera

| What | Now | Proposed |
|---|---|---|
| Follows | With lead to the front and toward the target | The same lead, eased in and out over about 0.35 s |
| Starts and stops | Follows speed | At most 2 pixels change of speed per frame |
| Shake | Sine in both axes after damage, in whole pixels | At most 2 pixels, 0.2 s, only after **your own** damage, a lance hit and an explosion |
| Turn, zoom | None | **None** |

The camera smooths in fractions of a pixel and rounds once, at the end. Stars, planet and rocks use the same rounded place. A test drives it from 0 to full speed and back, and checks that no step is larger than allowed and that none goes backward.

## Interface

| What | Length |
|---|---|
| A panel opens | 0.10 s, from 2 pixels lower, in three steps. Input counts from the first frame |
| From one screen to the next | 0.15 s, in four steps of darkness |
| A key is pressed | The frame of its place is yellow for 0.08 s |
| A cooldown ends | The frame flashes once |
| A find is aboard | Its icon goes to the lower left, 0.4 s, and the line says its name |
| A new goal | The line is yellow-white for 0.3 s, then yellow |
| The scanner finds something | One ring from the middle to the edge, 0.6 s |

Steps, not smooth fades: with 4 steps of alpha every in-between picture is the same on every computer, and can be tested.

## Less motion

**D8: follow Windows.** *Settings, Accessibility, Visual effects, Animation effects* answers through `SystemParametersInfo` with `SPI_GETCLIENTAREAANIMATION`. It needs no screen of our own, no key and no file. When it is off:

| Goes | Stays |
|---|---|
| Shake | Engine, lamps, sparks at half the number |
| Lead of the camera to the nose and the mouse | Following the ship, and the lead toward a target in a fight, or the target can be outside the picture |
| Screens and panels that move | They appear at once |
| Star layers at different speeds | One speed |
| Flashes over more than 32 pixels | A frame around the object instead |

Every warning in a fight is complete without motion, as a word and a bar. A test runs a fight both ways and checks that the same warnings are on the screen.

## Memory

No animation adds a row to a ship. The Wren has 96 pictures and keeps them. Blinking lamps, stages of a charge and hits are changes of palette or small sprites on top, because one more row for the Wren costs 0.6 MB and has to be made for its fitted parts as well.
