# A simple start

Status: 1 January 2027. **Decided by Stefan and built.** He chose these eight screens, without the phone. How it is made is in [ADR-023](ADR/ADR-023-story-steps.md), and the texts are ours. He has played it once, and [what he asked for after that](#after-his-first-game) is built and waits to be played. It replaces the [step by step start](21-Clear-Start.md), about which he said: "the story line is still not very clear. There are too much topics running in parallel", "Keep it simple with not too many people you can talk to and unclear actions you need to take". The drawings are mock-ups made with the real art. Spoilers for part 1.

On the way there he said: "We need to remove the phone, that comes later." The phone is the caller. In the first drawing the Raider also left an access card that looks like a phone, so the card is out as well.

**In short: one question, one person who talks, one action at a time.** The question is *where are the forty?* Ines is the only one who talks, always in the same box at the bottom of the screen, outside and inside. The box holds one line and one action.

![The start in eight screens](Images/simple-start-storyboard.png)

## What went wrong

The start was made clearer three times by adding: steps, explanations, panels. It now holds about 600 words in scenes and another 480 in answers, five rooms, four people and eight words to ask about. Almost half of Stefan's last game was spent inside the station, where nobody he could ask was ever asked anything except by order, and the longest stops were at the clues and at the caller. More explaining does not repair that. Taking away does.

## The eight screens

| | You see | You hear | You do |
|---|---|---|---|
| 1 | Your ship, and an arrow to the outpost | *One of our outposts has gone silent. Forty people. Find them.* | W: fly to the outpost |
| 2 | The dark outpost | *There it is. Not a single light. Let's wake the generator.* | Hold F: start the generator |
| 3 | Red lamps, and an arrow to the wreck | *Emergency power only. One breaker is burnt out, and that wreck should have a spare.* | Fly to the wreck |
| 4 | The wreck, with only the breaker beside it | *There's our breaker.* | Hold F: take it. Then the arrow points home |
| 5 | The lamps come on over forty beds, all made. First nobody says anything | *Hello? Anybody?* After the list: *Forty names, and soup at seven. Nobody here planned to leave. So where are they?* | Click the list on the wall and read it |
| 6 | One Raider, and two keys on the action bar | *Raider inbound. Our lights gave us away.* When it takes aim: *It's taking aim! Stop it, now!* | 1: attack it. E: jam its guns |
| 7 | The Raider breaks up, and the camera stays with it for a moment. Then an arrow points home | *Got it! Our first one, and we still have both wings.* Then: *The power opened Commander Halden's door as well. Come home, you should see this.* | Fly home to the outpost |
| 8 | Commander Halden's room, with a page on the desk | Nothing, until you have read it. Then the evening ends with an answer, and the next question: *where to?* | Click the page and read it |

After that comes the [first trip](#the-first-trip), and then you fly freely.

## After his first game

On 1 January Stefan played the eight screens, recorded it and asked for four things. Everything in the last column is how Claude answered them, numbers and words included.

| What he asked for | What happened in the recording | What was built |
|---|---|---|
| **A calm change to flying freely.** "I would establish a clear priority for contextual messages and introduce the additional combat abilities progressively." "Before collecting another item, the player should understand that their maximum shield capacity will decrease" | After the evening the whole interface appeared at once: six finds, five abilities and four texts together | The first trip, one voice at a time, abilities one by one, and the price of a find before you take it |
| **A first fight with one tactical action, and a stronger victory** | Both ships stood still and shot. The camera left the explosion at once | The Raider takes aim and E stops it. Then it lies open for 3 seconds, and hits do more. The victory has 5 seconds for itself |
| **The mystery by looking,** and "Allowing the player to examine his actual message would make the revelation feel like their discovery" | Ines said what was to be seen, and told what Halden wrote | A silent moment among the beds, the duty list on the wall with forty names, and Halden's page to read yourself |
| **A reward for coming home with finds** | The hangar opened at once | First a screen with what you brought home, that it is safe, and the shield that is whole again. One click later the hangar, which he called good and which stays as it was |

![The new moments, photographed in the game](Images/first-trip.png)

### The first trip

The box keeps leading until the first find is at home. It asks for one thing at a time: fly to the wreck, take one find, go home. Nobody is stopped from taking more.

- **Only the find in front of you has a name.** Below it stand what it gives, what it costs and what it does to your shield: *On board: shield from 100% to 75%*. The part of the bar that you would lose blinks.
- **One voice at a time.** Danger comes before the task, and the task before an explanation. What is less important waits, it is not shown smaller. This also holds after the first trip.
- **The abilities come one by one.** Attack and Jam in the first fight, the Lance after the first Raider, Vent after the second and the Burner after the third. A new one is named once, with its key. Until then it is not on the bar and nobody mentions it; whoever knows the key can already use it. Whoever fits the Deep shield gets Vent with it. Fights outside the story, such as F10, have all five.
- **The first Raider at the wreck is a Ram of your own level,** and the one after it is two levels above you. It was two and four, and the Lance is new at that moment.

### More time for E

On 1 January Stefan played this version: "It works well". His log showed that the first fight did not teach what E does. He pressed it three times, first 0.1 seconds after the Raider began to shoot, then just before E was ready again, then too late once more. After that fight he never used it again.

So **the first Raider aims for 4 seconds instead of 2,** and an E that stops nothing is ready again after 1.5 seconds instead of 10. Both hold only for the Raider that comes to the outpost. Every other fight keeps the rules of [03](03-Flying-and-Fighting.md). The numbers are Claude's.

### His second round

After that game Stefan gave feedback on presentation, dialogue and audio. Claude checked each point against the game. Everything in the last column is how Claude answered, numbers and most of the words included.

| What he asked for | What was built |
|---|---|
| **Camera.** "Keep important objects within a safe viewing area" | The box of Ines moved from the top to the bottom, for every screen of the start. The outpost stands up from its dock, so a box at the top hid exactly what you fly to |
| **Restoring the station.** "More dramatic through sequential lighting and machinery activation" | The lamps of the dock turn red one by one while the generator starts. Inside, the lamps above the beds come on from far to near, at 0.6, 1.2 and 1.8 seconds, and Ines stays silent until 4 seconds. Outside, the white lamps follow in a second wave |
| **Combat feedback.** "Emphasize weapon impacts, shield depletion, enemy destruction and successful tactical actions" | Only three moments became bigger: *Stopped!* with rings that close around the Raider, *Shield down* with pieces that fly off, and the victory, which was built before. A hit on your shield shows a short ring. Ordinary hits stay as they were: if everything is strong, the E that matters is lost among it |
| **Station interior.** "The smaller station view at 2:45 feels less immersive" | Until there are people to talk to, the station is the hangar over the whole screen, as the rooms before it |
| **Navigation.** "Consistent shapes as well as color" | A house is home, a diamond is the task, a triangle is a Raider: filled when it is seen, hollow when it is only a trace |
| **Dialogue.** "More natural and urgent", and more in the style of "Runs like a dream. Shines like a lamp." | About 35 lines of Ines are shorter. Two of his own lines are in the game as he wrote them: *Raider inbound. Our lights gave us away.* and *If we're going after the forty, we'll need better equipment. That wreck has parts.* The jokes stay out of the scenes with the beds and with Halden's page |

Audio was built separately. The sound of the lamps follows the same times.

![The second round, photographed in the game](Images/start-second-round.png)

What it costs: the full interface comes some minutes later, and whoever knows the game sees two keys at first instead of five. F4 twice brings all of this back.

## What was decided while building

- **The camera makes room for the box.** Near home it looks at the ship and the outpost together, above the box. Your ship never goes behind it.
- **The Raider comes to you.** It is a Lurker of level 1, it is called to the ship, and staying in the ring is enough to meet it. The dock repairs as always, but it hides nobody in this fight, or the Raider would leave again.
- **It is called a Raider** and nothing else. That there are kinds of them comes with the second one.
- **The action follows the fight:** press 1, turn to it, fly closer, keep the nose on it, press E when it takes aim.
- **In red light nobody goes in,** because there is nothing to see. The breaker goes in at once when you come home with it.
- **The finds beside the wreck stay out of sight** until the evening is over.
- **W and Esc do the same as a click** inside, so nobody gets out without the one line that matters.

A simulated beginner who presses 1 and turns, and does nothing else, played the whole evening twenty times without losing a ship, in 40 to 48 seconds of flying and fighting. The game itself was played with real keys, from the order to the first find.

## What moves to later

Nothing is deleted from the code. Each of these comes back alone, when it has a storyboard of its own.

| What | When |
|---|---|
| The finds and fitting them | The first thing after this evening |
| The caller, and the choice between Suri and Renn | With the question *where to?*, because listening to Raiders answers it. It moved to the third Raider only today, and this moves it again |
| Small parts and both errands | After the caller |
| The fire and the light switch | Dropped from the start. They can return as clues for the later questions. The duty list came back as the one thing to read among the beds |
| Suri, Renn and Marrow as people to talk to, the words, the notebook | One at a time, each with something only they can do |
| The list of rooms with shut doors | When there is a second room worth opening |

The breaker stays. It is the reason for the first trip.

## What it costs

- **There is little to choose.** It is a straight line of a few minutes, with one fight, in which only E is a choice. That is the price of a start in which nobody gets lost.
- **The mystery gets smaller.** Halden's log now says on the first evening that the Raiders took the crew alive. In [part 1](12-Part-1.md) that was an answer for later, so the later questions have to be rewritten.
- **Screen 8 asks a question that the game cannot answer yet.** The next storyboard has to be that answer, or the story stops there.

## How we know it works

Somebody who has never played can say after every screen what to do next, and afterwards in one sentence what happened to the forty. In the log no step takes longer than it takes to fly there.
