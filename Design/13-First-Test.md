# The first test

Status: proposed, 30 December 2026. What the first playable version has to contain and has to prove. It follows [08-First-Hour.md](08-First-Hour.md) and [11-Rules.md](11-Rules.md).

## What is in it

One map: the outpost, the wreck, and the edge of the Belt beside it. The Wren, the freighter, a Ram, a Lurker and one unarmed scout. Four pieces of equipment. One loss and one recovery. Nothing else.

## Order of building

Decided: **flying first.** Step 1 was only the Wren, rocks and both ways of steering, and answers question 1 below. Fighting and heat came next, without the pause ([15-Shared-World.md](15-Shared-World.md)).

**Step 1 is built and played.** Stefan's verdict on 30 December 2026: turning the ship (A and D) is the better way of steering, and the drift was fine but perhaps a little too much. The other way, flying to a side of the screen, is gone. Sideways drift now dies out a third faster.

**Step 2 is built, for the second time: lock a target and fire at it.** One Ram and two Lurkers between the rocks. Open `OutpostCommander.slnx` in Visual Studio and press F5.

The first version had a cannon that fired by itself and four crew orders on the keys 1 to 4. Stefan's verdict: too complex, and the cannon did not fire all the time. That was true. It stayed silent when the nose pointed elsewhere, when a rock was in between and when the weapon was too hot, and it never said why.

![The fighting test: a Lurker is locked, the ship flies another way](Images/fighting-test.png)

| Key | What it does | Again after |
|---|---|---|
| W, S, A, D | Fly | |
| Tab, or a mouse click | Lock a Raider that is in sight | |
| 1 Cannon | Light damage. Most of it glances off the front of a Ram | 0.35 seconds |
| 2 Lance | Heavy damage, and armor does not stop it | 3 seconds |
| 3 Missile | Flies around rocks, and breaks off the charge of a Ram | 6 seconds |
| 4 Mine | Stays behind for whoever is chasing you. Needs no target | 8 seconds |

A key that is held fires again as soon as its gun is ready. The guns turn by themselves, so you can fly one way and shoot another.

**One rule stands above the others: a gun that is ready and has a Raider in sight always fires.** With nothing locked, or with the locked one out of sight, it takes the nearest Raider it can see. A gun is yellow when its key will do something now. When a rock is in between, the picture says so. A test guards this rule.

**The crew works by itself.** It patches the hull when nobody has hit you for six seconds, and the shield comes back after four.

**Heat and cover work the same for both sides.** Cold, a ship is seen from 110 units, warm from 240 and hot from 420, and never through a rock. A warm Raider shows roughly from far away, or as a trace on the rock it is behind. The words THEY SEE YOU and UNSEEN are always on the screen.

**Not in this step:** crew orders, damaged slots, energy to divide, escorts, disabling and boarding, wrecks and salvage. A lost ship means starting again.

All numbers stand at the top of `GameLogic/Battle.cpp` and `GameLogic/Raider.cpp`. An automatic pilot that reacts after a quarter of a second and makes small mistakes played 14 fights in each way:

| How it plays | Won |
|---|---|
| Dodges, and uses all four guns | 13 of 14, in 19 to 30 seconds |
| Dodges, with only the cannon | 10 |
| Does not dodge | 10 |
| Dodges, with only the lance | 6 |
| Stands still and holds all four keys | 3 |

**So flying matters. Choosing guns does not:** dodging while holding all four keys was measured later, and it wins as often as choosing. See [16-Fight-Controls.md](16-Fight-Controls.md). It says nothing about fun either, and a person will need more time than this pilot.

What to look for while playing:

1. Does every key do what you expect, every time?
2. Do you choose between the guns, or do you just press whatever is ready? The second would mean that the guns are too alike.
3. Is there enough to do while flying, now that the guns aim by themselves?
4. Do you know why they saw you?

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
3. **Can you fly, watch and choose a gun at the same time?** Crew orders on top of that were too much. What the crew still does for you in a fight is open.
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
