# The station and the first evening

Status: 1 January 2027. **Decided:** the station is a safe home, outpost and crew are screens you click through, part 1 is being built, and the station needs a breaker from a wreck before its lamps come on. **Built:** the first evening, which is question 1 of [part 1](12-Part-1.md), and the [first errand](#the-first-errand). Also decided: the start goes [step by step](21-Clear-Start.md). That it starts with question 1, and how everything below works, is our choice until Stefan has played it. **Proposed:** what opens the shut doors, and everything under *Not built yet*. Spoilers for question 1. How it is made is in [ADR-017](ADR/ADR-017-story-of-one-commander.md).

![The hangar with all lamps on, with the task above the picture and what we know below it](Images/first-evening-station.png)

## A safe home with closed rooms

Nothing attacks you here while you look around. The danger is in the Belt and beyond, and you bring home what you find. **What remains of the abandoned station are its doors.** They use the old codes, so each one waits for something from outside: you go out for a key, and come back for the next door.

| Room | Now | What opens it *(the shut ones are proposed)* | What it tells | What it gives |
|---|---|---|---|---|
| **Hangar** | Open, at first in red light | | Soot on the inside of the door | Fitting the ship, see [06-Finds-and-Fitting.md](06-Finds-and-Fitting.md) |
| **Quarters** | Dark, and open once the breaker is in | The breaker | Forty beds, all made. A list with forty names. A light switch | Your home |
| **Stores** | Shut | Halden's card | Emptied. That is what Raiders do | One piece of equipment, and later the workshop |
| **Halden's rooms** | Shut | The same card | Every page about Earth's defenses is gone | A place to live, later, for somebody |
| **Radio room** | Shut | The courier's receiver | Ten months of recorded noise, some of it Raider speech | Suri hears further |

There is a sixth, the laboratory, that opens with the device. The game does not show it, not even as a shut door, because nothing may announce the device.

**The forty made beds stay as they are.** People who arrive get other rooms, until the crew comes home. The station has to look left behind and not old: it was full ten months ago. So a cup on a table, or a game of cards.

**The danger is that a room is only a page of text.** So each room also gives something you use on the next trip, and what is in it is a picture first.

## The first evening, as it plays

The order is fixed, and [21-Clear-Start.md](21-Clear-Start.md) says why. What to do next stands at the top of the screen, outside and inside.

1. **The order.** Farshield lost this outpost ten months ago, with forty people. *Find the forty.* Nothing attacks you.
2. **You start the generator.** Stop in the ring and hold F for 2.5 seconds. Only red lamps come on in the hangar, and you are inside. After this, going in takes 0.8 seconds.
3. **Something is broken.** One breaker in the switchboard is burnt through, and there is no other one here. That is all there is in red light.
4. **You fetch the breaker.** A ship of ours drifts between the rocks, and it has the same one. Hold F beside it for 1.5 seconds. Nobody hears that. The six finds beside it stay fastened until the station has light.
5. **You put it in.** One click on the switchboard, and all the lamps come on. Outside, the first window has light in it.
6. **You look at four things:** the fire in the hangar, and in the quarters the made beds, the duty list and the light switch. One person says what each of them means. The crew and the words appear with the first, and everybody has an answer to every word. Not every answer is true. After the fourth they draw the conclusion: the forty left here alive.
7. **You fetch something from the wreck.** The first three finds that you take bring a Raider each ([06-Finds-and-Fitting.md](06-Finds-and-Fitting.md)). When the first one breaks apart, Suri hears a whisper. At home you put the finds on the ship.
8. **You destroy two more.** They count over all rounds, so nobody has to win the hardest fight: whoever loses it gets an easier one in the next round. Suri hears the whisper again in the second. The third leaves a *caller* behind, the box that Raiders talk with. Hold F within 60 units for 1.5 seconds.
9. **You give it away.** To Suri or to Renn. There is only one. Only after this does the screen for fitting the ship open by itself, and the coils become something to ask about.
10. **Suri plays the first line**, whoever got it: `~~~ ~~~~~~~~~ ~~~ ~~~~~ ~~~~.` It is noise. She keeps it.

![The hangar in red light, with the breaker in your hands](Images/first-evening-breaker.png)

### The breaker

Stefan's idea: the station should ask for some work before it runs. It gives you a reason to fly to the wreck, and what you bring back changes the place that you come home to.

- **It is one trip,** because *the machine is broken, fetch a part* is the oldest errand in games.
- **It takes no room in the hold, and it cannot be lost.** It lies beside the wreck until you take it, and stays with you when the ship is lost.
- **The finds beside it wait until the lamps are on.** So it is one errand and not two.
- **Whoever had the station running before this was built keeps the light,** and never has to look for it.

### The words

The first evening has six words, and four people make 24 answers of them. Two examples of how they differ:

| | Ines | Renn | Suri | Marrow |
|---|---|---|---|---|
| **The made beds** | *Nobody ran, Commander. People who run leave a mess.* | *Then somebody gave them time.* | *Forty beds and not one crease. I keep listening for somebody who breathes.* | *I wouldn't know. Never been here.* |
| **The light switch** | *I was still feeling along the other wall when the light came on.* | *Marrow found it in the dark. I noticed. Did you?* | *I heard Marrow walk straight to it. Not one step too many.* | *I told you. They all have one there. Is there anything else, Commander?* |

The other words are the fire, the duty list, the caller and the first line. All texts stand in `OutpostCommander/Assets/Texts/en.json`, and when they are said in `GameApp/StoryTexts.cpp`. The names of the people are in [10-Story.md](10-Story.md#the-crew).

**At the bottom of the screen** stands what you want to know, and below it a short note of Suri for each thing you know: *Forty beds, all made. No bodies.* Beside it stand the lines of the Raiders, as far as she can read them.

## The caller

| | What it does | What you do for it |
|---|---|---|
| **Suri listens** | She writes down what Raiders say. Each new line makes one more word readable, in every line | Lie cold, unseen and almost still within 350 units of a Raider that is not fighting you, for 3 seconds. From 700 units she says that one is talking, and when you are near enough a panel shows which of the four is missing |
| **Renn calls** | One Raider comes to look where you are. The others hear nothing | Select one that you can see or trace and that has not fully noticed you, within 700 units, and press T. Again after 15 seconds |

![Suri has a line, and the Ram is nearly there](Images/first-evening-listening.png)

*Also taken before the finds: now the first Raider that comes to the wreck is a Lurker.*

There are six lines: the one she plays at home, and five that you listen for. Each Raider says one in a round. Every line after the first gives 2 points of Raider speech, so after all six it stands at 10, and one word of the first line is readable: *are*. The rest of it belongs to later questions ([the Raiders' language](10-Story.md#the-raiders-language)).

This is the first thing in the game where you want a Raider near you and do not want to fight it. If that is exciting, it carries the rest of part 1.

Whoever did not get it can have it too, once Ines has what she needs for it. That is the first errand.

## The first errand

**Raiders leave small parts,** and two people want them. No marker appears. After the first evening the station reminds you once that nobody has been asked about the coils, and the rest is up to you. You have a coil, you ask about it, and somebody tells you what they would do with one.

![Marrow has what was missing, and the still runs](Images/errand-still.png)

| | Wants | What you get |
|---|---|---|
| **Ines** | 2 coils, 1 lens | A line between Suri and Renn. Both have the caller from then on |
| **Marrow** | 2 coils, 1 servo | The still behind his crates runs *again*. He knows cargo, so the window of a selected Raider says what it carries |

- **The first Lurker leaves 2 coils, the Ram after it a servo, and the last Ram a servo and a lens.** No dice. So nobody can be served after the first Raider, a whole round is enough for one of the two, and the second round for the other. Whom you help first is up to you.
- **The coils are a word like the others.** You can ask all four about them once the caller has been given away and you have one. What the two want stands below those notes, in yellow, and in the locker on I.
- **The still is the eighth word.** The pipe it hangs on was soldered long before you came. It repeats what the light switch already says about Marrow, and adds nothing new to the plot.

How the parts and the locker work is in [20-Items-and-Trade.md](20-Items-and-Trade.md#what-is-built).

## The rules

- **Nothing of the story is ever lost.** The caller stays with you when the ship is lost. One that still floats when the round ends is gone, and the next Raider leaves another.
- **The station is safe.** A ship that is inside cannot be seen, hit or rammed, and is repaired. Outside everything goes on.
- **The station does not end with the round.** After the third Raider you keep flying, and R brings three more.
- **Everybody has their own story.** Who flies along does not see your caller, and your station is dark until you light it yourself.
- **The caller takes no room in the hold.**
- **It is remembered**, in `story.json`. F4 twice within three seconds starts the story over, and keeps your level and your finds.

## What was measured

A simulated beginner played the whole evening twenty times. That player reacts after 0.4 to 0.9 seconds, never dodges, and clicks once a second.

| | |
|---|---|
| Finished the evening within 8 minutes | 20 of 20 |
| Time, without reading anything | 190 to 245 seconds |
| Had seen all four clues when the caller was given away | 20 of 20 |
| Attacked before a find was taken | 0 of 20 |
| Texts that do not fit on the screen | 0 of all of them |

Eight of these beginners then went on until Ines and Marrow both had what they wanted. All eight did, in 3.8 to 4.5 minutes from the dark station, with one whole round won and at most two ships lost. The first of the two was served after 3.1 to 3.9 minutes, so right after the caller was given away.

After that the game itself was played with real key presses, from the order to the first line that Suri plays. **What that does not say** is whether anybody wants to read 24 answers. Only a person can tell.

## Weak points

1. **The breaker is fetched from a place where nothing happens.** You fly there and back for a light, half a minute in peace to learn flying.
2. **The station is a list with a picture.** You click, and do not walk. If the evening feels like a menu, it is because of this.
3. **Nearly all answers are there at once.** Each clue now has one person who explains it, and asking the others is extra. But whoever does is still emptying a list. Fewer answers that react to what you asked before would be better than more of them.
4. **Suri is the richer choice.** Her part grows for five more lines. Renn's is done after one press, and it helps most against groups, which are not there before question 2.
5. **The caller costs nothing.** Nobody misses it, and it takes no room. And since it comes with the third Raider, the coils and the lens for Ines' line are often at home already. Then Suri and Renn both have it a minute after you chose.
6. **The errand lasts two rounds, and then parts are good for nothing.** They pile up at home until there is a workshop.
7. **It asks for what you do anyway.** You destroy Raiders and press F. Only whom you serve first is a choice, and both get it in the end.

8. **The start leads you by the hand.** What that costs is in [21-Clear-Start.md](21-Clear-Start.md#what-it-costs).

## What to look at while playing

- Everything about the start is asked in [21-Clear-Start.md](21-Clear-Start.md#how-we-know-it-works).
- Does it feel good when the lamps come on, or were you only fetching something?
- Do you ask everybody everything, or do you stop? After how many?
- Renn asks how Marrow knew the switch. Do you start to wonder about Marrow?
- Whom do you give the caller, and why?
- Do you lie still beside a Raider a second time, when nothing asks you to?
- Do you want to know what the first line says?
- Do you look at what a Raider left, or only press F?
- Did you ask about the coils by yourself? Whom did you give the first ones, and did you think about it?
- Do you notice that Marrow's still runs *again*?

## Not built yet

Walking through the station, friends in your station, sounds for the station and the caller, choosing your name and portrait, and questions 2 to 5.

All eight words that fit in what the game stores are used. Question 2 brings more, and needs a wider field and a new version of the file ([ADR-017](ADR/ADR-017-story-of-one-commander.md)).
