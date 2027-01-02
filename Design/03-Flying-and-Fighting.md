# Flying and fighting

Status: 31 December 2026. **Decided** by Stefan after playing it: the way of fighting, in [What is settled](#what-is-settled). **Built:** everything in this document, except where it says proposed. The numbers were not decided one by one and may be tuned; those below are for level 1.

This is the only way to fight, everywhere: alone, over the network, in the first evening and later in the story. What you fight, and what decides a fight before the first shot, is in [04-Raiders-and-Tactics.md](04-Raiders-and-Tactics.md). How levels and skills change the numbers is in [05-Levels-and-Skills.md](05-Levels-and-Skills.md), and what finds do in [06-Finds-and-Fitting.md](06-Finds-and-Fitting.md).

## What is settled

**Changing one of these is Stefan's choice, and needs a new entry in [02-Decisions.md](02-Decisions.md).** The numbers can be tuned without one.

| Settled | Because |
|---|---|
| **One way to fight**, everywhere, without a pause | Nobody can stop a universe that others share, and several ways side by side were a mess |
| **A and D turn the ship.** The nose never follows the target by itself, and there is no sliding sideways | You fly as in EverQuest |
| **The ship stops when you let go of W** | Otherwise you fly past what you want to attack |
| **Select, then 1 switches the automatic attack on.** Selecting alone does not attack | You select to look first. If a click also attacked, judging an enemy would be impossible |
| **The other abilities are pressed by hand**, one instead of another | Each press has to be a choice |
| **A Raider that fights you comes to you, stays and faces you** | An automatic attack only works against an enemy that keeps itself in reach and in front of you |
| **A Raider watches first, and attacks a few seconds later** | Otherwise all of them come at once, before you have looked |
| **Every hit counts in full and shows its damage** | A hit that you cannot see feels like a cannon that does not work |
| **What comes is announced**, by a mark in space or a bar that fills | It has to say *where* and *when*, not only that something comes |
| **A Raider below a quarter of its hull runs once**, slowly | It makes the end of a fight exciting, because the rest of the time it stays |

**What these leave open.** From which side you hit a Raider does not matter, because it always turns to you. If that has to matter one day, armor alone will not do it: the Raider has to be busy with somebody else.

## One fight from start to end

You select a Raider and look at what the window says about it. You press 1 and fly up to it. It turns and comes to you. You let go of W, and you both lie still, nose to nose, while your cannon fires every second. It prepares an attack, and you decide: jam it, step out of it, or take it. After its attack it lies open, and every hit does more. Below a quarter of its hull it turns and limps off, and you try to finish it before it comes back.

![A Ram marks its charge in red. The cannon keeps firing at it by itself](Images/fight-ram-test.png)

*Both pictures in this document were taken before there were levels. The window now also shows a level, and no Raider is armored in front any more.*

The skill is in keeping the target in front, in choosing the ability that answers what the Raider does, in getting out of the marks, and above all in choosing whom to attack.

## Flying

| Key | What it does |
|---|---|
| W, or arrow up | Forward |
| S, or arrow down | Brakes first, then flies backwards. Backwards is slower than any Raider, so it buys time and no safety |
| A and D, or arrow left and right | Turn the ship. It keeps its course when you let go |
| Right mouse button, held | The nose follows the mouse, about twice as fast as with the keys |
| Space | A burst out of the way: with A or D to that side, with W forward, and without any of them backwards |

| | |
|---|---|
| Top speed | 170 units per second, 70 backwards |
| Stopping | Within a second |
| Turning | About 170 degrees per second with the keys, 315 at most with the mouse |
| Burst | About 85 units in 0.2 seconds, again after half a second, 16 heat |

Rocks stop ships and shots and block the view. The whole field has 72 of them. When their number was brought down, every one that is big enough to hide behind stayed around the places where the Raiders keep to. Ships of other commanders do not stop your shots.

**You cannot fly through anything large.** The station, the wrecks, Raiders and the ships of others stop you, as rocks do. It costs no hull, and the one exception is a Ram that charges. Only rocks block a shot or a view: a fight beside the station goes on as if it were not there, except that a Ram that charges into it damages itself.

- **You stop at another commander, and do not push them.** So nobody can shove you into a rock or towards a Raider.
- **At the dock a ship that lies still makes room** for one that flies in. The crew of a ship that lies still can also go inside while somebody flies against it. Two that leave the hangar at the same moment drift apart.
- **Raiders in a fight push each other apart.** On their rounds they still pass each other. When they made room there too, more of them woke up together, and in the hardest fights 73 of 100 were won instead of 79.
- **You still fly through small things:** finds, crates, the escape pod, and the courier while it hangs on a cable.

The game has only one level of height ([01-Vision.md](01-Vision.md)), so the place of a ship on the screen is its real place.

## Selecting

| Key | What it does |
|---|---|
| Click | Selects what is there: a Raider, a find, the wreck or the outpost. Clicking on an arrow at the edge of the screen selects what it points to, and a click on nothing lets go |
| Tab | The next Raider |
| C | Looks closer at the selected Raider ([04-Raiders-and-Tactics.md](04-Raiders-and-Tactics.md)) |
| Esc | Lets go of the selection |

Selecting costs nothing, gives nothing away and works at any distance. One thing is selected at a time. If you press 1, 2, 3 or E without a Raider selected, the game takes the nearest one, and one in sight goes before one that is only a trace. If no Raider is known, it says so.

## The action bar

| Key | Ability | What it does | Heat | Again after |
|---|---|---|---|---|
| **1** | **Attack** | **On or off.** The cannon fires by itself at the selected Raider: 12 damage, and one aim point, up to three | 9 a shot | 1 second |
| **2** | **Lance** | Uses all aim points: 6, 18, 46 or 92 damage for none to three. Pushes the Raider back a little | 24 | The shared second |
| **3** | **Burner** | 4 damage, and then 48 in 8 seconds. A second one starts over and adds nothing. What burns is warm, so it cannot hide | 14 | The shared second |
| **4** | **Vent** | All heat becomes shield, 4 for every 10. Worth most just before the ship overheats | Back to 0 | 9 seconds |
| **E** | **Jam** | Stops an attack that a Raider prepares, leaves it open for 3 seconds and gives all three aim points | 15 | 10 seconds, also when there was nothing to stop |

- **The cannon and the abilities reach 250 units, and 52 degrees to either side of the nose.** Jam works in every direction within the same 250 units, and Vent needs no target.
- **The target has to be in sight.** Nothing is fired at a Raider behind a rock.
- **A shared second.** After 2, 3 or 4 the others wait a second, and so does the cannon. So each press is instead of something else, and pressing everything is a bad way to fight. Jam does not wait for it.
- **Holding a key does nothing more than pressing it.** A press that comes up to 0.4 seconds too early is remembered.
- **2 and 3 also start the attack.** Jam and Vent do not.
- **The attack goes off** when the Raider is destroyed, when you let go of it or when you lose the ship. If you go straight from one Raider to the next, with Tab or a click, it stays on. Pressing 1 while the cannon cannot reach its target never switches it off.
- **There are no dice.** Who points at the target hits it, and a cannon hit always does the same.

**In the story the abilities come one by one:** 1 and E in the first fight, then one more after each of the first three Raiders ([22-Simple-Start.md](22-Simple-Start.md#the-first-trip)).

The action bar shows which ability is ready, and lights up the Lance at three aim points, and the Jam while the selected Raider prepares something within reach. In a fight the crew says the one line that matters, such as *It is open. Hit it now!* That an officer on duty decides what E does is decided and not built; until then E is always the Jam ([04-Raiders-and-Tactics.md](04-Raiders-and-Tactics.md)).

## Heat, shield and hull

**Heat is the one limit on everything that fights.** It runs from 0 to 100. Below 25 the ship is cold and from 70 it is hot, and that decides from how far you are seen ([04-Raiders-and-Tactics.md](04-Raiders-and-Tactics.md)).

- It falls by 6 a second, and by 26 when you have not fired for 2.5 seconds.
- **At 100 the ship is overheated** until it is back at 25: the cannon fires every 2 seconds, and the shared second becomes two. The guns stutter and never fall silent.

| | At level 1 | Comes back |
|---|---|---|
| **Shield** | 40. Takes a hit first | 5 a second, 4 seconds after the last hit |
| **Hull** | 100. At zero the ship is lost | 2.5 a second, 6 seconds after the last hit |

At home, both come back much faster ([11-Station.md](11-Station.md)). What happens when you lose the ship is in [08-Expeditions-and-Loss.md](08-Expeditions-and-Loss.md).

## How a Raider fights

There are two kinds of Raider in the game. Neither has armor.

| | Ram | Lurker |
|---|---|---|
| Hull at level 1 | 480 | 300 |
| Speed | 105, slower than you | 135, slower than you |
| Before you | Flies a small round near its post | Waits cold behind a rock |
| Where it fights | Anywhere within 200 units, turned to you | Comes to 140 units and shoots from there |
| Its attack | A charge in a straight line, at 330 units a second, until 45 units past where you were, and at least 110 units far | Five bolts that follow you |
| How you see it coming | The path is drawn in red for 0.7 seconds, after 0.4 seconds of aiming | An orange bar that fills for 2 seconds |
| What it does | 18 damage | 6 damage a bolt, 30 in all |
| Your answer | Step out of the red. From there on the path does not change. Jam stops it too | Jam it, put a rock between you, or vent: from a distance a cold ship is not seen, and the attack breaks off. Stepping aside does not help |
| Open after its attack | 2.2 seconds after a miss, 1.5 after a hit, 3 when it hits a rock, which also damages it | 1.8 seconds |

![A Lurker prepares a volley, which follows the ship. E stops it](Images/fight-lurker-test.png)

- **Open** means that every hit does 1.6 times the damage. The Raider does nothing while it lies open.
- **It watches first.** For 4 seconds it only turns to you, or for 2 when you are hot or when it already heard something. If you leave its sight it forgets, at half that pace. A hit wakes it at once.
- **It gives up.** When it has not seen you for ten seconds it goes back to its post. If you just went behind a rock close by, it waits up to four seconds for you to come out.
- **It runs once,** below a quarter of its hull, for six seconds and at 70 units a second. You can catch it easily. Then it turns around and fights on.
- **At most two attack at the same time,** and never in the same moment: there is at least 0.8 seconds between the start of two attacks. Otherwise no answer would be right.
- **It goes for the nearest ship that it sees.** That this becomes the hottest one is proposed ([04-Raiders-and-Tactics.md](04-Raiders-and-Tactics.md)).

Every Raider is slower than you, so leaving always works with an empty hold. A full one makes you slower ([06-Finds-and-Fitting.md](06-Finds-and-Fitting.md)).

## Why the cannon is silent

**When the attack is on and the cannon does not fire, the game always says why, and what to do.** It stands in large letters below the ship:

| Reason | What it says |
|---|---|
| Nothing selected | *Click a Raider, or press Tab* |
| The attack is off | *1 to attack*, once the cannon could reach it |
| Behind a rock | *Behind a rock: fly around it* |
| Not in sight | *Out of sight: fly closer* |
| More than 250 units away | *Too far: fly closer* |
| Beside the nose | *A: turn left to it*, or *D: turn right to it* |

A cannon that is only loading says nothing. The same reason goes into the log of the fight ([17-Playing-and-Testing.md](17-Playing-and-Testing.md#the-log-of-the-fight)), so the log and the screen cannot tell two stories.

## Known weak points

Stefan played it with these in it and settled the way of fighting, so they are a matter of tuning. The measurements behind them are in [17-Playing-and-Testing.md](17-Playing-and-Testing.md#simulated-players).

- **It is easy against Raiders of your own level.** One Raider alone never wins against the automatic attack, and whoever uses the action bar wins everything, in any order. How you press decides how long it takes and how often you are hit, not whether you win. Levels repair this in part, because you can choose a stronger Raider.
- **There is no middle.** At 18 damage for a charge the simulated newcomer beats a Ram every time, at 20 it wins 6 to 13 of 60. One charge more or less decides, and these fights are nearly all the same. So harder hits are not the way to make it harder. Raiders that call each other are ([18-Plan.md](18-Plan.md)).
- **A Lurker is far too easy for its level** ([05-Levels-and-Skills.md](05-Levels-and-Skills.md)).
- **Whoever learns the keys in a fixed order never has to look at the enemy.** That is the known weakness of an action bar. More Raiders that ask for different answers would help more than more keys.
- **Recovering has no price.** The hull is full again in well under a minute, and nothing comes meanwhile.
- **Attacking three Raiders with only the automatic attack takes long,** up to 115 seconds. Since two of them call each other, it is also nearly always lost by whoever flies straight in.
- **The fixed camera makes facing harder than in EverQuest.** There the view turns with you. Here you read the direction of a small ship, and left becomes right when it flies towards you. The camera cannot turn, because every sprite is drawn from one side. So the enemy does more of the work by staying in front of you. If turning still feels like work, the next thing to try is a nose that slowly helps while the attack is on. That goes against what is settled, so it is Stefan's choice.
- **An automatic attack is dull alone.** EverQuest players [wrote that themselves](https://everquest.allakhazam.com/editorial/110899_Melee.htm), and got away with it because they were talking to their group. Our answer has to be the Jam, the heat and the choice of whom to fight. If it is dull all the same, more tuning will not help.
- **Flying away means not shooting.**

**Proposed, not built:** that all keys can be changed, and a cannon that does more damage from behind. The second only makes sense once a Raider is busy with somebody else.

## Tried and dropped

**Do not build one of these again without asking Stefan.** All but the first were built and played.

| What it was | Why it went |
|---|---|
| **A command pause:** time stops, and you give each of six crew stations an order. Never built | Nobody can stop a universe that others share, and Stefan wants one way of fighting everywhere |
| **Crew orders without the pause,** and a cannon that fired by itself | Four orders were too much to do while flying, and the cannon did not fire all the time |
| **Four guns on 1 to 4,** with a locked target | Each gun only had to be ready, so there was nothing to choose: holding every key won 37 of 40 simulated fights, choosing 35. Steering and shooting also asked for the same fingers |
| **The nose follows the mouse,** you slide with A and D, dodge and fire by hand | "Much better", and its difficulty was right. But Stefan wanted to fly as in EverQuest, with one way of interacting from start to end. The burst and the marks in space come from here |
| **The nose follows the locked target,** with an action bar | Its action bar and its Raiders stayed. The nose went, because then the ship flies itself |
| **Drift:** the ship glides on without W | You flew past what you wanted to attack |
| **Armor on the front of a Ram** | It always faces you, so most hits did a quarter of the damage and seemed to do nothing |
| **Raiders that keep moving:** a Lurker that hid after two volleys, a Ram that charged far past you | *"The enemy is constantly moving away"* |

**What EverQuest does, for comparison.** Turning with the arrow keys and no key for sliding comes from the [key list](https://wiki.project1999.com/Key_Bindings) of Project 1999, a server by fans that rebuilds 1999 to 2001. So does an enemy that [runs below about a fifth of its health](https://wiki.project1999.com/Flee). That it stops in reach, faces you, and is hit within about 56 degrees of your nose is how [EQEmu](https://github.com/EQEmu/Server/tree/master/zone), another server by fans, reads the game.

**Considered and never built:** guns that turn to the mouse while the keys fly the ship in a direction on the screen (Stefan flew those keys and rejected them), a ship that flies itself while you choose maneuvers (you may end up watching), more guns with their own arcs, and dice for hits and dodges. With EverQuest's kind of formula dice hardly change who wins, but they hide why.
