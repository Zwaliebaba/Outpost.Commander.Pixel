# Finds and fitting

Status: 31 December 2026. **Decided:** you carry four finds and use three, one each on the nose, the spine and the stern, changed only at home. Each find in the hold takes a quarter of the shield. Ordinary Raiders leave small parts, which go into a locker of their own. **Built:** the hold, storage, the hangar and six finds in one wreck. **Proposed:** which finds there are, the other numbers, three more finds, and where finds come from later.

## The short version

**You carry up to four finds, keep all of them at the outpost, and use three.** Every place on the ship asks for a choice. What stops you from taking everything is your shield, and what makes it dangerous is staying: every find that you take is heard. A level makes you stronger, a find makes you different.

## The hold

| Finds on board | Top speed | Shield | Faster than | Fights as if you were, at level 5 |
|---|---|---|---|---|
| 0 | 170 | All of it | Everything | Your own level |
| 1 | 155 | Three quarters | Everything | 0.6 level lower |
| 2 | 140 | Half | Everything, a Lurker only just | 1.2 lower |
| 3 | 120 | A quarter | A Ram, not a Lurker | 2.0 lower |
| 4 | 100 | None | Nothing | 2.9 lower |

- **Every find takes one space.** Things that belong to the story take none.
- **To take one,** stop beside it and hold F for 2.5 seconds. A hit makes the crew start over.
- **G drops the last one you took**, at once, and that part of the shield can fill again. It floats there until you fetch it.
- **The burst stays as strong as ever**, so a marked attack can always be avoided.

![Two finds on board, and the Lurker that heard the first](Images/hold-test.png)

**Why the shield and not only the speed.** A simulated ship flew from the wreck to the dock 60 times with each load, without shooting or bursting, with up to all three Raiders beside it. It was home at least 98% of the time, also with four finds. A Ram charges at the place where you were, so whoever keeps flying is not hit, and in a fight the lower speed cost only 0.1 level. The shield is always on the screen, and it matters when you have to fight.

## Every find is heard

**Built.** The near wreck holds six finds, which is more than you can carry, so you always leave something behind. No Raider is there until you take something.

| You take | What comes | To take the next one you must beat it. The newcomer wins, loaded |
|---|---|---|
| The first | A Lurker of your own level | Every time |
| The second | A Ram, two levels above you | Every time, with a third of the hull left |
| The third | A Ram, four levels above you | 2% |
| The fourth | Nothing new. If you got this far, you earned it | |

**Only right after the first evening the Raiders are weaker:** the Lurker came to the outpost already, so the first find brings a Ram of your own level and the second a Ram two levels above you. You have only just learned to fight ([22-Simple-Start.md](22-Simple-Start.md#the-first-trip)).

**That makes G a decision.** Drop the load, let your shield fill, fight the third Raider at full strength and fetch everything again: then the newcomer wins 52%. Or go home with three. Nobody has to explain that choice.

The next find is on board 4.2 and 8.2 seconds after the first, for somebody who hurries. The Raider that heard it is within 250 units after 2.4 and about 6 seconds. Whoever hurries and never fights brings home one, two or three finds every time. With four, half of the ships are lost.

The third Raider keeps the round open: whoever goes home with two finds has met two Raiders, and the last one comes with the third find, now or on the next trip. When nothing is left to take, all three wait at their posts. After the last one it is quiet until you go into the station. [New Raiders come while you are inside](11-Station.md).

## At home

![The hangar in the game, with the large parts that the ship had until 1 January](Images/hangar-test.png)

- **At the dock** hold F to go inside, and everything in the hold goes into storage at once. Storage has no limit and is safe.
- **The hangar** is a room of the [station](11-Station.md). When you bring something home, you first see what it is and that it is safe, and a click opens the hangar. H opens it at any time. It compares the ship with and without the selected find in numbers, and says in words what a find is good and bad for.
- **Changing is free and takes no time,** as often as you like, but only here. What you put on before you leave is the decision.
- **A find that you do not have shows as *Not found yet*** under its place. You see that there is more, and not what it is.
- **You see what is fitted on the hull (decided),** in flight and in the hangar. The parts are small, follow the shape of the hull and mostly use its colors: a glass tip for the scanner, a gray sleeve on the nose for the plate, two barrels beside the nose, slats on the engines with one red line for the radiator, a blue ring around each engine for the shield, and a third nozzle for the burner.
- **No menu in flight.** The hold is a short list on the screen, and G is the only thing you can do with it.

**When you lose the ship,** what was on it and in its hold floats where it fell. So you can put something else on the new Wren and go back. It also makes you think twice about taking your best three into a hard fight. The rest of losing a ship is in [08-Expeditions-and-Loss.md](08-Expeditions-and-Loss.md).

**When you close the game,** what is at home or on the ship is kept by the server. What floats or is in the hold lies in the wreck again the next time. Nothing is lost for good, and closing the game is no way to escape with a full hold. How it is made is in [ADR-018](ADR/ADR-018-finds-storage-and-hangar.md).

## The six finds

**Built.** No find needs another key. They change how the ship, the cannon, the Vent or the shield behaves.

| Place | Find | Gives | Costs |
|---|---|---|---|
| **Nose** | **Focused scanner** | Finds ships up to 620 units ahead, within 23 degrees of the nose, however cold. Behind a rock it shows which rock | The cannon moves aside and loads a quarter slower |
| | **Prow plate** | Hits from the front, within 52 degrees of the nose, do 15% less | You turn a quarter slower |
| | **Short cannon** | The cannon does 40% more | It reaches 140 units instead of 250 |
| **Spine** | **Heat radiator** | Cools half as fast again while firing and 70% faster at rest, and the cannon fires every 0.8 seconds instead of every second | You are seen from a third farther away |
| | **Deep shield** | The shield holds 40 more | It no longer fills by itself. Only Vent fills it, or the dock |
| **Stern** | **Afterburner** | Top speed is a quarter higher | W makes heat, 5 a second |

**What they are worth, in levels:** how much stronger a Raider can be before the newcomer loses half the fights. 60 fights for each difference in level.

| | Level 1 | Level 5 | Level 20 | Wins with only the automatic attack, same level |
|---|---|---|---|---|
| Nothing fitted | 0 | 0 | 0 | 38 to 48% |
| Focused scanner | −0.1 | −0.4 | −0.2 | 12 to 35% |
| Prow plate | +0.6 | +0.6 | +0.7 | 97 to 100% |
| Short cannon | +0.2 | 0 | +0.1 | 100% |
| Heat radiator | +0.1 | 0 | +0.4 | 78 to 100% |
| Deep shield | +0.4 | +0.3 | +0.5 | 0 to 2% |
| Afterburner | 0 | −0.2 | +0.2 | 18 to 30% |
| Best set of three | +1.0 | +0.9 | +1.5 | |
| One, two, three, four in the hold | −0.3, −1.0, −1.6, −2.1 | −0.6, −1.2, −2.0, −2.9 | −0.6, −1.1, −1.5, −2.9 | |

**The Deep shield is a trap for whoever never presses 4.** The screen says so before you put it on. It adds 40 and does not double the shield, because together with a high Shields skill that was worth 1.2 levels alone.

## Three more finds

**The Heat store is built** and lies in the stores of the station ([23](23-Where-To.md#as-built)). With it everything cools 40% slower instead of half as fast, and it wins at most 7 of 100 fights more than an empty ship. **The other two are proposed.** Each place then has three. Since 2 January it has a use outside fights: with it nobody sees how hot [towing](26-The-Courier.md#what-the-tow-teaches) makes the ship. These numbers come from an earlier simulation at level 5, where differences below 0.2 are noise.

| Place | Find | Gives | Costs | Worth |
|---|---|---|---|---|
| **Spine** | **Heat store** | Raiders see you as cold until you are hot | You cool half as fast | +0.2 |
| **Stern** | **Decoy** | A burst leaves a hot spot behind that Raiders aim at | The burst costs twice as much heat | Not measured |
| | **Side racks** | Room for two more finds, which take no shield | The speed of four finds, and the stern is full | Nothing in a fight |

The Heat store does nothing for whoever only lets the cannon fire: that wins 14 of 100 fights one level up, against 16 without it. Some combinations will matter without being explained. The Heat store keeps you hot enough for a large Vent, and only Vent fills the Deep shield, but both want the spine. Side racks and an empty nose make a freighter that has to run.

## The rules that keep finds and levels apart

| | Levels and skills | Finds |
|---|---|---|
| What they do | Make you stronger | Make you different |
| How you get them | By fighting and practicing | By looking, and by daring to stay |
| Can you lose them | Never | Only what you took with you, and you can fetch it |
| Do they have a number | Yes | No. There is no Prow plate II |

1. **One find is worth at most one level, and the best three together at most two.** Taking a find off the shelf must never cost more than half a level.
2. **A find changes the ship, never a skill or its limit,** so it does not speed up practice.
3. **The odds in the window count your finds and your hold.** A Raider that is an *Even fight* with an empty hold can be *Leave now* with a full one, and you see that before you take the next find. They still use values that were measured before the finds were built. Those are within 0.5 level of the table above.
4. **Whatever happens to the ship, every find is in storage, on the ship, in the hold or in space.** Never gone, and never twice.

## Small parts

**Decided and built.** Ordinary Raiders leave small parts. They go into a separate locker, take nothing from your shield, and cannot be put on the ship. They repair the [second ship](27-A-Ship-From-Scrap.md), and the [first errand](11-Station.md#the-first-errand) wants them too when the caller is back.

There are three: coils, servos and lenses. Proposed for later: few kinds, and each wanted by a person or a recipe. Nothing exists only to be sold. The locker, the kinds and everything else that is not a find are in [20-Items-and-Trade.md](20-Items-and-Trade.md).

## Where finds come from later

*Proposed.*

- **A second wreck, farther away,** with the three other finds.
- **The signal tells what is there,** once you can read it. A radiator is warm, a scanner pulses, a plate is cold metal. So looking closer gets a second use: choosing where to go.
- **You always find all nine.** No luck. Everybody gets their own find (decided). Once there is trading, a find can be given away until it was fitted ([20](20-Items-and-Trade.md#finds-in-a-trade), decided, not built).
- **Some Raiders carry one:** one that stands above you, and whose window says that it carries something.
- **The flanks and the belly of the Wren stay closed,** so that other hulls can open them. What else can be fitted later, and taking a find apart for its blueprint, is in [07-Ships.md](07-Ships.md).

## What comes from EverQuest

| | EverQuest | Here |
|---|---|---|
| Carrying | Bags of [up to 10 items each](https://wiki.project1999.com/Bags). Weight is the brake | A hold for four finds. Your shield is the brake |
| Keeping | A bank | Storage at the outpost, without a limit |
| Using | One item for each place on your body | One find for each place on the ship |
| Changing | Spells: [8 ready out of a whole book](https://almarsguides.com/eq/general/spells.php) | Three, changed at home |
| Everything else | Bags, weight, merchants, trade | A locker beside the hold ([20](20-Items-and-Trade.md), not built). In the hold is no junk: whatever takes room there is a find you can use |

## Weak points

- **After the last find, collecting stops.** Six or nine finds are about one evening. More hulls and more regions have to bring more, and each find is made by hand.
- **There is a best set for a hard fight:** Prow plate and Deep shield. Whoever only fights will settle on it. The others need reasons outside the fight, such as cold Raiders that lie waiting, long ways home and more to carry. If those are missing, the choice is a false one.
- **The Focused scanner is the weakest find,** also in the hangar, where the numbers only show what it costs. What it gives is a cold Raider seen in time. If nobody ever puts it on, it needs more than a sentence.
- **A shield that carries your cargo needs an explanation.** The proposed one is that the hold is a field and not a room, and takes its power from the same place. If players do not believe that, the rule feels arbitrary.
- **Fleeing is always safe.** Whoever goes home after two finds never feels the danger. That is allowed, but if everybody does it, the third one has to be worth more, or a Raider has to learn to cut off your way. The second changes the fight, so it is not the first thing to try.
- **Three checks are not met.** When a find is added or changed: no find is worth more than one level or less than minus half a level, and no set more than two. Each find in the hold costs 0.3 to 0.9 levels, and a full hold 2 to 3. With only the automatic attack no find but the Deep shield, the Heat store and the Focused scanner wins fewer than 30% at the same level. The Raider that a find brings is at the wreck before the next find is on board. The cannon can fire 75% of the time with every set. All of that holds, except: the Afterburner makes the automatic attack alone win 18 to 30% instead of at least 30%, because its heat slows the cannon. A few odd sets, such as Short cannon with Deep shield and Afterburner, cost 0.4 to 0.6 levels. And at level 20 the fourth find in the hold costs 1.4 levels where at most 0.9 was planned. They punish a choice that nobody has to make.
- **Not measured:** being seen or not, the network delay, and whether a person ever hesitates. The simulation says that a find is fair, not that it is fun.

**What would prove it wrong:** you always take everything, or you put on three finds once and never open the hangar again.

## Considered

| Idea | Why not |
|---|---|
| Room for one find, and swapping it for another | You could not collect. Stefan asked to carry many and use a few |
| A ship that only gets slower with every find | Hardly matters, see the measurement above |
| Finds with levels, such as Prow plate II | A second ladder beside the levels |
| Only wrecks hold something, and Raiders leave nothing | Stefan chose small parts |
