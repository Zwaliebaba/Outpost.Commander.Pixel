# The station and the first evening

Status: 1 January 2027. **Decided:** the station is a safe home, outpost and crew are screens you click through, part 1 is being built, and the station needs a breaker from a wreck before its lamps come on. **Built:** the first evening, which is question 1 of [part 1](12-Part-1.md), and the [first errand](#the-first-errand). Also decided: the evening is the [simple start](22-Simple-Start.md) with eight screens, and the caller comes later. **Built and asleep:** the rooms, the people, the words, the notebook, the caller and the errand. They wait for the caller, and no Raider leaves one yet. That it starts with question 1, and how everything below works, is our choice until Stefan has played it. **Proposed:** what opens the shut doors, and everything under *Not built yet*. Spoilers for question 1. How it is made is in [ADR-017](ADR/ADR-017-story-of-one-commander.md).

![The hangar with all lamps on, with the task above the picture and what we know below it](Images/first-evening-station.png)

## A safe home with closed rooms

Nothing attacks you here while you look around. The danger is in the Belt and beyond, and you bring home what you find. **What remains of the abandoned station are its doors.** They use the old codes, so each one waits for something from outside: you go out for a key, and come back for the next door.

| Room | Now | What opens it *(the shut ones are proposed)* | What it tells | What it gives |
|---|---|---|---|---|
| **Hangar** | Open, at first in red light | | Soot on the inside of the door | Fitting the ship, see [06-Finds-and-Fitting.md](06-Finds-and-Fitting.md) |
| **Quarters** | Dark, and open once the breaker is in | The breaker | Forty beds, all made. A list with forty names. A light switch | Your home |
| **Stores** | Shut | Halden's key | Emptied. That is what Raiders do | One piece of equipment, and later the workshop |
| **Halden's rooms** | Shut | The same card | Every page about Earth's defenses is gone | A place to live, later, for somebody |
| **Radio room** | Shut | The courier's receiver | Ten months of recorded noise, some of it Raider speech | Suri hears further |

There is a sixth, the laboratory, that opens with the device. The game does not show it, not even as a shut door, because nothing may announce the device.

**The forty made beds stay as they are.** People who arrive get other rooms, until the crew comes home. The station has to look left behind and not old: it was full ten months ago. So a cup on a table, or a game of cards.

**The danger is that a room is only a page of text.** So each room also gives something you use on the next trip, and what is in it is a picture first.

## The first evening, as it plays

What happens, and what is said, is in [22-Simple-Start.md](22-Simple-Start.md). In short: you start the generator, fetch a breaker from the wreck, see forty made beds, destroy the Raider that saw the light, and read what Commander Halden wrote: the Raiders took them alive.

After that the station is one screen with one thing to do: what goes on the ship. Everything that follows on this page appears with the caller. **It is built and tested, and nothing in the game leads to it at the moment.** Each part comes back alone, and then this page says how.

![The hangar in red light, as it was before the simple start](Images/first-evening-breaker.png)

### The breaker

Stefan's idea: the station should ask for some work before it runs. It gives you a reason to fly to the wreck, and what you bring back changes the place that you come home to.

- **It is one trip,** because *the machine is broken, fetch a part* is the oldest errand in games.
- **It takes no room in the hold, and it cannot be lost.** It lies beside the wreck until you take it, and stays with you when the ship is lost.
- **The finds beside it are not there until the evening is over.** So it is one errand and not two.
- **Whoever had the station running before this was built keeps the light,** and never has to look for it.

### The words

*Asleep until the caller is back.* There are six words, and four people make 24 answers of them. Two examples of how they differ:

| | Ines | Renn | Suri | Marrow |
|---|---|---|---|---|
| **The made beds** | *Nobody ran, Commander. People who run leave a mess.* | *Then somebody gave them time.* | *Forty beds and not one crease. I keep listening for somebody who breathes.* | *I wouldn't know. Never been here.* |
| **The light switch** | *I was still feeling along the other wall when the light came on.* | *Marrow found it in the dark. I noticed. Did you?* | *I heard Marrow walk straight to it. Not one step too many.* | *I told you. They all have one there. Is there anything else, Commander?* |

The other words are the fire, the duty list, the caller and the first line. All texts stand in `OutpostCommander/Assets/Texts/en.json`, and when they are said in `GameApp/StoryTexts.cpp`. The names of the people are in [10-Story.md](10-Story.md#the-crew).

**At the bottom of the screen** stands what you want to know, and below it a short note of Suri for each thing you know: *Forty beds, all made. No bodies.* Beside it stand the lines of the Raiders, as far as she can read them.

## The caller

*Asleep: no Raider leaves one. It comes with the question* where to?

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

*Asleep with the caller.* **Raiders leave small parts,** and two people want them. No marker appears. After the first evening the station reminds you once that nobody has been asked about the coils, and the rest is up to you. You have a coil, you ask about it, and somebody tells you what they would do with one.

![Marrow has what was missing, and the still runs](Images/errand-still.png)

| | Wants | What you get |
|---|---|---|
| **Ines** | 2 coils, 1 lens | A line between Suri and Renn. Both have the caller from then on |
| **Marrow** | 2 coils, 1 servo | The still behind his crates runs *again*. He knows cargo, so the window of a selected Raider says what it carries |

- **A Lurker leaves 2 coils, a Ram a servo, and a guard of the Warren 2 lenses.** No dice. So nobody can be served after the first Raider, and Ines needs something from the Warren. Whom you help first is up to you.
- **The coils are a word like the others.** You can ask all four about them once the caller has been given away and you have one. What the two want stands below those notes, in yellow, and in the locker on I.
- **The still is the eighth word.** The pipe it hangs on was soldered long before you came. It repeats what the light switch already says about Marrow, and adds nothing new to the plot.

How the parts and the locker work is in [20-Items-and-Trade.md](20-Items-and-Trade.md#what-is-built).

## The rules

- **Nothing of the story is ever lost.** The caller stays with you when the ship is lost. One that still floats when the round ends is gone, and the next Raider leaves another.
- **The station is safe.** A ship that is inside cannot be seen, hit or rammed. Outside everything goes on.
- **The station repairs only after the fight,** at the dock and inside: 10 seconds after the last shot and the last hit, then 30 hull a second. A line below the ship counts down. A Raider also needs 10 seconds to forget whom it lost.
- **After the courier the strong Raiders wait further away,** 560 to 720 units from the dock instead of 335 to 515, so nobody can fight them from there. As long as the story needs the patrol it stays near home: moving it made that part harder, from 3 to 10 lost ships in 100.
- **Measured** with 400 clumsy players of level 2 against all three: going home when badly hurt, 4% lose the ship (10% of 200 before). Never going home, 28% (54% of 200 before). So it is the distance that makes it fairer. The wait alone changes hardly anything in who wins: it ends repair in the middle of a fight, and no more.
- **A Raider recovers as well** once it has forgotten you: 3% of its hull a second, so 33 seconds from almost nothing to whole. One that runs home to the Warren does not recover on the way, so it can still be followed. A flight home gives the Raiders about a quarter of a hull back, and the fights become a little longer: 121 seconds instead of 116. As many ships are lost as without it. At 5% somebody of level 4 begins to lose more, 7% instead of 4%, and at 10% twice as many. Winning the parts for the Ram costs 0.80 ships instead of 0.72.
- **The region never stays empty.** After the third Raider it is quiet, and the next ones come while you are in the station, where nobody sees them arrive. No key calls them: Stefan pressed R after the last Raider and said "that does not make sense". What floats outside stays where it is. With other commanders they only come when nobody is near their posts.
- **The story says where it stops.** When everything from the wreck is home, the question at the top becomes *That is the story so far. More is on its way.* That line goes when the next part is built.
- **Everybody has their own story.** Who flies along does not see your caller, and your station is dark until you light it yourself.
- **The caller takes no room in the hold.**
- **It is remembered**, in `story.json`. F4 twice within three seconds starts everything over, as a new player.

## What was measured

*Before the simple start, whose numbers are in [22-Simple-Start.md](22-Simple-Start.md#what-was-decided-while-building).* A simulated beginner played the whole evening twenty times. That player reacts after 0.4 to 0.9 seconds, never dodges, and clicks once a second.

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

8. **The start leads you by the hand.** What that costs is in [22-Simple-Start.md](22-Simple-Start.md#what-it-costs).

## What to look at while playing

- Everything about the start is asked in [22-Simple-Start.md](22-Simple-Start.md#how-we-know-it-works).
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
