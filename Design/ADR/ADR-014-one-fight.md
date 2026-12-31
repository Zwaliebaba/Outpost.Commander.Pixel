# ADR-014: One fight

31 December 2026. Accepted. Replaces [ADR-011](ADR-011-locked-fight.md) and [ADR-013](ADR-013-gunners-and-patient-raiders.md).

## Context

Three ways to fight stood side by side to be compared. Stefan played them and chose one: flying from one, attacking from another, and a normal attack that goes by itself.

## Decision

- **A scenario no longer says how you fight.** `Salvage` is the game and `FightOnly` the same fight without the wreck, for tests and for F10. There is one `StepShipAbilities`, one kind of Raider and one set of texts.
- **The automatic attack is a rule in `GameCommon`.** `fire` in a command means that the attack is on. The server fires the cannon when the target is seen, in reach and in front, and the client plays it on by the same rule.
- **The client switches the attack off** when the target is destroyed or the ship is lost, because the switch is only there.
- **The cannon waits for the shared cooldown.** Otherwise an ability would be free, and pressing everything would be the best way to play.
- **Only presses count.** A held key no longer repeats an ability, so a command carries one pressed ability and no held ones.

## Consequences

The wire format is version 7, so an older copy of the game cannot join.

The mouse fight, the missile, the heavy shot that charges and the locked nose are gone from the code. Sliding stays in the flight model without a key, because Stefan ruled it out "for now", and A or D still points the burst. Whoever wants one back finds it in the history, before this change.
