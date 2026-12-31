# The first test

Status: proposed, 30 December 2026. What the first playable version has to contain and has to prove. It follows [08-First-Hour.md](08-First-Hour.md) and [11-Rules.md](11-Rules.md).

## What is in it

One map: the outpost, the wreck, and the edge of the Belt beside it. The Wren, the freighter, a Ram, a Lurker and one unarmed scout. Four pieces of equipment. One loss and one recovery. Nothing else.

## Order of building

Decided: **flying first.** Step 1 was only the Wren, rocks and both ways of steering, and answers question 1 below. Fighting and heat came next, without the pause ([15-Shared-World.md](15-Shared-World.md)).

**Step 1 is built and played.** Stefan's verdict on 30 December 2026: turning the ship (then with A and D) is the better way of steering, and the drift was fine but perhaps a little too much. The other way, flying to a side of the screen, is gone. Sideways drift now dies out a third faster.

**Step 2 is built, for the third time: the nose follows the mouse.** One Ram and two Lurkers between the rocks. Open `OutpostCommander.slnx` in Visual Studio and press F5.

The first version had a cannon that fired by itself and four crew orders. Stefan's verdict: too complex, and the cannon did not fire all the time. The second had a locked target and four guns on the keys 1 to 4, and was still not satisfying. [16-Fight-Controls.md](16-Fight-Controls.md) explains why, and Stefan chose the first of its three ways to steer.

![The fighting test: a Lurker marks the line of its shots, and the Wren slides out of it](Images/fighting-test.png)

| Input | What it does | Costs |
|---|---|---|
| Mouse | The nose turns towards it | |
| W, S | Fly forward, brake | |
| A, D | Slide sideways, while the nose stays on the target | |
| Space | A short burst out of the way, in the direction of the keys you hold, or backward when you hold none | 16 heat |
| Left button, held | Cannon. Most of it glances off the front of a Ram | 3.6 heat a shot |
| Right button, hold and let go | Heavy shot, stronger the longer you hold, up to 0.9 seconds. Armor does not stop it. The ship turns half as fast while it charges | 30 heat |
| E | Missile. It follows a Raider and breaks off its attack | 7 seconds |

**Stefan's verdict on 30 December 2026: much better, and the difficulty is about right.** This way of fighting stays.

**The rhythm is read, dodge, punish.** A Ram marks the path of its charge in red and a Lurker the line of its shots, 0.7 seconds before it comes, and from then on the mark does not change. Whoever is outside it is safe, and a test guards that promise. After an attack a Raider is OPEN for about two seconds: its armor does not count and every hit does 1.6 times the damage. Never more than two attack at once, and never start together.

**Heat is the one limit.** At 100 the ship overheats, and until it has cooled to 25 the cannon only stutters. It never falls silent, because a held button that does nothing feels broken. The ring around the mouse shows the heat, and the two lines below the ship show shield and hull.

**The crew talks.** Suri warns for an attack from behind and says when a Raider is open, and the engine room says when it is too hot. It patches the hull when nobody has hit you for six seconds, and the shield comes back after four.

**Heat and cover work the same for both sides.** Cold, a ship is seen from 110 units, warm from 240 and hot from 420, and never through a rock. A warm Raider shows roughly from far away, or as a trace on the rock it is behind. The words THEY SEE YOU and UNSEEN are always on the screen.

**Not in this step:** crew orders, damaged slots, energy to divide, escorts, disabling and boarding, wrecks and salvage. A lost ship means starting again.

The numbers of the ship and its guns stand at the top of `GameCommon/CombatShip.cpp`, those of the fight in `GameLogic/Battle.cpp` and those of the Raiders in `GameLogic/Raider.cpp`. An automatic pilot that reacts after a quarter of a second and makes small mistakes played 24 fights in each way:

| How it plays | Won | Average length | Times hit |
|---|---|---|---|
| Dodges, rests its guns, uses everything | 24 of 24 | 39 seconds | 0.3 |
| The same, but reacts after 0.45 seconds | 24 | 45 | 0.8 |
| The same, without the burst | 24 | 43 | 2.5 |
| Dodges, and never lets go of the cannon | 24 | 48 | 0.2 |
| Misses four in ten marks | 20 | 33 | 6.2 |
| Stands still | 9 | 23 | 8.7 |
| Does not dodge | 1 | 19 | 7.1 |

**So dodging decides the fight, and that is the point of this version.** The burst is for whoever reacts late. Two things are weaker than hoped. Holding the cannon all the time does not lose, it only takes a quarter longer. And whoever sees every mark is almost never hit, so a practiced player may find this fight too easy. Both stay as they are, because Stefan found the difficulty about right.

What to look for while playing:

1. When you were hit, did you know why, and what you should have done?
2. Does the ship point where you want it, or are you fighting the ship?
3. Did you look at the ship or at the edge of the screen?
4. Do you want to press R again?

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

The automatic pilot played 12 fights at each delay and won them all, also with 5 to 10 of every 100 messages lost:

| Added delay, there and back | Time until the server answers |
|---|---|
| 0 ms | 25 ms |
| 50 | 79 |
| 100 | 129 |
| 200 | 237 |
| 300 | 345 |

At 200 ms it was hit 0.3 times per fight with prediction and 1.8 times without. **Two things to know.** Two commanders win in about 25 seconds and four in 17, so the fight does not grow with the number of players yet. And after a hit by a Ram at 200 ms the ship can jump visibly once, because the client cannot know about the hit.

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
| F4 | Only the fight, as it was before |

![The way home: loaded, and in the path of a Ram](Images/salvage-ram.png)

**The rules behind it.** Loaded, the Wren flies at 70% of its speed and gets there half as fast, which leaves it just faster than a Ram. The burst stays as strong, or no marked attack could be left. No Raider is there until you take something. Lying still at home without shooting hides you and repairs the hull. The finds go in different places, so with a second trip you can have both.

The automatic pilot played it 24 times with each find, once reacting after a quarter of a second and once after half a second. It won all 96 and never lost a ship. Out took about 15 seconds, home 20 and the hunt 35 to 48. A person who reads and hesitates will need a few minutes. In the fight alone, which it also played 24 times with each fit:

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

**Step 5 is built: select, look closer, and guns safe or live.** This is the first step of [20-EverQuest-Interaction.md](20-EverQuest-Interaction.md). Stefan played its first version, liked the interaction, and died within 30 seconds. What changed after that is step 6, below.

![A Raider that watches you. The yellow bar fills, and when it is full it attacks](Images/select-test.png)

The keyboard flies and the mouse selects, as in EverQuest. That is Stefan's choice of 31 December. In the fight with the mouse, F4, that is only so with **safe** guns, and with **live** ones it is the fight as it was.

| Key | What it does |
|---|---|
| W, S | Forward, and back. S brakes first, and backwards is slower than any Raider |
| A, D | Turn the ship. It keeps its course when you let go. There is no sliding, for now |
| Space | Bursts out of the way, with A or D to that side |
| Q | Guns safe or live. With nothing selected, live also selects the nearest Raider |
| Left button | Selects a Raider, a find, the wreck or home, also by the arrow at the edge |
| Tab | Selects the next Raider |
| Right button held | The nose follows the mouse |
| C | Looks closer at the selected Raider, 4 seconds for each thing learned |
| Esc | Lets go of the selection. Twice with nothing selected leaves the game |
| 1 | Charges the heavy shot. It goes off when the target is in front of the guns, and a hit makes it start over |
| E | Missile at the selected Raider |
| G | Drops the load. That was Q |

The window tells only what your commander knows. Of a trace that is one trait, and looking closer adds up to three: heat, movement, material, rhythm. Of a Raider in sight it is whether it has seen you. The odds and the advice come after you have looked closer at its kind, seen one open after its attack, or destroyed one you had recognized.

**The odds are a rule of thumb, in five steps.** They weigh your hull, your shield, what you fitted and whether you carry a load against what is left of the Raider. They know nothing of your heat, of how well you fly or of other Raiders nearby, and nobody has compared them with fights that were really won or lost.

Not in this step: Raiders that call each other, so the window cannot say who would hear it. Also no loot window, words, log or selecting friends.

What to look for while playing:

1. Do you still read the window after ten minutes?
2. Did you look closer because you wanted to know something, or because the key was there?
3. Does the ship feel right when it keeps its course by itself?

**Step 6 is built: guns that fire by themselves, and Raiders that watch first.** It is how the game with the wreck plays now, and F10 starts only the fight. F4 is still the fight with the mouse, to compare.

![The guns fire at the selected Ram by themselves, between the dotted lines](Images/hunt-test.png)

**Why everybody came at once.** In the first version the Raiders did not call each other, but your heat did it for them. A warm ship is seen from 240 units and a hot one from 420, and a few seconds of the cannon make you hot. In 180 fights played by the automatic pilot, a second Raider joined 833 times, and only twice was the ship cold. They also wandered over the whole map. A pilot that did not dodge played for 33 seconds on average before the fight was over.

**What changed:**

- **The guns fire by themselves** at the selected Raider, when it is within 270 units and within 40 degrees of the nose. You fly, choose, and decide when to use the heavy shot. The window says why the guns are silent.
- **Firing hardly heats the ship.** Heavy shots and bursts do, so being loud is a choice.
- **A Raider watches for 4 seconds before it attacks**, or 2 when you are hot or when it already heard you. Leave its sight and it slowly forgets. A hit wakes it at once.
- **Raiders stay near their post.** One that has not seen you for ten seconds goes back to it.

The automatic pilot fought 40 times in each way:

| The pilot | Won | Average time to win | Two attackers at once |
|---|---|---|---|
| Careful, answers every mark | 40 | 50 seconds | In 1 fight |
| Careful, answers half of them | 37 | 42 | Never |
| Careful, never dodges | 36 | 42 | Never |
| Careless, answers every mark | 40 | 37 | In 2 fights |
| Careless, never dodges | 38 | 35 | Never |

That was with the mouse to turn. **Flying with only the keyboard** is as good for whoever dodges: 40 of 40 won in 50 seconds, looking seven times a second. Half the dodges gives 35, and none at all 19. A turn with the keys is half as fast as with the mouse.

**Fewer asteroids.** Stefan found that there were too many. Of the 165 there are 72 left, in every way to play. Every rock that is big enough to hide behind stayed around the places where the Raiders keep to. The numbers under steps 2 to 5 are from before this.

**Two weak points.** It may now be too easy: careless wins as often as careful, and faster. So being careful is not rewarded yet, and that is what Raiders that call each other have to bring. And the guns do the work, so if flying is not interesting enough by itself, this gets dull after a few fights.

What to look for while playing:

1. Did you ever feel that you chose which Raider to fight?
2. Did you once back off while one was watching, and did that work?
3. What did your hands do during a fight, and was it enough? Do A and D turn too fast, too slow or right?
4. After F10, play F4. Which one makes you press R again?

**Beside it: another way to fight.** F9 starts the same fight with a locked target and an action bar. See [19-Locked-Fight.md](19-Locked-Fight.md).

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

1. **Is flying and turning towards a target fun?** In a fight the nose follows the mouse.
2. **Do players understand heat and cover without explanation?** Can they say why they were seen?
3. **Can you fly, watch and shoot at the same time?** Crew orders were too much, and so were four guns. The crew talks, and the officer on duty decides what E does (decided, not built).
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
