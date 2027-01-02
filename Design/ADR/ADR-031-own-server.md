# ADR-031: The game starts its own server

1 January 2027. Accepted. That the game starts and stops `OutpostServer.exe` is asked by Stefan. How it works is chosen by Claude and not confirmed.

## Context

Stefan has decided that a commander always lives on a server, also alone ([24](../24-Client-and-Server.md#playing-alone)), and that the first server runs on his own PC. With [ADR-028](ADR-028-server-program.md) that meant starting a second program before every game, and stopping it afterwards.

## Decision

**On the computer that has the address of the server, the game starts it.** There is one fixed address since [ADR-036](ADR-036-passkey-to-play.md). `ServerProcess` in `OutpostCommander` starts `OutpostServer.exe` from the folder of the game, without a window, and the game joins it over the real network code. On every other computer the game only connects.

- **The server stops when its standard input ends.** The game holds the other end of that pipe and never writes to it. Windows closes it when the game ends, in whatever way: closed, crashed, or stopped by the debugger. So there is nothing to clean up, and the server still gets the time to stop properly. On a normal end the game waits for that, five seconds at most.
- **The server says `READY`** on its standard output once the game can join. What it writes goes to the output window of Visual Studio.
- **There is one server for each port on a computer.** A second one finds the mutex of the first and ends with code 3. The game then joins the one that is there. So a second game on the same computer plays along with the first, and is asked for a passkey as if it were another computer. A server that somebody started by hand is used and never stopped.
- **When the server is gone, the game starts a new one,** for example when the first of two games closes. How far the commander is goes along. This also happens after a long stop at a breakpoint, because the server drops whoever is silent for five seconds.
- **When the server cannot start,** a screen says so, and the game goes on trying. The log of the fight has the reason after `SERVER`. Only F10 still plays inside the program.

`OutpostCommander.vcxproj` builds the server first, and `Build/PackageServer.targets` puts it beside the game and into the MSIX package. `Build/CheckOwnServer.ps1` starts the real game twice on the computer of the workflow, makes an account, signs in with it in the other game, kills one, closes the other, and looks at which servers are left.

## Consequences

- **Everything goes over QUIC.** A mistake there shows up in every game, and not only with friends.
- **The computer with the address listens on UDP port 27437.** Windows asks once for each place of the program whether others may reach it. Saying no keeps everybody else out.
- **When the game on that computer closes, everybody else loses the connection.** Start `OutpostServer.exe` by hand when it has to stay.
- A server that was started by hand from an older build is found as well, and then says that it has another version. Nobody plays until it is replaced.
