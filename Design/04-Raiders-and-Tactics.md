# Raiders and tactics

Status: 31 December 2026. **Decided:** heat and cover are the source of tactics, the crew talks and the officer on duty decides what E does, and the enemies after the jump are old machines. **Built:** heat, cover, the scanner, looking closer, the odds, and Raiders that watch before they attack. **Proposed:** everything else here, and all numbers.

This document is about what happens before and around a fight: who sees whom, whom you attack, and when. The fight itself is in [03-Flying-and-Fighting.md](03-Flying-and-Fighting.md).

## Heat and cover

**Heat gives you away, and rocks give cover (decided).** Everything that works hard makes heat, and heat is what others see. Large bodies block both shots and sight. Whoever is behind a rock cannot be seen or hit, and cannot see either. Nothing invisible has to be explained: cover is a rock, and heat is shown on the ship and its bars.

| Your ship | Heat, of 100 | Raiders see you from |
|---|---|---|
| Cold | Below 25 | 110 units |
| Warm | 25 to 70 | 240 |
| Hot | 70 and more | 420 |

These numbers are built. The Heat radiator makes them a third larger ([06-Finds-and-Fitting.md](06-Finds-and-Fitting.md)). Whether you are seen is always on the screen. A ship that lies still at the dock and has not fired for 1.5 seconds is hidden, but the station repairs it only after the fight ([11](11-Station.md)).

Attacking makes you hot and therefore visible, and cooling down makes you weak for a moment. That alternation gives a fight its rhythm, and rocks decide where you can take a breath. After 2.5 seconds without a shot a hot ship cools down within about three seconds. What each ability costs is in [03-Flying-and-Fighting.md](03-Flying-and-Fighting.md#the-action-bar).

**The weak point** is that hiding can become waiting. So cooling never takes more than a few seconds, and a cold ship has to be able to do something useful. Built is listening to Raiders with Suri ([11-Station.md](11-Station.md)). Proposed are drifting closer and laying mines.

**Proposed:** engines and weapons glow from blue through white to orange as they get hotter, on every ship in the same steps, and a ship behind a rock leaves a trace of heat at its edge for a few seconds.

## The scanner

### What you see

**Built.** The scanner follows nearly the same rule as the Raiders.

| | You see |
|---|---|
| A Raider that is cold and has not noticed you | Itself, within 110 units, with no rock in between |
| A Raider that is warm, or in a fight | Itself, within 420 units, with no rock in between |
| A warm Raider farther away, up to 700 units, or behind a rock | A trace: roughly where it is, or the rock it is behind |
| A Raider that you lost | Its last known place, until you can see that it is empty |

A Raider is warm while it flies and for two seconds after, while it prepares or fires a volley, for four seconds after a shot, and as long as it burns. The Focused scanner finds cold ones far ahead of the nose. The server sends only what the commander can know. The exceptions are deliberate: the mark of an attack, shots and explosions are also sent for a Raider out of sight, so that you see what comes.

### Traits

A signal has traits and no name. *Warm and pulsing* can be a reactor worth salvaging, or a Raider with its engine idling. The player learns to read them, and after ten hours the player is better at it, not the character. The lists are short so that they can be learned.

| Kind | Traits | In the game now |
|---|---|---|
| Heat | cold, warm, hot | cold, warm |
| Movement | still, drifting, turning, under power | all four |
| Material | metallic, rock, ice | metallic |
| Rhythm | steady, pulsing, irregular | steady, irregular |

A trace shows its heat at once. Looking closer with C adds one trait every four seconds. Only seeing something tells you what it is.

**Proposed for the rest of the game:** the chart remembers everything that was ever detected, and the player can add a mark. Beacons that you place give live sight around them for as long as they work. If one is destroyed, the live sight goes and the chart stays. A jammed scanner is full of noise: contacts disappear and only their last known position remains, while your own ship and its condition always stay visible. The *absence* of all noise is a find as well, see [10-Story.md](10-Story.md).

## Looking before you leap

**Built.** You first select something, then learn what it is, and only then act. Selecting never does anything else: it costs nothing, gives nothing away and works at any distance.

| You have | The window shows |
|---|---|
| A trace | The traits you know |
| A Raider in sight | Its kind, level and hull, and whether it has seen you |
| Understood its kind | The odds, and when it lies open |

You understand a kind once you have looked closer at one in sight for four seconds, seen one lie open, or destroyed one that you had recognized. That holds for every other one of its kind, also after you lose the ship, until you leave the server or it stops. So C is only for something new.

**The odds** come in five steps, *Easy*, *Good odds*, *Even fight*, *Bad odds* and *Leave now*, with blocks beside them. They weigh your level, hull, shield, hold and finds against the level, the kind and the remaining hull of the Raider. What the words are worth is measured in [05-Levels-and-Skills.md](05-Levels-and-Skills.md#what-was-measured). They know nothing of your heat, of how well you fly, or of other Raiders nearby.

**Proposed:** the window also says who would hear it, what a Raider is busy with (*it is not guarding anything, it is collecting metal*), and that it carries a find. Other commanders and beacons can be selected as well, as the wreck and the outpost can now.

## Noticing

**Built.** A Raider watches for four seconds before it attacks, or two when you are hot or when it already heard something. Leave its sight and it forgets, half as fast as it noticed. A hit wakes it at once. A Raider that has not seen you for ten seconds goes back to its post. With several commanders a Raider goes for the nearest ship it sees.

At most two Raiders attack at the same time, and two attacks never begin within 0.8 seconds of each other. Otherwise no answer would be right.

## Choosing your fight

*Built on 1 January, after Stefan said that he once stayed away from a Raider because it looked too strong. The two answers under the weak points are still proposed.*

- **Calling.** A Raider that grows sure of you calls, once. Every Raider within 150 units that is after nobody yet comes to look, **unless a rock is between them**. In EverQuest an enemy is helped by others of its kind that are close and [can see it, whether or not they can see you](https://wiki.project1999.com/Social). Here that becomes a rule about rocks.
- **The window says it before you attack.** *Another one would hear it call*, in red, or *Nobody would hear it call*, in green. The second line only shows when there is another one to be afraid of. Renn says the same aloud when you select one that is not alone. When a Raider calls, the word *Calls* blinks over it and Suri shouts.
- **Your heat decides how many you wake,** because it decides from how far you are noticed. Being out of reach of a call is not enough: whoever fights beside the other one wakes it as well. So you draw yours away.
- **Fleeing brings help.** Below a quarter of its hull a Raider runs once. It runs to the nearest other one within 450 units that is after nobody yet, and calls all the way.
- **Running home** *(built for [the trail](23-Where-To.md#as-built))*. While somebody looks for the place where the Raiders hide, whoever of the patrol is below 40% of its hull runs there instead, and does not turn back.
- **Going home.** A Raider that lost you goes back to its post and recovers slowly, 3% of its hull a second ([11](11-Station.md)). That it stays alert for half a minute is still *proposed*.

**The camp.** A Ram and a Lurker go round their posts side by side, on the way from home to the wreck. They are close enough to hear each other for about 6 seconds, and then apart for about 13. So whoever watches first finds a moment, and nobody waits long for it. The third Raider is alone. With F10 they always stand like that.

**Not in the start.** In the story the camp stands there whenever [new Raiders have come](11-Station.md), when everybody present has finished the first evening and has brought a find home. Before that Raiders still come one at a time, as in [22-Simple-Start.md](22-Simple-Start.md). In a round with a camp only the first find that is taken calls a Raider, the strongest of the three.

**Waiting and drawing one away is worth about two levels** to the simulated newcomer, with the same hands and the same keys. 200 rounds at level 1 for each row; the levels above you are those of the Ram, the Lurker beside it, and the one alone:

| Raiders above you | Attacks the first one it sees | Draws one away |
|---|---|---|
| 0, 2, 4 | 99% | 98% |
| 2, 4, 0 | 78% | 95% |
| 4, 0, 2 | 50% | 79% |
| 3, 3, 3 | 56% | 88% |
| 4, 4, 4 | 23% | 80% |
| 5, 5, 5 | 8% | 53% |

Two of them are awake at one moment in 72 to 83% of the rounds of the first, and in 16 to 23% of the second. Drawing away takes longer, 80 seconds instead of 50.

**Weak points.**

- **Against Raiders of your own level it makes no difference.** Whoever is stronger can still fly straight in. That is what levels are for, and it means that a camp has to be at your level or above to matter.
- **Help seldom arrives by fleeing.** 95% of the Raiders that flee are destroyed before they reach anybody, where about half was the aim. Running nearly twice as fast and for half as long again brought it to 92%, so it stays as it was. What could help is to run sooner, and that changes the fight itself.
- **Whoever can pull one can pull them all,** one by one, and then a camp is only slow. Against that: a patrol that passes, and a camp that starts searching when somebody has been missing for a minute.
- **A Lurker alone stays far too easy** for its level ([05](05-Levels-and-Skills.md#weak-points)). Here it matters mostly by the Ram that it brings.
- **In a shared universe people lead Raiders to others for fun,** so a Raider would have to follow only the group that woke it, until somebody else shoots at it. Not built.

### Example: ambush at the asteroid

1. You fly ahead of your freighter, towards a large asteroid. Suri reports a trace of heat along its edge.
2. You stop and look closer. A second one shows up behind it. Two at once is more than you want.
3. You wait until the first has turned away from its friend, hit it once from as far as the cannon reaches, and back off. It comes after you. The other stays.
4. It marks its charge in red. You get out of the mark, and hit it while it lies open.
5. Badly damaged, it runs towards its friend. You burn it down before it gets there.
6. You are hot now, and the second one looks your way. Behind the asteroid you cool down first.

Noticing the trace, choosing whom to attack first and knowing when to stop decide this fight. Steps 1 to 4 work today. Step 5 works as well, but it hardly ever gets there.

## Threat is heat

*Proposed, for two commanders or more.* A Raider goes for the ship that stands out most: its distance, divided by the distance at which it can be seen with its present heat. Lowest wins.

| Commander | Heat | Distance | Seen from | Result |
|---|---|---|---|---|
| A friend | hot | 300 | 420 | 0.71 |
| You | warm | 150 | 240 | **0.63, so it comes for you** |
| Another friend | cold | 100 | 110 | 0.91 |

If you cool down your number becomes 1.36: it no longer sees you, and turns to the friend who runs hot. **Running hot is the taunt, cooling down is letting go, and a rock is the way out.** Nothing new to learn and no window. A Raider changes its mind only for somebody who stands out a fifth more, and never during a marked attack, because the mark must stay true. Alone, threat does nothing.

What commanders can do for each other beyond that is in [09-Shared-Universe.md](09-Shared-Universe.md).

## Who you meet

Each enemy asks a question. A new one is first met alone, then combined, because a Lurker with a Static is a very different fight from either alone.

### Raiders

They are an alien race that prepares an attack on Earth, and they are the enemy without a twist (decided). Each has a military task, so a sharp player can read what they are planning.

| Raider | The question it asks | The answer | Its task | Its presence tells you |
|---|---|---|---|---|
| **Lurker** *(built)* waits cold behind a rock | Did you look for traces of heat? | Focused scanner, or come from the other side. Jam its volley, or put a rock in between | Cuts off supply routes | A supply ship is expected |
| **Ram** *(built)* charges along a line it marks in red | Do you see where it will go? | Get out of the red, and hit it while it lies open | Breaks beacons and outposts | An attack is coming |
| **Magpie** takes cargo and flees | What do you value? | Drop cheap cargo as bait | Carries off metal | They are building ships |
| **Static** jams the scanner | Can you fight without your scanner? | Watch the hulls themselves | Covers a larger force | Something is hiding behind it |

The two that are built, at level 1:

| | Hull | Speed | A hit does | Fights from |
|---|---|---|---|---|
| **Ram** | 480 | 105 | 18, one charge | 200 units, and charges just past you |
| **Lurker** | 300 | 135 | 6 for each bolt, five bolts in a volley | 140 units, and stays there |

Your own ship flies 170, so leaving always works unless you are loaded. A Ram that charges into a rock damages itself and lies open for longer. **The Lurker is too soft for its level,** see [05-Levels-and-Skills.md](05-Levels-and-Skills.md#weak-points). How both behave once they have noticed you is in [03-Flying-and-Fighting.md](03-Flying-and-Fighting.md#how-a-raider-fights).

An unarmed scout that only watches you and leaves has a model already. It waits for a place where noticing it matters, such as an escort.

### Old machines

After the jump you fight machines that guard their place and never chase you (decided). The **Moth** goes to heat and the **Warden** turns a beam (both proposed). They are worked out in [13-Part-2.md](13-Part-2.md).

### Named Raiders

*Proposed.* One Raider with a name in each deeper place, who carries what the next door needs, and one commander who comes back and remembers you.

## Disabling and boarding

*Proposed.* **Disabling** a ship instead of destroying it is harder and pays in information. A ship whose stern is shot out drifts, and is disabled. Any weapon can do it from behind; an ion lance does it faster and without damaging the hull. Because a Raider always turns to whoever fights it, reaching its stern needs a friend, or a ship that is busy with something else.

To board, stop beside a disabled ship and hold the same key as for salvage. It takes eight seconds and ends as soon as you move. You choose **one**: a blueprint, its orders and charts, or its pilot as a prisoner. All of it happens from the ship; there is no fighting on foot.

## Raiders adapt

*Proposed.* A trick that worked twice, they expect the third time. You see the change in their ships or formation before the fight starts. They adapt to one habit at a time, and never undo a weakness that you discovered yourself. In the first version they respond to one thing only: whether you usually come in hot or cold.

## Attacking a Raider outpost

*Proposed.* It can be attacked as soon as you find it, and a frontal attack fails. Its weaknesses can be discovered: the supply route, the shield generator, the blind side, the hour its fighters are away. One used well makes it nearly impossible, two hard, and four a triumph. No particular one is required. Your own outpost has the same kinds of weak spots, and the Raiders look for them too. The first one is worked out in [12-Part-1.md](12-Part-1.md).

## The crew in a fight

**Decided:** they talk and take no orders, and the officer on duty decides what E does and what is called out. You choose that officer before the fight, so there is no extra key. **Built:** the crew calls things out, and E is always the Jam. The choice of an officer is not built.

A proposal for the choice: Suri on the scanner shows every Raider for a few seconds, also behind rocks. The engine room throws out all heat at once. The third, Renn at the guns, jams an attack, as E does now. (In the game the skill for it is Suri's, so one of the two has to change.) Each also calls out something the others do not. **The risk** is that one of the three is always the best. It only works when what you are going to do asks for a different one now and then.
