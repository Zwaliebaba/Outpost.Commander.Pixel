# Levels and skills

Status: 31 December 2026. **Decided by Stefan: levels and limits, as in EverQuest.** Skills improve through use, a level sets how far, and both make your ship stronger. This ends *no experience points or levels* (Q17). How it works below is proposed. **Step 1 is built,** and what came out differently is under [What step 1 became](#what-step-1-became). It works out [21-Backlog.md](21-Backlog.md), which keeps his description. The way of fighting does not change.

## The short answer

**You have a level, your crew has skills, and every Raider has a level too.** Experience raises your level. Doing something raises the skill. The level sets the limit of every skill, so after each new level there is something to practice again.

**The best part is one that was not asked for: levels repair the easy fight.** Now every way of playing wins. With levels you choose how hard it gets, by choosing whom you attack. The simulated newcomer wins every time against its own level, 7 times in 10 or more at four levels above, and loses nearly always at six.

**The price is the new player beside the veteran.** At level 1 beside level 20 they do 16 to 18% of the damage. So whoever flies in a group is counted as at most three levels above the lowest one. Then it is 39%.

## The rules

**Your level.** You start at level 1. The story ends around level 12, and the frontier goes on to 50.

**The limit** of every skill is *(level + 1) × 5*, as in the description: 10 at level 1, 55 at level 10, 105 at level 20.

**What a point gives:** each point of a skill makes it 1% better. That is one rule for all of them, and you can check it in your head.

| Skill | Who | What gets better | What counts as practice |
|---|---|---|---|
| Cannon | Renn | Damage | A hit. More on a Raider that lies open |
| Lance | Renn | Damage | Fired with all three aim points |
| Burner | Renn | Damage | On a Raider that does not burn yet |
| Vent | Ines | Shield for each heat | Above 60 heat, before the ship overheats |
| Shields | Ines | How much the shield holds | Being hit. This one grows by itself |
| Jam | Suri | How long the Raider lies open | An attack that you stopped |
| Scanner | Suri | Speed of looking closer | Something new learned |
| Salvage | Marrow | Speed of taking and fitting | A find brought home |

**What a level gives.** The hull gets 5% of its first strength, and the limits go up by 5. At some levels something opens:

| Level | Opens |
|---|---|
| 4 | **Silence:** a jam that stops a Raider for 6 seconds, but does not open it |
| 6 | **Long barrel:** the cannon reaches 340 units, in half the angle |
| 8 | **Slow burn:** 60 damage in 16 seconds, instead of 48 in 8 |
| 10 | **Second shot**, the *double attack* of the description: every tenth shot of the cannon is double at skill 50, every fifth at 100 |

The first three are another way to use a key you have, chosen at home, and not a stronger one. So there are no more keys. They come from the first version of this design.

**A Raider has a level.** Each level adds 5% hull and damage, the same as you get. On top of that, **each level of difference makes it 10% harder to damage and 10% harder to survive**, up or down, up to ten levels. That second rule makes a level mean something. Without it, the newcomer still won every fight against Raiders eight levels higher.

**Practice** fills a bar, and a full bar is a point. The next one costs *50 + 2 × the skill*, as at the end of the description. No luck in it. At the limit it stops until your next level.

**Experience** comes from Raiders and from assignments. An assignment gives about a third of a level, so the story pulls you along without replacing the practice. Level 2 takes about four rounds against three Raiders, level 10 about ten.

**Strong Raiders teach more.** The steps are those of the description:

| Raider, compared with you | The window says | Experience and practice | Newcomer wins, against three, one after the other |
|---|---|---|---|
| 5 or more below | Easy | × 0.1 | 100%, no damage |
| 3 or 4 below | Easy | × 0.5 | 100%, no damage |
| 1 or 2 below | Good odds | × 0.8 | 100% |
| The same | Even fight | × 1.0 | 100%, 95% of the hull left |
| 1 or 2 above | Even fight | × 1.2 | 100%, 70% left |
| 3 above | Bad odds | × 1.5 | 98%, half left |
| 4 above | Bad odds | × 1.5 | 70 to 85% |
| 5 above | Leave now | × 1.5 | 36 to 46% |
| 6 above | Leave now | × 1.5 | 8% |

With this the odds in the window rest on something that was measured. Until now they were a guess.

## How it looks

![After a fight: what got better, a new level, and a Ram three levels above you](Images/study-skills-flight.png)

![K opens what the crew has learned](Images/study-skills-screen.png)

The Raider's level stands in its window. It has no color of its own, because red, green, yellow and blue are taken: the word and the number do the work. K opens the screen at any time. In flight you can only look, and the ways that levels open are chosen at home.

## What stays as it was

- **No dice.** A hit is a hit. Your description lets skill decide the chance to hit, dodge and parry. You settled that every hit counts, so here skill changes how much, and never whether.
- **No classes.** The hull takes their place, as [05-Ships.md](05-Ships.md) says. Later a hull can raise a limit: the Bastion for shields, the Lantern for the scanner. The Wren learns everything.
- **Equipment has no levels.** A find still works differently, and is not simply better. Two ladders at once would make both hard to balance.
- **Nothing is lost when you lose the ship.** Level and skills belong to you and the crew.

## A new player beside a veteran

| | The new one does |
|---|---|
| Both the same level | 49% of the damage |
| Three levels apart | 39% |
| Level 1 and 20, against Raiders of level 1 | 18% |
| Level 1 and 20, against Raiders of level 20 | 16% |

**In a group you count as at most three levels above the lowest.** Hull, skills and what the Raiders do to you are lowered, and what your levels opened stays. For the time you help, you get half the experience and practice, so helping is never for nothing and never the fastest way.

**Outside a group** a veteran is as strong as they are, and can clear a region for beginners in minutes. Everybody gets their own find, so nothing is stolen, and a Raider far below you gives a tenth. If it still becomes a nuisance, the region has to lower everybody who enters.

[15-Shared-World.md](15-Shared-World.md) asked that a new Wren can do something useful beside a commander of a hundred hours. **In a group that holds. Alone at the frontier it does not any more.** That follows from your choice, and no rule repairs it completely.

## Does it make people repeat dull things?

**Partly, and that is the real weak point.** [02-Ideas.md](02-Ideas.md) left out experience on purpose, because the best way to play would be to repeat. What works against it:

- **Easy Raiders teach little.** After 200 rounds against Raiders three levels below, the newcomer was level 13. Against its own level it was 20.
- **Pressing everything teaches less.** After 80 rounds the Lance was at 14 for whoever pressed every key all the time, and at 57 for the newcomer who waited.
- **Practice needs a Raider.** Nothing for rocks, wrecks, empty space, or a key that is cooling down. Burner, Vent and Jam count three times for each Raider, and hits on you ten times for each Raider, so making a fight last does not pay.
- **Assignments give experience** without a fight.

What remains is that the best way to grow is to look for Raiders two or three levels above you, one after another. That is at least a fight you can lose.

## How fast it goes

Four players for each row, simulated, against three Raiders of their own level each round. Only the fighting is counted. Flying, looking and docking come on top, probably two or three times as much.

| Rounds | Fighting | Level | Limit | Skills |
|---|---|---|---|---|
| 5 | 4 minutes | 2 | 15 | 4 to 8 |
| 10 | 8 | 3 | 20 | 8 to 15 |
| 20 | 16 | 5 | 30 | 15 to 25 |
| 40 | 32 | 7 | 40 | 26 to 40 |
| 80 | 65 | 12 | 65 | 43 to 60 |
| 200 | 161 | 20 | 105 | 77 to 104 |

So the skills run a little behind the limit, and that is intended: at every level there is something left to practice. **Skill counts as well as level.** At level 20 against Raiders three levels above, a crew with full skills wins 100%, one at half 76%, and one without any practice 11%.

## Where it is kept

There are no accounts yet, and now it matters: **a changed file is a stronger ship.** As long as you play alone or with friends who type your address, that harms nobody, so the first version keeps a small file beside the fight log, in the folder `OutpostCommander` of your documents. The server counts everything, tells the client, and refuses a level above the highest or a skill above its limit.

**When the shared world comes with accounts, everybody starts again at level 1.** The server cannot know which file is honest. Better said now than then.

## Building it

| Step | What | You play to find out |
|---|---|---|
| **1**, built | Levels 1 to 5, six fighting skills, levels for Raiders, the window, the lines after a fight, the screen, the file. After each round three new Raiders come: one of your level, one two above, one four above | Do you want the next level? Do you pick the hard one, or avoid it? |
| **2** | What levels open, scanner and salvage, and Raiders that call each other | Do you choose whom to fight, and with what? |
| **3** | Groups and the lowered veteran, with two computers | Is it fun for both? |

Raiders that call each other ([22-EverQuest-Gap.md](22-EverQuest-Gap.md)) can wait for step 2, because levels already bring the danger back. They stay important: with all three awake at once, the newcomer wins 60% against its own level, 14% at one above, and none at three above.

**The checks for step 1, written before the code.** Newcomers with reactions from 0.4 to 0.9 seconds, 200 rounds for each number:

- Same level: at least 95% won. Three above: 85 to 100%. Five above: 25 to 60%. Seven above: under 15%.
- The same within 15 points at level 2, 5, 10 and 20.
- The word in the window never says *Good odds* where fewer than 95% win, or *Leave now* where more than 60% do.
- At level 20 and three above, full skills win at least 50 points more often than none.
- After 80 rounds, waiting for the aim points has brought the Lance at least twice as far as pressing everything.
- With only the automatic attack, 30 to 70% won at the same level. It is 51% now.
- The cannon can still fire 75% of the time after the first hit, as the present test asks.
- A missing or broken file starts a new commander, and never stops the game.
- A script with real keys in the real game fights a round, gains a level, and has it after a restart.

### What step 1 became

Measured with the code of the game itself, 200 rounds for each number, against three Raiders one after the other:

| Raiders above you | 0 to 2 | 3 | 4 | 5 | 6 | 7 |
|---|---|---|---|---|---|---|
| Newcomer wins, at level 1, 2, 5, 10 and 20 | 100% | 97 to 100% | 72 to 90% | 37 to 50% | 7 to 12% | 1 to 7% |

All the checks above hold, with one change. **The Lance is compared after 10 rounds and not after 80,** because at level 5 every skill stops at 30 and both ways of playing get there. After 10 rounds whoever waits for the aim points has 17 to 18, and whoever presses everything has 4.

- **A Lurker is far too easy for its level.** Alone, the newcomer beats a Lurker eight levels above every time, and a Ram four levels above half of the time. So a round with the Ram at four above is won 64 to 74%, and one with a Lurker there always. Which Raider gets which level changes from round to round. The word in the window counts a Lurker as six levels lower, so that it tells the truth. The better repair is a more dangerous Lurker, after Stefan has played.
- **Level 5 comes after about 20 rounds,** a little faster than planned, because two of the three Raiders are above you and teach more.
- **Only the automatic attack loses these rounds,** all of them in 80. It wins 43 to 46% against its own level and nothing at two above. It still grows, slowly: level 2 after about 15 rounds.
- **Being hit teaches half of what was planned.** With real keys the Shields rose nine points in one minute, more than all the others together.
- **Everybody who hit a Raider gets all of its experience.** Dividing it would make a friend a cost.

**What would prove it wrong:** you go for the easy Raiders to be safe, or you look at the bars and not at the fight.

## Weak points

- **Repeating, and the distance between new and old.** Both above.
- **A Raider with a higher number is not a new Raider.** Levels make two kinds last longer, but a level 8 Ram fights like a level 1 Ram. New kinds stay necessary.
- **The automatic attack alone cannot grow past the Cannon.** It wins half its fights at its own level and none at three above. In EverQuest that was enough for a warrior.
- **The older pilot still wins everything at five levels above.** Whoever steps out of every mark is worth more than five levels. I would keep that: it is Challenge.
- **Everything already designed needs a level:** thirteen assignments, every region, and the frontier.

## What was looked at first

The first version of this document advised against strength: practice would only open new ways to use an ability. A bonus of 20% was the option between. In a fight against three Raiders at once it raised the newcomer from 53 to 92%, which is why Raiders have to grow along. Two ideas for the Vent, a cooler cannon and a heavier one did not pass, and a Lance that stops an attack was too weak in combination. The simulation is not part of the game.
