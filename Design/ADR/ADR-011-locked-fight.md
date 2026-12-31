# ADR-011: The locked fight is a scenario

31 December 2026. Accepted, for as long as both ways of fighting are being compared ([19-Locked-Fight.md](../19-Locked-Fight.md)).

## Context

A second way to fight has to be played beside the current one, over a network as well, without changing the current one.

## Decision

- **`Scenario::LockedFight`.** The server knows which way is played and tells it in every snapshot, so whoever joins gets the right keys and the right screen.
- **The action bar is in `GameCommon`** (`Abilities.h`), like the guns. The server plays it and the client plays it on by the same rules, so a key answers at once. Its state is part of `CombatShip`.
- **A lock is a wish of the client.** Each command carries the number of the contact that is locked. The server uses it only when that commander sees that Raider now. The nose is steered with the place that the command already carried, so flying did not change.
- **What a jam stopped is only for the server to say.** The client shows the cooldown at once, and the open Raider when the answer comes.
- **Shots follow their target on the server.** The client draws them straight on between two snapshots.

## Consequences

The wire format is version 3, so an older copy of the game cannot join. A snapshot grows by 43 bytes: 19 for the ship and 8 for each of three contacts. A command grows by 3 to 13.

Two ways to fight cost two sets of numbers and two sets of texts. When Stefan has chosen, the other one goes.
