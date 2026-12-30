# ADR-004: Libraries for a client and a server

30 December 2026. Decided by Stefan. Replaces the layout of ADR-001.

## Context

The game will become a client and a server. For now both are combined in `OutpostCommander.exe`, which will be split later. Code that grows together in the meantime would be hard to pull apart then.

## Decision

Six static libraries, as in the table of AGENTS.md §2: `NeuronCore`, `NeuronServer` and `NeuronClient` for the engine, `GameCommon`, `GameLogic` and `GameApp` for the game. What a library may build on is enforced by `Build/CheckProjectFiles.py`, so a client library that reaches for server code fails the build.

- **Tests follow the libraries.** Each library has its own test DLL in `Tests/<Library>Tests` (Stefan). It may use what its library may use, and the project check refuses more. So the drawing of `GameApp` is tested with a snapshot made by hand, which proves that a client needs nothing else.
- **The server decides.** `GameLogic` plays the simulation in ticks of 1/120 second. `GameApp` draws and decides nothing.
- **Two messages.** A `BattleCommand` goes to the server and a `BattleSnapshot` comes back. Both are plain structures in `GameCommon`. Today they are passed by a function call.
- **What never changes is not sent.** Client and server each build the rocks from the same seed.
- **The snapshot holds only what the commander may know.** A Raider behind a rock is not in it, and an unidentified one has no name. The server decides that, so a changed client has nothing to reveal. A test guards it.
- **Movement is shared.** `FlightModel` is in `GameCommon`, so that a client on a slow connection can predict its own ship.

## What this leaves open

- How the messages travel, and what they look like as bytes. A structure in memory is not a wire format: it has padding and no version.
- **The delay.** Turning the ship directly feels right because the answer comes within a frame. With a server elsewhere the client must predict its own ship and correct it. That is the hardest part of the split, and nothing of it exists yet.
- **Equal results.** Prediction and the shared rocks assume that client and server calculate the same. Two builds with different compiler settings may not (R16). Before the split, either both are built the same way or the server sends the rocks.
- **Many ships.** The goal is many players in one world (decision log). `GameLogic` now plays one ship with one command.
- **Shots and flashes** are sent whole within 460 units, also from a Raider that is out of sight. That is on purpose for now: you see where a shot comes from.
- **The command pause.** It cannot exist in shared space. See [15-Shared-World.md](../15-Shared-World.md).
