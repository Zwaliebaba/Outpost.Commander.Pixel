# Levels and skills

Status: 31 December 2026. **Decided:** levels and limits as in EverQuest. Skills improve through use, your level sets how far, both make the ship stronger, and Raiders and regions have levels. **Built:** levels 1 to 5, six fighting skills, and Raiders with levels. **Proposed:** the rules and numbers, also of what is built, and everything above level 5.

## The short version

**You have a level, your crew has skills, and every Raider has a level too.** Experience raises your level. Doing something raises the skill. The level sets the limit of every skill, so after each new level there is something to practice again.

**Levels let you choose how hard it gets, by choosing whom you attack.** The simulated newcomer wins every time against its own level, about four times in five at four levels above, and hardly ever at six. A level makes you stronger, and a find makes you different ([06-Finds-and-Fitting.md](06-Finds-and-Fitting.md)).

![A Ram destroyed: experience, a better skill and a new level](Images/levels-test.png)

## Your level

You start at level 1. Each level gives the hull 5% of its first strength and raises the limit of every skill by 5. The highest level now is 5. The story should end around level 12, and the frontier go on to 50 (proposed).

**Experience.** Built: a Raider gives 100, times what it teaches (below), to every commander who hit it. Dividing it would make a friend a cost. The next level needs 900 plus 210 for each level you have. Proposed: an assignment gives about a third of a level, so the story pulls you along without a fight.

**What a level opens** (proposed). The first three are another way to use a key you have, chosen at home, and not a stronger one, so there are no more keys.

| Level | Opens |
|---|---|
| 4 | **Silence:** a jam that stops a Raider for 6 seconds, but does not open it. A hit wakes it |
| 6 | **Long barrel:** the cannon reaches 340 units, in half the angle |
| 8 | **Slow burn:** 60 damage in 16 seconds, instead of 48 in 8 |
| 10 | **Second shot:** every tenth shot of the cannon is double at skill 50, every fifth at 100 |

## Skills

**Each point makes a skill 1% better.** That is one rule for all of them, and you can check it in your head. The limit is *(level + 1) × 5*: 10 at level 1, 30 at level 5, 55 at level 10, 105 at level 20.

| Skill | Who | What gets better | What counts as practice | Practice | For each Raider |
|---|---|---|---|---|---|
| **Cannon** | Renn | Damage | A hit. Half as much again on a Raider that lies open | 4 | Always |
| **Lance** | Renn | Damage | Fired with all three aim points | 12 | Always |
| **Burner** | Renn | Damage | Setting fire to a Raider that does not burn yet | 20 | 3 times |
| **Vent** | Ines | Shield for each heat | Venting above 60 heat, before the ship overheats, with a Raider selected in sight | 45 | 3 times |
| **Shields** | Ines | How much the shield holds, and how fast it fills | Being hit | 10 | 10 times |
| **Jam** | Suri | How long the Raider lies open | An attack that you stopped | 40 | 3 times |

*Proposed for later:* **Scanner** (Suri), looking closer faster, practiced by learning something new. **Salvage** (Marrow), taking finds faster, practiced by bringing one home.

**Practice fills a bar, and a full bar is a point.** The next one costs *50 + 2 × the skill*. There is no luck in it. At the limit practice stops, and nothing is saved up for the next level.

![K shows what the crew has learned](Images/skills-test.png)

K opens this screen at any time in flight, and the fight goes on behind it. After something improved, a few lines on the screen say so.

## Raiders have levels

Each level gives a Raider 5% more hull and damage, the same as you get. On top of that, **each level of difference makes it 10% harder to damage and 10% harder to survive**, up or down, up to ten levels. That second rule makes a level mean something. Without it the newcomer still won every fight eight levels up.

**Strong Raiders teach more.** This counts for experience and for practice:

| Raider, compared with you | Teaches |
|---|---|
| 5 or more below | × 0.1 |
| 3 or 4 below | × 0.5 |
| 1 or 2 below | × 0.8 |
| The same | × 1.0 |
| 1 or 2 above | × 1.2 |
| 3 or more above | × 1.5 |

The level stands beside a Raider's hull and in its window. It has no color of its own, because red, green, yellow and blue are taken: the number and the word for the odds do the work.

**Which levels you meet.** Built: three Raiders for each round, one of your level, one two above and one four above, counted from the lowest commander present. With the wreck they come in that order. **That is for testing and must not become the game,** because then growing changes nothing. Decided is that regions have levels. Then *we could not get past the entrance last week, and now we can* is possible, and that is what a level is for. Which place has which level is in the parts of the story, from [12-Part-1.md](12-Part-1.md) on.

## What there is not

- **No dice** (proposed). That every hit counts is decided, so a skill changes how much and never whether.
- **No classes.** The hull takes their place. Later a hull can raise a limit: the Bastion for shields, the Lantern for the scanner. The Wren learns everything.
- **No levels on equipment.** A find works differently and is not simply better. Two ladders at once would make both hard to balance.
- **Nothing is lost with the ship.** Level and skills belong to you and the crew.

## A new player beside a veteran

*Proposed, not built.* **In a group you count as at most three levels above the lowest.** Hull, skills and what the Raiders do to you are lowered, and what your levels opened stays. For the time you help you get half the experience and practice, so helping is never for nothing and never the fastest way. Finds stay as they are, because they are worth less than that.

| | The new one does |
|---|---|
| Both the same level | 49% of the damage |
| Three levels apart | 39% |
| Level 1 and 20, against Raiders of level 1 | 18% |
| Level 1 and 20, against Raiders of level 20 | 16% |

**Outside a group** a veteran is as strong as they are, and can clear a region for beginners in minutes. Everybody gets their own find, so nothing is stolen, and a Raider far below teaches a tenth. If it still becomes a nuisance, the region has to lower everybody who enters.

So a new Wren is useful beside a commander of a hundred hours in a group, and alone at the frontier it is not. That follows from having levels, and no rule repairs it completely.

## What was measured

With the rules of the game itself. **The newcomer** is a simulated player who sees everything 0.4 to 0.9 seconds late, turns clumsily, never dodges and uses the action bar ([17-Playing-and-Testing.md](17-Playing-and-Testing.md)). 200 rounds for each number, against three Raiders one after the other, at levels 1, 2, 5, 10 and 20. Since 1 January two of the three hear each other. The table still holds for whoever draws one away first, and whoever does not wins as if the Raiders were about two levels higher ([04](04-Raiders-and-Tactics.md#choosing-your-fight)).

| Raiders above you | The window says | Newcomer wins |
|---|---|---|
| 0 to 2 | *Even fight* | 100% |
| 3 | *Bad odds* | 97 to 100% |
| 4 | *Bad odds* | 72 to 90% |
| 5 | *Leave now* | 37 to 50% |
| 6 | *Leave now* | 7 to 12% |
| 7 | *Leave now* | 1 to 7% |

A Raider one or two below gives *Good odds*, and from three below it is *Easy*. The words are for a Ram and for a ship that is whole. A Lurker counts as six levels lower, so that the word tells the truth.

- **Speed.** Level 5 comes after about 20 rounds, some 16 minutes of fighting. Flying, looking and docking come on top, probably two or three times as much.
- **Waiting teaches more than pressing.** After 10 rounds, whoever waits for all aim points has the Lance at 17 to 18, and whoever presses everything has it at 4.
- **Only the automatic attack** won 43 to 46% of the rounds against its own level and nothing at two above, when the three stood apart. Now it wins 2% when it flies straight in, and about 80% when it draws one away. It still grows, slowly: level 2 after about 15 rounds.

**Beyond level 5** there is only a simulation of the same rules, four players for each row, against three Raiders of their own level:

| Rounds | Fighting | Level | Limit | Skills |
|---|---|---|---|---|
| 5 | 4 minutes | 2 | 15 | 4 to 8 |
| 10 | 8 | 3 | 20 | 8 to 15 |
| 20 | 16 | 5 | 30 | 15 to 25 |
| 40 | 32 | 7 | 40 | 26 to 40 |
| 80 | 65 | 12 | 65 | 43 to 60 |
| 200 | 161 | 20 | 105 | 77 to 104 |

So the skills run a little behind the limit, and that is intended. **Skill counts as well as level:** at level 20 against Raiders three levels above, a crew with full skills wins 100%, one at half 76%, and one without any practice 11%.

**These checks must keep holding** when a number changes: at the same level at least 95% won, three above 85 to 100%, five above 25 to 60%, seven above under 15%, and the same within 15 points at every level. The window never says *Good odds* where fewer than 95% win, or *Leave now* where more than 60% do. The cannon can fire 75% of the time after the first hit. Full skills win at least 50 points more often than none, at level 20 against Raiders three above. After 10 rounds, waiting for the aim points has brought the Lance at least twice as far as pressing everything. Only the automatic attack, flying straight in, wins fewer than half at the same level. The tests hold most of these with wider limits, because they play fewer rounds; the words in the window and the 15 points are not in a test.

## Weak points

- **It pulls towards repeating.** If doing something makes you better, the best way to play is to do it over and over, also when it is dull. Against that: easy Raiders teach little, practice needs a Raider, most lessons count only a few times for each one, and assignments give experience. After 200 rounds against Raiders three levels below, the newcomer was level 13, and against its own level 20. What remains is that the best way to grow is to look for Raiders two or three levels above you, one after another. That is at least a fight you can lose.
- **The distance between new and old,** above.
- **A Lurker is far too easy for its level.** Alone, the newcomer beats a Lurker eight levels above every time, and a Ram four levels above half of the time. The better repair is a more dangerous Lurker, after Stefan has played.
- **A Raider with a higher number is not a new Raider.** A level 8 Ram fights like a level 1 Ram, so new kinds stay necessary.
- **The automatic attack alone cannot grow past the Cannon.** In EverQuest that was enough for a warrior.
- **Whoever steps out of every mark is worth more than five levels.** That should stay: it is Challenge.
- **Shields rise fastest,** also after being hit was made to teach half of what was planned: nine points in one minute of play, more than all the others together.
- **Everything already designed needs a level:** thirteen assignments, every region, and the frontier.

**What would prove it wrong:** you go for the easy Raiders to be safe, or you look at the bars and not at the fight.

## Where it is kept

On the server, with a copy in `commander.json` in the folder `OutpostCommander` of your documents ([ADR-032](ADR/ADR-032-server-memory.md)). A server that does not know you yet reads that copy once. The server counts everything and refuses what cannot be, such as a skill above its limit. It cannot see whether a file is honest, so **a changed file is a stronger ship.** As long as you play alone or with friends that harms nobody. When the shared universe comes with accounts, everybody starts again at level 1. How it is made is in [ADR-016](ADR/ADR-016-levels-and-skills.md).

## Considered

| Idea | Why not |
|---|---|
| Practice that only opens new ways to use an ability, and gives no strength | Stefan chose strength. Every opening must also be made by hand, and once all are found practice means nothing |
| A small bonus of at most 20% | Stefan chose levels. In a fight against three at once it already raised the newcomer from 53 to 92%, so Raiders have to grow along anyway |
| Levels for the commander or for the crew only | Rejected when there were to be no levels at all |
| Skill decides the chance to hit, dodge and parry | Needs dice, and a well-aimed shot would miss |
| A chance to improve at each use | Luck. The bar gives the same without it |
