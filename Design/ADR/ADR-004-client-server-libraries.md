# ADR-004: Libraries for a client and a server

30 December 2026. Accepted. The six libraries, the split into client and server, and one test DLL for each library are Stefan's choice. How the server and the client divide the work is chosen by Claude.

## Context

The game will become a client and a server, for many players in one universe. Both are still in `OutpostCommander.exe`, and since 1 January 2027 the server is also a program of its own ([ADR-028](ADR-028-server-program.md)). Code that grew together would have been hard to pull apart.

## Decision

One solution, `OutpostCommander.slnx`, with six static libraries and two executables:

| Library | Side | Namespace | May build on |
|---|---|---|---|
| `NeuronCore` | Engine, client and server | `Neuron` | nothing |
| `NeuronServer` | Engine, server | `Neuron` | `NeuronCore` |
| `NeuronClient` | Engine, client | `Neuron` | `NeuronCore` |
| `GameCommon` | Game, client and server | `Game` | `NeuronCore` |
| `GameLogic` | Game, server | `Game` | `NeuronCore`, `NeuronServer`, `GameCommon` |
| `GameApp` | Game, client | `Game` | `NeuronCore`, `NeuronClient`, `GameCommon` |

`Build/CheckProjectFiles.py` enforces the last column, so a client library that reaches for server code fails the build. `OutpostServer` is built on the server side only. `OutpostCommander` is the only one that may use both sides, as long as the game has a server inside. It holds the entry point, the main loop, the network session and the files of the player. Everything else worth testing is in a library.

- **Tests follow the libraries.** Each library has its own test DLL in `Tests/<Library>Tests`. It may use what its library may use. So `GameApp` is tested with snapshots made by hand, which proves that a client needs nothing else.
- **The server decides.** `GameLogic` plays the simulation in ticks of 1/120 second. `GameApp` draws and decides nothing.
- **Two messages while playing.** A `BattleCommand` goes to the server and a `BattleSnapshot` comes back. Both are plain structures in `GameCommon`, and travel as bytes ([ADR-007](ADR-007-two-ships-over-a-network.md)).
- **What never changes is not sent.** Client and server each build the rocks from the same seed.
- **The snapshot holds only what the commander may know.** A cold Raider behind a rock is not in it, a warm one is only a trace at the rock, and an unidentified one has no name. The server decides that, so a changed client has little to reveal. A test guards it. The mark of an attack is sent with its exact place, also from a Raider out of sight.
- **Movement is shared.** `FlightModel` and `CombatShip` are in `GameCommon`, so that the client can predict its own ship.
- **`Art` and `Tools` are not projects.** `Art` holds the models and pictures that the textures are made from, `Tools` the scripts that make them. Neither ships.

## Consequences

- **Equal results are assumed.** Prediction and the shared rocks need client and server to calculate the same. Two builds with different compiler settings may not (R16 in `AGENTS.md`). The two programs are built from one solution, with the same settings.
- **Shots are sent whole within 460 units, and flashes wherever they are,** also from a Raider that is out of sight. That is on purpose for now: you see where a shot comes from.
- `GameLogic` plays up to four ships. Many players in one universe is a different size, and is only a proposal yet ([19-Servers.md](../19-Servers.md)).
