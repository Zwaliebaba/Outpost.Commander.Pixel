# A locked target and an action bar

> **Replaced on 31 December 2026.** There is one way to fight now, and Stefan settled it after playing: [13-First-Test.md](13-First-Test.md#what-is-settled). Do not build this one again without asking him. Its action bar and its Raiders came along. The nose that follows the target and F9 did not. The rest of this document is how it was.

Status: built on 31 December 2026 as a second way to fight, **beside the current one and not instead of it**. Stefan asked whether the World of Warcraft way of fighting would work here, and chose to play it with a locked target and an action bar. Which of the two would stay was open then.

![A Lurker was jammed and lies open, and the gunner has aimed as well as possible: now the lance](Images/locked-fight-test.png)

**F9 starts it, F4 the fight with the mouse.** Both use the same rocks and the same three Raiders.

## What went wrong the first time

The second version of the fight also locked a target and had four guns on 1 to 4 ([16-Fight-Controls.md](16-Fight-Controls.md)). The automatic pilot won 37 of 40 by holding all four keys and 35 by choosing. Each gun only had to be ready, so there was nothing to decide. World of Warcraft has the same keys but three things that version lacked, and they are what is built here:

1. **One cooldown for everything.** After an ability the next one waits a second, so each press is instead of another one.
2. **Abilities that need each other.** One builds something up, another uses it.
3. **Enemies that ask for an answer.** Something visible is being prepared, and one key stops it.

## How it plays

| Input | What it does |
|---|---|
| Tab, or a click on a Raider | Locks it. The nose follows it. An ability without a target takes the nearest |
| W, A, D, Space | Closer, circle left and right, burst out of the way |
| Right button, held | The nose follows the mouse instead, to fly away |
| 1 Cannon | 12 damage, and one aim point, up to three. 11 heat |
| 2 Lance | Uses all aim points: 6, 18, 46 or 92 damage. 24 heat |
| 3 Burner | Burns 8 seconds for 48 damage. A second one starts over and adds nothing. What burns is warm and cannot hide. 14 heat |
| 4 Vent | All heat becomes shield, 4 for every 10. So it is worth most just before the ship overheats. Every 9 seconds |
| E Jam | Stops an attack that is being prepared, opens the Raider for 3 seconds and gives all three aim points. Every 10 seconds, **also when there was nothing to stop**. Does not wait for the shared second. 15 heat |

**The Raiders.** The Ram charges as before, along a red mark that you step out of. The volley of a Lurker now follows you, so stepping aside does not help. It prepares it for two seconds with an orange bar. Three answers: jam it, put a rock between you, or vent, because a cold ship is not seen from far. With two Lurkers there is only one Jam. Raiders have half as much hull again, because nothing misses.

## What the automatic pilot says

400 fights for each way of pressing keys. The flying is the same in all of them, so only the keys make the difference. It reacts after 0.2 to 0.33 seconds.

| How it presses | Won | Average length | Times hit |
|---|---|---|---|
| Chooses | 381 of 400 | 43 seconds | 3.5 |
| A fixed order, without looking | 354 | 50 | 7.9 |
| Chooses, but never jams | 323 | 48 | 10.6 |
| Holds every key | 251 | 68 | 14.0 |
| Only the cannon | 41 | 152 | 17.8 |

**Choosing is real this time.** A test guards it.

**The weak point is the second row.** Whoever learns the order *burner, three times cannon, lance, three times cannon, lance, vent* and holds Jam wins 88% without looking at the enemy. That is the known weakness of this style: once you know the order, it is carrying it out. World of Warcraft hides that behind a dozen abilities, levels and gear, and this game decided against levels. More Raiders that ask for different answers would help more than more keys.

**Network delay is no reason to choose it.** The expectation was that a locked target forgives a slow connection better than aiming and dodging. The pilot does not confirm that. 60 fights each:

| Added delay, there and back | Locked: won, times hit | With the mouse: won, times hit |
|---|---|---|
| 0 ms | 60, 3.6 | 60, 0.0 |
| 100 | 58, 3.7 | 60, 0.2 |
| 200 | 58, 3.2 | 60, 0.1 |
| 300 | 57, 5.2 | 60, 0.0 |
| 500 | 52, 6.1 | 54, 3.6 |

Both hold up to 300 ms and both get worse at 500. The pilot does not get annoyed by a ship that jumps, so how it feels is still for a person to say.

## What to look for while playing

1. After which of the two do you want to press R again?
2. Did you look at the Raider or at the action bar?
3. Did you ever press a key because of what a Raider did, or only because it was ready?
4. Did 1 to 4 get in the way of A and D? In the second version that was the complaint.
5. Try F6 up to 200 ms in both. Does one of them suffer less?

**What would prove this way wrong:** if you find the order within a few fights and stop looking. **What would prove it right:** if a fight with friends asks for it, with one who jams and one who draws the fire. That is not built.

Not in this version: the finds, the officer who decides what E does, roles for groups, and enemies with phases. The numbers stand in `GameCommon/Abilities.h` and `Abilities.cpp`.
