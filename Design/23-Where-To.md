# Where to?

Status: 1 January 2027. **Decided by Stefan: built as drawn, all eight screens together.** He rejected building only the chase first. It continues the story after [the simple start](22-Simple-Start.md) and replaces question 2 in [12-Part-1.md](12-Part-1.md#2-who-had-our-card) as the next thing to build. Since 2 January a [wall](29-Five-Hours.md#the-wall-as-built) stands between both ways and the key, and only the second ship breaks it. The numbers below are from before that. Spoilers for part 1.

**In short:** you hurt a Raider, let it run, and follow it to where the Raiders hide. There you choose one of two ways in, and bring the key of Commander Halden home. It opens a door, and behind it stands the next question. Only Ines talks, in the same box, with one action at a time.

![The next part in eight screens](Images/where-to-storyboard.png)

## Why

After the last find Stefan asked: "there is nothing else to do, is that correct?" The start ends with the question *where to?*, and the game had no answer. The start also has nothing to choose, and this part gives a choice back.

## The eight screens

| | You see | You do |
|---|---|---|
| 1 | The first find is on the ship. An arrow points to the Raiders | Fly there |
| 2 | The two that patrol near home | Attack one of them, whichever you like |
| 3 | It is badly hurt and runs | Stop shooting, and follow it |
| 4 | A knot of rocks, the Warren, with two ways in | Choose left or right |
| 5 left | Wide open, and a Ram on its round | Fight it, or wait for a gap |
| 5 right | Narrow and dark, and a Lurker that waits | Fly slowly, or strike first |
| 6 | Halden's key, which the Raiders stole | Hold F: take it. Then the arrow points home |
| 7 | The stores open. The racks are empty, except for one find | Click the list on the wall |
| 8 | The ships that left on the last day. A courier never came back | The next question: *find that ship*, which is [question 3](12-Part-1.md#3-did-anybody-know) |

## What is different from question 2

| Question 2 | Here | Why |
|---|---|---|
| Listening to Raiders answers *where to?* | Following one does | It needs no caller and no new person, and it is something you do |
| An access card | A key | The card looked like a phone in the first drawing of the start |
| The supply ship, Captain Vos, Pim, ice, errands | Later, one at a time | Taking away is what made the start clear |

## As built

The numbers and the new find are ours, and Stefan has not judged them yet.

**Letting one go.** Below 40% of its hull a Raider of the patrol runs for home instead of to a friend. It flies 125 units a second, stops burning, and never turns back. Whoever keeps shooting follows it all the same, and sees the Warren that way. Simulated beginners need 1.5 to 4 seconds to read what Ines says and then press 1:

| Level | The first one that runs gets away | Ends well |
|---|---|---|
| 1 | 189 of 200 | All |
| 3 | 196 of 200 | All |
| 5 | 139 of 200 | All |

So the attack does not stop by itself. When both of the patrol are destroyed, two others come after 12 seconds, without a visit to the station.

**The Warren** lies 940 units from home, above it on the screen. It is there from the start for everybody, and whoever finds it alone skips the chase. Both ways end at the key. The left one is 170 units wide, the right one 68. A guard that is destroyed stays away until the ship has been in the station.

| Way in | Habit | Damage to shield and hull together, middle value |
|---|---|---|
| Both | Fights the guards | 65 to 78% |
| Both | Slips past them | 21 to 26% |

All 720 simulated journeys brought the key home, in 38 to 77 seconds. Of each group of 60, 0 to 5 lost their ship on the way. **The two ways hardly differ in danger,** so for now the choice is one of taste.

**On a bad connection** (100 ms, 10 of 100 messages lost) 12 of 12 who slipped past brought the key home, at most 10 seconds after they saw the Warren. That works because the game shows your own ship where it is now. Who flew by the late picture of the server got stuck and lost up to seven ships.

**Only the key floats there.** Five crates with lamps lay around it, as scenery. They looked like the parts that a Raider leaves, and Stefan tried to get at them. He chose to remove them (2 January 2027). So the place looks emptier, and it has no red light of its own any more.

**The key is never lost.** With a destroyed ship it jumps home in the pod.

**The find in the stores** is the [Heat store](06-Finds-and-Fitting.md#three-more-finds). It fits what the right way teaches: who stays cold is not seen. It wins at most 7 of 100 fights more than an empty ship.

## Weak points

- **With friends** the region has only three Raiders. While one of you looks for the Warren no patrol comes, so everybody who still hunted it learns the way at that moment.
- **Ships no longer squeeze between two rocks** that stand closer together than they are wide. That was needed here, and holds everywhere ([ADR-030](ADR/ADR-030-warren.md)).

## How we know it works

Somebody who plays it for the first time follows the Raider without being told twice, can say why they went left or right, and asks afterwards what happened to the courier.
