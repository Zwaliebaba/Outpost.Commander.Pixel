# The first test

Status: proposed, 30 December 2026. What the first playable version has to contain and has to prove. It follows [08-First-Hour.md](08-First-Hour.md) and [11-Rules.md](11-Rules.md).

## What is in it

One map: the outpost, the wreck, and the edge of the Belt beside it. The Wren, the freighter, a Ram, a Lurker and one unarmed scout. Four pieces of equipment. One loss and one recovery. Nothing else.

## Order of building

Decided: **flying first.** Step 1 is only the Wren, rocks and both ways of steering, and answers question 1 below. Fighting, heat and the pause follow if flying is fun.

**Step 1 is built.** Open `OutpostCommander.slnx` in Visual Studio and press F5. You fly past eight beacons between the rocks, and keep the nose on each one for a second to scan it. Four of them move. Tab switches the way of steering and starts again, and the game remembers the best time for each.

| | Steering 1: turn the ship | Steering 2: fly to a side of the screen |
|---|---|---|
| W, S | Thrust, brake | Up, down |
| A, D | Turn left, turn right | Left, right |
| Shift | | Turn without thrust |

Look for these things while playing:

- Does steering 1 feel reversed when you fly towards the bottom of the screen?
- Can you aim well enough with steering 2? It knows only eight directions, and in this view they lie up to 63 degrees apart. The scanning arc is 32 degrees to either side because of that, and a narrower weapon would not work with it.
- Does the ship drift too much, or too little? All numbers for this are together in `Game/FlightModel.h`.
- Does turning in sixteen steps look smooth enough?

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

1. **Is flying and turning towards a target fun?** Try both steering methods with the same task.
2. **Do players understand heat and cover without explanation?** Can they say why they were seen?
3. **Do timed orders make the pause interesting?** Count pauses, but only to understand them. Somebody who likes to pause often is not playing it wrong.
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
