# ADR-014: One fight

31 December 2026. Accepted. That there is one way to fight, and which one, is Stefan's choice ([03-Flying-and-Fighting.md](../03-Flying-and-Fighting.md#what-is-settled)). How it is built is chosen by Claude.

## Context

The fight has to answer at once on a slow connection, and the server has to decide it. There were once three ways to fight side by side, each with its own numbers, texts and rules. That is what this ends.

## Decision

**The scenario does not say how you fight.** `Salvage` is the game and `FightOnly` the same fight without the wreck, for tests and for F10. There is one `StepShipAbilities`, one kind of behavior for Raiders and one set of texts.

**What the client says:**

- **`fire` in a command means that the attack is on.** The client switches it off when the target is destroyed, when nothing is selected or when the ship is lost, because the switch is only there.
- **Every command carries the number of the selected contact.** The server fires at it only when that commander sees that Raider now. Looking closer and Renn's call also work on a trace.
- **The ship turns towards a place that every command carries.** The client works that place out from A, D or the mouse. So neither the server nor the prediction knows whether a key or the mouse turned the ship.
- **Only presses count.** Holding a key does not repeat an ability, so a command carries at most one pressed ability.

**What `GameCommon` plays, on the server and in the prediction** (`Abilities.h`):

- **The automatic attack.** The cannon fires when the target is seen, in reach and in front.
- **The action bar.** Its state is part of `CombatShip`, so a key answers at once.
- **The cannon waits for the shared cooldown.** Otherwise an ability would be free, and pressing everything would be the best way to play.

**What only the server says:**

- **What a jam stopped.** The client shows the cooldown at once, and the open Raider when the answer comes.
- **Where shots go.** They follow their target on the server. The client draws them straight on between two snapshots.
- **How far a Raider has noticed somebody.** That is in the Raider, one fraction from 0 to 1. The client gets it only for a Raider that its commander sees, because it can be seen in how the Raider behaves.

## Consequences

- Noticing is one number for each Raider and not one for each commander. With friends, the Raider can be watching one ship and attack because of another.
- Sliding sideways is in the flight model without a key, because Stefan ruled it out "for now". A or D, held during a burst, points it to that side.
- The older ways to fight are not in the code. Whoever wants one back finds it in the history of the repository.
