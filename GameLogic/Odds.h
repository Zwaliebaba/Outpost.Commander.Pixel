#pragma once

#include "BattleMessages.h"
#include "CombatShip.h"
#include "Raider.h"

namespace Game
{

  /// By the levels of both, which was measured with the Newcomer of the tests. What is damaged, loaded or fitted counts for as many levels
  /// as make the same difference.
  [[nodiscard]] Odds OddsAgainst(const Raider& _raider, const CombatShip& _ship) noexcept;

} // namespace Game
