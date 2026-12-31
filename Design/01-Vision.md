# Vision

Status: proposed, 30 December 2026

## The game in one paragraph

You are a Farshield commander, sent far from Earth to recover an abandoned outpost and turn it back into the first line of defence against the Raiders. You fly out in a ship you built and equipped yourself, into places nobody has charted, and decide each time how far to push before you turn back. What you bring home becomes the next ship, and the next ship reaches somewhere the last one could not.

## Fixed by the brief

An RPG in space with quests, material gathering, enemies and self-built ships. Pixel art, 640 pixels wide, 2.5D isometric with shadows. Fun focus on Fantasy, Discovery and Challenge.

## The three kinds of fun

The terms come from the [MDA framework](https://users.cs.northwestern.edu/~hunicke/MDA.pdf) (Hunicke, LeBlanc, Zubek). An aesthetic is only useful as a goal if it can reject features, so each one below has a test.

| Fun | What the player should feel | Test for a feature |
|---|---|---|
| **Discovery** (lead) | "What is that, and can I get to it?" | Does it reveal something the player did not know, and can use? |
| **Challenge** | "I got out because I planned well" | Can a better decision beat a bigger number? |
| **Fantasy** | "This is my command, my ship, my crew" | Would a commander do this, or would they delegate it? |

Discovery leads because it is the one that connects the other two: finds feed the shipyard, and the shipyard sets what you dare attempt.

### Where this choice is weak

**A fourth kind of fun is in the brief, and it stays secondary.** Building your own ships is Expression. With fixed hulls and equipment slots it is not a pillar, so ship building must earn its place through Discovery and Challenge. The danger is that it shrinks to picking the best part from a list; [05-Ships.md](05-Ships.md) has three rules against that.

**Collecting materials pulls towards Submission**, the "pastime" kind of fun. It is the default in this genre and it works against Challenge. The proposed rule is that no quest or recipe ever asks for a quantity that requires repeating an activity the player has already mastered.

**Discovery is the most expensive fun to make.** A secret is used up once found, and hand-made secrets do not scale for a small team. It needs systems that produce discoveries (see scanning and dismantling in [02-Ideas.md](02-Ideas.md)) with a small number of hand-made places on top.

**Escort missions are a known sore point.** The mock-up's example quest is "Escort the supply ship", where the player's success depends on a slow companion they do not control. It becomes a strength if the player commands the freighter and equipped it.

## What the mock-up tells us

![Reference mock-up](Images/reference-mockup.png)

**It is not isometric yet.** The fighter is seen from above and behind, the hangars almost from the front, and the planet as a flat backdrop. In a true isometric view the camera looks down and there is no horizon, so a planet cannot sit beside the station. It has to lie *below* the action as in the studies below.

**Its real resolution is lower than 640.** The image is 1672 pixels wide and its art pixels are roughly 4 image pixels, so the art is about 418 pixels wide. At 640×360 we can keep these sprite sizes and show about one and a half times as much space in each direction, or keep the framing and draw finer detail. More visible space suits Discovery, so that is the proposal.

**The interface takes about a fifth of the height.** Permanent bars at the bottom leave a wide, low window, and isometric views need height. Proposal: a compact interface that expands when needed.

**640×360 is a good frame.** It is 16:9 and scales by whole numbers to 720p, 1080p, 1440p and 4K.

## The shadow problem

Shadows need a surface to fall on, and open space has none. A first solution put them on a grid below the ships. That gave clear heights, but it looked like flying over a floor and no longer like space, so it has been dropped.

The solution is to take away the need for it: **everything flies at one level.** Then a ship's place on the screen is always its real place, and nobody has to judge heights. Shadows remain where they belong in space, on hulls and on other objects.

![In flight](Images/study-space-flight.png)

In this picture the front of the freighter lies in the shadow of the outpost, while its engines are still in the sun. This picture is the reference for the look of the whole game (Stefan's preference). The command pause kept it and only added the weapon arc of the selected ship. *(There is no pause any more; the picture stays as a reference for the look.)*

![Command pause](Images/study-space-pause.png)

## What the game is not

It is not a space simulator with real flight physics, not an economy or trading game, and not an endless procedural galaxy.

This list used to end with "not multiplayer". That is reversed: the game becomes one world with many players (Stefan, 30 December 2026). What that does to the rest is in [15-Shared-World.md](15-Shared-World.md).
