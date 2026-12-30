# Combat

Status: the form is decided (Q2: real time with a command pause). The details below are proposed, 30 December 2026.

## What the player does

You steer the ship yourself in real time. At any moment you can pause, look around the grid, and give orders to crew stations and escorts. Flying is about position; the pause is about intent.

## The known weakness of this form

Games with a tactical pause often collapse into pausing every second, which removes both the pace and the tension. Limiting the number of pauses feels like punishment. The proposed solution is that **pausing is free but orders take time**:

- Each crew station holds one order at a time.
- An order takes a few seconds to carry out, and the player sees a bar filling at that station.
- Replacing an order loses the progress made.

Pausing again right away then gains nothing, because everybody is busy. The skill is in predicting where the fight will be in four seconds.

## The six stations

These follow the buttons in the mock-up.

| Key | Station | Typical orders | Cost |
|---|---|---|---|
| 1 | Repair | Restore a slot, seal a fire, cool a system | The equipment is off during repair |
| 2 | Weapons | Fire at a target, or at one slot of it | Heat, ammunition |
| 3 | Cargo | Drop cargo as bait, cover or to become lighter | You lose what you drop |
| 4 | Scanner | Widen the grid, focus on a target, go silent | Energy, or your sight |
| 5 | Crew | Move a person to another station | Both stations are empty meanwhile |
| 6 | Escorts | Hold, screen, flank, retreat | They leave their current task |

The mock-up shows a planet on button 6, which suggests the map. The map is not needed in a fight, so escorts take that place during combat.

## Three resources that pull against each other

**Energy** feeds shields, scanner and engines, and comes from sunlight. **Heat** comes from weapons and engines, and leaves in shadow. **Hull** protects the slots, which are lost one by one on the side that is hit. Sunlight refills what shadow drains and shadow cools what sunlight heats, so the right place to be keeps changing. That is what should keep the player moving.

## Example: ambush at the asteroid

1. Your freighter enters the shadow of a large asteroid. The grid shows two shadows beside it, but you see only one rock.
2. You pause. The scanner focuses on the second shadow (four seconds), the freighter gets the order to hold.
3. A raider breaks cover before the scan finishes. It is armoured in front, so shooting head-on only makes heat.
4. You fly through the asteroid's shadow to cool down and come out on its flank. Energy drops while you do.
5. You pause and target its engine. It survives, but it can no longer flee.
6. Choice: destroy it safely, or board it for a blueprint while a second signal appears at the edge of the grid.

The numbers never decided this fight. Reading the shadow, taking the angle and choosing when to stop did.

## Enemies as questions

| Enemy | The question it asks | Answer to discover |
|---|---|---|
| **Lurker** hides in shadow | Did you look at the grid? | Focused scan, or light from another angle |
| **Ram** armoured in front | Can you get beside it? | Let it charge, then turn |
| **Magpie** takes cargo and flees | What do you value? | Drop cheap cargo as bait |
| **Moth** follows heat | Can you stay cool? | Hide in shadow, or lead it to another enemy |
| **Hush** jams the scanner | Can you fight without the grid? | Watch the hulls themselves |

The raiders are survivors who are hiding you (decided, Q13), so their behaviour must hold up on a second playthrough:

| Enemy | Looks like | Is really |
|---|---|---|
| **Lurker** | An ambush | A sentry guarding a dark route; it fires at engines, never at the cockpit |
| **Ram** | An attack on your property | Breaking a beacon as fast as possible |
| **Magpie** | Theft | Taking power cells and beacon parts, and leaving food and medicine |
| **Hush** | Sabotage | Covering you while something passes |
| **Moth** | A strange raider | Not a raider at all, but the first scout of what is coming |

**Disabling** is therefore possible from the first fight: shoot out the engine slot and the ship drifts. That is harder than destroying it, and it pays in information instead of salvage. Raiders also break off when you switch your lights off, which nobody tells the player.

A new enemy is first met alone, then combined. Lurker with Hush is a very different fight from either one alone.

## Controls

Keyboard and mouse first (decided, Q11). The layout is proposed.

| Input | Action |
|---|---|
| W / S | Thrust and brake |
| A / D | Turn the ship |
| Left mouse button | Mark a target, or a slot on that target |
| Right mouse button | Order for the selected station: move, guard, scan here |
| 1 to 6 | Select a station |
| Space | Pause and resume |

You do not aim by hand. Weapons fire at the marked target while it is inside the arc of their slot, so aiming means flying the ship into the right position. That keeps the skill in positioning, and leaves the mouse free for command.

The weak point is turning with A and D. When the ship flies towards the bottom of the screen, left and right feel reversed to some players. The alternative is that the keys give a direction on the screen and the ship turns towards it by itself, which is easier to learn but makes it harder to keep a flank pointed at an enemy. Both should be tried.

## To be tested first

How long an order should take, whether players can judge height from the shadow while moving, and which of the two steering methods works best with weapon arcs.
