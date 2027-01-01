# The station and the first evening

Status: 31 December 2026. **Decided:** the station is a safe home, outpost and crew are screens you click through, and part 1 is being built. **Built:** the first evening, which is question 1 of [part 1](12-Part-1.md). That it starts there, and how everything below works, is our choice until Stefan has played it. **Proposed:** what opens the shut doors, and everything under *Not built yet*. Spoilers for question 1. How it is made is in [ADR-017](ADR/ADR-017-story-of-one-commander.md).

![The hangar of the station, with Suri](Images/first-evening-station.png)

*Taken before the finds were built. The hangar now also has a button for what is on the ship.*

## A safe home with closed rooms

Nothing attacks you here while you look around. The danger is in the Belt and beyond, and you bring home what you find. **What remains of the abandoned station are its doors.** They use the old codes, so each one waits for something from outside: you go out for a key, and come back for the next door.

| Room | Now | What opens it *(proposed)* | What it tells | What it gives |
|---|---|---|---|---|
| **Hangar** | Open | | Soot on the inside of the door | Fitting the ship, see [06-Finds-and-Fitting.md](06-Finds-and-Fitting.md) |
| **Quarters** | Open | | Forty beds, all made. A list with forty names. A light switch | Your home |
| **Stores** | Shut | Halden's card | Emptied. That is what Raiders do | One piece of equipment, and later the workshop |
| **Halden's rooms** | Shut | The same card | Every page about Earth's defenses is gone | A place to live, later, for somebody |
| **Radio room** | Shut | The courier's receiver | Ten months of recorded noise, some of it Raider speech | Suri hears further |

There is a sixth, the laboratory, that opens with the device. The game does not show it, not even as a shut door, because nothing may announce the device.

**The forty made beds stay as they are.** People who arrive get other rooms, until the crew comes home. The station has to look left behind and not old: it was full ten months ago. So a cup on a table, or a game of cards.

**The danger is that a room is only a page of text.** So each room also gives something you use on the next trip, and what is in it is a picture first.

## The first evening, as it plays

1. **You arrive.** The outpost is dark, and nothing attacks you. *Find out why the outpost is dark.*
2. **You start the generator.** Stop in the ring and hold F for 2.5 seconds. The first window lights up, and you are inside. After this, going in takes 0.8 seconds.
3. **You look around.** Two rooms are open, three doors are shut. Four things can be looked at, and each one gives you a word: the fire in the hangar, and the made beds, the duty list and the light switch in the quarters.
4. **You ask.** Four people, and every one of them has an answer to every word. Not every answer is true.
5. **You go out.** Something of yours is drifting between the rocks: the wreck, with its six finds, and a Raider for each of the first three that you take ([06-Finds-and-Fitting.md](06-Finds-and-Fitting.md)).
6. **You bring something home.** The first Raider you destroy leaves a *caller* behind, the box that Raiders talk with. Hold F within 60 units for 1.5 seconds.
7. **You give it away.** To Suri or to Renn. There is only one.
8. **Suri plays the first line**, whoever got it: `~~~ ~~~~~~~~~ ~~~ ~~~~~ ~~~~.` It is noise. She keeps it.

### The words

Six words and four people make 24 answers. Two examples of how they differ:

| | Ines | Renn | Suri | Marrow |
|---|---|---|---|---|
| **The made beds** | *Nobody ran, Commander. People who run leave a mess.* | *Then somebody gave them time.* | *Forty beds and not one crease. I keep listening for somebody who breathes.* | *I wouldn't know. Never been here.* |
| **The light switch** | *I was still feeling along the other wall when the light came on.* | *Marrow found it in the dark. I noticed. Did you?* | *I heard Marrow walk straight to it. Not one step too many.* | *Every station has one. By the door, on the right, behind the pipe.* |

The other words are the fire, the duty list, the caller and the first line. All texts stand in `GameApp/StoryTexts.cpp`. The names of the people are in [10-Story.md](10-Story.md#the-crew).

**Suri's notebook** at the bottom of the screen keeps a short note for each thing you know: *Forty beds, all made. No bodies.* Beside it stand the lines of the Raiders, as far as she can read them.

## The caller

| | What it does | What you do for it |
|---|---|---|
| **Suri listens** | She writes down what Raiders say. Each new line makes one more word readable, in every line | Lie cold, unseen and almost still within 350 units of a Raider that is not fighting you, for 3 seconds. From 700 units she says that one is talking, and when you are near enough she says what is wrong when she hears nothing |
| **Renn calls** | One Raider comes to look where you are. The others hear nothing | Select one that you can see or trace and that has not fully noticed you, within 700 units, and press T. Again after 15 seconds |

![Suri has a line, and the Ram is nearly there](Images/first-evening-listening.png)

*Also taken before the finds: now the first Raider that comes to the wreck is a Lurker.*

There are six lines: the one she plays at home, and five that you listen for. Each Raider says one in a round. Every line after the first gives 2 points of Raider speech, so after all six it stands at 10, and one word of the first line is readable: *are*. The rest of it belongs to later questions ([the Raiders' language](10-Story.md#the-raiders-language)).

This is the first thing in the game where you want a Raider near you and do not want to fight it. If that is exciting, it carries the rest of part 1.

*Proposed:* whoever did not get this caller can have the next one.

## The rules

- **Nothing of the story is ever lost.** The caller stays with you when the ship is lost. One that still floats when the round ends is gone, and the next Raider leaves another.
- **The station is safe.** A ship that is inside cannot be seen, hit or rammed, and is repaired. The world goes on outside.
- **The station does not end with the round.** After the third Raider you keep flying, and R brings three more.
- **Everybody has their own story.** Who flies along does not see your caller, and your station is dark until you light it yourself.
- **The caller takes no room in the hold.**
- **It is remembered**, in `story.json`. F4 twice within three seconds starts the story over, and keeps your level and your finds.

## What was measured

A simulated beginner played the whole evening twenty times. That player reacts after 0.4 to 0.9 seconds, never dodges, and clicks once a second.

| | |
|---|---|
| Finished the evening within 8 minutes | 20 of 20 |
| Time, without reading anything | 69 to 107 seconds, with one find brought home |
| Attacked before a find was taken | 0 of 20 |
| Texts that do not fit on the screen | 0 of all of them |

After that the game itself was played with real key presses, from the dark station to the second line that Suri writes down. **What that does not say** is whether anybody wants to read 24 answers. Only a person can tell.

## Weak points

1. **The station is a list with a picture.** You click, and do not walk. If the evening feels like a menu, it is because of this.
2. **All answers are there at once.** After the first few, you are emptying a list. Fewer answers that react to what you asked before would be better than more of them.
3. **Suri is the richer choice.** Her part grows for five more lines. Renn's is done after one press, and it helps most against groups, which are not there before question 2.
4. **The caller costs nothing.** Nobody misses it, and it takes no room.

## What to look at while playing

- Do you ask everybody everything, or do you stop? After how many?
- Do you notice that Marrow knows more than he says, without being told?
- Whom do you give the caller, and why?
- Do you lie still beside a Raider a second time, when nothing asks you to?
- Do you want to know what the first line says?

## Not built yet

Walking through the station, a second caller, friends in your station, sounds for the station and the caller, choosing your name and portrait, and questions 2 to 5.

A seventh and eighth word still fit in what the game stores. Question 2 brings more, and needs a wider field and a new version of the file ([ADR-017](ADR/ADR-017-story-of-one-commander.md)).
