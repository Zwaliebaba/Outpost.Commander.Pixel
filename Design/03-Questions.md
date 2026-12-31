# Questions and decisions

Status: 30 December 2026

## Decide next

No question is open. The next ones come from playing: **at which delay does flying and fighting stop feeling good**, and **is carrying a find home exciting or slow?** ([13-First-Test.md](13-First-Test.md)). What is marked *proposed* in the other documents can still be changed.

## Decision log

| Date | Decision | Reason |
|---|---|---|
| 30-12-2026 | **Q3.** Open space with a tactical grid that carries the shadows. Rejected: the whole game above a planet's rings; a mix of both | Stefan's choice; keeps the look of the mock-up |
| 30-12-2026 | **Q1.** The player controls only the ship. Outpost and crew are interactive screens. Rejected: walking around as the commander | Stefan's choice; effort goes to flying, building and exploring |
| 30-12-2026 | **Q2.** Real time with a command pause. Rejected: pure action; turn-based on a grid | Stefan's choice; fits the commander role. Worked out in [04-Combat.md](04-Combat.md) |
| 30-12-2026 | **Q5.** Equipment slots on fixed hulls. Rejected: modules on a small grid; free-form | Stefan's choice; far less art and easier to balance. Worked out in [05-Ships.md](05-Ships.md) |
| 30-12-2026 | **Q6.** Expression is not a fourth pillar | Follows from Q5; reopen if ship building gets more depth |
| 30-12-2026 | **Q7.** Render sprites from 3D models, then touch up. Rejected: everything by hand; an artist or bought assets | Stefan's choice; shadows and facings come from one model. Worked out in [06-Art-Direction.md](06-Art-Direction.md) |
| 30-12-2026 | **What a sprite file contains.** One DDS per object with material, light and normal; the shader picks the color from the palette. Rejected: a color DDS plus a normal map; color only, without a normal map | Stefan's choice; explosions can light a ship without leaving the palette. Worked out in [17-Art-Pipeline.md](17-Art-Pipeline.md) |
| 30-12-2026 | **Q11.** Keyboard and mouse first. Rejected: controller first; both equal | Stefan's choice; pointing during the pause is fastest with a mouse. Worked out in [04-Combat.md](04-Combat.md) |
| 30-12-2026 | **Q10.** Hopeful frontier with a dark secret. Rejected: heroic adventure; lonely and mysterious; dry humour | Stefan's choice. Worked out in [07-Story-and-Crew.md](07-Story-and-Crew.md) |
| 30-12-2026 | **Q13.** The raiders are survivors of Outpost Six and were hiding you. Rejected: plain enemies; only one group of them | Stefan's choice; the secret sits in the main mechanic. See [07-Story-and-Crew.md](07-Story-and-Crew.md) and the enemy table in [04-Combat.md](04-Combat.md) |
| 30-12-2026 | **Q9.** A destroyed ship becomes a recoverable wreck; blueprints and crew are never lost. Rejected: return to last save; permanent loss | Stefan's choice; failure creates the next quest. Worked out in [09-Loss-and-Progress.md](09-Loss-and-Progress.md) |
| 30-12-2026 | **Q13 revised.** The Raiders are evil aliens preparing an attack on Earth. The twist that they were hiding you is dropped | Stefan's choice, replaces the earlier Q13 |
| 30-12-2026 | **Q4.** The setting is StarWatch, with a lost outpost, the Raiders and a vanished advanced race with faster-than-light communication and wormholes | Stefan's storyline, see [07-Story-and-Crew.md](07-Story-and-Crew.md) |
| 30-12-2026 | **Q3 revised.** No shadows on a ground plane. Shade falls only on ships and objects | Stefan: with a ground shadow it no longer looks like space |
| 30-12-2026 | **Q14.** StarWatch is simply good and did not know why the outpost was lost. Rejected: StarWatch kept it quiet; one officer knew | Stefan's choice; the secret moves to the vanished race |
| 30-12-2026 | **Look.** The in-flight picture is the reference: black space, stars, at most a faint grid near the ship. Rejected: a full-screen grid, and lines around stations or shade | Stefan confirmed this with the picture |
| 30-12-2026 | **Old race.** The player does not know they exist until a device is found after several assignments. Trying it leads to a completely different part of the galaxy. Their fate stays a mystery | Stefan's storyline; replaces the proposal that the Raiders wiped them out |
| 30-12-2026 | **Q12.** The reference is a book series, Vaughn Heppner's The Lost Starship and its sequels, not a game | Stefan's choice |
| 30-12-2026 | **Q15.** The old race is called the Quiet. Rejected: the Wayrights; the Lamplighters | Stefan's choice. The Raider jammer Hush is renamed Static to avoid confusion |
| 30-12-2026 | **Q16.** StarWatch is now called Farshield. Older entries in this log keep the old name. Rejected: StarShield (SpaceX's military network); Outer Watch | Stefan's choice. No trademark check done yet |
| 30-12-2026 | **Halden** was a prisoner of the Raiders and kept the device's secret. Rejected: died in the raid; fate unknown | Stefan's choice |
| 30-12-2026 | **After the first jump** you are stranded for a while. Rejected: travelling back and forth at once | Stefan's choice; trying the device is a real risk |
| 30-12-2026 | **Q8.** The game is 10 to 15 hours long. Rejected: 5 to 6 hours; 25 hours or more | Stefan's choice |
| 30-12-2026 | **Light and shade** are only for the looks. Rejected: a rule of play | Stefan's choice. Replaced by heat and cover, see below |
| 30-12-2026 | **The repository** stays public, story included | Stefan's choice |
| 30-12-2026 | **Q17.** No experience points or levels. Rejected: levels for the commander; levels for the crew only | Stefan's choice; growth through ships, equipment, crew and knowledge |
| 30-12-2026 | **Heat and cover** are the source of tactics: heat gives you away, and large bodies block shots and scanners. The exact rules and numbers in [11-Rules.md](11-Rules.md) stay proposed until the first test | Proposed after light and shade became looks only; accepted when Stefan merged it |
| 30-12-2026 | **Interface.** The two pictures in [06-Art-Direction.md](06-Art-Direction.md) are the reference, in flight and during the pause. Rejected: a pause where only the selected station opens; less in flight | Stefan's choice |
| 30-12-2026 | **Commander.** You choose a name and a portrait. The crew does the talking and you answer with short choices. Rejected: a fixed character; never seen or named | Stefan's choice |
| 30-12-2026 | **Finding the Quiet.** By missing noise on the scanner. The patches are visible from the first hour and mean something only after the device is found. Rejected: only through the devices | Stefan's choice. The patches must be larger than in the first drawing |
| 30-12-2026 | **After the jump** you meet a friendly living people who use the old devices without understanding them. Rejected: alone there; a people you can't trust | Stefan's choice |
| 30-12-2026 | **The ending.** The Raider attack is always stopped. Then you decide who gets the devices, which changes the closing scenes. Rejected: one fixed ending; a war you can lose | Stefan's choice |
| 30-12-2026 | **Difficulty.** One level, with separate aids the player can switch on. Rejected: easy, normal and hard; no options | Stefan's choice |
| 30-12-2026 | **Language.** English first, with room in the panels for longer words. Rejected: English and Dutch from the start; English only | Stefan's choice |
| 30-12-2026 | **An earlier world.** The game stands alone and matches no earlier Outpost:Commander game or story | Confirmed by Stefan |
| 30-12-2026 | **The first test** starts now, with flying only: the Wren, rocks and both ways of steering. Fighting and the pause follow if flying is fun. Rejected: the whole first test at once; designing further first | Stefan's choice. See [13-First-Test.md](13-First-Test.md) |
| 30-12-2026 | **Steering.** A and D turn the ship, W is thrust and S brakes. Rejected: keys that give a direction on the screen | Stefan's choice after flying both |
| 30-12-2026 | **Drift** is right in principle, but a little less of it | Stefan, after flying. Sideways drift dies out a third faster now |
| 30-12-2026 | **Full screen.** The game starts in borderless full screen | Stefan's choice |
| 30-12-2026 | **Client and server.** The game becomes a client and a server later. The code is split into six libraries for that now, in one executable for the time being | Stefan's choice. See [ADR-004](ADR/ADR-004-client-server-libraries.md) |
| 30-12-2026 | **Many players in one world.** This is what the client and the server are for. Rejected: one player with a clean split; a few friends together | Stefan's choice. Reverses "not multiplayer" in the vision. The effects are in [15-Shared-World.md](15-Shared-World.md) |
| 30-12-2026 | **What players share.** Everyone flies the same regions and can meet; outpost and assignments are your own. No pause in shared space. Rejected: one war for everyone; own space with a shared base | Stefan's choice. Limits the command pause of Q2. See [15-Shared-World.md](15-Shared-World.md) |
| 30-12-2026 | **Players never attack each other.** Rejected: only in marked regions; everywhere | Stefan's choice; everyone serves in Farshield |
| 30-12-2026 | **Players and each other, refined.** Not on day one. Later they interact more, and there may be regions where you can move to and fight other players | Stefan. Softens the entry above |
| 30-12-2026 | **The next step** of the first test is fighting without the pause: two Raiders, heat, cover, and orders that run while the fight goes on. Rejected for now: two ships over a network; rewriting the design first | Stefan's choice |
| 30-12-2026 | **Textures** are DDS files, and rendering is Direct3D 12 | Stefan's choice. Uncompressed, because block compression damages pixel art. See [ADR-003](ADR/ADR-003-sprite-sheet.md) |
| 30-12-2026 | **Tests.** Every library has its own test DLL, `<Library>Tests`, in the folder `Tests` | Stefan's choice |
| 30-12-2026 | **How you shoot.** Tab or a click locks a target, and 1 to 4 each fire a gun at it, with a time to wait. The guns turn by themselves. Replaces the cannon that fired by itself and the four crew orders. Rejected: aiming with the mouse; guns that point forward | Stefan's choice after playing: the first version was too complex, and the cannon did not fire all the time. What the crew does in a fight is open again. See [04-Combat.md](04-Combat.md) |
| 30-12-2026 | **How you steer a fight.** The nose follows the mouse, W flies there, A and D slide, Space is a burst out of the way. The left button fires forward, the right button charges a heavy shot, E uses the one special slot. Attacks are marked in space, and leave the Raider open. Heat is the one limit. Replaces turning with A and D, and the locked target with guns on 1 to 4. Rejected: flying one way and shooting another; commanding the helm; playing all three side by side | Stefan's choice from [16-Fight-Controls.md](16-Fight-Controls.md), after playing two versions that did not satisfy |
| 30-12-2026 | **Packages.** NuGet packages from Microsoft are allowed, and the game is packaged as MSIX | Stefan's choice. See [ADR-005](ADR/ADR-005-msix-and-microsoft-packages.md) |
| 30-12-2026 | **The fight with the mouse stays**, and its difficulty is about right | Stefan, after playing: "much better" |
| 30-12-2026 | **The next step** is two ships over a network, over msQUIC, with an adjustable delay | Stefan's choice. See [ADR-007](ADR/ADR-007-two-ships-over-a-network.md) |
| 30-12-2026 | **No pause in any fight**, also not in your own assignments. Ends Q2, the command pause | Stefan's choice; one way of fighting everywhere |
| 30-12-2026 | **The crew in a fight.** They talk, and the officer on duty decides what E does and what is called out. You choose that officer before the fight, so there is no extra key | Stefan's choice. See [04-Combat.md](04-Combat.md) |
| 30-12-2026 | **Windows 11 and Windows Server 2022 or newer**, for the game and for the server. No Windows 10, no Linux | Stefan's choice; that is what msQUIC with Windows' own encryption needs |
| 30-12-2026 | **What sharing the world gives on day one.** Traces of others, such as beacons and wrecks, and fighting side by side. Everyone gets their own find | Stefan's choice. Refines "not on day one" above. See [15-Shared-World.md](15-Shared-World.md) |
| 30-12-2026 | **After the story: a frontier that shifts.** Raiders take and lose regions, signals move, and all commanders push the front together | Stefan's choice |
| 30-12-2026 | **The next step** is salvaging and fitting: a wreck, two finds with room for one, the trip home, and the find on the Wren | Stefan's choice. How it works is proposed, see [08-First-Hour.md](08-First-Hour.md) and [13-First-Test.md](13-First-Test.md) |
| 31-12-2026 | **A log of the fight, and first an analysis of what is missing from EverQuest**, instead of trial and error. Until then the way Raiders move stays as it is | Stefan's choice, after he could not attack. See [13-First-Test.md](13-First-Test.md) and [ADR-015](ADR/ADR-015-fight-log.md) |
| 31-12-2026 | **One way to fight.** Fly as in EverQuest, where A and D turn the ship and the nose does not follow the target. Attack a selected target with the action bar. The normal attack goes by itself. This ends the nose that follows the mouse, the fight with the mouse, and the locked target as a separate way to fight | Stefan's choice, after playing all three. That one key switches the attack on and off, and that the special abilities stay by hand, is how we read "like EverQuest". See [13-First-Test.md](13-First-Test.md) and [ADR-014](ADR/ADR-014-one-fight.md) |
| 31-12-2026 | **An enemy that stands and fights.** Four repairs in one step, before the next playtest: Raiders stay and face you, the ship stops when you let go of W, every hit of the cannon counts, and Raiders hit less hard. Replaces the drift of 30 December. Rejected: keeping the drift; changing the plan first | Stefan's choice, after the analysis in [22-EverQuest-Gap.md](22-EverQuest-Gap.md) |
| 31-12-2026 | **Fewer asteroids.** Less than half are left. That those near the Raiders' posts stay, as cover, is our choice | Stefan's choice. See [13-First-Test.md](13-First-Test.md), step 6 |
| 31-12-2026 | **Moving as in EverQuest**, in the fight with guns that fire by themselves: W and S fly forward and back, A and D turn the ship, and a mouse click selects. No sliding sideways for now | Stefan's choice. See [13-First-Test.md](13-First-Test.md), step 5 |
| 31-12-2026 | **Interacting as in EverQuest, around the fight with the mouse.** *(The fight with the mouse was replaced later that day, see above.)* You select, consider and pull. Q makes the guns live, and then it is the fight as it was. Rejected: guns that fire by themselves, to compare; deciding after playing the locked target | Stefan's choice. The rules and numbers in [20-EverQuest-Interaction.md](20-EverQuest-Interaction.md) stay proposed |
| 31-12-2026 | **Room for the interface.** One size, 640×360, with two alphabets: the small one for lists, values and item descriptions, the large one for story, crew talk and warnings. Rejected: a finer layer for the interface; large letters only; a larger picture for everything | Stefan's choice. The view and the ships are fine as they are. See [18-Interface-Room.md](18-Interface-Room.md) |
| 31-12-2026 | **A second way to fight, to compare.** *(Compared, and replaced by one fight, see above.)* A locked target and an action bar, as in World of Warcraft, beside the fight with the mouse. An experiment: which one stays is open | Stefan's choice. See [19-Locked-Fight.md](19-Locked-Fight.md) |
| 31-12-2026 | **The next step** is skills through use, with a design first. Whether they may make a ship stronger is open, because it touches Q17 | Stefan's choice. See [23-Skills.md](23-Skills.md) |
