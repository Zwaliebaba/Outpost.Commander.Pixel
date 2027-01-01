# ADR-007: How copies of the game share a fight

30 December 2026. Accepted. That it is built over msQUIC, with an adjustable delay, is decided by Stefan. How it works is chosen by Claude and not confirmed.

## Context

Many players will share one universe ([09-Shared-Universe.md](../09-Shared-Universe.md)). The riskiest part is how steering feels when the server is far away, so that is built first and small: up to four commanders between the same rocks.

## Decision

**The server decides, 120 times a second.** A client sends only what its commander presses. `BattleServer` plays one numbered command per ship per tick. When none has arrived it repeats what was held, without the presses, and when too many wait it shortens the queue, so that a hiccup does not leave a lasting delay.

**The client predicts its own ship.** Each answer from the server says which command it has played. The client takes that picture and plays every later command on top of it (`Prediction.cpp`), with the same code as the server (`CombatShip.cpp` and `Abilities.cpp` in `GameCommon`). So ship, guns and heat answer at once, and only hits wait for the server. Raiders, friends and shots are moved forward to the same moment, so a marked attack comes when it seems to come. A correction fades in about a quarter of a second, and jumps when it is larger than 60 units.

**Keys and pictures are datagrams of at most 1100 bytes.** Nothing of it is sent again. What must arrive goes over a stream beside them ([ADR-029](ADR-029-reliable-stream.md)). A client repeats its unconfirmed commands, at most 64 in a packet, 60 times a second. The server sends a whole picture 40 times a second, so a lost message is overtaken by the next one. A picture that does not fit leaves out shots of commanders before those of Raiders.

**A client introduces itself first,** over the stream. The level, the finds and the story of a commander go to the server before the first command ([ADR-016](ADR-016-levels-and-skills.md)).

**Nothing from outside is trusted.** Every number that arrives is checked, and a message that is too short, too long or nonsense is dropped whole. Tests cut and damage messages at every place.

**Playing alone goes the same way**, over a link inside the program. There is one path to test, and the added delay and loss work without a second computer.

**The parts:** `Link` is the interface in `NeuronCore`, with `LocalLink`, `DelayedLink` for the delay and loss, and `QuicLink` over MsQuic. `Session` in the executable puts them together. The keys are in [17-Playing-and-Testing.md](../17-Playing-and-Testing.md).

**The server listens on UDP port 27437.** From 49152 on, Windows hands ports out and sets blocks of them aside, so a higher port cannot be used on every computer. On one computer the block was 50365 to 50464.

**Versions.** The protocol is named `outpost-battle-3`, and `BattleWire.cpp` holds the version of the messages. A server answers another version that it is another one, so client and server must be the same build. Whoever changes a message raises that number.

## Consequences

- **The client does not check who the server is.** The test server makes its own certificate, and the client accepts any. The traffic is encrypted, but somebody in between could pose as the server. That is acceptable for a test on your own network. **It has to change before there are accounts.**
- The key of that certificate is stored in Windows for the current user, under the name `OutpostCommanderTestServer`, because Windows does the encryption in another process.
- Client and server both need Windows 11 or Windows Server 2022. `msquic.dll` is loaded when somebody first plays over a network, so playing alone does not need it.
- Anyone who can reach the port can join while a copy is the server. There is no password, and there are at most four commanders.
- `msquic.dll` is listed as content of the executable, because the MSIX package does not pick it up otherwise (Stefan wants it in the deployment for sure). The workflow fails when it is missing. **After an update of the NuGet package, the version in that path changes too.** Forgetting it stops the build.

## What this does not solve

- **Shots do not look back in time.** The server does not work out what a commander saw when they fired. Because everything is drawn at the moment the server will hear the command, aiming still works, but a Raider that turns in that short time is not where it was drawn.
- **More than one region.** A ship can leave the region ([ADR-020](ADR-020-sectors.md)), but there is no other one to arrive in, and no other server.
- **Who may see a friend.** Friends are always shown, wherever they are. In a region with many commanders that is too much to send.
- **Who the server is.** With F2 it still lives inside a copy of the game, and when that copy closes, the fight is over for everyone. `OutpostServer.exe` ([ADR-028](ADR-028-server-program.md)) goes on.
