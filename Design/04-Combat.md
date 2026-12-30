# Combat

Status: real time with a command pause (Q2) and heat and cover as the source of tactics are decided. The details below are proposed, 30 December 2026. The exact rules are in [11-Rules.md](11-Rules.md).

> **Changed by the first test (decided, Stefan, 30 December 2026).** You lock a target, and the keys 1 to 4 each fire a gun at it, with a time to wait before it can fire again. The guns turn by themselves. This replaces weapons that fire by themselves, and in the fighting test it also replaces the orders to six stations, which were too much to do while flying. The stations below are the older proposal, and which of them come back is open. What is built is described in [13-First-Test.md](13-First-Test.md).
>
> **The price:** the ship's direction no longer decides what you can shoot, so position counts only through armor, rocks and dodging. And the crew has nothing to do in a fight that the player sees, which weakens the feeling of being in command. A station that adds one strong ability to those four keys, instead of a menu of orders, may bring that back.

## What the player does

You steer the ship yourself in real time. At any moment you can pause, look around the grid, and give orders to crew stations and escorts. Flying is about position; the pause is about intent.

## The known weakness of this form

Games with a tactical pause often collapse into pausing every second, which removes both the pace and the tension. Limiting the number of pauses feels like punishment. The proposed solution is that **pausing is free but orders take time**:

- Each crew station holds one order at a time.
- An order takes a few seconds to carry out, and the player sees a bar filling at that station.
- Replacing an order loses the progress made.

Pausing again right away then gains nothing, because everybody is busy. The skill is in predicting where the fight will be in four seconds.

## The six stations (older proposal)

These follow the buttons in the mock-up.

| Key | Station | Typical orders | Cost |
|---|---|---|---|
| 1 | Repair | Restore a slot, seal a fire, cool a system | The equipment is off during repair |
| 2 | Weapons | Fire at a target, or at one slot of it | Heat |
| 3 | Cargo | Drop cargo as bait, cover or to become lighter; salvage; board a disabled ship | You lose what you drop, or stand still |
| 4 | Scanner | Look further, focus on a target, go silent | Energy, or your sight |
| 5 | Crew | Move a person to another station | Both stations take no orders meanwhile |
| 6 | Escorts | Hold, screen, flank, retreat | They leave their current task |

The mock-up shows a planet on button 6, which suggests the map. The map is not needed in a fight, so escorts take that place during combat.

## Three resources that pull against each other

**Energy** comes from the reactor at a steady rate, and is divided between shields, scanner and engines. More for one is less for the others. **Heat** comes from everything that works hard, gives you away on scanners, and shuts a system down if it rises too high. **Hull** protects the slots, which are lost one by one on the side that is hit.

Attacking makes you hot and therefore visible, and cooling down makes you weak for a moment. That alternation gives a fight its rhythm, and rocks decide where you can take a breath.

## Example: ambush at the asteroid

1. Your freighter approaches a large asteroid. Suri reports a trace of heat along its edge: something was hot there a moment ago.
2. You pause. The scanner focuses on that spot (four seconds), and the freighter gets the order to hold.
3. A Raider breaks cover before the scan finishes. It is armoured in front, so shooting head-on only makes heat.
4. You put the asteroid between you and it, cool down, and come out on its flank. For those seconds you cannot see it either.
5. You pause and target its engine. It survives, but it can no longer flee.
6. Choice: destroy it safely, or board it for a blueprint and its orders while a second signal approaches.

Numbers never decided this fight. Noticing the trace, taking the angle and choosing when to stop did.

## Enemies as questions

| Enemy | The question it asks | Answer to discover |
|---|---|---|
| **Lurker** waits cold behind a rock | Did you look for traces of heat? | Focused scan, or approach from the other side |
| **Ram** armoured in front | Can you get beside it? | Let it charge, then turn |
| **Magpie** takes cargo and flees | What do you value? | Drop cheap cargo as bait |
| **Moth**, an old machine, only after the jump, follows heat | Can you stay cool? | Drift cold, or lead it to another enemy |
| **Static** jams the scanner | Can you fight without seeing the others on your scanner? | Watch the hulls themselves |

The Raiders are an alien race preparing an invasion of Earth, and they are the enemy without a twist (decided, Q13 revised). Each type has a military role, so a sharp player can read what they are planning:

| Enemy | Its task | What its presence tells you |
|---|---|---|
| **Lurker** | Cuts off supply routes | A supply ship is expected |
| **Ram** | Breaks beacons and outposts | An attack is coming |
| **Magpie** | Carries off odd, seemingly worthless parts | They are looking for something |
| **Static** | Covers a larger force | Something is hiding behind it |
| **Moth** | None, it is not a Raider | An old device is nearby |

**Disabling** a ship instead of destroying it is harder and pays in information: orders, routes, the weak spot of their outpost.

**Raiders adapt.** A trick that worked twice, they expect the third time. You see the change in their ships or formation before the fight starts, they adapt to one habit at a time, and they never undo a weakness you discovered yourself. In the first version they respond to one thing only: whether you usually come in hot or cold.

## Attacking a Raider outpost

It can be attacked as soon as you find it, and a frontal attack will fail. Its weaknesses can be discovered: the supply route, the shield generator, the blind side, the hour its fighters are away. Two weaknesses used well make it hard but possible; four make it a triumph. Your own outpost has the same kinds of weak spots, and the Raiders look for them too.

A new enemy is first met alone, then combined. Lurker with Static is a very different fight from either one alone.

## Controls

Keyboard and mouse first (decided, Q11). Flying, locking and firing are decided; the rest of the layout is proposed.

| Input | Action |
|---|---|
| W / S | Thrust and brake |
| A / D | Turn the ship |
| Left mouse button | Lock the target nearest to the click |
| Tab | Lock the next target |
| 1 to 4 | Fire that gun at the locked target; hold to repeat |
| Space | Pause and resume, where a pause exists. Not in the fighting test |

You do not aim by hand (decided): the guns turn to the locked target by themselves. Rejected: aiming with the mouse, and guns that only point forward. The skill is in dodging, in finding a line without a rock in it, and in choosing the gun that fits the enemy.

Turning with A and D is decided (Stefan, after flying both). The alternative, keys that give a direction on the screen, knows only eight directions and could not aim as precisely. The known weak point remains: when the ship flies towards the bottom of the screen, left and right feel reversed to some players. All keys can be changed.

## To be tested first

See [13-First-Test.md](13-First-Test.md).
