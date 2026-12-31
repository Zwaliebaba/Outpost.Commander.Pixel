# What is missing from EverQuest

Status: 31 December 2026. **Step 1 is built, played and settled:** *"This is fine now."* What holds from now on is in [13-First-Test.md](13-First-Test.md#what-is-settled). Everything below was written before that, so *today* is the fight as it was then. **Steps 2 and 3 are proposals.** Stefan could not attack in the one fight, saw the enemy *constantly moving away*, and asked for an analysis before more trial and error. This compares the game as it is coded on `main` (pull request 23) with EverQuest, follows one fight from start to end, and closes with one target and a build order. The rules of the fight are in [13-First-Test.md](13-First-Test.md), the plan for selecting, pulling and talking in [20-EverQuest-Interaction.md](20-EverQuest-Interaction.md).

## The short answer

**Most of EverQuest's controls are there. What is missing is an enemy that stands and fights.** In EverQuest an enemy that hates you walks up to you, turns its face to you and stays there until one of you is nearly dead. That is why an automatic attack works at all: the enemy keeps itself in reach and in front of you. We took over the automatic attack and the turning with A and D, but kept Raiders that were made for the fight with the mouse, where chasing a moving target *was* the game.

Four things break the fight today, and they hold each other up:

1. **Close by, a Ram circles you instead of facing you.** It cannot attack, and you cannot keep it in front of you.
2. **When the cannon does hit a Ram, you do not see it.** Its armor is in front, it always turns its front to you, and such a hit takes less than one pixel off its bar.
3. **Letting go of W does not stop the ship.** You fly past what you wanted to attack.
4. **Raiders hit too hard for a fight that runs by itself.** Today problem 1 hides this. Repair 1 alone and you lose every fight in 20 seconds.

So they have to be repaired **together, in one step, before you play again**. Everything else on the list, such as pulling, loot and words, is absent but breaks nothing.

## Today against EverQuest, along one fight

*Breaks* means the fight does not work because of it. *Absent* means that something is missing and the rest works without it. The sources, and how far to trust them, are at the end.

| Moment | EverQuest | Our game today | |
|---|---|---|---|
| **Moving** | The arrow keys walk and turn. Sliding sideways has no key by default. You stand still when you let go | W, S, A and D do the same, without sliding. Letting go of W leaves the ship coasting: from full speed it crosses its whole gun reach in 1.8 seconds | **Breaks** |
| **View** | Behind or through the eyes of your character, so what is in front of you is in the middle of the screen | A fixed view from above. You read your direction from a small ship | Harder, see below |
| **Finding** | You see it standing there from far away | It hides cold behind a rock and shows as *Heat* or *?*. With the wreck there is no Raider at all until you take a find | Our own idea, keep it |
| **Targeting** | A click, or a key for the nearest | A click, or Tab | The same |
| **Judging** | A color for its level, and a sentence about its mood | Odds in five steps, whether it has seen you, and its weak side | There, in another form |
| **Pulling** | You draw one away. Friends of the same faction that are close and can see it come along | It watches for 4 seconds, then attacks. Raiders never help each other | Absent |
| **Approach** | It runs to you, and you cannot outrun it without a spell | You go to it. Every Raider is slower than you | **Breaks**, partly |
| **Staying in reach** | It stops in front of you and keeps facing you | The Ram charges 363 units, past you and off the screen, or circles you. The Lurker leaves for another rock after two volleys | **Breaks** |
| **Automatic attack** | On or off. It hits when you are in reach and face the target, about 56 degrees to either side | On or off, within 250 units and 52 degrees to either side | The same |
| **What a hit does** | Every normal hit counts, also from the front. Some classes do *more* from behind | On the front of a Ram a quarter: 3 of 480 | **Breaks** |
| **Abilities** | A few keys with long timers, beside the automatic attack | Four keys with a shared second, and the cannon waits for them | Busier, but it works |
| **How hard it hits** | A fair opponent takes a while to kill you, so there is time to decide | Four hits of a Ram, or three volleys of a Lurker, from full shield and hull | **Breaks** as soon as they stay |
| **Fleeing** | Below about a fifth of its health most enemies run, and get slower and slower. Not while friends are near | Never. It moves away all the time, so running away says nothing | Absent |
| **Feedback** | A line for every hit and miss, and a message when you are too far away or cannot see it | Sparks and a bar. The reason for silence stood in small letters in a corner. Pull request 24 puts it under the ship and adds a log | **Breaks**, half repaired |
| **The end** | A body with loot, and experience | An explosion, and nothing | Absent |
| **Recovering** | Sit down for minutes. At level 1 health comes back at about 1 point per 6 seconds, or 2 when you sit | Shield after 4 seconds, hull after 6. From 40 to 100 takes about 30 seconds | Shorter, and that is good |

**To your question whether the enemy also moves away all the time in EverQuest: no.** It comes to you, stays, and runs once, at the end. That is exactly what makes the running exciting.

## The four that break the fight

### 1. The Ram circles you

A Ram only stops to aim when you are within 17 degrees of its nose. Otherwise it flies on at full speed while it turns. At that speed its smallest circle has a radius of 66 units. If you are closer than that, it can never point at you, so it flies around you without end.

Tested with only the Ram's own rules: no rocks, no player, a target that lies still, and a Ram at full speed in 36 directions.

| Distance to you | Directions from which it circles, and does not attack within 20 seconds |
|---|---|
| 30 to 60 units | 50% |
| 80 | 38% |
| 100 | 33% |
| 130 | 16% |
| 160 and more | 0% |

**So whoever fights as in EverQuest, by flying up to the enemy and stopping there, walks into this. Whoever keeps their distance never sees it.** It is a defect left from the fight with the mouse, not a matter of balance. The draft that lets Raiders stay (`raiders-stay.patch`) does not repair it.

### 2. Hits that you cannot see

In the test below, 82% of the cannon hits on a Ram struck its armor. Such a hit does 3 damage of 480, and the bar above it is 49 pixels wide, so it shrinks by a third of a pixel. A full hit is 1.2 pixels. The cannon fires, there are sparks, and nothing seems to happen. That looks the same as *I cannot attack*.

The armor also asks for something you can no longer do. *Get beside it* was good advice when you could slide around it. Now you only turn, and it turns with you.

### 3. The ship does not stop

After full speed the ship drifts on for hundreds of units when you let go of W. The first log, made by a script with real keys for [pull request 24](https://github.com/Zwaliebaba/Outpost.Commander.Pixel/pull/24), shows it: the Lurker is 104 units ahead, then 49, then 30, then behind the ship, and the cannon is silent.

You said on 30 December that the drift was fine, perhaps a little too much. That was for flying alone. A fight where the ship has to keep facing something asks for a ship that stands still when you do nothing.

### 4. Too much damage for a fight that runs by itself

Your ship has 140 points of shield and hull together. A Ram that stays with you hits for 45, about every four seconds. The cannon needs 40 seconds for its hull, without armor. As long as Raiders kept leaving, nobody noticed.

## Measured: why it must be one step

Only a Ram, 60 fights per row, with the real rules of `main`. The player is simulated: they react after half a second, press A or D for about as long as needed, let go of W when they are close, and never dodge. *Slow* reacts after 0.8 seconds. Fights end after 4 minutes.

| Only the automatic attack | Cannon could fire | Won | Lost | No end | Length |
|---|---|---|---|---|---|
| Today | 32% | 2 | 45 | 13 | 94 s |
| Today, slow | **4%** | 0 | 12 | 48 | 220 s |
| Only the draft that lets Raiders stay | 33% | 7 | 41 | 12 | 94 s |
| Only a ship that stops | 23% | 0 | 0 | 60 | 240 s |
| Only a Ram that faces you | 79% | 0 | **60** | 0 | 20 s |
| Only no armor against the cannon | 42% | 27 | 33 | 0 | 47 s |
| Only less damage | 36% | 16 | 31 | 13 | 113 s |
| **All together** | **97%** | 20 | 40 | 0 | 29 s |
| **All together, slow** | **94%** | 26 | 34 | 0 | 31 s |

| With the abilities as well | Cannon could fire | Won | Lost | No end | Length |
|---|---|---|---|---|---|
| Today | 83% | 59 | 1 | 0 | 16 s |
| Today, slow | 23% | 31 | 29 | 0 | 60 s |
| **All together** | 95% | 60 | 0 | 0 | 14 s |
| **All together, slow** | 91% | 60 | 0 | 0 | 20 s |

Read three things from this. **No single repair works**, which is why trying one after the other felt like going in circles. **Today a small difference in reaction decides everything**, from 32% to 4%, and all together that difference is gone. And the abilities still matter, because the automatic attack alone wins 20 to 26 of 60 against one Ram.

**What this cannot tell:** the player is a model, and its half second is a guess. It proves that the fight can work, not that it is fun. The build task made its own measurements, with other players and all three Raiders. A script that pressed real keys could fire 44% of the time, with a rock in between as the largest reason.

## Why the pilot said that all was well

It won 80 of 80 fights that you could not play. Five reasons:

1. **It fights in a way nobody else does.** It keeps 130 to 180 units away and backs off when a Ram comes near. It is closer than 60 units only 8% of the time, against 89% for the simulated player. So it never met the circling Ram.
2. **It was asked whether it won**, and never how long the cannon was silent, or whether anything visible happened.
3. **It cannot get lost.** It knows the exact place of every Raider, also outside the screen, and flies around rocks by the same rules as they do.
4. **It never forgets.** The attack is always on, the target always selected. It does not press 1 twice.
5. **It was made together with the fight.** It learned to live with the Raiders, so what was wrong with them looked normal.

**So a pilot that wins is no proof.** From now on a fight has to pass with clumsy players as well: one that closes in, one that stops, one that is slow, one that uses only the automatic attack. And it has to pass on what a person notices.

## The target: one fight from start to end

> You see a Raider and select it. The window says that it is an even fight, and that a second one can hear it. You wait until it is alone, press 1 and hit it. **It turns and comes to you.** You let go of W, and you both lie still, nose to nose. Your cannon fires every second and each hit takes a visible piece. It prepares an attack, and you decide: jam it, take it, or burst away. Below a quarter of its hull it turns and limps off towards its friend. You get it just in time, or you do not. Then its wreck floats there, with something in it.

| Part | The rule | Today |
|---|---|---|
| Your ship | Stops within a second when you let go of W. A and D turn, as now | Drifts on |
| A Raider in a fight | Comes to you, stops, and keeps its nose on you | Circles, charges past, or hides |
| The Ram | Charges, ends beside you, and turns back to you | Ends 363 units further |
| The Lurker | Comes out from behind its rock to 140 units, and holds its place there | Leaves after two volleys |
| Cannon | Full damage from every side. **From behind it does more**, which pays for friends and for good flying | A quarter on the front |
| Damage | A Ram hits for 18, a bolt for 6. Starting values from the test above | 45 and 10 |
| Automatic attack alone | About even against one Ram, usually lost against three | Lost |
| Fleeing | Once, below a quarter of its hull, slowly enough to catch | Never |
| Feedback | A number at each hit, and the reason for silence under your ship | Sparks |

**Selecting should not start the attack.** In EverQuest these are two separate things, and your own description calls that *the important design principle*: you select to look first. If a click also attacked, judging and pulling would be impossible. When you wrote that *the guns do not auto fire when selected*, I think a clear answer from the game was missing. So 1 stays, it stays on while you fly closer, and the game always says what it waits for.

**The keys and the action bar stay as they are.** I also tried a cannon that does not wait for the abilities, as in EverQuest. With the abilities in use, fights got even shorter and easier, so there is no reason for it now.

## Decisions that stand in the way

- **The fixed camera makes facing harder than in EverQuest.** There the whole view turns with you. Here you have to read the direction of a small ship, and left becomes right when it flies towards you. That is not a reason to turn the camera, because every sprite is drawn from one side. But the enemy has to do more of the work, by staying in front of you. If turning still feels like work after step 1, the next thing to try is a nose that slowly helps while the attack is on. Today's decision is that it never does.
- **Drift.** *Right in principle, a little less* does not go together with this fight. It has to go while you fight, and I would take it out everywhere, or the ship has two ways of flying.
- **No experience and no levels.** They do not break the fight. But a fight in EverQuest is calm and long, and what kept people at it was growing. Ours gives nothing at the end, not even loot. So loot from every Raider is needed, and skills that improve through use ([21-Backlog.md](21-Backlog.md)) become the most important open question after step 2.
- **You are alone, and that is the greatest risk of all.** A player wrote in 1999 that fighting hand to hand was mindless: switch on the attack, and press a button whenever it pops up. EverQuest got away with it, because you were talking to your group. Our answer has to be the Jam, the heat and the choice of whom to pull. If step 1 works and is still dull, that is the reason, and more tuning will not help.

Nothing else is in the way. No pause, 640×360, turning without sliding and one fight all fit EverQuest.

## Build order

Three playtests in total. Each step has to pass its own checks first, and only then do you play.

| Step | What | It passes when | You play to find out |
|---|---|---|---|
| **1. An enemy that stands and fights** | All four repairs together, a number at each hit, fleeing. The log and the reason for silence are in pull request 24 | See below | Is a fight with one Raider good? Is it calm or dull? |
| **2. A reason to choose your fight** | Raiders that call each other unless a rock is in between. A Raider that flees brings its friend. The window says who will hear it. Every Raider leaves small parts, in a locker of their own (decided on 31 December, see [24-Finds-and-Fitting.md](24-Finds-and-Fitting.md)). Finds you can put on the ship do not come from them | Pilots that pull one at a time win clearly more than pilots that charge in. Fleeing Raiders are caught about half the time | Do you wait and plan before you press 1? |
| **3. Others** | Threat by heat with two commanders, and asking about words | Works at 100 and 200 ms delay. Heat changes whom a Raider goes for | Is it better together? |

**The checks of step 1**, for every kind of Raider alone and with five simulated players: half a second and 0.8 seconds, each with and without abilities, and the old pilot.

- The cannon can fire at least 80% of the time, from the first hit on.
- It is never silent for longer than 3 seconds in the middle fight, except while a Raider flees.
- No fight lasts longer than 90 seconds without an end.
- With only the automatic attack, 30 to 70% won against one Ram, and fewer than half against all three.
- With the abilities, at least 95% won.
- A Ram that starts at any distance, in any direction, attacks within 5 seconds.
- A script with real keys in the real game, the same as in pull request 24, reaches 80% as well. Only this one also covers the screen, the keys and the selection.

**Step 1 is built,** without the bonus from behind, because a Raider that always faces you hardly ever shows its back. What it measured, and which checks it does not pass, is in [13-First-Test.md](13-First-Test.md). The rest of this section is from before.

A trial version with the numbers above, and with fleeing, already comes close. The cannon could fire 82 to 97% of the time against either kind, and in the usual fight it was silent for 1.3 seconds at most. The automatic attack alone won 20 to 26 of 60 against a Ram and 18 to 20 of 60 against all three. **One thing is off:** it won all 60 against a lone Lurker, so the Lurker is too easy now. **Not tried:** the bonus from behind, the network delay, the longest single fight, and the script.

If you play step 1 and it is not good, the log shows which rule failed. If it is good, step 2 needs no change to the fight itself.

## Sources

There is no complete description of the EverQuest of 1999, so the facts come from three places of different weight.

| Source | Era | Used for |
|---|---|---|
| [Manual of the EverQuest Trilogy](https://www.mocagh.org/miscgame/everquesttrilogy-manual.pdf) | Early 2000s, the original publisher | Clicking a target, a key for the automatic attack (0 there, Q in the list below), considering, looting with a right click, more damage from behind, skills through use |
| Project 1999, a server by fans that rebuilds 1999 to 2001: [keys](https://wiki.project1999.com/Key_Bindings), [helping each other](https://wiki.project1999.com/Social), [fleeing](https://wiki.project1999.com/Flee), [ticks](https://wiki.project1999.com/Tick_(mechanic)), [beginner's guide](https://wiki.project1999.com/Dumbledorf's_Norrath_in_a_Nutshell:_A_Beginner's_Guide) | A copy of 1999 to 2001 | Turning with the arrows, no key for sliding, who comes along, fleeing below about 20% (the page itself puts a question mark), enemies that you cannot outrun |
| [How enemies flee](https://www.eqemulator.org/forums/archive/index.php/t-17869.html), observed by a player | The real servers in February 2005 | Between 15 and 25%, down to about 40% of its speed, not while friends are near |
| [Source of EQEmu](https://github.com/EQEmu/Server/tree/master/zone), a server written by fans | No single era | The enemy stops in reach and faces you, about 56 degrees to either side, and the messages *too far away* and *cannot see your target*. This is their reading of the game, not the original code |
| [Health per level](https://everquest.allakhazam.com/wiki/Racial_Regeneration) | Changed until 2012 | 1 standing and 2 sitting at level 1. That this is per tick of 6 seconds is my reading |
| [Letter about fighting hand to hand](https://everquest.allakhazam.com/editorial/110899_Melee.htm), [memories of players](https://massivelyop.com/2015/02/28/the-game-archaeologist-ten-facts-of-everquest-life-circa-1999/) | 1999, and looking back in 2015 | Automatic attack is dull alone, and much time went into resting |

I found no reliable source for how long a fight took in 1999, so this document gives no number for it. *A fair opponent takes a while* is my reading of the timers and of the description you sent.
