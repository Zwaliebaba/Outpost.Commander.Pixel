# Engineering decisions

Status: 1 January 2027. One file for each decision about how the game is built. What the game is stands in the [design documents](../README.md), and what Stefan has decided about it in [02-Decisions.md](../02-Decisions.md). Each file says who chose what.

| Number | Decision | Touches |
|---|---|---|
| [002](ADR-002-rendering-and-scaling.md) | Draw at 640×360, enlarge by whole numbers, filter nothing | `NeuronClient` |
| [004](ADR-004-client-server-libraries.md) | Six libraries, so that client and server can part. The server decides, the client draws | All projects, `Build/CheckProjectFiles.py` |
| [005](ADR-005-msix-and-microsoft-packages.md) | The game is an MSIX package. NuGet packages from Microsoft are allowed, nothing else | `OutpostCommander`, the workflow |
| [006](ADR-006-msquic-and-pix.md) | MsQuic for the network, PIX events for the renderer | `NeuronCore`, `NeuronClient` |
| [007](ADR-007-two-ships-over-a-network.md) | In datagrams: numbered commands, whole pictures, and a client that predicts its own ship | `GameLogic`, `GameCommon`, `GameApp`, `NeuronCore` |
| [008](ADR-008-surface-sprites.md) | One DDS per object with material, light and normal. The shader picks the color | `NeuronClient`, `GameApp`, `Tools`, `Art` |
| [009](ADR-009-sound.md) | XAudio2 with 3D sound, described by `Audio.json` | `NeuronClient`, `GameApp`, `Assets` |
| [010](ADR-010-two-alphabets.md) | A large and a small alphabet, with a width per letter | `NeuronClient`, `GameApp`, `Tools/BakeSprites.py` |
| [012](ADR-012-select-and-consider.md) | Selecting is only in the client. Looking closer happens on the server | `GameApp`, `GameLogic` |
| [014](ADR-014-one-fight.md) | One way to fight, with the automatic attack and the action bar in shared code | `GameCommon`, `GameLogic`, `GameApp` |
| [015](ADR-015-fight-log.md) | A log of the fight in the player's documents, with one reason for a silent cannon | `GameApp`, `OutpostCommander` |
| [016](ADR-016-levels-and-skills.md) | Progress travels with the ship and is kept by the server, with a copy in `commander.json` | `GameCommon`, `GameLogic`, `OutpostCommander` |
| [017](ADR-017-story-of-one-commander.md) | Every commander has their own story. The server decides it, the client has the texts | `GameCommon`, `GameLogic`, `GameApp` |
| [018](ADR-018-finds-storage-and-hangar.md) | A find has one state and one place, and is drawn on top of the ship | `GameLogic`, `GameApp`, `Tools/RenderSprites.py` |
| [019](ADR-019-arm64.md) | ARM64 next to x64, built and tested by Stefan and not by the workflow | All projects, `Build/CheckProjectFiles.py` |
| [020](ADR-020-sectors.md) | Places are an int64 sector and a float inside it. A region lies in one sector | `GameCommon`, `GameLogic`, `GameApp` |
| [021](ADR-021-small-parts.md) | Small parts are numbers beside the finds, and the same Raider always leaves the same | `GameCommon`, `GameLogic`, `GameApp` |
| [022](ADR-022-cppwinrt.md) | COM through C++/WinRT, and nothing from WRL | `NeuronClient`, `OutpostCommander`, `Build/CheckProjectFiles.py` |
| [023](ADR-023-story-steps.md) | The step of the story follows from the story, and is not stored | `GameCommon`, `GameLogic`, `GameApp` |
| [024](ADR-024-canvas.md) | Letters, panels, rows and buttons are in the engine. One area for drawing and for clicking | `NeuronClient`, `GameApp` |
| [025](ADR-025-texts.md) | One JSON file with texts per language. The code decides which one is shown | `NeuronClient`, `GameApp`, `Assets` |
| [026](ADR-026-debug.md) | One header for `NEW`, `DebugTrace`, `Fatal` and the asserts. An assert is for our own mistakes, never for what arrives | `NeuronCore`, `Build/CheckProjectFiles.py` |
| [027](ADR-027-universe-map.md) | The client alone remembers what the commander flew past, in `map.json` | `GameApp`, `OutpostCommander` |
| [028](ADR-028-server-program.md) | `OutpostServer.exe`, a server without a window, and how it is measured | `OutpostServer`, `NeuronServer`, `GameLogic`, the workflow |
| [029](ADR-029-reliable-stream.md) | Who you are, what you own and what you do in the station go over one reliable stream. A picture names the record it belongs to | `NeuronCore`, `GameCommon`, `GameLogic`, `GameApp` |
| [030](ADR-030-warren.md) | The Warren is part of the rock field, its guards use the three places for Raiders, and no ship squeezes through a gap that is too narrow | `GameCommon/Warren`, `GameCommon/Obstacles`, `GameLogic/Battle` |
| [031](ADR-031-own-server.md) | The game starts its own server, joins it, and leaves none behind | `OutpostCommander`, `OutpostServer`, the workflow |
| [032](ADR-032-server-memory.md) | A server is known by its key and a player by a secret, and the server keeps one file for each commander | `NeuronCore`, `GameLogic`, `GameApp`, `OutpostServer` |
| [033](ADR-033-courier.md) | Each commander has their own courier. It hangs on a cable with a longest length, and its place is not stored | `GameCommon/Courier`, `GameLogic/StoryRun`, `GameLogic/Battle` |
| [034](ADR-034-second-ship.md) | The kind of ship travels with every ship. Who is fooled is decided for each Raider and each commander | `GameCommon/SecondShip`, `GameLogic/Battle`, `GameLogic/StoryRun`, `GameApp/WorkshopView` |
| [035](ADR-035-passkeys.md) | Players sign in with a passkey that our own server knows. What is signed names the server, so it is good for no other one | `NeuronCore/Passkey`, `NeuronClient/PasskeyPrompt`, `GameCommon`, `GameLogic/AccountDesk`, `GameApp/AccountView` |
| [036](ADR-036-passkey-to-play.md) | One server at a fixed address, and nobody plays there without a passkey. The first account owns it and gives out invitations | `GameCommon/ServerProgram`, `GameLogic/AccountDesk`, `GameLogic/BattleServer`, `OutpostCommander/Session` |
| [037](ADR-037-palette-looks.md) | A look, such as hit or friend, is a set of colors in `Palette.dds` and never a tint | `Art/PaletteLooks.json`, `NeuronClient/Sprite.h`, `GameApp/GameCanvas.h` |
| [038](ADR-038-solid-ships.md) | The station, the wrecks and every ship stop a ship. What stands still is a list of circles that both sides build, and what moves only ever stops itself | `GameCommon/Solids`, `GameCommon/Obstacles`, `GameLogic/Battle`, `GameCommon/Prediction` |
| [039](ADR-039-connection-screen.md) | Without a server, a picture of the signal says where it stops, with what to check below it. The last picture of the game stays behind it, and a note warns first | `GameApp/ConnectionView`, `OutpostCommander/Session` |
| [040](ADR-040-wall.md) | The wall before the key belongs to each commander. Both sides keep two lists of solid things and choose by the story | `GameCommon/Warren`, `GameCommon/Solids`, `GameLogic/Battle`, `GameApp/BattleClient` |

## A new one

- **When:** a file format, a message, the shape of a subsystem, a new package, or an exception to a rule in `AGENTS.md`. Not for a number that is being tuned.
- **The next number is 039.** The file is `ADR-039-<slug>.md`. Numbers are never used again, also not those of the list below.
- **In the same commit** as the change that it describes, with a line in the table above.
- **It has** a title, the date, whether it is accepted, who chose what (Stefan, or Claude and not confirmed), the context, the decision and the consequences. The consequences say what it rules out.
- **Figures are measured**, and the text says how.
- **It says what is true now.** When a later change alters a part, correct the file in that change. When a decision is replaced as a whole, move what still holds into the new file, remove the old one and add it to the list below.

## Retired numbers

The files are in the history of the repository.

| Number | Was | What still holds is in |
|---|---|---|
| 001 | The first layout of the solution, with four projects | [004](ADR-004-client-server-libraries.md) |
| 003 | All sprites in one sheet, as a DDS | [008](ADR-008-surface-sprites.md), the rule for the DDS format |
| 011 | The fight with a locked target, as a second way to fight | [014](ADR-014-one-fight.md) |
| 013 | Guns that fire by themselves, as a third way to fight | [014](ADR-014-one-fight.md) |
