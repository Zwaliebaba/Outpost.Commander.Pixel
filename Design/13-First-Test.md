# The first test

Status: proposed, 30 December 2026. What the first playable version has to contain and has to prove. It follows [08-First-Hour.md](08-First-Hour.md) and [11-Rules.md](11-Rules.md).

## What is in it

One map: the outpost, the wreck, and the edge of the Belt beside it. The Wren, the freighter, a Ram, a Lurker and one unarmed scout. Four pieces of equipment. One loss and one recovery. Nothing else.

## Order of building

Decided: **flying first.** Step 1 was only the Wren, rocks and both ways of steering, and answers question 1 below. Fighting and heat came next, without the pause ([15-Shared-World.md](15-Shared-World.md)).

**Step 1 is built and played.** Stefan's verdict on 30 December 2026: turning the ship (then with A and D) is the better way of steering, and the drift was fine but perhaps a little too much. The other way, flying to a side of the screen, is gone. Sideways drift now dies out a third faster.

**Step 2 is built, and has been replaced four times.** Fighting one Ram and two Lurkers between the rocks. How it plays now is under [The fight](#the-fight).

| Version | What came of it |
|---|---|
| A cannon that fired by itself and four crew orders | Too complex, and the cannon did not fire all the time |
| A locked target and four guns on 1 to 4 | Still not satisfying. [16-Fight-Controls.md](16-Fight-Controls.md) explains why |
| The nose follows the mouse, dodge by hand | "Much better", difficulty about right |
| A second one beside it, with a locked target and an action bar | Kept for its attack. [19-Locked-Fight.md](19-Locked-Fight.md) |
| A third one, with EverQuest's flying and guns that fire by themselves | Kept for its flying |

Three ways side by side became a mess, so Stefan had them made into one on 31 December 2026: **fly as in EverQuest, attack with the action bar, and the normal attack goes by itself.** The others are gone from the game.

**Heat and cover work the same for both sides.** Cold, a ship is seen from 110 units, warm from 240 and hot from 420, and never through a rock. A warm Raider shows roughly from far away, or as a trace on the rock it is behind. Whether you are seen is always on the screen.

**Not in this step:** crew orders, damaged slots, energy to divide, escorts, disabling and boarding.

**Step 3 is built: two ships over a network.** Up to four copies of the game fly around the same rocks and fight the same Raiders. How it works is in [ADR-007](ADR/ADR-007-two-ships-over-a-network.md).

![Two ships in one fight: the other commander is blue](Images/network-test.png)

| Key | What it does |
|---|---|
| F1 | Play alone |
| F2 | Be the server. You also play yourself |
| F3 | Join a server: type its address and press Enter. 127.0.0.1 is this computer |
| F5, F6 | 50 ms less or more delay, up to 500. Also works alone |
| F7 | Lose 0, 5 or 10 of every 100 messages |
| F8 | Prediction off and on, to feel what it does |

The upper right corner shows how long an answer takes. Shots pass through friends. Whoever loses their ship gets a new one with R while the others fight on.

The automatic pilot played 12 fights at each delay, with the fight of that day, and won them all, also with 5 to 10 of every 100 messages lost:

| Added delay, there and back | Time until the server answers |
|---|---|
| 0 ms | 25 ms |
| 50 | 79 |
| 100 | 129 |
| 200 | 237 |
| 300 | 345 |

At 200 ms it was hit 0.3 times per fight with prediction and 1.8 times without. **Two things to know.** Two commanders win in about 25 seconds and four in 17, so the fight does not grow with the number of players yet. And after a hit by a Ram at 200 ms the ship can jump visibly once, because the client cannot know about the hit. The locked target held up to 300 ms as well ([19-Locked-Fight.md](19-Locked-Fight.md)). The one fight of now was not measured with delay.

What to look for while playing:

1. At which delay does it stop feeling good, and what goes wrong first: steering, dodging or aiming?
2. Does the other ship move smoothly?
3. Is fighting side by side more fun than alone, or only busier?

**Step 4 is built: the wreck, the two finds and the way home.** This is the first test of whether the game is fun beyond a fight. It is what the game starts with now.

![The wreck with the two finds. The Wren has room for one](Images/salvage-test.png)

You fly to a signal between the rocks, take one of two finds, carry it home while a Ram comes to look, and Ines fits it. You see it on the hull. Then two Lurkers arrive as well, and you hunt all three. What the finds do is in [08-First-Hour.md](08-First-Hour.md).

| Key | What it does |
|---|---|
| F, held | The ship brakes. The crew takes the find in reach (2.5 seconds), or fits it at home (2 seconds). A hit makes it start over |
| G | Drops what is on board, at once. It floats there until somebody fetches it |
| R | After losing the ship: a new Wren at home. What the old one carried or had fitted floats where it fell |
| F1 | Starts over |

![The way home: loaded, and in the path of a Ram](Images/salvage-ram.png)

**The rules behind it.** Loaded, the Wren flies at 70% of its speed and gets there half as fast, which leaves it just faster than a Ram. The burst stays as strong, or no marked attack could be left. No Raider is there until you take something. Lying still at home without shooting hides you and repairs the hull. The finds go in different places, so with a second trip you can have both.

The automatic pilot played it 24 times with each find, once reacting after a quarter of a second and once after half a second. This was with the fight of before 31 December. It won all 96 and never lost a ship. Out took about 15 seconds, home 20 and the hunt 35 to 48. A person who reads and hesitates will need a few minutes. In the fight alone, which it also played 24 times with each fit:

| Fitted | Average length of the fight | Overheated |
|---|---|---|
| Nothing | 41 seconds | 18% of the time |
| Scanner | 33 | 27% |
| Radiator | 34 | 2% |
| Both | 30 | 0% |

So both finds are worth about the same and neither is a trap. **Two weak points.** The pilot was not hit once on the way home, so the trip may be too safe for whoever always runs. And the price of the radiator hardly shows in these numbers, because the pilot looks for the fight anyway.

What to look for while playing:

1. Did you doubt which one to take, and do you know why you chose?
2. Was the way home exciting, or only slow?
3. Did the ship feel different after fitting, before you read what had changed?
4. Did you go back for the other one?

**Step 5 is built: select and look closer.** This is the first step of [20-EverQuest-Interaction.md](20-EverQuest-Interaction.md).

The window tells only what your commander knows. Of a trace that is one trait, and looking closer adds up to three: heat, movement, material, rhythm. Of a Raider in sight it is whether it has seen you. The odds and the advice come after you have looked closer at its kind, seen one open after its attack, or destroyed one you had recognized.

**The odds are a rule of thumb, in five steps.** They weigh your hull, your shield, what you fitted and whether you carry a load against what is left of the Raider. They know nothing of your heat, of how well you fly or of other Raiders nearby, and nobody has compared them with fights that were really won or lost.

Not in this step: Raiders that call each other, so the window cannot say who would hear it. Also no loot window, words, log or selecting friends.

## The fight

This is the only way to fight, in the game with the wreck, alone and over the network. F10 starts only the fight, by the same rules. That is a shortcut for testing, and the game does not mention it.

![The Ram marks its charge in red. The cannon keeps firing at it by itself](Images/fight-ram-test.png)

| Key | What it does |
|---|---|
| W, S | Forward, and back. S brakes first, and backwards is slower than any Raider |
| A, D | Turn the ship. It keeps its course when you let go, and it never turns to the target by itself |
| Right button, held | The nose follows the mouse |
| Space | Bursts out of the way, with A or D to that side |
| Click, or Tab for the next Raider | Selects, also by the arrow at the edge |
| C | Looks closer at the selected Raider, 4 seconds for each thing learned |
| Esc | Lets go of the selection. Twice with nothing selected leaves the game |
| F9 | Opens the folder with the log of the fight |
| **1 Attack** | **On or off.** The cannon fires by itself every second at the selected Raider, within 250 units and 50 degrees of the nose. 12 damage, 9 heat, and one aim point, up to three. It goes off when the Raider is destroyed, or when you let go of it. Pressing 1 while the cannon cannot reach its target never switches it off |
| 2 Lance | Uses all aim points: 6, 18, 46 or 92 damage. 24 heat |
| 3 Burner | Burns 8 seconds for 48 damage. A second one starts over and adds nothing. 14 heat |
| 4 Vent | All heat becomes shield, 4 for every 10. Every 9 seconds |
| E Jam | Stops an attack that fills an orange bar, opens the Raider for 3 seconds and gives all three aim points. Works in every direction. Every 10 seconds, also when there was nothing to stop. 15 heat |

1, 2, 3 and E take the nearest Raider when nothing is selected, and 2 and 3 also start the attack. After 2, 3 or 4 the others wait a second, **and so does the cannon**, so each press is instead of a shot. Holding a key does nothing more than pressing it.

![A Lurker prepares a volley, which follows the ship. E stops it](Images/fight-lurker-test.png)

**The Raiders.** The Ram marks the path of its charge in red, and whoever is outside it is safe. The volley of a Lurker follows you, so stepping aside does not help: jam it, or put a rock between you. After an attack a Raider is OPEN, its armor does not count and every hit does 1.6 times the damage.

**A Raider watches for 4 seconds before it attacks**, or 2 when you are hot or when it already heard you. Leave its sight and it slowly forgets. A hit wakes it at once. It stays near its post, and goes back when it has not seen you for ten seconds. The first version had none of this, and your own heat drew all three together.

**Fewer asteroids.** Stefan found that there were too many. Of the 165 there are 72 left. Every rock that is big enough to hide behind stayed around the places where the Raiders keep to.

### Why the cannon is silent

Stefan could not attack in the first version of this fight. Three things were wrong:

- **Raiders move out of reach.** A Lurker goes behind another rock after every two volleys, and a Ram charges 360 units, far past the ship. An automatic pilot that needs 0.6 seconds to react could fire during 59% of a fight, against 81% for one that needs 0.25. A clumsy one that pressed real keys in the real game got to 44%, with the target behind a rock for 31% of the time. A ship that lies still and turns after half a second could fire at a lone Ram 24% of the time. **This is not repaired yet**, because what is missing from EverQuest is being looked at as a whole first.
- **A second press on 1 switched the attack off again,** also while it was only waiting for its target. Repaired.
- **Nothing said that there was nobody to attack.** In the game with the wreck no Raider is there until you take a find. Repaired.

The reason now stands in large letters below the ship, with what to do: *D: turn right to it*, *Too far: fly closer*, *Behind a rock: fly around it*.

**The log** has every key, what was selected, whether the attack was on, each shot and hit, and each time that the cannon fell silent, the reason. Once a second it adds where everything was, and at the end how the time was spent. It is `fight-log.txt` in the folder `OutpostCommander` of your documents, with the one of the time before beside it. It also has a line when the cannon is silent although nothing stands in its way, which would be a defect. How it works is in [ADR-015](ADR/ADR-015-fight-log.md).

### What the automatic pilot says

80 fights for each way of pressing keys, flying with the keyboard and reacting after 0.2 to 0.33 seconds. The flying is the same in all of them.

| How it presses | Won | Average length | Times hit |
|---|---|---|---|
| Chooses | 80 | 39 seconds | 0.0 |
| A fixed order, without looking | 80 | 40 | 3.6 |
| Chooses, but never jams | 80 | 43 | 10.0 |
| Presses everything, all the time | 76 | 68 | 16.7 |
| Only 1, the automatic attack | 24 | 65 | 19.1 |

When it chooses and reacts after 0.35 to 0.48 seconds it still wins 80, and 75 when it does not see the red marks at all.

**The automatic attack does not win the fight for you**, and that was the danger of it. A test guards it.

**The weak point is the second row.** Choosing costs fewer hits, but no longer wins more fights than a learned order. In F9 that was 381 against 354 of 400. The Raiders come one at a time now, so there is time to do it wrong. Making them hit harder does not repair that: it makes the automatic attack hopeless before it troubles the learned order. What should repair it is Raiders that call each other, because then two ask for the Jam at once.

A person is not this pilot. It never forgets a key and never looks for one.

What to look for while playing:

1. Did you look at the Raider or at the action bar?
2. Did you ever press a key because of what a Raider did, or only because it was ready?
3. Is it too easy? Did you once back off while one was watching?
4. Do A and D turn too fast, too slow or right, while your fingers also have to reach 1 to 4?
5. Are 72 asteroids right?

The numbers stand in `GameCommon/Abilities.h` and `Abilities.cpp`, those of the Raiders in `GameLogic/Raider.cpp`.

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

Later, dismantling the find instead must also work: the standard Wren can finish the hour, with more trouble.

The **Lantern** follows later: nose, two spine slots, belly, stern, no flanks, a hold of 3 and twice the scanner range.

## Questions, in order of risk

1. **Is flying and turning towards a target fun?** A and D turn the ship, and the cannon only fires at what is in front.
2. **Do players understand heat and cover without explanation?** Can they say why they were seen?
3. **Can you fly, watch and shoot at the same time?** Crew orders were too much, and so were four guns. Now the cannon fires by itself and four keys are left. The crew talks, and the officer on duty decides what E does (decided, not built).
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
