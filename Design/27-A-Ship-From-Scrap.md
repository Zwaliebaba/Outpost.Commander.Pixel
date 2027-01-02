# A ship from scrap

Status: 2 January 2027. **Built, and nobody has played it yet.** Stefan asked for a use for loot, so that there is something to do between the parts of the story, and chose to have all eight screens built as drawn. It came after [26-The-Courier.md](26-The-Courier.md), and since 2 January it comes before the key: the Ram has to break [a wall](29-Five-Hours.md#the-wall-as-built). So the story waits for it now. That [ice starts the workshop, once](02-Decisions.md), was decided before. The details and all numbers are chosen by Claude. How it is made is in [ADR-034](ADR/ADR-034-second-ship.md). Spoilers for part 1.

**In short:** the wreck of a Ram stands in the hangar, and you repair it with what Raiders carry. At the end you have a second ship, and you choose what goes in it: our shield, or the call sign that makes Raiders take you for one of theirs. Only Ines talks, in the same box.

![A ship from scrap, in eight screens](Images/ram-storyboard.png)

## Why

**There was no loot at all.** Raiders left parts only when you had the caller, and the caller left the game with the [simple start](22-Simple-Start.md). So coils, servos and lenses were built, and nobody could find one. After the courier nothing was left to collect.

**What we had planned is not good enough.** [20-Items-and-Trade.md](20-Items-and-Trade.md) has a workshop that makes containers, beacons and probes. Containers help you carry more parts to make more containers. Beacons and probes save you a flight, and nothing in the region is more than about ten seconds from home. None of them is something you look forward to.

**A ship is.** Building ships is in the first sentence of the brief, and the game has one ship. This also uses what is there already: the pictures of the Ram, the parts, the locker and the Warren.

## The eight screens

The drawing came first. The game differs from it in the small things below the table.

| | You see | You do |
|---|---|---|
| 1 | The wreck of a Ram in the hangar. The drone brought it | Click it |
| 2 | The four things that are missing, and who has them | Choose what to fetch first |
| 3 | One pale rock among the gray ones | Hold F: cut ice. The workshop has its fuel, for good |
| 4 | Two Raiders, and under each of them what it carries | Attack the one that has what you need |
| 5 | The engines burn. Each part you bring changes the ship in the hangar | Look at it, and go on |
| 6 | The guards are back in the Warren | Left or right, as you like, and bring the lenses home |
| 7 | The same ship twice | Choose our shield or their call sign. At home you can change it at any time |
| 8 | Two Raiders, and you between them. They fly on | Go where you like, or shoot first |

**What the game adds to the drawing:**

- **A small list of what is missing** in the corner, while you are outside. It counts what is at home and what is on board.
- **Yellow arrows to everything that is still to be found,** and an arrow home as soon as you carry something for the Ram. So *in any order* is something you see.
- **Three ships side by side** once you have chosen for the first time, and a frame around the one that flies.
- **Parts at the dock come in by themselves.** At the dock `F` opens the door, so what floated there could not be taken.

## The parts

| | Needs | From | Trips |
|---|---|---|---|
| **Fuel** | 1 ice | The pale rock, past the wreck. Hold F for three seconds | One, without a fight |
| **Engine** | 4 servos | Rams, 1 each | Two rounds of three Raiders |
| **Cooling** | 4 coils | Lurkers, 2 each | The same two rounds |
| **Eyes** | 2 lenses | The guards of the Warren | One |

- **The order is free,** and every part is fitted as soon as it is home.
- **What a Raider carries depends on its kind,** never on luck. A guard of the Warren carries 2 lenses beside that. Nobody leaves anything before you have looked at the wreck, or after it is whole.
- **Nothing is lost.** With a destroyed ship the parts float where it fell. The ice stays with you, also in the pod.
- **New Raiders and new guards come while somebody is at home,** because without that nobody could finish. Only for as long as the Ram needs something.

## The second ship

| | The Ram with our shield | The Ram with their call sign |
|---|---|---|
| **Flies** | A fifth slower, and turns a quarter slower than the Wren | The same |
| **Takes** | Hits from the front do a quarter less. Half the shield of the Wren | The same plates, and no shield |
| **Raiders** | Attack it as they attack the Wren | Ignore it until you hit one. Then that one knows, and so does every Raider within 150 units of it. They forget it when you dock |
| **Good for** | A fight you go into with the nose first | Choosing the first hit, or not fighting at all |

- **You choose the ship in the hangar,** before you leave. The Wren stays as it is, and the way of fighting does too.
- **Finds stay on the Wren.** Otherwise every find needs its own pictures for the new hull ([07](07-Ships.md#size-of-the-art)).
- **When you lose it,** it stands in the hangar again, like the Wren. Nobody collects the parts twice. That [will change](29-Five-Hours.md#next-losing-the-heavy-ship).
- **It gives a reason for the next wreck.** A Lurker in the same place, with another trait, needs no new system.

## What was measured

**The whole repair,** in the game as built: 200 simulated players who fetch everything and choose a ship. 199 of them finished. The fastest took 4 minutes, half of them less than 5:15, and nearly all less than 6:20. They lost none to two ships on the way. The one that did not finish got stuck between rocks beside the Warren, which a person would not. They never stop to look or read, so a person needs longer: we guess 10 to 15 minutes, and that is not measured.

**The two ships,** before it was built: simulated beginners in a trial version, 32 for each number, without finds, at level 2 and level 5. They fight round after round and hardly rest, so they lose more ships than a person. Only compare the numbers with each other.

| Ship | Ships lost for three Raiders destroyed | Ships lost by 32 who fight their way to the key in the Warren |
|---|---|---|
| The Wren | 0.5 to 0.6 | 2 |
| Ram with the full shield | 0.1 | 0 |
| **Ram with half the shield** | **0.5 to 0.6** | **2** |
| Ram with the call sign, no shield | 1.2 | 16 |

- **With half a shield the Ram is about as good as the Wren** in these fights. With the full shield there would be no reason to fly the Wren.
- **Three Raiders take about 65 seconds.**
- **The call sign hardly helps anywhere today.** 160 beginners slipped past the guards of the Warren in the Wren. 130 were noticed, half or more took no damage at all, and nobody lost the ship. There is nothing in the region yet that you cannot simply fly past.

## Weak points

1. **The call sign needs a place that deserves it.** That is the largest risk. Today it is a beautiful moment and no advantage. The next question of the story, *find our forty*, is where it should count: a place with too many Raiders to fight, and two ways to do it, loud in the Wren or quiet in the Ram. That has to be designed together with it.
2. **It is over after a quarter of an hour.** Asking for more parts makes it longer and not better, because it would be the same three Raiders again. More to do comes from a second wreck, or from more kinds of Raiders.
3. **Two thirds of the work is fighting the Raiders you know.** What is new is that you choose them for what they carry. If nobody cares whom they attack, this is a shopping list.
4. **A red ship between red ships can confuse.** Yours has green navigation lights, no name above it, and only a hull below it. If that is not enough, it needs a mark of its own.
5. **Keeping the courier as a second ship was rejected.** This is a second ship too, but one that you work for, and the courier still goes to Earth.
6. **It is another thing to judge.** The Warren and the courier have not been played yet, and this leans on both.
7. **The screen has a lot of yellow while you collect:** up to three arrows, a list and the box. That is the price of a free order.

## What stays away

**Metal, mass, containers and selling** (steps 2 and 4 of [20](20-Items-and-Trade.md#in-which-order)). Mass only slows the ship, so it does not make anybody leave something behind, and metal would be a toll on every recipe. They can come when there is more than one thing to build. **Beacons and probes** wait for a larger region. **The caller, the errands and the other people** stay asleep.

## How we know it works

Somebody who plays it for the first time can say why they fetched that part first, attacks a Raider for what it carries without being told, and tries both ways in screen 7.
