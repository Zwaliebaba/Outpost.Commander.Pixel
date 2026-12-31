# From the EverQuest guide to Outpost:Commander

Status: 31 December 2026. **Analysis and proposal. Nothing here is decided, and nothing is built from it.** Stefan wrote a five-page guide to classic EverQuest, which follows one party from Qeynos to the gnolls of Blackburrow and back. This document turns that trip into one of ours, and compares it with what we planned and what is coded.

**The story has moved on since.** [26-Abandoned-Station.md](26-Abandoned-Station.md) took over the Warren and the caller, and gave them another reason: finding the crew. Where the two differ, 26 is right. The errand with Marrow and Captain Vos below is only an example, and the comparison is with the game and the plans before 26.

[22-EverQuest-Gap.md](22-EverQuest-Gap.md) compared the *fight*. This compares everything around it, and repeats the fight only where the guide adds something.

*Coded* means `main` plus levels 1 to 5 in [pull request 29](https://github.com/Zwaliebaba/Outpost.Commander.Pixel/pull/29). *Planned* includes the settled fight in [27](https://github.com/Zwaliebaba/Outpost.Commander.Pixel/pull/27) and carrying finds in [30](https://github.com/Zwaliebaba/Outpost.Commander.Pixel/pull/30). All three were open when this was written.

## The short answer

**We have built the end of the guide and not the beginning.** Fighting alone (page 4) and growing (page 5) work. A reason to leave (page 2), a place to go (page 1) and something worth making (page 3) exist on paper or not at all.

Three gaps matter more than all the others:

1. **Nobody asks you for anything.** There is no person, no errand and no hand-in in the game. A fight is its own reason.
2. **There is no place, only a round.** Three Raiders appear, and when they are gone you press R and everything starts over. They always stand 0, 2 and 4 levels above you, wherever you are. So *we could not get past the entrance last week, and now we can* cannot happen, and that is what a level is for.
3. **The party has no roles.** Up to four commanders can fight together, but all fly the same ship, nobody can do anything *for* somebody else, and they cannot say a word to each other. Half of page 4 has nothing to stand on.

The third is the most expensive, and it needs other people to be online. The first two can be tested alone, so I would do those first.

## The guide as one of our expeditions

*Everything in this story is proposed. Captain Vos, the Warren and the caller are new names. It plays in part 1, after the supply ship has arrived, and hints at nothing that comes after the device.*

### 1. Preparing

Old Marrow has a still behind the cargo racks. Ines wants it gone, because it drinks from her cooling system. It has stopped, and Marrow would like that to be nobody's business.

You select him and press H. He is short of a **cooling coil**. Ask about the coil, and he says that **Captain Vos** of the supply ship has a crate of them. Ask Vos, and she does not give Farshield stores to people who make drink. But the Raiders in **the Warren** call each other down on her ships. Whoever brings her a **caller**, the box they do it with, can have a coil and no questions.

Nothing was accepted, and no marker appeared. You know who wants what, and where they are. A commander who already had a caller in the hold could have given it at once.

You fit the ship at the dock. The Warren is full of cold Raiders, so the Focused scanner finds them behind rocks, but it makes the cannon slower.

### 2. The way in

| Blackburrow | The Warren, a dense knot of rocks at the edge of the Belt |
|---|---|
| Landmarks through Qeynos Hills | The dead freighter, then the split rock. Alone Raiders of level 1 and 2 on the way |
| Consider a gnoll | Select a Raider, C to look closer: its level, the odds, whether it has seen you, and who would hear it |
| Watch a patrol finish its route | A Ram flies its round past the mouth. You lie cold and count |
| Which gnolls help each other | Raiders within 150 units come along, unless a rock is in between |
| Darkness, and a light source | Rocks block the scanner, and cold Raiders do not show. The Focused scanner is the lamp |
| A camp with a way out | A pocket beside the mouth with one entrance and cover on three sides |
| Deeper is harder | Level 1 and 2 at the mouth, 3 and 4 in the lanes, 5 to 7 at the back |

### 3. Two come instead of one

You are with three others. The scout hits a Lurker from as far as the cannon reaches, and backs off to the pocket. A Ram heard it too.

| In the guide | Here | Can it be done now? |
|---|---|---|
| The warrior holds the first gnoll | One commander runs **hot**. A Raider goes for whoever stands out most | No. It goes for the nearest ship it sees |
| Assist: everybody on the same target | One key selects what your friend has selected | No |
| The enchanter puts the second to sleep | **Silence**, a jam that stops a Raider for 6 seconds. Hitting it wakes it | No. Silence is proposed for level 4 |
| The cleric heals, and draws attention | A commander gives shield to a friend, gets hot from it, and so becomes the target | No. Nobody can help another ship |
| The hurt gnoll runs for help | Below a quarter of its hull it runs to the nearest other Raider | Half. It runs, and brings nobody |
| Call the retreat | Out of the mouth and out of sight. After ten seconds they give up | Yes, but too easily, see below |

### 4. What is left behind

The Lurker leaves a caller and some metal. The Ram leaves metal. Everybody gets their own, so there is nothing to divide.

Now the question of the guide: go on or go home? You are hot, your shield is low, and the first Raider you destroyed comes back about five minutes after it fell. Deeper in there is a find, but each find in the hold takes a quarter of your shield. Somebody has to watch the lane while the others cool down.

### 5. Home

Vos takes the caller, gives you the coil, and tells you that her next run will be a day shorter. Marrow gets his coil, and one more window is lit. Ines notices the cooling, and tells you so.

At the workshop, metal and a second coil would make a radiator. But a coil is also what the Deep shield needs, and you have one. So you know why you would go back, and it is not because a list says *2 of 5*.

The Cannon went up two points, Shields one. The back of the Warren is still too much for you. Next week it will not be.

## The gaps, page by page

| Mark | Means |
|---|---|
| **Built** | It is in the game, perhaps in another form |
| **Partly** | A piece of it is in the game |
| **Planned** | It is in our documents, and not in the game |
| **Missing** | It is in neither, or only as a single line |
| **Left out** | Better without it, or decided against |

### Page 1: preparing and travelling

| In the guide | Our plan | In the game | |
|---|---|---|---|
| Race, class and city | You choose a name and portrait (decided). The hull is the class | One hull, no name | **Planned** |
| A party of up to six, with roles | Fighting side by side (decided). No roles | Up to four, all the same. A friend is shown without a name | **Missing** |
| Buying food and supplies | Everything you need is free | Nothing | **Left out** |
| Choosing what to prepare | Three finds, and an officer who decides what E does (both decided) | Fixed keys. Two finds that can both be fitted | **Planned** |
| Consider: attitude and strength | The same | Level, odds, and whether it has seen you | **Built** |
| Watching a patrol | A patrol that passes a camp | A Ram flies a small square around its post | **Partly** |
| Who stands close enough to help | Raiders that call each other (22, step 2) | They never do | **Planned** |
| A dungeon with an entrance and depth | One line: *a derelict or hollow asteroid* | One open field of 72 rocks | **Missing** |
| Darkness and a light source | Cold ships and the Focused scanner | Built. Light itself is only for the looks (decided) | **Built** |
| Enemies that come back while you are there | *A frontier that shifts* (decided), but no rule for a single place | Only after all three are gone and you press R | **Missing** |
| A world others are in | Shared space, own story (decided) | One fight for four, which ends for everybody at once | **Planned** |
| Resting while somebody watches | Cooling down behind a rock | The hull fills in well under a minute, and nothing comes meanwhile | **Partly** |

### Page 2: people, errands and reputation

| In the guide | Our plan | In the game | |
|---|---|---|---|
| Hail, and ask about words | The same, by clicking (20, step 3) | No person at all | **Planned** |
| An errand without accepting it | The story follows what you *know* (12). This fits very well | Nothing | **Planned** |
| Giving an item to the right person | Only the story's own objects | Only fitting a find | **Missing** |
| Experience for an errand | About a third of a level | Only from Raiders | **Planned** |
| An errand you can repeat | *No quantities to collect* (07, proposed) | Nothing | **Missing** |
| Reputation with groups | Nothing. Only single choices that a crew member remembers | Nothing | **Missing** |
| Guards that attack you, merchants that refuse | Farshield is simply good (decided) | Nothing | **Left out** |

### Page 3: gathering, making and trading

| In the guide | Our plan | In the game | |
|---|---|---|---|
| Loot from ordinary enemies | Small parts, in a locker of their own (decided) | An explosion, and nothing | **Planned** |
| Dividing the loot | Everybody gets their own find (decided) | The same | **Left out** |
| Hunting, gathering, buying materials | Four materials: metal, ice, cells, relics | None | **Planned** |
| Making things in steps | A workshop that builds from blueprints. No parts in between | None | **Planned** |
| Making fails, and costs the material | Nothing | Nothing | **Left out** |
| Getting better at making | Salvage as a skill, for taking and fitting. Nothing for making | Nothing | **Missing** |
| Trading with players and merchants | No shop, no prices. Nothing about players | Nothing | **Missing** |
| The last bag slot, and weight | Room for four, paid with your shield (decided) | Room for one | **Planned** |
| A bank | Storage at the outpost | None | **Planned** |

### Page 4: the fight

| In the guide | Our plan | In the game | |
|---|---|---|---|
| Target, face it, automatic attack | Settled | The same | **Built** |
| Abilities with a wait, and an interrupt | Settled | Lance, Burner, Vent, and Jam as the interrupt | **Built** |
| Pulling one away from the others | 22, step 2 | They come one by one by themselves, because none calls another | **Planned** |
| Assist | Nothing | A friend cannot be selected | **Missing** |
| Putting the second one to sleep | Silence at level 4 (PR 29, proposed) | Nothing | **Planned** |
| Healing somebody else | *Nobody can heal another ship* (20) | Vent helps only yourself | **Missing** |
| Threat and taunt | Threat by heat (20, proposed) | The nearest ship it sees | **Planned** |
| A fleeing enemy brings help | 22, step 2 | It flees once, alone | **Partly** |
| Luck decides hits, dodges and resists | No dice (proposed). Every hit counts (decided) | No dice | **Left out** |
| A log of the fight | Three lines on the screen, L for all | Numbers at each hit, and a file (F9) | **Partly** |
| Retreating in time | A loaded ship is slower and has less shield | Every Raider is slower than you, so leaving always works | **Partly** |
| Calling a target, warning others | Nothing. No document has a way for players to talk | Nothing | **Missing** |

### Page 5: growing, dying and longer goals

| In the guide | Our plan | In the game | |
|---|---|---|---|
| Skills through use, with a limit from the level | Decided | Six skills, levels 1 to 5 | **Built** |
| Defense grows by being attacked | The same | Shields | **Built** |
| A level opens something new | At level 4, 6, 8 and 10 | Not yet | **Planned** |
| Death: your things stay where you fell | A wreck you can recover (decided) | The finds float where you fell | **Built** |
| Death: you lose experience | *Nothing that was learned is lost* (PR 29, proposed) | The same | **Left out** |
| Friends help you recover | Nothing. Everything is your own | A friend can guard you while you fetch it | **Partly** |
| Later you can go deeper | Regions get levels (decided) | Raiders always follow your level | **Planned** |
| What you own is still there tomorrow | Accounts, later | Your level is kept. **Fitted finds are gone after each round** | **Partly** |
| Guilds and raids | The frontier (decided), without groups larger than four | Nothing | **Missing** |

### Added up

| Page | Built | Partly | Planned | Missing | Left out |
|---|---|---|---|---|---|
| 1. Preparing and travelling | 2 | 2 | 4 | 3 | 1 |
| 2. People, errands and reputation | 0 | 0 | 3 | 3 | 1 |
| 3. Gathering, making and trading | 0 | 0 | 4 | 3 | 2 |
| 4. The fight | 2 | 3 | 3 | 3 | 1 |
| 5. Growing, dying and longer goals | 3 | 2 | 2 | 1 | 1 |
| **Together, 49** | **7** | **7** | **16** | **13** | **6** |

The rows are not equally heavy, so read the pattern and not the sum: of pages 2 and 3, nothing at all is in the game.

## Where our own plans disagree

The guide brings these out, and each needs an answer before the part it is about can be built.

1. **Do ordinary Raiders leave something?** *Decided by Stefan on 31 December: yes, small parts, as advised here and under 2.* [22-EverQuest-Gap.md](22-EverQuest-Gap.md) wants a wreck with something in it from every Raider. The design for finds (PR 30) says that ordinary Raiders leave nothing, *or the junk is back*. The errand on page 2 of the guide rests on a fang.
   *My advice:* parts, but few kinds, and each wanted by a person or a recipe. Nothing exists only to be sold.
2. **Where do parts go?** The decided hold has four places and each costs a quarter of your shield. That is right for a find and absurd for a fang.
   *My advice:* a small locker beside the hold, for parts, without a price in shield. The guide has the same split: weight and room are two problems.
3. **Does a place have a level, or does it follow you?** Decided is that regions get levels. Coded is that Raiders follow the lowest commander. That was right for testing levels. It must not become the game, because then growing changes nothing.
4. **The crates of [11-Rules.md](11-Rules.md)** count one space each, in a hold of two. With four spaces for finds nobody has said what a crate of metal costs.

## Where the guide goes against a decision

| The guide | Decided | My advice |
|---|---|---|
| Players agree who gets the fang | Everybody gets their own find | Keep yours. What it costs: dividing loot is one of the reasons people talked |
| Corrupt guards, hostile cities | Farshield is simply good, Raiders are simply evil | No factions with numbers. In part 1 there is only a handful of people to be liked by. Let a *person* remember what you did. After the jump there are strangers, and reputation could return there |
| A roll for every hit | Every hit counts | Keep yours |
| Players trade equipment | Nothing decided. *Not a trading game* is proposed | Leave trade for later. With own finds for everybody there is little to trade |
| Losing experience when you die | Blueprints and crew are never lost. Experience was not mentioned | Do not lose it. But then something else has to make you careful: what is fitted stays behind, and today that costs only the flight back |

## What I would not copy

- **Waiting.** In Blackburrow a gnoll comes back after [about 22 minutes](https://wiki.project1999.com/Zone_Spawn_Timers). That gives a party time to rest and talk. A fight here lasts half a minute and you are often alone, so 22 minutes would be an empty place. I would start at five, and only where nobody is looking.
- **Repeating for its own sake.** The guide says that the player can repeat the hunt. The real quest [paid less experience each time](https://wiki.project1999.com/Moonstones), and people still did it all evening. Ours should pay in experience once, and after that only in coils.
- **Failing at the workbench.** It takes material from you without a decision that you could have made better.
- **A party that you need.** The guide shows a warrior, a cleric, an enchanter, a wizard and a scout, all awake at the same time. **That is the weakest point of the guide as a model for us.** A small game will often have one player online. Everything in it has to work alone, and get better with a friend.

**So who is the party when you are alone?** The crew talks but does not fight. The best answer in our own plans is an escort: Pim in a second Wren, who attacks what you attack and needs no orders. Orders in a fight were tried, and were too much. The weak point is that a second ship makes an easy fight easier, so this only fits in after Raiders call each other.

## What I would do, in this order

Levels 1 to 5 and then the finds are decided, and stay first.

| Step | What | Closes | You play to find out |
|---|---|---|---|
| **A. One errand, from start to end** | The Warren, with its own levels, Raiders that call each other and that come back. Marrow, Vos and six words. A caller, a coil, giving it, and Marrow's window that lights up. What you own is kept | The two gaps that can be tested alone, and step 2 of document 22 | Do you go back in after you have the caller? Do you go deeper than you had to? |
| **B. Together** | Threat by heat, assist, giving shield to a friend, Silence, and four short calls on keys, such as *my target* and *get out*. Pim as the escort | The third gap | Does somebody do something for somebody else? |
| **C. The workshop** | Two or three parts, and two recipes that want the same one | Page 3 | Do you save a part instead of using it? |
| **Later** | Reputation after the jump, a front that needs many, trade | | |

**A has to be one step.** The place without the errand is only a harder fight, and the errand without the place is only fetching. The four repairs of the fight had the same property, and there too it was right to do them together.

**What makes A more than a small step in the code:** the server knows exactly three Raiders and one result for everybody, won or lost. A place that stays needs any number of Raiders, each with its own clock, and no end. The rocks need no new technique: they already block flight, shots and sight, so the Warren can be built from them.

**What would prove A wrong:** you click through Marrow's words without reading, or you clear the mouth five times because that is the easiest way to a level.

**What this analysis cannot say:** whether an errand is fun in this game. It compares lists. Nobody has played one here.

## To choose

1. **Is step A the next thing to design, after the finds?** Or first what players do for each other?
2. **Do ordinary Raiders leave parts?** *Decided on 31 December: yes, in a locker of their own.*
3. **When you are alone, is Pim your party?** Not needed before step B.

## Sources

The guide is Stefan's, *EverQuest game design guide*, five pages, 31 December 2026. I checked the points that a rule of ours would lean on, against [Project 1999](https://wiki.project1999.com/Blackburrow), a server by fans that rebuilds 1999 to 2001. The errand with the fang, the moonstone and the stout is as the guide tells it. That page does not say which guards like you more or less afterwards, so I did not check that part. The 22 minutes, the enemies that help each other and the players who drag them to the exit are from the page on the zone and on spawn times.

What the game does was read in the code: `GameLogic/Battle.cpp`, `Raider.cpp` and `SalvageRun.cpp`, and `GameCommon/BattleMessages.h`, as of commit `cbbb983`. It was not played for this.
