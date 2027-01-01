# ADR-028: A server program of its own

1 January 2027. Accepted. That there is one, and that it comes before more of the story, is decided by Stefan. How it works is chosen by Claude and not confirmed.

## Context

The server was a part of the game. It ticked in the picture loop of whoever pressed F2, so a hitch on that screen slowed the fight for everybody, and the fight was over when that game closed. The plan is in [24-Client-and-Server.md](../24-Client-and-Server.md).

## Decision

**`OutpostServer.exe` is a console program.** It builds on `NeuronCore`, `NeuronServer`, `GameCommon` and `GameLogic`, and on nothing of the client. `Build/CheckProjectFiles.py` refuses anything else. The game connects to it with F3, as to a copy of the game.

- **`RegionHost`** in `GameLogic` holds the regions. A real server plays **one**, because everybody is in one place (decided, [09](../09-Shared-Universe.md#when-there-are-thousands)). Four commanders fit in it, and a fifth is turned away. More regions exist only for measuring.
- **When the last commander leaves, the region begins anew.** Before, somebody always stayed: the player who was the server. On a server that goes on, the next one would find the Raiders and the round of somebody else.
- **`TickTimer`** in `NeuronServer` wakes the program for every tick, with a high-resolution timer of Windows. An ordinary one can be two ticks late. After a hitch of more than a tenth of a second time is lost, and nothing leaps ahead.
- **`TickMeter`** counts the ticks that were not done before the next one. The server says so when a minute has less than 99 of 100 on time.
- **`--measure <players> <seconds>`** lets simulated players connect to it over the real network of the same computer. The workflow runs it with 100 for 30 seconds. It fails when somebody did not get in, or heard less than 90 of 100 pictures. How fast it was is printed and not checked, because that depends on the computer.

## Consequences

- **The game still has a server inside,** for playing alone and for F2. Stefan has decided that everybody plays on a server, also alone. That can only happen when the server remembers commanders, so until then both exist, with the same code.
- **The server remembers nothing.** Who joins still says how far they have come ([ADR-016](ADR-016-levels-and-skills.md)).
- It is not in the MSIX package of the game. It needs `msquic.dll` beside it.
- Everything runs on one thread, apart from MsQuic's own. Whether that is enough is measured below.
- The simulated players run in the same program and take their part of the processor, so what is measured is the worse case.

## Measured

With 100 simulated players in 25 regions of four, in the fight alone, for 3,600 ticks, on a computer of GitHub. The players run in the same program.

| Build | Ticks on time | One tick for all 25, on average | At worst | Players that came in | Pictures heard |
|---|---|---|---|---|---|
| Debug, 1 January 2027 | 6 of 100 | 20.5 ms | 69.9 ms | 100 of 100 | 100 of 100 |
| **Release,** 1 January 2027 | 100 of 100 | 1.0 ms | 5.8 ms | 100 of 100 | 100 of 100 |

A tick may take 8.3 ms. **Start a server as Release.** Debug checks every step through every list and is about twenty times as slow, which is still enough for one region. To measure Release again, start the workflow by hand and choose it.
