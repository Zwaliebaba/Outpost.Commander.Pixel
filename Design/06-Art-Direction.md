# Art direction

Status: rendering from 3D models with touch-up is decided (Q7). The details below are proposed, 30 December 2026.

![In flight](Images/study-space-flight.png)

**It must look like space.** Real black, visible stars, no coloured floor and no shadow below ships (decided). The in-flight picture above is the reference (Stefan's preference). A full-screen grid never appears; the command pause only adds lines around the selected ship, none around stations or shade.

## Frame and camera

640×360, scaled by whole numbers only. The camera is fixed at the classic 2:1 isometric angle and never rotates or zooms. There is no horizon; planets and nebulae lie below the ships.

| Object | Size on screen, longest side |
|---|---|
| Fighter, starting ship | 60 to 70 pixels |
| Freighter | 140 to 150 pixels |
| Home Outpost | about 370 pixels |
| Asteroids | 20 to 75 pixels |

These sizes come from the study, where the outpost already fills more than half the width. Growing the outpost must therefore happen upwards and in detail, or on its own screen.

## One light for the whole game

Light always comes from the left of the screen and falls to the right. This is a production rule: with sprites rendered in advance, every new light direction doubles the number of sprites. Regions differ in the colour and strength of light, never in its direction.

An object behind a large body uses the same sprite with a darker, bluer palette. This is for the looks only (decided) and changes nothing in play.

**Heat, on the other hand, must be readable.** Engines and weapons glow from blue through white to orange as they get hotter, on every ship and in the same steps. Orange for heat must stay clearly different from the red of the Raiders.

## What must be readable in flight

The studies show no interface yet, and the outpost alone fills more than half the width. So the interface stays small and grows only during the pause.

| In flight | Added during the pause |
|---|---|
| A small outline of your ship with the state of each slot | The same outline of the target, to pick a slot |
| Shield, hull, and heat as one colour scale | The four energy units and where they go |
| Running orders as bars | All six stations and their orders |
| Arrows at the edge for targets outside the picture | Weapon arc and route |

Friend and enemy differ in shape of the marker, not only in colour. The nose of your ship must be recognisable in every facing, also behind a rock.

## Sound and response

Every action gets one clear answer in picture and in sound, and important messages also work with the sound off.

| Event | Picture | Sound |
|---|---|---|
| Hit on you | Flash on the side that was hit, slot blinks in the outline | Dull, from that side |
| Target outside the arc | Arc flickers once | Short dry click |
| Hot, overheated | Glow to orange, then steam | Rising hum, then a hiss |
| Order done | Bar closes | The crew member says one word |
| Something found | Trait appears letter by letter | A tone for each kind of trait |
| Jammed | Noise over the scanner | Loud static |
| Docking | Hangar lights go on one by one | The engine fades and you hear the outpost |

Space always has a soft background noise. That is mood at first, and later the reason the Quiet can be noticed.

## From model to sprite

1. **Silhouette first.** A hull must be recognisable as a black shape at game size, in every facing.
2. **Simple model** with a few large shapes. Detail smaller than two pixels turns to noise.
3. **Render** in sixteen facings.
4. **Limit the colours** to the shared palette, without smooth gradients.
5. **Touch up by hand:** clean the outline, strengthen the cockpit, add highlights.

The touch-up decides whether it looks like pixel art or like a small 3D picture. The weak point is consistency, since sixteen facings touched up by hand can flicker when the ship turns. So outline and palette are corrected in all facings, and handmade detail goes only where it can be repeated exactly: cockpit, emblem and engine.

## Colour has meaning

| Colour | Meaning |
|---|---|
| Cyan | The faint grid around the ship, your scanner |
| Green | You and your fleet |
| Red | Raiders |
| Yellow | Quest or something to pick up |
| Warm orange light | People, safety, home |
| Violet | The Quiet. Never used before the device is found, so the player has not seen this colour until then |

Meaning never depends on colour alone; markers also differ in shape, as they do in the mock-up.

## First proof: the Wren

Sixteen facings, in light and in shade. The sheet still shows the ground shadow that has since been dropped. Rendered from one model and **not yet touched up by hand**, so steps 1 to 4 are tested and step 5 is not.

![Sixteen facings of the Wren](Images/wren-sheet.png)
![The Wren turning](Images/wren-turn.gif)

**What works.** The facings hold together as one ship while turning. Light and shade can be told apart at a glance, with the same sprite and only another palette. Stefan likes this look for the ship. Green accents replace the red ones from the first study, which solves the clash with the enemy colour.

**What does not work yet.**

- In shade the green almost disappears, and with it the sign that this is your ship. That matters more now that shade is only for the looks, because it must not cost the player anything. Proposal: small navigation lights that keep their colour in the dark, like the engines do.
- The cockpit nearly vanishes when seen from behind, so nose and tail are told apart mainly by the engines. It needs to be larger or brighter in the touch-up.
- The dark wing tips run into the black of space. They need a lighter upper edge, more so now that there is no grid behind them.

**What it does not answer.** How many hours the touch-up of sixteen facings takes. That decides whether six hulls are realistic, so it should be measured on this ship before a second one is designed.
