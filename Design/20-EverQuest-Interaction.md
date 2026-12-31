# Interacting the way EverQuest does

Status: 31 December 2026. **Decided by Stefan, after playing: one fight, as in EverQuest, and that fight is settled.** A and D turn the ship, you select a target, 1 switches the attack on and off, and it goes by itself. The special abilities are on an action bar. What is settled and how it plays is in [13-First-Test.md](13-First-Test.md#what-is-settled). The rest is proposed. Stefan asked how this game can use the same way of interacting as EverQuest, and sent a description of it, written for a fantasy game on foot. This document translates that to a ship in space. What is said below about guns safe and live, Q, and the fight with the mouse is the first plan, which lasted until he played it. How much is built stands under *Building it*, and the numbers are starting values that nobody has played.

## The short answer

**Take the grammar, and be careful with the fight.** In EverQuest you first select something, then learn what it is, and only then act. That fits this game better than anything else in the description, because it is what the scanner was meant for and never got: a way to *look before you leap*.

Four parts fit almost unchanged: **select and consider, pulling, threat, and asking people about words**. Two should stay out: levels, which are decided against, and a camera that turns and zooms. One was a real choice: **guns that fire by themselves would replace the fight you called "much better"**. That fight stays, and EverQuest goes around it. The version that was not chosen is kept below, with the reasons.

![Select and consider in flight. The target window says what is known, and Renn says what to do with it](Images/study-everquest-proposed.png)

## Selecting is not acting

One thing is selected at a time: a Raider, a wreck, a beacon, a commander, a base, or an unknown signal on the scanner. Selecting never does anything else. It costs nothing, gives nothing away, and works at any distance.

| Input | What it does |
|---|---|
| Left click, or Tab for the next Raider | Selects |
| C | Considers: the scanner looks closer |
| H | Hails |
| Q | Makes the guns live, or safe again |
| Right click, close by | Uses it: opens a wreck, reads a beacon, docks at your outpost, hails a friendly ship |
| Esc | Closes a window, then clears the selection |

A right click on something too far away does not fly you there. The crew says that it is too far, and you do the flying, as in EverQuest.

**The mouse is the conflict.** In the fight it already turns the nose, fires and charges, and EverQuest wants the same buttons for selecting and using. Q solves it, and is also the key that starts an attack in EverQuest:

| | Guns safe | Guns live |
|---|---|---|
| Moving the mouse | Only moves the pointer | The nose follows it |
| Left button | Selects | Fires |
| Right button, short | Uses | |
| Right button, held | The nose follows the mouse | Charges the heavy shot |
| W, S, A, D, Space | The same | The same |
| Tab, C, E | The same | The same |

**The weak point is that two modes can be mixed up:** you want to fire and you select, just when it matters. So the pointer changes shape, guns never switch by themselves, and Suri asks for them when you are hit while they are safe. If you still get it wrong after an evening, this split is wrong.

Three keys move: Q drops cargo today and Esc closes the game. Dropping becomes G, and Esc gets a menu.

## Considering

**This is the best idea in the description.** EverQuest answers two questions: what does it think of me, and can I beat it? The second is a color for the difference in level. This game has no levels, and its colors are taken: green is a friend, red a Raider, yellow an assignment, blue another commander. So here the answer is in words, and it is built from what you know.

| You have | You see |
|---|---|
| A signal on the scanner | One trait: *metallic* |
| Considered it, 4 seconds for each trait | *Metallic, cold, still* |
| Seen it with your own eyes | What it is, its hull, and whether it has seen you |
| Fought one before | How it attacks, when it lies open, and how many others would hear it |

What you already know appears at once when you select. C is only needed for something new, or it becomes a key you press on everything. The first Ram gets *"Never seen one of those"* from Renn. The tenth gets its weak side. That makes **understanding**, the fourth kind of progress in [09-Loss-and-Progress.md](09-Loss-and-Progress.md), visible for the first time.

**The odds** come in five steps, from *easy* to *leave now*, with blocks beside them so that they do not depend on color. The server compares how long you would need with how long you would last, with your ship as it is now: fitted, damaged and hot.

**The weak point** is that the odds can be wrong. With the mouse, dodging decides: the pilot won 24 of 24 fights when it dodged and 1 of 24 when it did not. Odds cannot know which of the two you are. So the useful half is *who hears it* and *where it is weak*, and the blocks are the part to drop first.

## Pulling

In EverQuest you do not attack a camp. You draw one enemy away from it. An enemy that is attacked is helped by others of its kind that are close and [can see it, whether or not they can see you](https://wiki.project1999.com/Social). Here that becomes a rule about rocks:

- A Raider that notices you **calls**. Raiders within 150 units come along, **unless a rock is between them**.
- Coming in cold you are noticed at 110 units, warm at 240 and hot at 420. These numbers exist. So your own heat decides how many you wake.
- A hit always wakes the one that is hit.
- A Raider that has not seen you for ten seconds goes home, repairs, and stays alert for half a minute.

So you look at a camp, find the one behind the rock, wake it cold, and fight it where the others cannot see it. Today Raiders never call each other, so the three in the test are three separate problems. **This gives the most fun for the least work**, and it makes the fight begin before the first shot.

**Weak points.** Whoever can pull one can pull them all, one by one, and then a camp is only slow. Against that: a patrol that passes, and a camp that starts searching when somebody has been missing for a minute. And in a shared world, people lead Raiders to others for fun. So a Raider follows only the group that woke it, until somebody else shoots at it.

## Threat is heat

EverQuest keeps a hidden list of who an enemy hates most. **This game can show that list on the ships.** A Raider goes for the ship that stands out most: the distance to it, divided by the distance at which it could be seen with its present heat. Lowest wins.

| Commander | Heat | Distance | Seen from | Result |
|---|---|---|---|---|
| Marlowe | hot | 300 | 420 | 0.71 |
| You | warm | 150 | 240 | **0.63, so it comes for you** |
| Okafor | cold | 100 | 110 | 0.91 |

If you cool down, your number becomes 1.36: it no longer sees you, and turns to Marlowe. Running hot is the taunt, cooling down is letting go, and a rock is the way out. Nothing new to learn, no window, and [15-Shared-World.md](15-Shared-World.md) already hoped for it. Today a Raider simply takes the nearest ship it sees.

It changes its mind only for somebody who stands out a fifth more, and never during a marked attack, because the mark must stay true.

**What does not come along** is the trio of protector, healer and attacker. Nobody can heal another ship here, and hulls have no roles yet. Alone, threat does nothing at all.

## Asking about words

Selecting somebody and pressing H starts a talk. Words in the answer are marked, and a click asks about them. What you have learned stays on a list, and **you can ask anybody about any of it**.

![Marrow is hailed. The marked words can be clicked, and the words you learned earlier are below](Images/study-everquest-words.png)

This fits because [12-Quest-State.md](12-Quest-State.md) already says that the story depends on what you *know*. A word is a fact you can hold. You find a card, so you can ask Marrow about Halden, and notice that he changes the subject. No quest marker told you to.

- **Clicking, not typing.** Typing means guessing the writer's word, and every translation would have to guess again. Raph Koster, who designed Ultima Online, writes that keywords [allowed more variety than fixed conversations, and were swept away when games had to be translated](https://www.raphkoster.com/?p=526).
- **It adds to your choice, it does not replace it.** Decided is that you answer with short choices. Those stay for decisions, such as what to do with the card. Words are for asking.
- **The list keeps the secret.** It never shows an empty place, and before the device no word points to the Quiet.
- **Never in a fight.** Nothing pauses, so a talk closes when a Raider sees you.

**The weak point is the writing.** Five crew members and twenty words make a hundred answers in part 1. If most of them are *"I don't know"*, people click through a list. So each word gets a real answer from two people, and the others say something that shows who they are.

## Looting, and losing

Most of this exists. A wreck stays, you lie still beside it, and [losing your ship](09-Loss-and-Progress.md) already works like the corpse you have to fetch in EverQuest, without the lost experience.

New is the window: right-click a wreck and see what is in it, what each thing does and what fits in the hold. You keep flying while it is open, and it closes when you leave. *Take all* is missing on purpose, because choosing is the point here. Everybody gets their own find, so there is nothing to divide. With only two finds, the way it works now, floating beside the wreck, is better. The window is for wrecks with more.

There is no shop. The people of assignment 8 exchange one thing for one thing they know, in the same window.

## The log

Three lines in small letters, lower left. They fade after a few seconds, and L keeps the whole log open. In a fight nobody reads, so the crew says the one line that matters, in large letters. **The log earns its place after you lose:** the last ten seconds, line by line, answer the first question of every test, *when you were hit, did you know why?*

## The fight: two versions

### 1. EverQuest around the fight you have *(chosen first, then replaced)*

Select, consider and pull with the guns safe. Then Q, and it is the fight of today: the nose follows the mouse, you dodge and fire. E stays the one special key.

### 2. The guns fire by themselves *(rejected first, then chosen, with the abilities of F9)*

The full EverQuest fight, as a third one to play beside F4 and F9. It would not have been F9 with another name. There, the nose follows the target by itself and you press every shot. Here it is the other way around: **the guns do the shooting, and you do the flying**.

- Q starts the guns. Each fires by itself when its target is in reach, in its arc, and it is ready.
- The nose does **not** follow the target. Hold the right button to turn. That is the *facing* of EverQuest, and with it the place of a slot on the hull finally matters.
- One to six are what you fitted. EverQuest makes you choose a few spells to carry, and [the hangar](05-Ships.md) already does that.

| Gun | Damage | Every | Arc | For |
|---|---|---|---|---|
| Cannon, nose | 12 | 1.0 s | 60° in front | Everything |
| Flank gun, left or right | 8 | 0.8 s | 90° to one side | Circling |
| Rail gun, nose | 40 | 4.0 s | 20° in front | One heavy hit, needs a steady nose |
| Turret, spine | 5 | 0.8 s | All around | Shooting while you flee |

**There are no dice in it.** The description rolls for a hit, a dodge and a parry. With its own formula, 12 damage and equal strength, and before any dodge or parry, a Ram takes about 36 shots, give or take four. So dice hardly change who wins, but they do hide why. Here a shot hits when it is in the arc and nothing is in between. *Open* changes the damage, and the log can say which one did.

**A long charge** is the spell that takes time to cast. A hit makes it start over.

### Why not the second, as it seemed before playing

- **You liked the first.** This also ends dodging by hand as the thing that decides a fight.
- **Automatic attack is dull alone.** A player wrote about EverQuest itself that melee was [boring: switch on the attack, then press the button whenever it is ready](https://everquest.allakhazam.com/editorial/110899_Melee.htm). The calm is there to talk, plan and look after a group. A fight here lasts about 40 seconds, and often you are alone.
- **The nearest thing we built has that weakness.** In [the fight with a locked target](https://github.com/Zwaliebaba/Outpost.Commander.Pixel/pull/17), a fixed order of keys still wins 354 of 400 fights, against 381 for choosing.

**What speaks for it:** it is one way of interacting from start to end, without guns safe and live. It is calmer, it makes slots matter, and with friends it could be the better one. The arcs may also give the flying a question that F9 does not ask. That is a guess, and only playing can tell.

## What stays out

| In the description | Here | Why |
|---|---|---|
| Levels, experience, strength and agility | *(Levels and experience: yes, since 31 December, see [23-Levels-and-Skills.md](23-Levels-and-Skills.md).)* No | Decided against. It would also break *a new Wren must be useful beside a commander of a hundred hours* |
| The camera turns with the right button | The ship turns, the camera does not | Everything is drawn from one side, with light from the left. A turning camera means new pictures of every rock, base and ship |
| Zooming | No | Pixels only scale by whole numbers. Looking further is what the scanner does |
| All windows at once | Only what you ask for | See the picture below |
| Typing words | Clicking | See above |
| F1 to F6 for your group | Later | Pointless until you can do something for a friend |
| Resting between fights | Already there | Behind a rock you cool down and get patched. Patrols give it a price |

![The same moment with every window of the description](Images/study-everquest-everything.png)

**All windows do fit**, in small letters, and that is a surprise. They cover 25% of the screen, against 6% for the first picture and about 7% for what you decided for flight. But every one of them is at an edge, and *looking at the edge instead of the ship* was the complaint that ended the second fight.

**Two warnings about the description itself.** In its table of weapons a slower one always does more damage per second, so the heavy hammer always wins. Slow needs a price, which is why the rail gun above has a narrow arc. And its color for difficulty stands or falls with levels, so leaving those out means building *consider* differently, not leaving out a detail.

## Building it

**Moving is as in EverQuest too:** A and D turn, S flies back, and the mouse is for selecting. **Step 1 is built, without guns safe and live, and part of step 2:** Raiders watch before they attack. After playing step 1 Stefan expected the guns to fire by themselves, and after playing three fights side by side he chose one. Not built: Raiders that call each other. Keys and what to look for are in [13-First-Test.md](13-First-Test.md), the engineering in [ADR-012](ADR/ADR-012-select-and-consider.md) and [ADR-014](ADR/ADR-014-one-fight.md).

What it asks of the code: the selection lives in the client, and the client decides nothing with it. *Consider* is a question to the server, which answers only what this commander may know. Otherwise a changed client reads the whole camp through the rocks. The call, the threat and the way home of Raiders belong to `GameLogic`, the words to the story data.

| Step | What | Wrong if |
|---|---|---|
| 1 | Select, consider and attack, on the map with the wreck | You stop reading the window after ten minutes |
| 2 | A camp of four Raiders that call each other, with threat by heat | You charge in anyway and win, or pulling is only slow |
| 3 | Hail and words, with Marrow and Ines and eight words | You click them all from left to right |

## Still open

**Words to ask about**, next to the short choices. My advice is yes, small first. Levels were decided against earlier. That the camera never turns or zooms was not a separate decision, but it follows from drawing every sprite in advance from one side.
