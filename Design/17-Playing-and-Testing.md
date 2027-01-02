# Playing and testing

Status: 31 December 2026. **Built:** the game as it can be played now, its keys, its files, the network test and the simulated players. **Proposed:** how to test with people, and what to measure for the whole game. The way of working in [How a change to playing is made](#how-a-change-to-playing-is-made) is a rule for this repository, and stands in `AGENTS.md`.

## Starting

The game is for Windows 11, or Windows Server 2022 or newer (decided). Only playing over a network really needs it. It is built from `OutpostCommander.slnx` with Visual Studio 2026; how is in `AGENTS.md`. It starts in full screen and connects by itself to the server at `outpost.zwaliebaba.com`. `--server <name or address>` makes it go to another one, and `--server 127.0.0.1` to one on the same computer.

**The first time it asks for a passkey** ([ADR-036](ADR/ADR-036-passkey-to-play.md)). Choose *Make an account*, type a name, and let Windows make the passkey: with your phone if you want to play on another computer too. Write down the recovery code that follows. After that this computer is remembered, and the game starts with the first evening, or where you left the story. **The first account on a server owns it.** Everybody after that needs an invitation from the owner, and types it before the name.

What there is to play now:

1. **The first evening at the station** ([11-Station.md](11-Station.md)): a dark outpost, a broken breaker, forty made beds and the first Raider, in [eight screens](22-Simple-Start.md).
2. **The wreck and the way home** ([06-Finds-and-Fitting.md](06-Finds-and-Fitting.md)): six finds, and a Raider for each of the first three that you take.
3. **The fight** ([03-Flying-and-Fighting.md](03-Flying-and-Fighting.md)), alone or with up to four commanders.
4. **Levels 1 to 5 and six skills** ([05-Levels-and-Skills.md](05-Levels-and-Skills.md)), which are kept.

## All keys

### In flight

| Key | What it does |
|---|---|
| W or arrow up, S or arrow down | Forward; brake and backwards |
| A and D, or arrow left and right | Turn |
| Right mouse button, held | The nose follows the mouse |
| Space | Burst out of the way |
| Click, Tab | Select; the next Raider |
| C | Look closer at the selected Raider |
| 1 | Attack on or off |
| 2, 3, 4, E | Lance, Burner, Vent, Jam |
| F, held | Brakes the ship and works: takes the find, the caller or the parts in reach, or goes into the station at home |
| G | Drops the find that was taken last |
| T | Renn calls the selected Raider, if he has the caller, or Ines laid her line |
| K | What the crew has learned. K or Esc closes it. The fight goes on behind it |
| I | The locker: what is in it, what is at home, and who wants something of it. I or Esc closes it. It also shows itself for a moment when something goes in |
| M | The universe map. M or Esc closes it, and so does a Raider that attacks. The ship flies on behind it |
| H | All keys. H or Esc closes them. The fight goes on behind it |
| R | Only with F10: fight again after the last Raider, or after a lost ship. In the story new Raiders come while you are in the station |
| Esc | Closes the map, then the keys, then the skills, then the locker, then lets go of the selection. Twice within 3 seconds, with nothing selected: leaves the game |

### In the station

| Key | What it does |
|---|---|
| Click | On the first evening it goes on, and so do W and Esc. Later it chooses a room, a thing, a person or a word. Gives the caller or parts to somebody. While somebody speaks, it goes on |
| H | The hangar, where finds are put on the ship. When you bring something home, a click on what you brought opens it |
| Up, down or click, then Enter or a second click | In the hangar: choose a find, and put it on the ship or take it off |
| Esc | From the hangar back into the station, and from the station into the ship |
| W, or arrow up | Straight into the ship. In the hangar, arrow up chooses a find |

### Always

| Key | What it does |
|---|---|
| Esc, then Enter | Your account: another passkey, a new recovery code, signing out other computers, and for the owner of the server an invitation. The game goes on behind it |
| F9 | Opens the folder with the log of the fight |
| F11 | A window, and full screen again |

### Only to test

**These keys work in a Debug build.** In a Release build they are off, so that others do not have them, and `--test-keys` turns them on ([ADR-036](ADR/ADR-036-passkey-to-play.md)).

| Key | What it does |
|---|---|
| F4 twice, within 3 seconds | Everything from the start on the server, as a new player: level, skills, finds, parts and story. Your account stays, and the server keeps one copy of what was. The delay and the loss of F5 to F7 stay |
| F5, F6 | 50 ms less or more delay, up to 500 |
| F7 | Loses 0, 5 or 10 of every 100 messages. What must arrive comes later instead |
| F8 | Prediction off and on, to feel what it does |
| F10 | Only the fight, with a Ram and two Lurkers, inside the program and without the server. F10 again goes back |


Starting `OutpostCommander.exe` with `--art-preview` shows every texture instead of the game: up and down for the texture, left and right for the picture, Space to animate, L for light, Home for all ships, Esc to close.

## What the game writes

Everything is in the folder `OutpostCommander` in your documents, or in the public documents when Windows protects yours. **When OneDrive gives two computers the same documents,** the second one has a folder of its own in it, such as `Computer-LAPTOP`, and everything below is in there ([ADR-032](ADR/ADR-032-server-memory.md)). Nothing is sent anywhere, except that your name, level, skills, finds, parts and story go to the server.

| File | What it holds |
|---|---|
| `commander.json` | A copy of level, skills, finds and parts, as long as the server is on this computer. A server takes it once, when you make an account and it does not know you yet |
| `story.json` | The same for the story |
| `Server`, a folder | The commanders and accounts of the server on this computer, one file for each. A file with `-before` is from before the last F4 twice |
| `servers.json` | Your secret for each server, hidden by Windows. Whoever loses it signs in again with the passkey or the recovery code |
| `map.json` | What you flew past. Throw it away for a dark map |
| `commander-before.json`, `story-before.json`, `map-before.json` | What you had before the last F4 twice. To go back, close the game, give them the names without *-before*, and throw `servers.json` away |
| `fight-log.txt` | The log of this game |
| `fight-log-previous.txt` | The log of the game before |

A file that cannot be read never stops the game. It is kept as `commander-broken.json`, `story-broken.json` or `map-broken.json`, and a new one begins ([ADR-016](ADR/ADR-016-levels-and-skills.md), [ADR-017](ADR/ADR-017-story-of-one-commander.md)). A changed file is a stronger ship on a server that does not know you yet, and as long as everybody is invited that is accepted ([05-Levels-and-Skills.md](05-Levels-and-Skills.md)).

### The log of the fight

It holds every key, what was selected, whether the attack was on, each shot and hit, and each time that the cannon fell silent, the reason. Once a second it adds where your ship and its target were, and at the end how the time was spent, such as *In reach 70%, behind a rock 12%*. It writes `SILENT WITHOUT A REASON` when nothing stands in the way of the cannon and it still does not fire for a second, which would be a defect. When a fight feels wrong, this file is the first thing to look at. How it works is in [ADR-015](ADR/ADR-015-fight-log.md).

## Two ships over a network

Up to four copies of the game fly around the same rocks and fight the same Raiders. The server listens on UDP port 27437, and all copies must be the same build. How it works is in [ADR-007](ADR/ADR-007-two-ships-over-a-network.md).

**On the computer that `outpost.zwaliebaba.com` leads to, the game starts the server,** and stops it again ([ADR-031](ADR/ADR-031-own-server.md)). Everywhere else it only connects, and that works as long as the first one plays. As long as the name is not known in the internet, every computer needs it in its file `C:\Windows\System32\drivers\etc\hosts`, with the address of the computer with the server. Windows can ask there once whether others may reach the server. Saying no keeps everybody else out.

**To let a server go on without you,** start `OutpostServer.exe` with a double click before the game ([ADR-028](ADR/ADR-028-server-program.md)). Take the Release build. The game then plays on that one and does not stop it. It says how many commanders are there, and Ctrl+C stops it.

When the last commander leaves, the region begins anew. A server remembers you ([ADR-032](ADR/ADR-032-server-memory.md)). When it does not answer, is full, has another version of the game, or is not the server that was at that address before, a screen says so, and there is no game until that is solved. If the server has really moved to another computer, take the old one out of `servers.json`.

**When the server does not answer,** the screen shows the addresses of the computer with the game and three things to check, in this order. The keys on it can be clicked, and L shows the log. In the middle of a flight a note appears first, and after five seconds of silence the last picture stays behind the screen ([ADR-039](ADR/ADR-039-connection-screen.md)). The window of the server shows its own addresses, warns when the name leads somewhere else, and says *A game has reached this server* whenever one gets there. When it never says so, something is in between: the address is another one, or Windows does not let UDP port 27437 through its firewall. The log of the fight has the code of MsQuic after `SERVER`.

**What is where:** your commander is on the server. A second copy of the game on the same computer asks for a passkey, and needs an account of its own to fly beside the first. When a Raider is after you and the connection ends, your ship stays for ten seconds and can be lost. Come back in time, and you go on with it.

**Your commander on another computer:** choose *Sign in with a passkey* there, with a passkey **in your phone**, or use the recovery code. A passkey of Windows Hello works only on the computer where it was made. A computer stays signed in. How it works is in [ADR-035](ADR/ADR-035-passkeys.md).

The upper right corner shows how long an answer takes, when the server is on another computer. Other commanders are blue. Shots pass through friends, and whoever loses their ship jumps home in the pod while the others fight on.

| Added delay, there and back | Measured until the server answers |
|---|---|
| 0 ms | 25 ms |
| 50 | 79 |
| 100 | 129 |
| 200 | 237 |
| 300 | 345 |

**What is known.** An earlier way of fighting still worked for a simulated player at 300 ms and with 10 of every 100 messages lost, and got worse at 500. **Stefan tried the fight of now with 100 ms added, and it still feels good** (1 January 2027). It has not been measured with delay. After a hit by a Ram at 200 ms the ship can jump visibly once, because the client cannot know about the hit. And a fight gets easier with each friend ([09-Shared-Universe.md](09-Shared-Universe.md)).

**What to find out by playing:**

1. At which delay above 100 ms does it stop feeling good, and what goes wrong first: turning, stepping out of a mark, or the Jam?
2. Does the other ship move smoothly?
3. Is fighting side by side more fun than alone, or only busier?

## Simulated players

The tests in `Tests/GameLogicTests` play hundreds of fights in seconds with the rules of the game itself. They stand for people, and they are not people.

| Player | What it does | What it proves |
|---|---|---|
| **Newcomer** | Sees everything 0.4 to 0.9 seconds late, holds A or D a little too long or too short, flies up to a Raider, lets go of W, never dodges | Whether a fight works for somebody who plays for the first time |
| **Pilot** | Reacts after 0.2 to 0.33 seconds, steps out of every mark, never gets lost and never forgets a key | Whether one way of pressing keys is better than another. **That it wins proves nothing** |

There is also one that plays the first evening ([11-Station.md](11-Station.md)).

**The Newcomer,** 60 fights a row, against Raiders of its own level and without any practice. *Can fire* is counted from the first hit on a Raider until it is gone, except while it runs. *Silence* is the longest one of a fight, in the middle fight of the 60. *All three* are a Ram and two Lurkers as they stood until 1 January, far apart. Now two of them stand together and call each other; what that does is in [04](04-Raiders-and-Tactics.md#choosing-your-fight).

| Plays with | Sees late by | Against | Won | Average length | Can fire | Silence |
|---|---|---|---|---|---|---|
| Only 1 | 0.5 s | A Ram | 60 | 35 s | 99% | 0.0 s |
| Only 1 | 0.8 s | A Ram | 60 | 35 s | 98% | 0.2 s |
| Only 1 | 0.5 s | A Lurker | 60 | 22 s | 95% | 0.9 s |
| Only 1 | 0.8 s | A Lurker | 60 | 23 s | 93% | 1.3 s |
| Only 1 | 0.5 s | All three | 26 | 85 s | 97% | 1.1 s |
| Only 1 | 0.8 s | All three | 36 | 89 s | 95% | 1.5 s |
| Everything | 0.5 s | A Ram | 60 | 12 s | 100% | 0.0 s |
| Everything | 0.8 s | A Ram | 60 | 18 s | 100% | 0.0 s |
| Everything | 0.5 s | A Lurker | 60 | 7 s | 78% | 0.9 s |
| Everything | 0.8 s | A Lurker | 60 | 10 s | 78% | 1.3 s |
| Everything | 0.5 s | All three | 60 | 35 s | 93% | 0.9 s |
| Everything | 0.8 s | All three | 60 | 49 s | 87% | 1.4 s |

**The Pilot,** 60 fights a row, against all three:

| How it presses | Won | Average length | Times hit |
|---|---|---|---|
| Chooses | 60 | 29 s | 0.0 |
| A fixed order, without looking | 60 | 33 s | 10.0 |
| Chooses, but never jams | 60 | 32 s | 10.0 |
| Presses everything, all the time | 60 | 75 s | 12.8 |
| Only 1 | 60 | 110 s | 20.0 |

Both tables were made before there were levels and finds, so they hold for a bare Wren at level 1. What stronger Raiders do is in [05-Levels-and-Skills.md](05-Levels-and-Skills.md), and what each find is worth in [06-Finds-and-Fitting.md](06-Finds-and-Fitting.md).

**Real keys in the real game.** A clumsy script that presses real keys in the real game had its target in reach for 70% of the time, on the way from one Raider to the next included, and for 94% from the first hit on a Raider until it was gone. In 100 seconds it destroyed two of the three with only the automatic attack. This is the only check that also covers the screen, the keys and the selection.

**Spread the reaction time** over the fights of one measurement. With one fixed value the share of wins can jump between 4 and 100% for the same change.

## How a change to playing is made

Several fights were built from a description and did not survive being played. The one that stayed was made in this order, so a change to flying, fighting or the controls follows it:

1. **Look at the whole before repairing a part.** Follow one moment of play from start to end, write down everything that breaks it, and say what the target is. Repairs that only work together are built together, as one change.
2. **Write the checks before the code,** with numbers: what must be possible, how often, for how long.
3. **Let clumsy players try it,** such as the Newcomer.
4. **Play the real game with real key presses,** and read the log.
5. **Then one playtest by Stefan,** with the checks that failed named beforehand. Whether it is fun is his verdict.

### Why the whole first

The fight before the present one had four defects: a Ram that circled the ship instead of facing it, hits on its armor that nobody could see, a ship that glided on without W, and Raiders that hit too hard once they stayed. Each was repaired alone in a simulation, and then all together. Only the automatic attack, 60 fights against one Ram:

| | Cannon could fire | Won | Lost | No end after 4 minutes |
|---|---|---|---|---|
| As it was | 32% | 2 | 45 | 13 |
| Only a ship that stops | 23% | 0 | 0 | 60 |
| Only a Ram that faces you | 79% | 0 | 60 | 0 |
| Only no armor | 42% | 27 | 33 | 0 |
| Only less damage | 36% | 16 | 31 | 13 |
| **All together** | **97%** | 20 | 40 | 0 |

**No single repair worked.** The four defects held each other up, and trying one after the other would have felt like going in circles.

### Why a pilot that wins proves nothing

The Pilot won 80 of 80 fights that Stefan could not play:

1. **It fought in a way nobody else does.** It kept its distance, so it never met the circling Ram.
2. **It was asked whether it won,** and never how long the cannon was silent, or whether anything visible happened.
3. **It cannot get lost.** It knows where every Raider is, also outside the screen.
4. **It never forgets.** Its attack is always on and its target always selected.
5. **It was made together with the fight,** so what was wrong with the fight looked normal.

So a fight has to pass with clumsy players, and on what a person notices. **The checks that every change to the fight has to pass,** for each kind of Raider alone and for all three:

- The cannon can fire at least 75% of the time, from the first hit on.
- It is never silent for longer than 3 seconds in the middle fight, except while a Raider runs.
- With the abilities, the Newcomer wins every fight against its own level. With only the automatic attack it wins some of the fights against all three, and not nearly all.
- A Ram that starts at any distance and in any direction attacks within 5 seconds.
- A script with real keys in the real game has its target in reach at least 80% of the time, from the first hit on. The checks above are in the tests; this one is done by hand.

Two goals that were set beforehand were not met, and Stefan settled the fight with that known: the automatic attack alone should have won 30 to 70% against one Ram and wins all, and no fight should have taken longer than 90 seconds.

## What to ask while playing

**The fight**

1. Did you look at the Raider or at the action bar?
2. Did you ever press a key because of what a Raider did, or only because it was ready?
3. Is it too easy? Did you once back off while one was watching?
4. Do A and D turn too fast, too slow or right, while your fingers also have to reach 1 to 4?
5. When you were hit, did you know why, and what you should have done?
6. Are 72 asteroids right?

**The wreck and the finds**

1. Did you ever leave a find behind on purpose, or drop one to fight?
2. Did you change what you use between two trips, and did the ship feel different?
3. Which find would you never put on? That one has to change.

**Levels**

1. Do you want the next level, or do you forget that there is one?
2. Do you pick the hard Raider, or stay away from it?
3. Do you look at the lines about what was learned, or at the fight?
4. Is a Ram four levels above you exciting, or only longer?

**Raiders that call each other** (F10, or the story after the first evening and the first find)

1. Did you wait and plan before you pressed 1, or did you find out afterwards that there were two?
2. Did you notice that one called the other, and did you know why?
3. Did you read the line about who would hear it, or did you look at where they flew?
4. Was drawing one away clever, or only waiting?

**The second ship** ([27](27-A-Ship-From-Scrap.md), after the courier)

1. What did you fetch first, and why?
2. Did you attack a Raider because of what it carried?
3. Did you look at the ship in the hangar each time you came home, or did you fly out at once?
4. Did you try both ways, and which ship do you fly now?
5. Did you ever lose sight of which of the red ships was yours?

The questions about the first evening are in [11-Station.md](11-Station.md), those about the network above.

## Questions for the whole game, in order of risk

1. **Is flying and turning towards a target fun?**
2. **Do players understand heat and cover without explanation?** Can they say why they were seen?
3. **Can you fly, watch and shoot at the same time?** Crew orders were too much, and so were four guns. Now the cannon fires by itself and four keys are left.
4. **Can everything be read at 640×360?** Direction, friend or enemy, what is ready.
5. **Does carrying something home feel exciting or slow?**
6. **Does losing the ship lead to a plan or to frustration?**

## Testing with people

*Proposed.* This is a hobby project, so three to five people who have not read the design are enough for each round. Watch without helping, and ask afterwards: what happened, why, and what do you want to do next? If two people get stuck in the same place, change that first.

## Walk through on paper first

*Proposed.* These need no game, only somebody with the rules at the table:

- Every route and both answers in question 2 of [part 1](12-Part-1.md), and all three solutions in question 4.
- Losing the ship before the generator runs, right after the jump, and a fourth time.
- A player who dismantles everything, loses every cargo and spends every crate on something else.

## What to measure for the whole game

*Proposed.* The length of 10 to 15 hours is decided. Whether it is affordable is not known. Measure two things: how many hours a ship costs from model to finished sprite, with the Wren as the first one ([16-Art-Pipeline.md](16-Art-Pipeline.md)), and how long the first hour really takes to play. If six hulls or thirteen assignments turn out to be too much, shorten part 3 first and never the moment of the jump.
