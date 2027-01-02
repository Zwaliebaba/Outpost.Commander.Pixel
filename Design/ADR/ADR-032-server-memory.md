# ADR-032: The server remembers commanders

1 January 2027. Accepted. That a commander lives on a server, and that storage is built now, is decided by Stefan. How it works is chosen by Claude and not confirmed, also that a commander moves from the files to the server.

## Context

How far a commander had come was in files on the computer of the player, and every server believed them. Anybody could change them in a text editor, go back to an older copy, or save a ship by leaving before the last hit. And the client accepted any server, so no secret could be sent to one.

## Decision

**A server is known by its mark,** the SHA-256 of the public key in its certificate. Windows keeps the private key under the name `OutpostCommanderServer`, for one user of one computer, so the mark stays when the server starts again or gets another address. The client remembers which mark answered at which address, and ends the connection before it has said anything when it is another one. There is no certificate from an authority, because a server at home has no name that one could vouch for. That is the way of SSH.

**A player has a secret for each server,** 32 random bytes that the client makes at the first contact. They go in the hello, over the encrypted stream. The server keeps the SHA-256 of them and never the secret. No server learns what another one knows. The client keeps marks and secrets in `servers.json`, the secrets hidden with the data protection of Windows (`NeuronCore/Secret`), so only the same user on the same computer can read them. The plan said that the server makes the secret. That would need one message more, and a lost answer would lose the commander.

**`CommanderArchive` in `GameLogic` has one file for each commander,** in `Server` in the folder of the game in the documents. The name is the hash, and level, finds, parts and story are in one file that is replaced as a whole (`NeuronCore/SafeFile`). All commanders are in memory, and a thread of its own writes. A tick never waits for the disk.

- **When:** at once when finds, parts, level, points or story change, at most every ten seconds for practice, when somebody leaves, and when the server stops.
- **A file that cannot be read stops the start of the server.** Going on would let that commander begin anew and write over the file.
- **A disk that refuses** is tried again every five seconds, and the server says so once a minute.

**The server believes a commander once.** Whoever makes an account and is not known yet brings what their game has in its files. From then on only the server counts. So nobody loses what they have, and a changed file works once for each server. That has to end before strangers play.

**Who leaves while a Raider is after them leaves the ship behind for ten seconds.** It can be lost. Whoever comes back in that time goes on with it. The same commander a second time pushes the first connection out, because that one is most often dead. If it is not, its game is told so and stays away ([ADR-035](ADR-035-passkeys.md)).

**F4 twice is a hello that asks to start over.** The server keeps one copy of what was, with `-before` in the name. An account stays.

**A second game on the same computer is another computer to the server.** It makes its secret from the one of the first game and its own number. Otherwise the two would push each other out. Only the first game writes the files.

## Consequences

- **`commander.json` and `story.json` are copies now.** The first game keeps them up to date as long as it plays on a server on the same computer. They are for a server that does not know this commander yet. Playing on a server elsewhere does not change them.
- **Who loses `servers.json` or the computer loses the commanders on all servers,** except where a passkey in a phone or a recovery code gives them back ([ADR-035](ADR-035-passkeys.md)). Who steals it as the same user of Windows has them.
- **Two computers can share the documents,** through OneDrive. Neither can read the secrets of the other, and each took the file of the other for a broken one and put it aside. So the folder belongs to the computer whose secrets are in it, and another one keeps all its files in `Computer-<name>` inside it (`OutpostCommander/GameFolders`, 2 January 2027).
- **The first contact is trusted.** Somebody in between at that moment is not noticed. The server prints its mark when it starts, and it is in `servers.json` of whoever joined.
- **A server that moves to another computer has another mark.** Players have to take it out of their `servers.json`, and are somebody else there. Copying the folder of the commanders is not enough.
- **Closing the game still saves the ship on the own server,** because that server stops with the game.
- Plain files are enough for a server that plays one region. For thousands of players, see [19](../19-Servers.md).
- A server with another port has a folder of its own, `Server-<port>`.
- **Since [ADR-036](ADR-036-passkey-to-play.md) a secret alone is not enough to play.** It has to belong to an account with a passkey.
- The hello is 86 bytes, and the version of the messages went up.
