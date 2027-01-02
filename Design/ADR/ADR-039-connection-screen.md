# ADR-039: The screen without a server

2 January 2027. Accepted. Stefan asked for a fancier screen when there is a network problem, judged a drawing of every moment, and chose to build all of it. The details are chosen by Claude.

## Context

There is no game without the server ([ADR-036](ADR-036-passkey-to-play.md)), so everybody sees this screen at some time. It was two lines of text on black. It did not say where to look first, and when the server went away in a fight the picture turned black without a warning.

## Decision

**A picture that says where it stops.** Your ship is this computer and a beacon is the server, both with their address. A signal flies between them. The beacon is dark when nothing came back, lit when the server answered, and broken when another server answers. Each sign also has a word, so nothing depends on color alone.

**One panel below it:** what happened, what to do about it, the keys, and when the next try comes. When nothing answers it has three checks, in the order in which they are quick to make. On the computer with the server the first two make no sense, so there it points at the log. The frame is yellow only when the game waits for the player.

**The keys can be clicked.** `L` shows the log, as F9 does in the game.

**A warning comes first.** When no picture has come for one second, a note says so over the game, with a bar that is full after five seconds. That is when MsQuic gives up, and both use `GONE_AFTER_MILLISECONDS`.

**The last picture stays.** `Main` keeps the sprites of the last frame of the game, and `ConnectionView` draws them darkened behind the panel until the commander plays again. They are drawn without lights.

**Your own doing is no loss.** Starting over and the fight of F10 never show a lost connection.

## Consequences

- **The game cannot know where a signal got lost.** The red cross means that nothing came back, and never where the fault is.
- What the server really does with a ship in a fight is in `BattleServer::IsLeft`: it stays ten seconds. The text says so, and has to change with it.
- `ConnectionView` names each trouble in one table. A new answer of the server needs a line there and its texts.
