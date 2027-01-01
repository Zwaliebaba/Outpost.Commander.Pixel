# ADR-015: A log of the fight in the documents of the player

31 December 2026. Accepted. The log is Stefan's choice. How it is made is chosen by Claude.

## Context

After a fight somebody has to be able to find out why it went as it did, above all why the cannon was silent.

## Decision

- **The client writes it, from the picture that was on the screen.** It says what the player could know. `FightLog` in `GameApp` makes the lines and knows no files, so tests can read them.
- **One function says why the cannon is silent** (`WhySilent`), for the log and for the text below the ship. They cannot tell two stories.
- **When nothing stands in its way and the cannon still does not fire for a second, the log says so.** Then the client and the server do not agree.
- **The file is `fight-log.txt` in `Documents\OutpostCommander`, not in AppData.** The game is an MSIX package, and Windows sends what a package writes to AppData to a folder that nobody finds. The log of the time before is kept as `fight-log-previous.txt`.
- **F9 opens the folder.** Not F12, because Visual Studio's debugger takes that key.
- **A file that cannot be written stops nothing.** Windows can protect the documents, so the public ones are the second choice, and then the game goes on without a log.

## Consequences

- It is written to the disk line by line, a few lines a second, so it survives a crash.
- It holds every key that was pressed in the game, except while an address is typed. Nothing is sent anywhere.
