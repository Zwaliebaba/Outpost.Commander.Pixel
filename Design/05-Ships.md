# Ships

Status: equipment slots on fixed hulls is decided (Q5). The details below are proposed, 30 December 2026.

## What this choice gives up, and how to repair it

The brief says "build your own ships". With fixed hulls the risk is that you *choose* a ship and fill it with the highest numbers. Three rules keep it feeling like building:

1. **A hull is built, never bought.** Its blueprint comes from a find, its frame needs the one relic that belongs to it, and you watch it grow in the outpost hangar between expeditions.
2. **Slots have a place on the hull.** Where a slot sits decides what the equipment in it can do.
3. **Equipment has no levels.** There is no Laser Mk II. A new item works differently, it is not simply better.

In return the game becomes much easier to balance, each hull can have a strong silhouette and character, and the art becomes affordable.

## Slots have a position

| Position | Strength | Weakness |
|---|---|---|
| **Nose** | Strongest weapons and focused scanner | Only fires forward |
| **Flank** (left and right) | Covers the side, good while circling | Blind on the other side |
| **Spine** (top) | All-round turret, best cooling | Raises the profile, seen from further away |
| **Belly** | Cargo, mines, drones | Poor cooling |
| **Stern** | Decoys, tow cable, silent engine | First thing a pursuer hits. If it fails, the ship drifts |

Every hull has its engine, reactor and a basic scanner built in, so no choice of equipment can leave a ship unable to fly or see. The layout of the Wren and the Lantern is in [13-First-Test.md](13-First-Test.md); the other hulls follow once those two have proved themselves

The same item in another slot is another tactic. A heat radiator on the spine cools well but shows up on enemy scanners; on the belly it is hidden but slow.

Damage hits the slot on the side that was struck. Equipment there fails first, so turning the right side towards the enemy is a skill.

## Hulls

Six hulls across the whole game, two of them in part 1 (Wren and Lantern, with the Shrike as an optional find). Each has one trait no other hull has. The hull plays the part of the character class.

| Hull | Trait | Asks the player to |
|---|---|---|
| **Wren**, the starting ship | Restarts from a full shutdown at once | Hide by going cold |
| **Mule**, freighter | Its hold can be ejected as cover | Plan the way home |
| **Lantern**, explorer | Twice the grid, almost no weapons | See everything, avoid fights |
| **Shrike**, interceptor | Its nose weapon grows stronger with speed | Attack in passes |
| **Bastion**, gunship | Four flank slots | Fight side-on |
| **Umbra**, late find | Stores heat instead of radiating it | Stay unseen, then release everything at once |

Older ships stay useful as escorts and freighters under your command. The hull you outgrow becomes part of the fleet, which is where the "Commander" in the title comes from.

## Making a ship yours

A name, a colour scheme and an emblem from finds. Weapons and the spine item are visible on the hull. Scars from fights in which a slot was destroyed remain until you choose to repaint them. All of this belongs to that one ship and survives being wrecked and recovered.

Colours are free, with two limits: the green navigation lights always stay, so a red ship is still recognisable as yours, and violet is not on offer before the device is found.

## Discovering equipment

A found item can be installed or **dismantled**. Dismantling destroys it but teaches the blueprint, so every rare find asks whether you use it now or understand it forever.

Some items react to each other, and the game does not tell you: a mining laser aimed at an ice load makes a cloud that blocks scanners. These combinations are what players will tell each other about. Part 1 contains at least one that every player can make: the tow cable on a mine drags it into a formation.

## Size of the art

Six hulls in sixteen facings is 96 sprites. Ten visible weapons in sixteen facings add 160. That makes 256, against 640 for the module grid that was dropped, both before enemies and damage states.
