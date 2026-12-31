#include "pch.h"

#include "Odds.h"

namespace Game
{

Odds OddsAgainst(const Raider& _raider, const CombatShip& _ship) noexcept
{
  // In a whole fight, with the time in which nobody can shoot. Starting values, after the automatic pilot.
  constexpr float SHIP_DAMAGE_PER_SECOND = 28.0F;
  constexpr float FITTED_FACTOR = 1.2F; // The pilot needs about a fifth less time with either find.
  constexpr float RAM_DAMAGE_PER_SECOND = 10.0F;
  constexpr float LURKER_DAMAGE_PER_SECOND = 16.0F; // Both as if every attack hits.
  constexpr float HIT_FRACTION = 0.5F;
  constexpr float LOADED_HIT_FRACTION = 0.75F; // Out of the way takes longer.

  const float gunFactor = (_ship.hasScanner ? FITTED_FACTOR : 1.0F) * (_ship.hasRadiator ? FITTED_FACTOR : 1.0F);
  const float neededSeconds = _raider.Hull() / (SHIP_DAMAGE_PER_SECOND * gunFactor);
  const float hurtPerSecond = (_raider.Kind() == RaiderKind::Ram ? RAM_DAMAGE_PER_SECOND : LURKER_DAMAGE_PER_SECOND) *
                              (_ship.isLoaded ? LOADED_HIT_FRACTION : HIT_FRACTION);
  const float lastingSeconds = (_ship.hull + _ship.shield) / hurtPerSecond;
  const float ratio = lastingSeconds / std::max(neededSeconds, TICK_SECONDS);

  constexpr std::array<float, 4> LIMITS{0.5F, 0.9F, 1.4F, 2.5F};
  const auto step = std::ranges::count_if(LIMITS, [ratio](float _limit) { return ratio >= _limit; });
  return static_cast<Odds>(static_cast<std::uint8_t>(Odds::LeaveNow) + step);
}

} // namespace Game
