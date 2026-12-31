#pragma once

#include "BattleMessages.h"
#include "CombatShip.h"
#include "Raider.h"

namespace Game
{

/// Compares how long the ship needs with how long it lasts, as it is now: damaged, loaded, and with what is fitted to it. It cannot know
/// how well the commander dodges, so it takes a middling one.
[[nodiscard]] Odds OddsAgainst(const Raider& _raider, const CombatShip& _ship) noexcept;

} // namespace Game
