# Plan

Status: 1 January 2027. **The order below is proposed,** except where it says decided. This document says what is in the game, what could come next, what is open, and which ideas wait.

## What is in the game

One region, for up to four commanders over a network: a dark station, a wreck with its breaker and six finds, 72 rocks, and three Raiders in each round.

| Part | Built | Stefan's verdict |
|---|---|---|
| Flying and the one fight | [03](03-Flying-and-Fighting.md) | **Settled** |
| Raiders that call each other, and a camp of two | [04](04-Raiders-and-Tactics.md#choosing-your-fight) | Waits to be played |
| Two ships over a network, with adjustable delay | [17](17-Playing-and-Testing.md#two-ships-over-a-network) | A fight still feels good with 100 ms of delay. Two commanders together wait to be played |
| A server program without a window | [17](17-Playing-and-Testing.md#two-ships-over-a-network), [24](24-Client-and-Server.md) | Nothing to see: the game plays as before |
| Levels 1 to 5, six skills, Raiders with levels | [05](05-Levels-and-Skills.md) | Waits to be played |
| Carry four finds, use three, six finds | [06](06-Finds-and-Fitting.md) | Waits to be played |
| The first evening at the station, in eight screens | [22](22-Simple-Start.md), [11](11-Station.md) | The two versions before it were not clear. He played this one and asked for four things, which are built and wait to be played |
| The way to the Warren, left or right, and the key of the stores | [23](23-Where-To.md) | Built, and waits to be played |
| The courier: find it, tow it home, and send it to Earth | [26](26-The-Courier.md) | Built, and waits to be played |
| A wall before the key that only the second ship breaks, with the repair before the key | [29](29-Five-Hours.md#the-wall-as-built) | Built, and waits to be played |
| A second ship, repaired with parts of Raiders | [27](27-A-Ship-From-Scrap.md) | Built, and waits to be played |
| Small parts from Raiders, and the locker | [20](20-Items-and-Trade.md#what-is-built) | Waits to be played, with the second ship. The [first errand](11-Station.md#the-first-errand) is asleep |
| The escape pod that you steer until it jumps home | [08](08-Expeditions-and-Loss.md#when-the-ship-is-destroyed) | Waits to be played |
| A universe of int64 sectors, with one region in it | [ADR-020](ADR/ADR-020-sectors.md) | Nothing to see: the game plays as before |
| The universe map on M, with one region on it | [25](25-Universe-Map.md) | He chose the drawing. Waits to be played |
| Two alphabets, and placeholder sounds | [15](15-Look-and-Interface.md) | The alphabets are decided. Nobody has judged the sounds by ear |

**Decided and not built:** the officer who decides what E does, your own name and portrait, levels that belong to a region, traces of other commanders, the quiet patches, aids for difficulty, the frontier, and the story from question 2 on.

## What could come next

Every step is one playtest. What to look for is in [17-Playing-and-Testing.md](17-Playing-and-Testing.md#what-to-ask-while-playing).

| Step | What | You play to find out |
|---|---|---|
| **1. Play what is there** | Eight parts wait for a verdict, and the next steps lean on them | Is it fun beyond a fight? |
| **2. The Warren** *(question 2 of [part 1](12-Part-1.md#2-who-had-our-card))* | The place itself is built, in a simpler story ([23](23-Where-To.md)). Still to come: its own levels, and Raiders that come back. That they [call each other](04-Raiders-and-Tactics.md#choosing-your-fight) is built already. The supply ship that follows you, Captain Vos and Pim, and Halden's card | Do you wait and plan before you press 1? Do you go deeper than you had to? |
| **3. More ways** | What levels open, the scanner and salvage skills, the far wreck with three more finds, signals that tell what is there | Do you fit the ship for what you expect? |
| **4. Together** | Threat by heat, selecting what a friend selected, shield for a friend, short calls, and the lowered veteran ([09](09-Shared-Universe.md#doing-something-for-each-other)) | Does somebody do something for somebody else? |
| **5. The workshop** | *Built, ahead of the others:* a second ship, repaired with parts of Raiders ([27](27-A-Ship-From-Scrap.md)). It replaces the older idea of two recipes that want the same part | Do you attack a Raider for what it carries? |
| **Before 6: five hours** | The story until the courier leaves should take about five hours *(decided)*. The first step is built: a wall before the key that only the second ship breaks. Next is [losing the heavy ship](29-Five-Hours.md#next-losing-the-heavy-ship), with a workshop that makes lost finds again *(decided, how is proposed)*. Then, *proposed* in [29](29-Five-Hours.md), a larger region, mining, bots and new kinds of Raider. It replaces step 2 and much of step 5 | Does a key that you see and cannot reach make you want the ship? |
| **6. Find our forty** | *Drawn, not decided, and waits for the five hours:* slip between the guards of a Raider cargo ship with the call sign, or fight them, and let a beacon show where the crew is ([28](28-Find-Our-Forty.md)) | Do you wait for a guard to pass, and back off in time? |
| **Then** | Questions 3 to 5 of part 1, and the Lantern | |
| **Later** | Parts 2 and 3, a server that remembers, and accounts ([24](24-Client-and-Server.md#in-which-order)), the frontier | |

**What had to hold for Raiders that call each other:** simulated players that pull one at a time win clearly more than those that charge in. That holds. A fleeing Raider would be caught about half the time. That does not: it is 95%. **What has to hold for step 4:** it works at 100 and 200 ms delay, and heat changes whom a Raider goes for.

**Items have an order of their own** in [20](20-Items-and-Trade.md#in-which-order). Its first step, the locker, is built ahead of the Warren, and its workshop is step 5 here. Mass and containers, selling and trading have no place in this table yet.

**Step 2 is one step on purpose.** The place without the question is only a harder fight, and the question without the place is only fetching. It is also more than a small step in the code, because the server knows exactly three Raiders and one end for everybody.

**Its weak point:** it is large, and it puts the place, the escort and the talking into one playtest. Raiders that call each other were taken out of it and built first. If something is not good, it will be hard to see which. The escort is the first thing to leave out.

**If the whole game turns out to be too much work,** part 3 is shortened first, and never the moment of the jump. What to measure for that is in [17](17-Playing-and-Testing.md#what-to-measure-for-the-whole-game).

## Open questions

**For Stefan, before the part it is about is built:**

| Question | Our advice | Needed for |
|---|---|---|
| Is the Warren the next thing to design and build? | Yes, after playing what is there | Step 2 |
| When you are alone, is Pim your party? | A second ship makes an easy fight easier, so only if the camp turns out hard enough | Step 4 |
| How does a fight grow with the number of commanders? | More Raiders, spread over the region, because a crowd has to find some too ([09](09-Shared-Universe.md#five-hundred-commanders-in-one-place)). How many is not worked out. Now it gets easier with each friend | Step 4 |
| Does a level gate anything, or only comfort? | Only comfort. A door asks for a thing | Step 2 |
| How large is the outpost in the picture, 166 or 370 pixels? | None yet | When it grows |

**Where the plans do not fit together yet.** Nobody should build from these before they are worked out:

- **Raiders follow the level of the commander** in the code, and regions get levels by decision. The first was right for testing. If it stays, growing changes nothing.
- **Materials and hulls.** Where materials go is proposed in [20](20-Items-and-Trade.md), but what a hull costs was counted in crates that no longer exist ([08](08-Expeditions-and-Loss.md#materials)).
- **Energy, damage per place, and the older list of twelve items** come from before the one fight ([07](07-Ships.md#not-reconciled-yet)).
- **Old wrecks and safe finds.** One plan gives the equipment of the oldest wreck to the Raiders, and the finds are never gone ([08](08-Expeditions-and-Loss.md#the-numbers-not-reconciled)).
- **Traits of hulls** that need a shutdown or an attack in passes do not fit how a ship flies now ([07](07-Ships.md#hulls)).
- **Who commands the station while you are away,** and what Ines has to choose in part 3, have no place in the written-out story yet ([10](10-Story.md#the-crew), [13](13-Part-2.md)).

**Known weak points that playing has to judge** stand at the end of each document. The three that matter most: the fight is easy against your own level, a Lurker is far too easy for its level, and whoever goes home with two finds is never in danger.

## Backlog

Ideas that are wanted or at least worth keeping, and not planned. **Nothing here is decided, and nothing here is built until it is picked up.** An entry says what must be settled first. An idea that is picked up goes into the document it belongs to, and leaves this list.

| Idea | Settle first |
|---|---|
| All keys can be changed | Nothing |
| A cannon that does more damage from behind | A Raider has to be busy with somebody else, so not before step 4 |
| Walking through the station instead of clicking | Whether the list with a picture feels like a menu ([11](11-Station.md#weak-points)) |
| Finds that react to each other without the game saying so | More finds |
| Blueprints by taking a find apart | Something to build, and a second copy to take apart |
| Combinations of Raiders, a Raider with a name, Raiders that adapt | Raiders that call each other |
| Reputation, after the jump | Part 2 |
| Regions where players fight each other | A shared universe that works |
| A target to practice on, that teaches up to a low limit | Whether practice needs it, since every lesson now asks for a Raider |
| Pictures with a finer grid for the hangar and the star chart | Whether the small letters fall short |
