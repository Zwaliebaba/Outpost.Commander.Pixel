# Art direction

Status: rendering from 3D models with touch-up is decided (Q7). The details below are proposed, 30 December 2026.

![In flight](Images/study-space-flight.png)

**It must look like space.** Real black, visible stars, no coloured floor and no shadow below ships (decided). The in-flight picture above is the reference (Stefan's preference). A full-screen grid never appears; only the selected ship may get lines, and stations and shade never.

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

## Interface

Decided by Stefan: these two pictures are the reference. *(No fight has a pause any more, so the second picture and what is said about it are history. The interface of the fight is in [13-First-Test.md](13-First-Test.md#what-is-settled).)* The interface stays small in flight and grew only during the pause. Both pictures show the same moment, at the real size of 640×360 and with the ship in the middle, where the camera keeps it in the game.

![The interface in flight](Images/study-interface-flight.png)

**In flight** it takes about 7% of the screen. Bottom left is your ship with its six slots, shield, hull and heat. Bottom right is the scanner, drawn as an ellipse so directions match the picture. Running orders appear at the bottom only while they run. An arrow at the edge points to anything important outside the picture.

![The interface during the command pause](Images/study-interface-pause.png)

**During the pause** it takes about 25%. Energy and all six stations appear, and the target gets the same outline as your own ship, so you can pick a slot. In this example the Ram is armoured in front. Renn has the order to fire at the stern, and the dotted route shows how you get there. The diamond marks where you will be in four seconds, when the order is ready.

| Sign | Meaning |
|---|---|
| Corner angles | Enemy |
| Chevron below the ship | Friend |
| Question mark | Unknown signal |
| Filled, half, crossed out, hollow slot | Working, damaged, off, empty |

### What the study shows

- **It is readable.** Capitals are seven pixels high, which is 21 on a full HD screen. That leaves room for about four words per line in a panel, so orders and names must be short. English comes first, but another language can need a third more room, so no English text may fill its line.
- **Shape has to carry the meaning.** In a simulation of the most common colour blindness, the green of friends and the red of Raiders become nearly the same yellow. The signs above still tell them apart; the colours on the hulls do not.
- **The outpost needs a camera rule.** With the ship in the middle, the outpost only fits in part. The camera should shift towards it when you come close.
- **The pause covers the bottom of the picture.** The freighter partly disappears behind the stations here. Looking around during the pause is therefore a necessity, not an extra.
- **A quiet patch is too hard to see.** There is one in the scanner in the first picture, left of the middle, and it is nearly invisible. Moving noise will help, but the patch must be larger or the noise denser, because the first clue to the Quiet depends on it.
- **Text needs a dark backing** wherever it can lie over a planet or the outpost.

**What it does not answer.** A still picture cannot show whether you can follow all this while flying. The Ram also still uses the general Raider model, so its armour cannot be read from the ship itself yet.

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
