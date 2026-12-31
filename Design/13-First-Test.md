# The first test

Status: 31 December 2026. **The way of fighting is decided**, see [What is settled](#what-is-settled). The rest is proposed. What the first playable version has to contain and has to prove. It follows [08-First-Hour.md](08-First-Hour.md) and [11-Rules.md](11-Rules.md).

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

Three ways side by side became a mess, so Stefan had them made into one on 31 December 2026: **fly as in EverQuest, attack with the action bar, and the normal attack goes by itself.** The others are gone from the game. After four more repairs he played it again and settled it: *"This is fine now."*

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

**Step 4 is built: the wreck, the finds and the way home.** This is the first test of whether the game is fun beyond a fight. It is what the game starts with now. Since 31 December you carry four finds and use three ([24-Finds-and-Fitting.md](24-Finds-and-Fitting.md)).

![The wreck with six finds, two of them on board](Images/hold-test.png)

You fly to a signal between the rocks and find six things that still work. Each one that you take costs a quarter of your shield and brings a Raider: first a Lurker of your level, then a Ram two levels above you, then a Ram four levels above you. At home everything goes into storage, and in the hangar you choose one for the nose, one for the spine and one for the stern. You see them on the hull. What you own is there again the next time you start the game.

| Key | What it does |
|---|---|
| F, held | The ship brakes. The crew takes the find in reach (2.5 seconds), or takes you into the station at home (0.8 seconds, the first time 2.5 for the generator), where everything on board goes into storage. A hit makes it start over |
| H, in the station | Opens the hangar, where you choose what is on the ship. It opens by itself when you bring something home. Up, down or a click chooses a find. Enter, or another click, puts it on the ship or takes it off. Esc goes back to the station, W into the ship |
| G | Drops what was taken last, at once. It floats there until you fetch it |
| R | After losing the ship: a new Wren at home. What the old one carried or had fitted floats where it fell. After the last Raider: the next round, where the wreck has everything again that you do not own |
| F1 | Starts over |

![The way home: loaded, and in the path of a Ram](Images/salvage-ram.png)

**The rules behind it.** With one to four finds on board the Wren flies at 91, 82, 71 and 59% of its speed, so with three it is just faster than a Ram. The burst stays as strong, or no marked attack could be left. No Raider is there until you take something. Lying still at home without shooting hides you and repairs the hull and the shield.

What to look for while playing:

1. Did you ever leave a find behind on purpose, or drop one to fight?
2. Did you change what you use between two trips, and did the ship feel different?
3. Do you know which one you would never put on? That one has to change.

**What follows is from the first version,** with two finds and room for one. The automatic pilot played it 24 times with each find, once reacting after a quarter of a second and once after half a second. This was with the fight of before 31 December. It won all 96 and never lost a ship. Out took about 15 seconds, home 20 and the hunt 35 to 48. A person who reads and hesitates will need a few minutes. In the fight alone, which it also played 24 times with each fit:

| Fitted | Average length of the fight | Overheated |
|---|---|---|
| Nothing | 41 seconds | 18% of the time |
| Scanner | 33 | 27% |
| Radiator | 34 | 2% |
| Both | 30 | 0% |

So both finds are worth about the same and neither is a trap. **Two weak points.** The pilot was not hit once on the way home, so the trip may be too safe for whoever always runs. And the price of the radiator hardly shows in these numbers, because the pilot looks for the fight anyway.

**Step 5 is built: select and look closer.** This is the first step of [20-EverQuest-Interaction.md](20-EverQuest-Interaction.md).

The window tells only what your commander knows. Of a trace that is one trait, and looking closer adds up to three: heat, movement, material, rhythm. Of a Raider in sight it is whether it has seen you. The odds and the advice come after you have looked closer at its kind, seen one open after its attack, or destroyed one you had recognized.

**The odds are a rule of thumb, in five steps.** They weigh your level, your hull, your shield, what is in the hold and what is on the ship against the level, the kind and what is left of the Raider. They know nothing of your heat, of how well you fly or of other Raiders nearby. Since there are levels they rest on simulated fights.

Not in this step: Raiders that call each other, so the window cannot say who would hear it. Also no loot window, words, log or selecting friends.

## The fight

### What is settled

Decided by Stefan on 31 December 2026, after playing. **Changing one of these is his choice, and needs a new entry in the [decision log](03-Questions.md).** The numbers can be tuned.

| Settled | What it replaced, and why that went |
|---|---|
| **One way to fight**, everywhere, without a pause | Three ways side by side to compare: "a bit of a mess". The pause ended earlier, because nobody can stop a shared world |
| **A and D turn the ship.** The nose never follows the target, and there is no sliding sideways | The nose that followed the mouse, and the one that followed the target. The first was "much better" than what came before, but he wanted to fly as in EverQuest |
| **The ship stops when you let go of W** | Drift. You flew past what you wanted to attack |
| **Select, then 1 switches the automatic attack on.** Selecting alone does not attack | A cannon on a mouse button, and guns with a key each. With four guns, holding every key won more often than choosing |
| **The other abilities are pressed by hand**, one instead of another | Four crew orders, which were too much to do while flying |
| **A Raider that fights you comes to you, stays and faces you** | Lurkers that hid after two volleys, and Rams that charged far past you or circled close by. "The enemy is constantly moving away" |
| **A Raider watches first, and attacks a few seconds later** | Raiders that attacked on sight. All three came at once, and he died within 30 seconds |
| **Every hit counts in full and shows its damage** | The armor on the front of a Ram. It always faces you, so you could never get beside it, and most hits did a quarter |
| **What comes is announced**, by a mark in space or a bar that fills | A word above the Raider, which said that something came and not where |
| **A Raider below a quarter of its hull runs once**, slowly | Raiders that fought to the end |

**What these leave open.** From which side you hit a Raider no longer matters, because it always turns to you. If that has to matter again, armor alone will not do it: the Raider has to be busy with somebody else.

### How it plays

This is the only way to fight, in the game with the wreck, alone and over the network. F10 starts only the fight, by the same rules. That is a shortcut for testing, and the game does not mention it.

![The Ram marks its charge in red. The cannon keeps firing at it by itself](Images/fight-ram-test.png)

| Key | What it does |
|---|---|
| W, S | Forward, and back. Without either the ship stops within a second. S brakes first, and backwards is slower than any Raider |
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

**The Raiders come to you and stay.** A Lurker comes to 140 units and shoots from there. A Ram turns on the spot, charges just past you and comes back. The Ram marks the path of its charge in red, and whoever is outside it is safe. The volley of a Lurker follows you, so stepping aside does not help: jam it, or put a rock between you. After an attack a Raider is OPEN and every hit does 1.6 times the damage. No Raider has armor: from every side a hit counts in full, and its damage rises from it as a number. Below a quarter of its hull a Raider runs once, for six seconds, slower than you.

**A Raider watches for 4 seconds before it attacks**, or 2 when you are hot or when it already heard you. Leave its sight and it slowly forgets. A hit wakes it at once. It stays near its post, and goes back when it has not seen you for ten seconds. The first version had none of this, and your own heat drew all three together.

**Fewer asteroids.** Stefan found that there were too many. Of the 165 there are 72 left. Every rock that is big enough to hide behind stayed around the places where the Raiders keep to.

### Levels and skills

**Step 7 is built: you have a level, your crew has skills, and every Raider has a level too.** This is step 1 of [23-Levels-and-Skills.md](23-Levels-and-Skills.md). There are five levels for now.

![A Ram destroyed: experience, a better skill and a new level](Images/levels-test.png)

![K shows what the crew has learned](Images/skills-test.png)

| | |
|---|---|
| Skills | Cannon, Lance, Burner, Vent, Shields, Jam. Each point makes it 1% better. They improve by doing it, against a Raider |
| Limit | (level + 1) × 5, so 10 at level 1 and 30 at level 5 |
| Level | From Raiders you destroy. It raises the limits by 5 and the hull by 5% |
| Raiders | Each time one of your level, one two above and one four above. Which is which changes with every round. The number stands beside its hull and in its window |
| K | What the crew has learned, at any time. The fight goes on behind it. K or Esc closes it |
| R | The next round, with three new Raiders |

**It is kept** in `commander.json`, beside the log of the fight. Throw that file away to start again at level 1. How it works is in [ADR-016](ADR/ADR-016-levels-and-skills.md).

**In the game with the wreck** the Raiders have the same three levels. They come in that order, one for each find that you take: a Lurker, a Ram and another Ram.

What to look for while playing:

1. Do you want the next level, or do you forget that there is one?
2. Do you pick the hard Raider, or stay away from it?
3. Do you look at the lines about what was learned, or at the fight?
4. Is a Ram four levels above you exciting, or only longer? A Lurker four above is still easy, and that is a known weak point.

The numbers in the tables below are from before there were levels. They hold for a commander without practice against Raiders of the same level.

### Why the cannon is silent

Stefan could not attack in the first version of this fight. Three things were wrong, and all three are repaired:

- **Raiders moved out of reach.** A Lurker went behind another rock after every two volleys, and a Ram charged 360 units, far past the ship. Your own ship glided on as well, and the armor of a Ram took three quarters of most hits. A clumsy script that pressed real keys in the real game had its target in reach for 44% of the time. Repairing one of these alone changed little, so Stefan chose to repair them together (31 December 2026).
- **A second press on 1 switched the attack off again,** also while it was only waiting for its target.
- **Nothing said that there was nobody to attack.** In the game with the wreck no Raider is there until you take a find.

The same script now has its target in reach for 70% of the time, on the way from one Raider to the next included, and for 94% from the first hit on a Raider until it is gone. In 100 seconds it destroyed two of the three with nothing but the automatic attack.

The reason now stands in large letters below the ship, with what to do: *D: turn right to it*, *Too far: fly closer*, *Behind a rock: fly around it*.

**The log** has every key, what was selected, whether the attack was on, each shot and hit, and each time that the cannon fell silent, the reason. Once a second it adds where everything was, and at the end how the time was spent. It is `fight-log.txt` in the folder `OutpostCommander` of your documents, with the one of the time before beside it. It also has a line when the cannon is silent although nothing stands in its way, which would be a defect. How it works is in [ADR-015](ADR/ADR-015-fight-log.md).

### What the automatic pilots say

60 fights in each row. **The newcomer** stands for somebody who plays for the first time: sees everything 0.5 or 0.8 seconds late, holds A or D a little too long or too short, flies up to a Raider, lets go of W and never dodges. "Can fire" is counted from the first hit on a Raider until it is gone, except while it flees. The silence is the longest one of a fight, in the middle fight of the 60.

| Newcomer | Against | Won | Average length | Can fire | Silence |
|---|---|---|---|---|---|
| Only 1, 0.5 s | A Ram | 60 | 35 seconds | 99% | 0.0 s |
| Only 1, 0.8 s | A Ram | 60 | 35 | 98% | 0.2 s |
| Only 1, 0.5 s | A Lurker | 60 | 22 | 95% | 0.9 s |
| Only 1, 0.8 s | A Lurker | 60 | 23 | 93% | 1.3 s |
| Only 1, 0.5 s | All three | 26 | 85 | 97% | 1.1 s |
| Only 1, 0.8 s | All three | 36 | 89 | 95% | 1.5 s |
| With 2, 3, 4 and E, 0.5 s | A Ram | 60 | 12 | 100% | 0.0 s |
| With 2, 3, 4 and E, 0.8 s | A Ram | 60 | 18 | 100% | 0.0 s |
| With 2, 3, 4 and E, 0.5 s | A Lurker | 60 | 7 | 78% | 0.9 s |
| With 2, 3, 4 and E, 0.8 s | A Lurker | 60 | 10 | 78% | 1.3 s |
| With 2, 3, 4 and E, 0.5 s | All three | 60 | 35 | 93% | 0.9 s |
| With 2, 3, 4 and E, 0.8 s | All three | 60 | 49 | 87% | 1.4 s |

The older pilot reacts after 0.25 seconds and steps out of every red mark. Against all three:

| How it presses | Won | Average length | Times hit |
|---|---|---|---|
| Chooses | 60 | 29 seconds | 0.0 |
| A fixed order, without looking | 60 | 33 | 10.0 |
| Chooses, but never jams | 60 | 32 | 10.0 |
| Presses everything, all the time | 60 | 75 | 12.8 |
| Only 1, the automatic attack | 60 | 110 | 20.0 |

**The weak point is that it is now easy.** Attacking works, and what was given for it is danger:

- One Raider alone never wins from the automatic attack. The plan was 30 to 70% against a Ram. It has no middle: at 18 damage a charge the newcomer wins all 60 with a third of the hull left, at 20 it wins 6 to 13. One charge more or less decides, and these fights are nearly all the same.
- Whoever uses the action bar wins everything, in any order. How you press decides how long it takes and how often you are hit, not whether you win.
- The fights against all three with only the automatic attack can take 115 seconds. The plan was 90.

Stefan played it with these weak points in it and settled the way of fighting, so they are a matter of tuning. What should make it harder again is Raiders that call each other, not Raiders that hit harder or run away.

A person is not this pilot. It never forgets a key and never looks for one.

What to keep looking for while playing:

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
