# Vision

Status: 31 December 2026. **Decided:** open space without a ground shadow, one ship under your control, the outpost and the crew as screens, one universe with many players and a story of your own, levels and skills, 10 to 15 hours, one difficulty, keyboard and mouse first, English first. **Built:** flying, one way of fighting, a wreck to empty, fitting finds, levels 1 to 5 and the first evening at the station. The rest of this document is proposed. It names the later regions, so it gives away a little of the story.

## The game in one paragraph

You are a Farshield commander, sent far from Earth to recover an abandoned outpost and turn it back into the first line of defense against the Raiders. You fly out in a ship that you equipped yourself, into places nobody has charted, and decide each time how far to push before you turn back. What you bring home changes what your ship can do, and the next trip reaches somewhere the last one could not.

## Fixed by the brief

A role-playing game in space with quests, material gathering, enemies and self-built ships. Pixel art, 640 pixels wide, 2.5D isometric with shadows. The fun is Fantasy, Discovery and Challenge.

The game stands alone and matches no earlier Outpost:Commander game or story (decided). Its touchstone is a book series and not a game ([10-Story.md](10-Story.md)).

## The three kinds of fun

The terms come from the [MDA framework](https://users.cs.northwestern.edu/~hunicke/MDA.pdf) (Hunicke, LeBlanc, Zubek). A kind of fun is only useful as a goal if it can reject features, so each one has a test.

| Fun | What the player should feel | Test for a feature |
|---|---|---|
| **Discovery** (lead) | "What is that, and can I get to it?" | Does it reveal something the player did not know, and can use? |
| **Challenge** | "I got out because I planned well" | Can a better decision beat a bigger number? |
| **Fantasy** | "This is my command, my ship, my crew" | Would a commander do this, or would they delegate it? |

Discovery leads because it connects the other two: finds change the ship, and the ship sets what you dare attempt.

### Where this choice is weak

**A fourth kind of fun is in the brief, and it stays secondary** (decided). Building your own ships is Expression. With fixed hulls and equipment slots it is not a pillar, so building must earn its place through Discovery and Challenge. The danger is that it shrinks to picking the best part from a list. [07-Ships.md](07-Ships.md) has three rules against that.

**Levels pull against Challenge.** When fighting raises your level, the best strategy can be to repeat fights. Levels are decided, so the rules have to make repeating a poor way to grow: easy Raiders teach little, and assignments teach without a fight. See [05-Levels-and-Skills.md](05-Levels-and-Skills.md).

**Collecting materials pulls towards Submission**, the "pastime" kind of fun. It is the default in this genre and works against Challenge. The proposed rule is that no quest or recipe asks for a quantity that requires repeating an activity the player has already mastered.

**Discovery is the most expensive fun to make.** A secret is used up once found, and hand-made secrets do not scale for a small team. It needs systems that produce discoveries, such as reading signals, listening to Raiders and trying out finds, with a small number of hand-made places on top. In a shared universe it is harder still ([09-Shared-Universe.md](09-Shared-Universe.md)).

**Escort missions are a known sore point**, because success depends on a slow companion that you do not control. The rules in [14-Part-3.md](14-Part-3.md#an-escort-that-you-lead) are the answer on paper.

## Space, at one level

The game takes place in open space. In flight you see stars, planets and ships, with at most a very faint grid close to your own ship (decided). There is no shadow on a ground plane and no grid across the screen, because both look like flying over a floor.

**Everything flies at one level** (proposed, and built that way). A ship's place on the screen is then always its real place, and nobody has to judge heights. Shadows remain where they belong in space: on hulls and on other objects. How it looks is in [15-Look-and-Interface.md](15-Look-and-Interface.md).

## Core loop

**Seconds:** fly, look for cover, watch your heat, select, look closer, then fight or slip away.

**An expedition, 15 to 25 minutes** *(proposed)*: choose a signal at the outpost, fit the ship for what you expect, travel, find out that you were partly wrong, and decide whether to go on. Every find in the hold makes the way home weaker and slower, and that is where the tension lives. The steps are in [08-Expeditions-and-Loss.md](08-Expeditions-and-Loss.md).

**In between:** nothing presses at the outpost. Fitting the ship, talking to the crew and studying the chart are there for evenings when you do not want to fight, and the game can be stopped at any moment.

**The campaign:** what you find and learn opens the closed rooms of the station and the next region. After the story a frontier that shifts goes on for all commanders together (decided).

**What the game has of this today** is one round: a wreck, up to three Raiders that come for what you take, the way home and the hangar. Then the next round begins.

## The RPG, translated

| Traditional RPG | Here |
|---|---|
| Town | The home outpost, which grows visibly with your finds |
| Overworld | The regions and the routes between them |
| Dungeon | A dense place outside with a mouth, lanes and a back, entered with the ship |
| Party | The crew, met through screens and talk, and other commanders beside you |
| Equipment | Finds, each with its own place on the hull |
| Character class | The hull you fly |
| Experience points | A level for you, and skills for the crew that improve by doing |
| Spells | The abilities on the action bar |

**You control only the ship** (decided), so the crew has to carry the Fantasy. You choose your own name and portrait (decided, not built), the crew does the talking, and you answer with short choices. They speak during flight, have an opinion on the risks you take, and see something others miss: the engineer hears a failing reactor, the scanner operator doubts a signal. They warn, disagree and are sometimes wrong. The outpost is a set of screens that you click through, and it changes with everything you bring home.

## Discovery through the scanner

The scanner shows a signal's traits, such as *metallic, cold, still*, and never its identity. The player learns to read them. After ten hours the player is better at this, not only the character. How it works is in [04-Raiders-and-Tactics.md](04-Raiders-and-Tactics.md).

Later in the game the *absence* of a signal becomes a find as well ([10-Story.md](10-Story.md)).

## The universe: regions, each with its own rule

*Proposed. Regions get levels (decided); how high each stands is in the documents of the parts.*

| Region | What changes | Part |
|---|---|---|
| **Outpost Orbit** | Nothing. A bright sun, a planet below, plenty of room | 1 |
| **The Belt**, with **the Warren** at its edge | Cover everywhere, and it moves. In the Warren the Raiders stand close enough to help each other | 1 |
| **The Graveyard** | Farshield wrecks from the fall of the outpost, some of them bait, and Raiders that collect metal | 1 |
| **Raider Reach** | They own the scanner coverage here, you are the intruder | 1 |
| **The Wrong Stars** | Another sun, another color of light, nothing on the chart, no home to return to | 2 |
| **The Veil** | A warm nebula that hides heat, yours and theirs, and old machines that still work | 2 |

The regions of part 2 must never be visible or announced before the jump. [Part 2](13-Part-2.md) calls its dangerous place *the old place*, and nobody has said yet whether that lies in the Veil.

What exists today is one region: the outpost, the wreck, and 72 rocks between them.

## What the first picture asked for

![Reference mock-up](Images/reference-mockup.png)

This mock-up was the start. Three things follow from it.

- **It is not isometric.** The fighter is seen from above and behind, the hangars almost from the front, and the planet as a flat backdrop. In a true isometric view there is no horizon, so a planet lies *below* the action.
- **Its real resolution is lower than 640.** The art is about 418 pixels wide. At 640×360 the same sprites show about one and a half times as much space in each direction, and that suits Discovery.
- **Its interface takes a fifth of the height.** Isometric views need height, so ours is small in flight.

640×360 is settled. It is 16:9 and scales by whole numbers to 720p, 1080p, 1440p and 4K.

## What the game is not

It is not a space simulator with real flight physics, not an economy or trading game, and not an endless procedural galaxy.

**It must be fun with nobody else online**, even though it is one universe with many players.
