#include "pch.h"

#include "Odds.h"

namespace Game
{

Odds OddsAgainst(const Raider& _raider, const CombatShip& _ship) noexcept
{
  // One level more makes a Raider so much stronger: its hull and its damage grow, and what the ship does counts for less.
  constexpr float STRENGTH_PER_LEVEL = 1.33F;
  constexpr float LOADED_FACTOR = 1.5F; // Turning and getting away take longer.
  // Alone, a Lurker eight levels up is beaten as surely as a Ram two levels up. What is fitted does not count: it changes how you fight.
  constexpr float LURKER_EASIER_LEVELS = 6.0F;

  const float whole = _ship.FullHull() + _ship.FullShield();
  const float shipStrength = (_ship.hull + _ship.shield) / whole / (_ship.isLoaded ? LOADED_FACTOR : 1.0F);
  constexpr float ALMOST_NOTHING = 0.001F;
  const float ratio = std::max(_raider.HullFraction(), ALMOST_NOTHING) / std::max(shipStrength, ALMOST_NOTHING);
  const float levelsAbove = static_cast<float>(_raider.Level()) - static_cast<float>(_ship.progress.level) -
                            (_raider.Kind() == RaiderKind::Lurker ? LURKER_EASIER_LEVELS : 0.0F) +
                            std::log(ratio) / std::log(STRENGTH_PER_LEVEL);

  struct Step
  {
    float belowLevels;
    Odds odds;
  };
  constexpr std::array<Step, 4> STEPS{{{-2.5F, Odds::Easy}, {-0.5F, Odds::Good}, {2.5F, Odds::Even}, {4.5F, Odds::Bad}}};
  const auto* const step = std::ranges::find_if(STEPS, [levelsAbove](const Step& _step) { return levelsAbove < _step.belowLevels; });
  return step != STEPS.end() ? step->odds : Odds::LeaveNow;
}

} // namespace Game
