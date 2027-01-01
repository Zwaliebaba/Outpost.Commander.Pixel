#include "pch.h"

#include "Odds.h"

namespace Game
{

  Odds OddsAgainst(const Raider& _raider, const CombatShip& _ship) noexcept
  {
    // One level more makes a Raider so much stronger: its hull and its damage grow, and what the ship does counts for less.
    constexpr float STRENGTH_PER_LEVEL = 1.33F;
    // How many levels weaker so many finds in the hold make a ship, and how many levels stronger each find that is fitted. Measured with
    // simulated fights (Design/06-Finds-and-Fitting.md).
    constexpr std::array<float, HOLD_SIZE + 1> HOLD_LEVELS{0.0F, 0.4F, 0.9F, 1.7F, 2.4F};
    constexpr std::array<float, FIND_COUNT> FIND_LEVELS{-0.3F, 0.8F, 0.1F, 0.2F, 0.4F, 0.1F, 0.0F};
    // Alone, a Lurker eight levels up is beaten as surely as a Ram two levels up.
    constexpr float LURKER_EASIER_LEVELS = 6.0F;

    const float whole = _ship.FullHull() + _ship.FullShield();
    const float shipStrength = (_ship.hull + _ship.shield) / whole;
    constexpr float ALMOST_NOTHING = 0.001F;
    const float ratio = std::max(_raider.HullFraction(), ALMOST_NOTHING) / std::max(shipStrength, ALMOST_NOTHING);
    float shipLevel = static_cast<float>(_ship.progress.level) - HOLD_LEVELS[std::min(_ship.holdCount, HOLD_SIZE)];
    for (std::size_t i = 0; i < FIND_COUNT; ++i)
    {
      shipLevel += _ship.fitted.Has(static_cast<FindKind>(i)) ? FIND_LEVELS[i] : 0.0F;
    }
    const float levelsAbove = static_cast<float>(_raider.Level()) - shipLevel -
                              (_raider.Kind() == RaiderKind::Lurker ? LURKER_EASIER_LEVELS : 0.0F) +
                              std::log(ratio) / std::log(STRENGTH_PER_LEVEL);

    struct Step
    {
      float belowLevels;
      Odds odds;
    };
    constexpr std::array<Step, 4> STEPS{{{-2.5F, Odds::Easy}, {-0.5F, Odds::Good}, {2.5F, Odds::Even}, {4.5F, Odds::Bad}}};
    const auto step = std::ranges::find_if(STEPS, [levelsAbove](const Step& _step) { return levelsAbove < _step.belowLevels; });
    return step != STEPS.end() ? step->odds : Odds::LeaveNow;
  }

} // namespace Game
