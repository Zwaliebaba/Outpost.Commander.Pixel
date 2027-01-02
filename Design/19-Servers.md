# Servers for thousands of players

Status: 1 January 2027. **Decided:** the universe is divided into int64 sectors, and that is built ([ADR-020](ADR/ADR-020-sectors.md)). **Decided:** the servers are a design for now, and a place has no copies: everybody who is there is in one crowd. **Everything else below is proposed, and nothing of it is built.** What many players do to the game itself is in [09-Shared-Universe.md](09-Shared-Universe.md#when-there-are-thousands). How the game first becomes two programs is in [24-Client-and-Server.md](24-Client-and-Server.md).

## In short

**The size of the universe was the easy half.** Thousands of players are mostly a question of how many of them are in one place. So the universe is made of regions, and every region runs whole on one server, however many are in it. Nobody is ever handed over from one server to another in the middle of a fight.

## What one server costs

Measured on 1 January 2027, with the fight as it is: four commanders and three Raiders, simulated players, one core of a 2.1 GHz Xeon, built with g++ and not with the compiler of the game.

| | Measured | What follows |
|---|---|---|
| One tick of one fight | 5.3 microseconds | 0.6 milliseconds for each second of play |
| One picture for one commander | 1.5 microseconds | 0.06 milliseconds for each second of play |
| Size of a picture | 505 bytes on average, 593 at most | 40 a second: about 20 kB a second for each commander |

- **Calculating is cheap.** One core could play a thousand such fights at once. In practice it will be a few hundred, because sending through the network was not measured and will cost more than the fight.
- **Sending is expensive.** With about 55 bytes around each picture (estimated) it is 22 kB a second. A thousand commanders who play day and night receive **59 terabytes a month**. At the list prices of Azure, [as quoted in 2023](https://www.digitalocean.com/resources/articles/azure-egress-costs), that is roughly **4,800 dollars a month**, and far more than the computers. Check the price before choosing a host.
- **So the first thing to save is traffic,** and not processor time: 20 pictures a second instead of 40 halves it, and sending only what changed saves more. Both touch how the fight feels from far away, so they wait for the verdict on the delay.

## What a crowd costs

Measured on the same computer, in a changed copy of the code: everybody in one region, flying about at random, with three Raiders, and only the nearest 30 friends in each picture.

| Commanders in one region | One tick | One picture | Of one core |
|---|---|---|---|
| 40 | 46 microseconds | 5 microseconds | 1% |
| 200 | 235 microseconds | 12 microseconds | 12% |
| 500 | 610 microseconds, 2,210 at worst | 25 microseconds | 57% |

A tick may take 8,300 microseconds. **So 500 commanders do not have to slow down,** on two conditions:

- **Raiders have to be looked at only where they are near.** The test had three. Now every commander is compared with every Raider and every rock between them, which takes about 0.3 microseconds. With a Raider for every three commanders that would be about 25,000 microseconds for 500, three times too slow. Dividing the region into squares and comparing only neighbors removes most of that.
- **A friend has to become smaller in the message.** A picture with 30 friends was 1,204 bytes, without a single shot in it, and 1,100 fit. A friend takes 26 bytes now and needs about 12: the place beside the ship, as shots already have it, and no speed in full floats.

**What is left is traffic:** 500 full pictures 40 times a second are about 23 MB a second for one place. One server can send that. Without the limit of 30, every picture would hold 13 kB of friends, and it would be 260 MB.

**When it still gets too slow,** the region makes its ticks longer for everybody alike, and the client has to know how long a tick is now. It calculates with a fixed 1/120 of a second today, and its prediction would be wrong from the first slow tick on.

## The parts

| Part | What it does | How many |
|---|---|---|
| **Region server** | Plays regions, each as one `Battle`, and knows nothing about the others | As many as there are players for |
| **Directory** | Knows which region runs where, how full it is, and where a new commander begins | One, with a second one ready |
| **Accounts** | Who somebody is | One service |
| **Storage** | Level, skills, finds, story, and where the commander is. Later also traces and the frontier | One database |

- **The client talks to one region server directly.** The directory gives it an address and a ticket that works once. A server in between would add delay to every key.
- **A region never runs on two servers.** That is the rule that keeps the rest simple. A fight then always has all of its ships in one memory, as now.
- **Empty space belongs to nobody.** It is where a commander changes servers.

## Going from one region to another

The code already has the seam: a ship that flies over the edge of its sector is alone, and nothing from the region reaches it.

1. The ship leaves the region. The server writes down what the commander has.
2. The directory says which server has the next region.
3. The client connects there with its ticket while the ship still flies through empty space.
4. The new server reads what was written, and the ship arrives. Only then does the old one let go.

**Exactly one server owns a commander at any time.** Each handover raises a number in the storage, and a server with an older number may not write any more. Without that, a server that hangs for a moment could bring back a find that was already given away.

**If the next server does not answer,** the ship turns around into the region it came from. It is never lost between two.

## What is written down, and when

- **At once:** a level, a find that reaches the hangar, every step of the story. Later also every sale and every trade, with everything that both commanders carry ([20](20-Items-and-Trade.md#what-trading-needs-before-it-is-safe)).
- **Once a minute, and when leaving:** experience, practice, hull, and the place.
- **Never:** Raiders, shots and rocks. After a crash a region starts again as it does for a new round.

So a crash costs at most a minute of practice and the trip you were on. What was in the hold is the open point: lost, or back in the wreck. Back in the wreck is kinder, and it is what the game does after a round.

**Every place that is written down has its sector.** A position without one is worth nothing once there is a second region.

## Accounts

- **The client checks who the server is** first ([ADR-032](ADR/ADR-032-server-memory.md)).
- **Players sign in with a passkey of our own** (decided and built, [ADR-035](ADR/ADR-035-passkeys.md)). There are no Microsoft accounts, and we store no password. Each server has its own accounts. With more servers they have to share one list, and that is not worked out.
- Everybody starts again at level 1 that day, because a file on somebody's own computer proves nothing.
- Names, addresses and what people did are personal data. Asking for as little as possible is the cheapest protection.

## What fits the rules of this repository

The server needs Windows, because msQUIC uses Windows' own encryption (decided), and only packages from Microsoft are allowed. SQL Server or Azure SQL fits that, through ODBC from the Windows SDK. **The price of it:** Windows servers cost more by the hour than Linux, and that is paid for as long as the game exists. Leaving Windows would be a new decision, and can wait until the bill is real.

## In which order

Each step is useful without the next one. **Steps 1 and 2 are worked out as five smaller ones in [24](24-Client-and-Server.md#in-which-order).**

| Step | What | Done when |
|---|---|---|
| **1. A server of its own** | A program without a screen that plays many regions at once. Simulated players connect over the real network | 1,000 of them for an hour, and 99 of 100 ticks are on time |
| **2. Who is who** | Accounts, a checked certificate, storage | A server that is switched off in the middle of a fight costs nobody more than a minute |
| **3. Two regions** | Flying from one to the other, on two computers | 10,000 handovers by simulated players, no commander lost, and none twice |
| **4. A crowd** | Only what is near, a smaller friend, and time that can slow down | 500 simulated players and 170 Raiders in one region, and 99 of 100 ticks are on time |
| **5. The frontier** | What all regions share | Belongs to the design of the frontier |

**Not before the game is fun for four.** None of this makes a fight better, and steps 2 to 5 cost money every month from the day they run. Step 1 is the only one that pays for itself early: it shows what a real crowd costs, and then the numbers above can be replaced by measured ones.

## What the code has to give up on the way

- At most four commanders and exactly three Raiders, both as fixed arrays and as numbers of one byte.
- One end of the round for everybody. A region that stays needs Raiders that come back ([18-Plan.md](18-Plan.md#what-could-come-next), step 2).
- Every friend in every picture. Instead the nearest 30, and your own group always.
- One size of picture. Who is far away can be told less often and with fewer bytes.

## Weak points

- **The measurements are small.** They say nothing about a crowd with many Raiders, and nothing about the network of a real server.
- **One region cannot be larger than one server.** There are no copies, so a few thousand in one place will slow down, whatever we do.
- **Everything hangs on the directory and the storage.** When either is down, those who play go on, and nobody can change regions or sign in.
- **A server for a continent.** Commanders far from it have a large delay. With servers on two continents there are two universes, or a delay between them. Nobody has chosen yet.
