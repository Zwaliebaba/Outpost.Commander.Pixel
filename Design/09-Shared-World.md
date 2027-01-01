# Many players in one world

Status: 1 January 2027. **Decided:** what stands under [What is decided](#what-is-decided). **Built:** up to four commanders in one fight over a network. The rest is proposed. How the network works is in [ADR-007](ADR/ADR-007-two-ships-over-a-network.md), how to start it in [17-Playing-and-Testing.md](17-Playing-and-Testing.md).

## What is decided

- **One world with many players.** This is what the client and the server are for.
- **Shared space, own story.** Everyone flies the same regions and can meet. Your outpost and your assignments are your own.
- **No fight has a pause**, also not in your own assignments.
- **On day one players leave traces and can fight side by side.** You find the beacons and wrecks of other commanders, and can help in a fight. Everyone gets their own find.
- **Players do not attack each other on day one.** Later they interact more, and there may be separate regions where players can fight each other.
- **After the story comes a frontier that shifts.** Raiders take and lose regions, signals move, and all commanders push the front together.
- **Windows 11 and Windows Server 2022 or newer**, for the game and for the server.

## What works now

| | |
|---|---|
| Commanders | Up to four, between the same rocks, against the same Raiders |
| Finds, story, station | Everybody has their own. Nobody sees your caller, and your station is dark until you light it yourself |
| A friend | Always visible, drawn in blue. Shots pass through friends |
| Losing a ship | You come back with R while the others fight on |
| Raiders | Take their level from the lowest commander when the round begins. Each goes for the nearest ship it sees |
| Experience | Everybody who hit a Raider gets all of it, so a friend is never a cost |
| What the server sends | Only what a commander may know. A changed client finds nothing behind a rock |

**What is missing:** traces of others, selecting a friend, doing anything for a friend, talking to each other, a server that runs by itself, and accounts.

**The fight does not grow with the number of players.** Two win faster than one, and four faster still.

## What many players do to the rest of the design

| Part of the design | What happens to it |
|---|---|
| **You save the outpost, you find the device** | A thousand commanders cannot all be the only one. So the story is your own, in places that only you and your group enter. All of you recover the same station, which is odd, and I would accept it and not explain it |
| **Dangerous places** | Shared. You meet others there and can help. What a card or a word told you is known only to you |
| **Stranded after the jump** | The far side is a shared region too, and everyone there is stranded as well. A group that jumps together arrives together. Whoever jumps alone cannot reach friends at home until assignment 9, so that part stays short |
| **The Raider attack is always stopped, and you decide who gets the devices** | The choice changes your own story, not the world |
| **10 to 15 hours of story** | A shared world needs a reason to come back after it: the frontier. It is the most expensive part here |
| **The clock counts your expeditions** | Your outpost is safe while you are away. World events run on real time |
| **One difficulty with aids** | In a shared fight only aids for seeing, hearing and controls can work |
| **Wrecks and what is in them** | Counted for each commander, and nobody can empty yours |

## The three kinds of fun

**Discovery takes the hardest hit, and it is the lead.** One player finds the device, and by the evening everybody has read about it. The full story is also readable in this public repository (decided). Hand-made secrets are used up once for all players together. What survives is what differs from player to player or changes over time: whom you asked, what you gave away, signals that move, wrecks of others, regions that shift. The end of the story does not survive, and no rule can change that.

**Challenge** holds if a better decision keeps beating a bigger ship. A level that makes you stronger works against that, see below.

**Fantasy** changes. "This is my command" is weaker when a hundred commanders are waiting at the same dock.

## A new commander beside a veteran

**In a group you count as at most three levels above the lowest** (proposed, not built). Your hull, your skills and what Raiders do to you are lowered. What your levels opened stays, and so do your finds. For the time that you help, you get half the experience and practice, so helping is never for nothing and never the fastest way. What that does to the damage is measured in [05-Levels-and-Skills.md](05-Levels-and-Skills.md).

**Outside a group** a veteran is as strong as they are, and can clear a region for beginners in minutes. Everybody gets their own find, so nothing is stolen, and a Raider far below you teaches almost nothing. If it still becomes a nuisance, the region has to lower everybody who enters.

So a new Wren is useful beside a commander of a hundred hours **in a group, and no longer everywhere**. That follows from having levels, and no rule repairs it completely.

## When there are thousands

*Proposed, except where it says decided. How the servers do it is in [19-Servers.md](19-Servers.md).*

**The universe is large enough** (decided and built): int64 by int64 sectors of 65,536 units. A Wren crosses one sector in six and a half minutes, and nobody will ever see the last one.

**So the danger is not too little space, but too much.** A thousand commanders who spread out never meet, and then the world feels empty although it is full. Players begin close together and spread out over time (Stefan), and the rules below are there to keep that from going too fast.

### How the world grows

**Copies follow the hour, and regions follow the months.** In the evening there are many times more players than in the morning, and a region that was opened for the evening stands empty the next day. So a crowd gets a second copy of the same region, which disappears again. A new region opens when its neighbors were full for weeks, and then it stays.

- **New regions open next to those that are full,** around the place where everybody begins. Nobody can fly past the last open region.
- **A region never closes.** One that has become quiet stays reachable, and is where traces of others are the oldest. That is worth something for Discovery.
- **Between regions you jump or follow a beacon.** Flying there yourself takes minutes with nothing to see, and is only for whoever wants to.
- **Most of it has to be made by rules and not by hand.** What is made by hand goes into regions of the story, where it is seen by everybody. [01-Vision.md](01-Vision.md#the-world-regions-each-with-its-own-rule) gives each region a rule of its own, and we have six of those. Beyond that the regions begin to look alike. **This is the real limit of the size of the world, and not the numbers.**

### Five hundred commanders at one dock

Your own station is yours, so this cannot happen there. It happens at places that everybody shares: a base of Farshield, or the front on the evening when it breaks. Every commander has to be told about every other one, so 500 cost more than a hundred times as much as 40.

| | How it plays | What it costs |
|---|---|---|
| **Copies, at most 40 commanders in each** *(our advice)* | A busy place that still works as a fight. You may end up beside strangers, and friends in another copy | "One world" gets a crack: two commanders can be in the same place and not see each other |
| **Everybody in one place,** and you see the nearest 30 | The great battle that people talk about for years | It has to run slower. EVE Online had [6,557 in one battle](https://www.eveonline.com/news/view/fury-at-fwst-8-battle-report), slowed down as far as it can from beginning to end. Our fight is about seconds, and slowed down it is another game |
| **A queue at the door** | Honest and simple | Nobody plays a game to stand in line |

Two lessons from World of Warcraft, where [the makers told what went wrong](https://pcgamer.com/the-server-tech-that-saved-wow-10-years-ago-is-causing-problems-for-classics-season-of-discovery-dev-reveals-a-layer-is-actually-just-sharding-with-a-lot-of-sticky-tape):

- **Count for each region, and not for the whole world.** They could not set a limit for one place, so one full region meant sixteen empty copies of all the others.
- **Keep places free for a group.** Five friends arrived one by one, the copy was full after the second, and the others were sent elsewhere. So a group reserves its places together, and some are always kept for friends of those who are inside.

**What holds "one world" together** is then not the copy but what all copies share: the same frontier, the same names, the same traces, and that you can always go to a friend.

**40 is a guess.** The fight was built for one to four. Nobody knows yet whether twelve ships in one fight can still be read on a screen of 640 by 360, and that may well be the lower limit.

## Doing something for each other

*Proposed, nothing is built.* Everybody flies the same hull, and nobody can do anything *for* somebody else. This is the largest gap compared with a party in EverQuest. It is also the most expensive to close, because it needs other people to be online.

| What a party needs | How it could work here |
|---|---|
| Somebody draws the enemy | One commander runs **hot**. A Raider goes for whoever stands out most ([04-Raiders-and-Tactics.md](04-Raiders-and-Tactics.md)) |
| Everybody on the same target | One key selects what your friend has selected |
| The second enemy is kept out | **Silence**, a jam that stops a Raider for six seconds |
| Somebody heals | A commander gives shield to a friend, gets hot from it, and so becomes the target |
| Calls | Four short ones on keys, such as *my target* and *get out* |

With two commanders one can run hot while the other comes in cold. The Moth of [part 2](13-Part-2.md) is made for that.

**Nothing may need a party.** A small game will often have one player online, so everything has to work alone and get better with a friend. **When you are alone, Pim could be your party**, as an escort that attacks what you attack ([07-Ships.md](07-Ships.md)). Whether they should be is open.

## Still to choose

- **How does a fight grow with the number of commanders?** More Raiders, stronger ones, or a Raider that takes on two at once?
- **How do we stop players from harming each other in other ways?** Taking what somebody fought for, leading Raiders to them, blocking a dock. Proposed: everyone who took part gets their own find, ships do not collide with each other near a base, and a Raider follows only the group that woke it until somebody else shoots at it. Shots that pass through friends are built.
- **What does the frontier do when few people play?** A front that needs a hundred commanders falls on a quiet evening. Proposed: it moves with what each commander does, compared with how many are there.
- **What happens when a place is full?** Copies, one crowd, or a queue, see [above](#five-hundred-commanders-at-one-dock). Our advice: copies.
- **Do players trade?** Nothing is decided. While everybody gets their own finds there is little to trade, so it can wait. The world has no shop and no prices either way (proposed).
- **Which places are only for you and your group,** and which for everybody? In the test everyone sees the same wreck.

## Dividing nothing

Everybody gets their own find, so there is no quarrel about loot. **What that costs:** dividing it is one of the reasons why people in EverQuest talked to each other. Something else has to give them a reason.

## What it costs besides design

- Accounts, hosting and backups, for as long as anybody plays. The game stops existing when the server does.
- Cheating, abuse and moderation, and the privacy law that comes with keeping data about people.
- **When accounts come, everybody starts again at level 1.** Until then your level is in a file of your own, and the server cannot know which file is honest.
- A world with ten players in it feels emptier than a game for one.

## What it asks of the code

All three are built, small:

1. **Many ships, each with its own command,** for up to four.
2. **A client receives only what its commander can see.** Otherwise a changed client would show every Raider behind every rock. On day one that only spoils Discovery for everyone else. In a region where players fight each other it would decide every fight. The one exception is friends, who are always sent, and with many commanders that is too much ([19-Servers.md](19-Servers.md#what-one-server-costs)).
3. **The client predicts its own ship** and corrects it when the server disagrees.

**Before there are accounts** the client has to check who the server is, which it does not do now ([ADR-007](ADR/ADR-007-two-ships-over-a-network.md)).

## Order

Accounts, storage and a world that remains come only after the fight over a network feels good to a person. With which delay it stops feeling good is not known yet.
