# ADR-013: Gunners and patient Raiders belong to the scenario

31 December 2026. Superseded by [ADR-014](ADR-014-one-fight.md): there is nothing left to compare. What it says about noticing and about turning with the keys still holds.

## Context

After playing, Stefan expected the guns to fire by themselves at what is selected, and several Raiders reached the ship at once. The fight with the mouse has to stay as it was, to compare.

## Decision

- **`HasGunners(Scenario)` decides both.** It holds for `Salvage` and for the new `Hunt`. `FightOnly` and `LockedFight` did not change. One question in one place, so removing a way of fighting later means removing one function.
- **The gunners are in `GameCommon`** (`StepShipGunners`), so the client plays them on like the other guns. `fire` in a command means that the guns are live, and the target is the contact that the command already carried.
- **The heavy shot is still held and let go.** The client holds it until the server's picture says that it is charged and the target is in front of the guns.
- **The keys turn the ship through the place that the nose has to point at**, which every command already carries. So neither the server nor the prediction knows whether a key or the mouse turned it. Flying backwards is new, and part of the flight model.
- **Noticing is in the Raider.** One fraction, from 0 to 1. The client gets it only for a Raider that its commander sees, because it can be seen in how the Raider behaves.

## Consequences

Noticing is one number for each Raider and not one for each commander. With friends, the Raider can be watching one ship and attack because of another.

A contact grows by 4 bytes, and with flying backwards the wire format is version 6. There are three sets of texts for three ways to fight.
