# The first test

Status: proposed, 30 December 2026. What the first playable version has to contain and has to prove. It follows [08-First-Hour.md](08-First-Hour.md) and [11-Rules.md](11-Rules.md).

## What is in it

One map: the outpost, the wreck, and the edge of the Belt beside it. The Wren, the freighter, a Ram, a Lurker and one unarmed scout. Four pieces of equipment. One loss and one recovery. Nothing else.

## Order of building

Decided: **flying first.** Step 1 was only the Wren, rocks and both ways of steering, and answers question 1 below. Fighting and heat came next, without the pause ([15-Shared-World.md](15-Shared-World.md)).

**Step 1 is built and played.** Stefan's verdict on 30 December 2026: turning the ship (A and D) is the better way of steering, and the drift was fine but perhaps a little too much. The other way, flying to a side of the screen, is gone. Sideways drift now dies out a third faster.

**Step 2 is built: fighting without the pause.** A Ram and a Lurker between the rocks, and four crew orders that run while the fight goes on. It replaces the flight between beacons. Open `OutpostCommander.slnx` in Visual Studio and press F5.

| Key | What it does | What it costs |
|---|---|---|
| W, S, A, D | Fly | Thrust makes you warm |
| Tab, F | Next target; hold fire | |
| 1 Repair | 6 seconds. Brings back a slot that is off, half working. With no slot off: 20 hull | Nothing else is repaired meanwhile |
| 2 Heavy shot | 3 seconds. The next shot does more than three times the damage. It waits for a side without armor | The cannon is silent meanwhile, and the shot is hot |
| 3 Decoy | 1.5 seconds. Both Raiders go for it instead of you | You have two |
| 4 Focus | 3 seconds. Then you see through rocks for 6 seconds | You get warmer, and every Raider nearby hears it |

Pressing a key again cancels its order.

**Heat and cover work the same for both sides.** Cold, a ship is seen from 110 units, warm from 240 and hot from 420, and never through a rock. A warm Raider behind a rock leaves a trace on it. The words THEY SEE YOU and UNSEEN are always on the screen.

**Not in this step:** energy to divide, moving crew, escorts, disabling and boarding, wrecks and salvage. A lost ship means starting again.

All numbers stand at the top of `GameLogic/Battle.cpp` and `GameLogic/Raider.cpp`. They are tuned with an automatic pilot that reacts after 0.2 seconds and makes small mistakes. It won 11 of 14 fights with the scanner and repair orders, and 8 of 13 without any order. A won fight took between 13 seconds and two minutes, and one was still undecided after 150 seconds. **That says the fight can be won and that orders help. It says nothing about fun.**

What to look for while playing:

1. Is there time to give an order while you fly? If not, the pause was doing more than giving calm.
2. Do you know why they saw you?
3. Does going behind a rock to cool down feel like a choice, or like waiting?
4. Do sixteen steps of turning look smooth enough?

## The starting Wren

| Part | At the start |
|---|---|
| Built in | Engine, reactor (4 units), basic scanner, hold of 2 spaces |
| Nose | Light cannon |
| Flanks (left, right) | Empty |
| Spine | Empty |
| Belly | Small shield |
| Stern | Empty |

The two finds lead to two different ships:

| | **Seeker** | **Brawler** |
|---|---|---|
| Built with | Focused scanner on the nose, cannon moved to a flank | Cannon on the nose, radiator on the spine |
| Good at | Finding the Lurker before it attacks | Staying in the fight |
| Weak at | Attacking head-on | Being seen from further away |

Dismantling the find instead must also work: the standard Wren can finish the hour, with more trouble.

The **Lantern** follows later: nose, two spine slots, belly, stern, no flanks, a hold of 3 and twice the scanner range.

## Questions, in order of risk

1. **Is flying and turning towards a target fun?** The steering is chosen: turn the ship.
2. **Do players understand heat and cover without explanation?** Can they say why they were seen?
3. **Can you give orders while the fight goes on?** Count the orders per fight. If players stop giving them, the crew is decoration.
4. **Can everything be read at 640×360?** Direction, friend or enemy, damaged slot, running order.
5. **Does carrying something heavy home feel exciting or slow?**
6. **Does losing the ship lead to a plan or to frustration?**

## How to test

This is a hobby project, so three to five people who have not read the design are enough for each round. Watch without helping, and ask afterwards: what happened, why, and what do you want to do next? If two people get stuck in the same place, change that first.

## Walk through on paper first

These need no game, only somebody with the rules at the table:

- Every route and both answers in assignment 2, and all three solutions in assignment 4.
- Losing the ship before the generator runs, right after the jump, and a fourth time.
- A player who dismantles everything, loses every cargo and spends every crate on something else.

## What to measure for the whole game

The length of 10 to 15 hours is decided. Whether it is affordable is not yet known. Measure two things here: how many hours the Wren costs from model to finished sprite, and how long the first hour really takes to play. If six hulls or thirteen assignments turn out to be too much, shorten part 3 first and never the moment of the jump.
