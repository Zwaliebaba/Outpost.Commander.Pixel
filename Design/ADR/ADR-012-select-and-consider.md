# ADR-012: The client selects, the server considers

31 December 2026. Accepted. Selecting and looking closer as in EverQuest is Stefan's choice. How it works is chosen by Claude. The rules of play are in [04-Raiders-and-Tactics.md](../04-Raiders-and-Tactics.md).

## Context

You select something, look closer at it, and decide when to attack. Other commanders are in the same space, and a changed client must not learn more than its commander knows.

## Decision

- **The selection lives in the client** (`Selection`). It changes nothing in the region. Only the number of the selected Raider and the wish to look closer go to the server.
- **Looking closer happens on the server.** It counts the seconds for each commander, four for each thing learned, and sends a trait, whether a Raider sees you, and the odds only once they are known. Until then the field says `Unknown`.
- **What a commander learned about a kind stays** after losing the ship and in the next round, until the server stops. It is in no file.
- **Whether you attack is held by the client** (`Helm`) and sent with every command as `fire`. The server needs no state for it ([ADR-014](ADR-014-one-fight.md)).
- **The course is held by the client too.** `Helm` remembers the heading and gives the server a place far ahead to point at.

## Consequences

- Other commanders cannot see that your attack is on or off. Should Raiders or friends ever react to that, it has to move to the server.
- A friend cannot be selected. `Selection` knows Raiders, finds, the wreck and the outpost.
