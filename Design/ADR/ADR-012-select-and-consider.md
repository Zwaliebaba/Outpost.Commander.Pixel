# ADR-012: The client selects, the server considers

31 December 2026. Accepted, for step 1 of [20-EverQuest-Interaction.md](../20-EverQuest-Interaction.md).

## Context

You select something, look closer at it, and decide when to attack. Other commanders are in the same space, and a changed client must not learn more than its commander knows.

## Decision

- **The selection lives in the client** (`Selection`). It changes nothing in the world. Only the number of a contact and the wish to look closer go to the server.
- **Looking closer happens on the server.** It counts the seconds for each commander and sends a trait, whether a Raider sees you, and the odds only once they are known. Until then the field says `Unknown`.
- **What a commander learned about a kind stays** after losing the ship and in the next fight, until the server stops.
- **Whether you attack is held by the client** (`Helm`) and sent with every command as `fire`. The server needs no state for it ([ADR-014](ADR-014-one-fight.md)).
- **The course is held by the client too.** It aims far ahead along the heading, so the rules of flying did not change.

## Consequences

The wire format changed, together with that of [ADR-013](ADR-013-gunners-and-patient-raiders.md), so an older copy of the game cannot join.

Other commanders cannot see that your guns are safe. Should Raiders or friends ever react to that, it has to move to the server.
