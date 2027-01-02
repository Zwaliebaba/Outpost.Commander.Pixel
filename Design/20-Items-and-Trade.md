# Items and trade

Status: 1 January 2027. **Decided:** items work in the full EverQuest style, with containers, mass, selling and trading between players, mass only slows the ship, a find can be traded until you have fitted it, and everything has a name that fits a spaceship. What was decided before stays: you carry four finds and use three, each find in the hold takes a quarter of the shield, and small parts have a locker of their own. **Built:** [step 1](#what-is-built), the locker with small parts. **Everything else here is proposed,** and not simulated or played. Stefan has said yes to nothing after step 1 yet. **Step 1 is asleep:** Raiders leave parts only when you have the caller, and the caller is out of the game for now. [27](27-A-Ship-From-Scrap.md) proposes another use for parts, before steps 2 and 3. The finds themselves are in [06-Finds-and-Fitting.md](06-Finds-and-Fitting.md).

## The short version

**Finds stay as they are. Everything else goes into the locker.** The locker has four racks. On a rack goes a container, and the kind of container decides how much you can bring home. What you carry has mass, and mass slows you down. At home you keep it, build with it, hand it over, or sell it to Farshield. Later you trade it with other commanders.

**The danger of this system is sorting.** EverQuest is played in windows, and we have 640 by 360 pixels. So you never move a thing from one container to another: the locker is one list, whatever stands on the racks.

**Trading comes last, and it is the expensive part.** It cannot be safe while your belongings are in a file on your own computer.

## What is built

**Step 1, in which nothing costs you anything yet.** The errand that uses it is in [11](11-Station.md#the-first-errand), and how it is made in [ADR-021](ADR/ADR-021-small-parts.md).

- **Each Raider leaves the same every time:** the first Lurker 2 coils, the Ram after it a servo, the last Ram a servo and a lens. Only for whoever hit it, and everybody gets their own.
- **One pull with F takes everything within 60 units,** and the caller with it. It takes 1.5 seconds and starts over when you are hit.
- **The locker shows itself for 4 seconds** when something goes in. I keeps it open and adds what is at home and who wants what.
- **At home it empties by itself.** When you lose the ship, it floats there as one canister. Up to four places with parts wait for you, also in the next round. With a fifth, the oldest is gone.

**Left out on purpose: the ten places, and putting something overboard.** With three kinds no place can ever run out, so the limit would be a rule that nobody meets. Both come with materials and mass in step 2. So does the question whether you leave something behind.

## The names

| EverQuest | Here | On the screen |
|---|---|---|
| Worn item | **Fitted** find, at the nose, the spine or the stern | *on the ship* |
| *No equivalent* | **Hold:** the four places for finds | *Hold, 2 of 4* |
| General inventory | **Locker:** the space for everything else | *Locker* |
| One of its 8 places | **Rack** | *Racks* |
| Bag | **Container:** a crate, an ore bin, a field crate | *Field crate* |
| Weight | **Mass** | *Mass 49 of 100* |
| Bag that reduces weight | **Field crate** | *half the mass* |
| Bank | **Storage**, at your station | *in storage* |
| Merchant | **Captain Vos**, who buys for Farshield in the **Stores** | *Farshield pays* |
| Platinum and copper | **Credits** | *Credits 212* |
| Tradeskill | **Workshop** | |
| Corpse | **Wreck** | |
| Loot | **Salvage** | |
| Trade window | **Transfer**, from ship to ship | *Transfer* |
| Bazaar | **Exchange**, at a base of Farshield | |
| *Lore:* you can have one | **Single** | *You have one* |
| *No Drop:* cannot be traded | **Registered** | *Registered to you* |
| [*Attunable*](https://everquest.allakhazam.com/wiki/eq:Item_Tags): until you have worn it | **Registers when fitted** | *Registers when you fit it* |

**Why the space is not called hull.** *Hull* is already the kind of ship, and the green bar that says how much it can still take. One word for both would make *your hull is full* good news and bad news. **Mass and not weight,** because nothing weighs anything out there, and everything still has to be pushed.

## What you can have

| Kind | Examples | Where it goes | How many | Can be traded |
|---|---|---|---|---|
| **Find** | Prow plate, Heat radiator | Hold, storage, on the ship | One registered, and one spare | Until it is fitted |
| **Material** | Metal, ice, cells | Locker, storage | Stacks of 20 | Yes |
| **Small part** | Coil, servo, lens | Locker, storage | Stacks of 20 | Yes |
| **Made thing** | Beacon, probe | Locker, storage | Stacks of 5 | Yes |
| **Container** | Crate, ore bin, field crate | On a rack, or in storage | As many as you like | Yes, when empty |
| **Relic** | One for each new hull ([07](07-Ships.md)) | Kept with the story, takes no place | Single | No, registered |
| **Thing of the story** | Breaker, caller, Halden's card | Takes no place, is never lost | Single | No, registered |

**This answers two open questions.** Materials and small parts are not the same thing, but they live in the same locker under the same rules. And a crate of metal no longer costs a place in the hold.

### The first six kinds

Few on purpose. **Each has at least two uses besides selling.**

| | Mass | Comes from | Wanted for |
|---|---|---|---|
| **Metal** | 4 | Wrecks, asteroids | Containers, repairs of the station, the front |
| **Ice** | 3 | Large asteroids | The fuel of the workshop, once (decided); air for more people |
| **Cells** | 1 | Wrecks that still have power | Beacons, the lamps in new rooms |
| **Coil** | 1 | Lurkers, which have to stay cold | Field crates, probes, Marrow's still ([12](12-Part-1.md)) |
| **Servo** | 2 | Rams, which carry heavy plates | Ore bins, shut doors |
| **Lens** | 1 | The last and strongest Ram of a round | Beacons, probes |

Which Raider you fight decides what you get. So you can choose whom to attack for what it carries, and the window of a selected Raider can say so.

## The locker

![The locker in flight](Images/study-items-locker.png)

*A study, drawn over an older picture of the fight.*

- **Four racks on the Wren.** A bare rack takes one stack. Other hulls can have more, and the Mule is the obvious one.
- **The containers decide how many places there are.** What is in which one, nobody has to know. The game puts metal and ice into the ore bin, and what weighs most into the field crate.
- **You choose the containers at home,** in the same way as finds: free, and as often as you like.

| Container | Places | | How you get it |
|---|---|---|---|
| **Crate** | 4, for everything | You begin with two | Bought |
| **Ore bin** | 6, only for metal and ice | For a trip to the asteroids | Made: 5 metal and a servo |
| **Field crate** | 4, for everything | What is inside counts for half its mass | Made: 4 metal and 3 coils |

**So the racks are a second choice before you leave,** next to the three finds. Two crates and two bare racks are ten places. Four field crates are sixteen, and carry twice the mass. In EverQuest [such bags](https://wiki.project1999.com/Bags) are treasures, and here the field crate is the first thing worth saving parts for.

**In flight there is almost nothing to do:**

- **Hold F** once, and the cable takes everything of yours that floats within reach. Not one piece at a time.
- **I opens the list,** and the fight goes on behind it. In flight you can only look, and put a stack overboard.
- **If it does not fit,** it stays where it is, and the screen says what is full: the places or the mass.

## Mass

**25 mass slow the ship as much as one find in the hold.** At 100 the locker is full.

| Load | 0 | 25 | 50 | 75 | 100 |
|---|---|---|---|---|---|
| Top speed | 170 | 155 | 140 | 120 | 100 |

Finds count as 25 each in this table, and the ship never gets slower than 100. The burst never gets weaker, as now.

**Mass and places each limit something else.** Twenty-five pieces of metal are two stacks, and the mass is full. Small parts weigh almost nothing, and there the places run out first. If one of the two never stops anybody, it should go.

**The honest problem: slower is hardly a price.** In EverQuest [too much weight slows you until you cannot move](https://eqlwiki.com/Weight), and something is always behind you there. Here a ship with the speed of four finds, and *no shield at all*, was home at least 98% of the time in 60 flights ([06](06-Finds-and-Fitting.md#the-hold)). A full locker gives the same speed and leaves you the whole shield. What it costs is time: the wreck is about 1,490 units from the dock, so at top speed that is 15 seconds instead of 9.

**It stays that way (decided):** mass only slows, as in EverQuest. Rejected: being seen from farther away, which was our advice, and paying with the shield.

**So the places have to do the choosing,** and mass decides how long the way home takes. It counts for more as the way gets longer, and in a region of its own size it may be a real price. Until then few will leave something behind because of its mass, and that is fine.

**With four finds on board, mass costs nothing more,** because that ship is already as slow as it gets. It also has no shield. We accept that.

## At home: the Stores

![The Stores, with racks, storage and the quartermaster](Images/study-items-stores.png)

*A study. The numbers in it are examples.*

The station already has a room with this name. It opens with Halden's card, and the workshop comes there. The locker, storage, the workshop and selling all belong in it. Finds stay in the hangar.

- **When you dock, the locker empties by itself** into storage, like the hold. Storage has no limit. EverQuest's bank has [16 places to start](https://www.eqprogression.com/everquest-inventory-windows-guide), and that makes you throw things away, which is not fun here.
- **For each kind you say once how many to keep.** What is above that is *spare*. One key sells everything spare. The game sets the number first, from what open recipes and errands ask for.
- **Packing is for made things only.** What you packed last time is packed again.

**The test:** from the dock back into space in three keys, when nothing is new. And less than one minute in the Stores for a trip of fifteen minutes.

## Selling

**Captain Vos buys for Farshield.** She comes with the supply ship in question 2 of [part 1](12-Part-1.md#2-who-had-our-card), so before that nothing can be sold. That is late enough to know what you would rather keep.

| | EverQuest | Here |
|---|---|---|
| Who buys | [Every merchant, and the price depends on your charisma and standing](https://wiki.project1999.com/Vendor) | One person, at one fixed price for each kind |
| What is for sale | A fixed stock, and what others sold there | Crates, and a few parts at four times what she pays |
| Money | Has [weight](https://wiki.project1999.com/Dumbledorf's_Norrath_in_a_Nutshell:_A_Beginner's_Guide) | Has no mass |

- **A supply ship can pay only so much,** 300 credits to begin with, and the next one comes after three expeditions. Without a limit the best way to play is to repeat the easiest fight, and that is what the [vision](01-Vision.md#where-this-choice-is-weak) warns of.
- **Never for sale:** finds, hulls, field crates, and whatever opens a door. What is necessary stays free, such as repairs of the Wren.
- **Credits buy time and comfort.** A missing coil, a second crate, a fee at the Exchange.
- **The strangers of part 2 know no prices.** They exchange one thing for one thing ([13](13-Part-2.md#8-who-lives-here)). That makes them different from home, so it stays.

## Making things

The workshop is a later step in the [plan](18-Plan.md#what-could-come-next), and only its rules belong here. **Making never fails.** Two recipes always want the same part, so that there is something to decide: a field crate and a probe both want coils, and beacons and probes both want lenses. **No recipe asks for more than one good trip brings home.**

**Nothing that is made changes the fight.** The fight is settled. A beacon marks a place for you and for others, and a probe tells one trait of a signal from far away. Both are for looking around, which is the fun that comes first. A find stays the only thing that changes your ship.

## When you lose the ship

- **The whole locker floats as one canister** beside your finds, and one pull of the cable takes it in.
- **The last three canisters wait for you,** each where you lost the ship. With a fourth, the oldest is gone. Finds are never lost, as before. In EverQuest a body [stays for seven days](https://wiki.project1999.com/Corpse). A real clock punishes whoever has a busy week, so we count ships.
- **Nobody else can empty it.** The same holds for everything you put overboard: only you see it. So there is exactly one way for something to change owner, and that is the transfer.
- **The containers themselves come home with the new Wren.** Losing them would mean fetching your parts with nothing to put them in.

## Trading

![A transfer in which the other one just changed the offer](Images/study-items-transfer.png)

**Transfer: two ships beside each other.** Select a friend within 60 units, hold F, and both see both sides.

- **Every change takes away both marks,** shows what it was before, and blocks the key for two seconds. In EverQuest a player has to [check the window before accepting](https://wiki.project1999.com/Dumbledorf's_Norrath_in_a_Nutshell:_A_Beginner's_Guide). Here the window does it for them.
- **When both marks are on, everything changes hands at once,** or nothing does.
- **A hit closes it.** Nothing has changed hands then.
- **It only takes what fits** in the places and the mass of the other one.

**Exchange: you leave something at a base and somebody buys it while you are away.** In EverQuest players made their own market [in a tunnel](https://wiki.project1999.com/East_Commonlands), and a [zone with traders](https://everquest.allakhazam.com/db/quest.html?quest=5977) came later. The same order fits here. The Exchange is worth building when hundreds play, and is empty before that. Three rules for it:

- **It shows only what lies at that base,** not in the whole universe. Then carrying something from one region to another is worth a trip.
- **You can use it from your own station,** so that it does not bring the one crowd of [09](09-Shared-Universe.md#five-hundred-commanders-in-one-place) to one dock.
- **A tenth of the price disappears.** Credits come into the game every day, and something has to take them out.

### Finds in a trade

**A find can be traded until you put it on your ship (decided).** From then on it is registered to you for good. Rejected: finds never, which was our advice, and everything always. What follows is proposed.

- **Each commander finds each kind once, ever.** Now the wreck holds everything that you do not own. With trading that is a machine: take the plate, give it away, and the wreck has another. So what you gave away does not come back. You can only get one from somebody else.
- **You can have one registered and one spare of a kind.** Whoever fits a friend's plate still has their own in the wreck, and can pass that one on. There are never more plates than commanders who found one.
- **In a transfer a find goes from hold to hold.** It needs a free place there, and takes a quarter of the shield of whoever gets it. A spare one in storage you first take along in the hold.
- **Before you put one on, the hangar says that it can no longer be given away.**
- **Finds are not for sale on the Exchange.** Only from ship to ship, from somebody you met. Blizzard closed the auction house of Diablo III because [it undermined the core of the game: kill monsters to get cool loot](https://news.blizzard.com/en-us/article/10974978/diablo-iii-auction-house-update). Ours is going out to look.

**What it costs:** a friend can hand a new commander four finds on the first evening, and the wreck is then only for whoever wants to look. And everybody can find all of them, so a spare find is a present more than something to trade.

**The reason to trade** has to come from the rest, and two things have to give it:

- **Regions differ in what they have,** so a commander from the ice and one from the wrecks have something for each other.
- **The front asks for supplies.** After the story all commanders push it together (decided). Each can bring what they have, and it never has enough. This is also what keeps collecting alive when your own station is finished.

**No real money, ever.** Not for credits and not for things. That changes the law that applies, the cheating and the reason to play, all at once.

## What trading needs before it is safe

**Today it cannot be.** Your belongings are in `commander.json` in your own folder. Copy the file, give everything to a friend, put the copy back, and everything exists twice. No check in the game can see that. So until the servers keep belongings there is no trade, also not among friends, because what is made that way would stay.

Even then it is hard. EverQuest had [an exploit that copied platinum and materials in 2023](https://mmos.com/news/everquest-players-complain-about-duping-exploit), 24 years after it came out. It was repaired, and the players complained that the damage to the economy was not.

| Needed | Why |
|---|---|
| **Accounts, and a client that checks the server** | Otherwise nobody owns anything. Step 2 in [19](19-Servers.md#in-which-order) |
| **The server decides everything.** The client only says *I want to give six coils* | A changed client can ask for anything |
| **One transaction for both sides** | Written as two steps, a crash in between makes two or none |
| **Everything the two carry is written with it** | What you picked up a minute ago is not in the storage yet. Without this, a crash after the trade gives you the old locker back |
| **The number of the server that owns the commander is checked in the same transaction** | A server that hung for a moment could still give away what another one already gave ([19](19-Servers.md#going-from-one-region-to-another)) |
| **Every trade has a number of its own** | A message that arrives twice must not count twice |
| **A ledger that is only added to:** what, how many, from whom, to whom, why | To find out what happened, and to take it back |
| **A daily count:** everything made, minus everything used, is everything there is | A copy shows up the next day, not after a month |
| **A backup is put back for everybody or for nobody** | Putting back one commander copies whatever they gave away |

**One thing makes it easier:** a region runs whole on one server, and two ships in a transfer are always in the same region. So a trade never has to be agreed between two servers. The Exchange works in the storage alone.

**Two kinds of record.** Metal is a number for each commander. Whatever is single or has a maker is a row of its own, with one owner and one place, so it cannot be in two places.

**What no transaction solves:** people who cheat each other with words, sell credits for money outside the game, or let a program play for them. That takes rules, a way to report somebody, and a person who reads the reports. This is a cost for as long as the game exists, and the best reason to wait with the Exchange.

## Where it clashed with earlier choices

| Earlier | Full EverQuest style | How this design solves it |
|---|---|---|
| Hold for four finds, paid in shield (decided) | Bags for everything | Two spaces. The hold is for finds and the locker for the rest |
| Small parts cost no shield (decided) | Weight is the brake | Mass only slows (decided), and the places in the locker are the real limit |
| Everybody gets their own find (decided) | Everything can be traded | A find can be traded until it is fitted (decided). Each commander finds each kind once |
| No junk: nothing exists only to be sold (proposed) | Bags full of things to sell | The rule stays, and selling is the last of several uses |
| No shop and no prices (proposed) | Merchants | **This one goes.** One buyer at home. The strangers keep their way |
| Change finds only at home (decided) | Swap almost everywhere | Stays. It also holds for containers |
| No recipe asks for repeating what you can do already (proposed) | Tradeskills are mostly that | Stays. The front takes what is left over |
| Nothing may need a party (proposed) | Some things you get only from others | Stays. Trading saves time and opens nothing |

## On the screen

Everything above fits in the small alphabet, as the three pictures show. They were drawn with the letters of the game at 640 by 360. Four rules keep it pleasant:

1. **Lists and never a grid of icons.** A name and a number can be read at five pixels. An icon that small cannot, and every kind would need one.
2. **No dragging.** Everything works with up, down and one key.
3. **One thing at a time has an explanation,** in the panel on the right, as in the hangar.
4. **About twenty lines are the limit of a list.** That is some sixteen kinds with their headings. So a new kind has to replace one, or earn a second page. This is the real limit on how much EverQuest fits here, and we think it is a good one.

**While you fly, the locker covers 14% of the picture,** and only when you ask for it.

## In which order

Each step is one playtest, and each is useful when the next one never comes.

| Step | What | You play to find out |
|---|---|---|
| **1. Things with a number.** *Built* | The locker without containers. Coils, servos and lenses from Raiders, one pull of the cable, the list on I, and the first errand | Do you look at what a Raider left, or only press F? |
| **2. Mass and containers** | Metal and ice, ten places, mass, the racks, the Stores. First simulated, as with the finds | Did you ever leave something behind, or choose another container? |
| **3. The workshop** | Ore bin, field crate, beacon and probe | Did you save a part instead of using it? |
| **4. Selling** | Captain Vos, credits, *keep* and *spare* | Did you think about selling something, or only press S? |
| **5. Transfer** | After accounts and storage on a server (step 2 of [19](19-Servers.md#in-which-order)). Then 10,000 trades by simulated players, with servers switched off in the middle, and the count still right | Did somebody give something away, and why? |
| **6. The front and the Exchange** | When there are hundreds of players | Is there something you go and get because somebody else needs it? |

**Steps 1 to 4 need no server.** Step 5 is where it gets expensive. If after step 3 nobody ever hesitates over a part, stop there: trading things that nobody wants does not make them wanted.

**What it asks of the code.** A find keeps its one state ([ADR-018](ADR/ADR-018-finds-storage-and-hangar.md)) until step 5. A spare one, and whether you ever found a kind, do not fit in that list, so trading finds needs a new decision there. Beside it stands a list of kinds with numbers, in its own class ([ADR-021](ADR/ADR-021-small-parts.md)). Everything now goes in pictures of at most 1,100 bytes, 40 times a second, that are never sent again ([ADR-007](ADR/ADR-007-two-ships-over-a-network.md)). A locker of 24 places fits, at about 50 bytes. Storage and a transfer do not belong there: they need messages that are sure to arrive, and those do not exist yet.

## Weak points

- **Mass has little weight.** It costs seconds and no danger, so a field crate is worth less than it sounds.
- **It is a second game beside the first.** Flying and fighting are what was tested and liked. Every hour in the Stores is one without them.
- **It may bring in the collecting for its own sake** that the vision wants to keep small. The supply ship's limit and small recipes work against that. They are also what somebody who loves EverQuest will call stingy.
- **One list is not what EverQuest players know.** Part of them likes to arrange their bags. Here that pleasure is gone, for the sake of the screen.
- **The reason to trade is thin,** because everybody can find everything. The front has to carry it, and the front is not designed yet.
- **Trading with three people online is giving presents.** That is fine, and it is not an economy.
- **All numbers are first guesses,** except the speeds and the flights home, which were measured for finds.

**What would prove it wrong:** you press F and S and never look at the list. Then the locker is only a slower way to get credits.
