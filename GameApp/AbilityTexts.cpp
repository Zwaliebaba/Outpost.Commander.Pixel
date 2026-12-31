#include "pch.h"

#include "AbilityTexts.h"

namespace Game
{

namespace
{

/// The locked Raider while it is in sight, or null.
const Contact* SeenTarget(const BattleSnapshot& _state, std::uint8_t _targetIndex) noexcept
{
  const bool isSeen = _targetIndex < RAIDER_COUNT && _state.contacts[_targetIndex].state == ContactState::Seen;
  return isSeen ? &_state.contacts[_targetIndex] : nullptr;
}

} // namespace

const AbilityText& TextOf(Ability _ability) noexcept
{
  static constexpr std::array<AbilityText, ABILITY_COUNT + 1> TEXTS{{
    {"", ""},
    {"1", "Cannon"},
    {"2", "Lance"},
    {"3", "Burner"},
    {"4", "Vent"},
    {"E", "Jam"},
  }};
  return TEXTS[static_cast<std::size_t>(_ability)];
}

std::string_view TargetProblemText(const BattleSnapshot& _state, std::uint8_t _targetIndex) noexcept
{
  if (_targetIndex >= RAIDER_COUNT)
  {
    const bool isAnybodySeen = std::ranges::any_of(_state.contacts, [](const Contact& _c) { return _c.state == ContactState::Seen; });
    return isAnybodySeen ? "Tab or a click locks a target" : std::string_view{};
  }
  std::optional<AimTarget> target;
  if (const Contact* seen = SeenTarget(_state, _targetIndex))
  {
    target = {seen->position, seen->velocity};
  }
  switch (FindTargetProblem(_state.ship, target))
  {
  case TargetProblem::NoTarget:
    return "Out of sight";
  case TargetProblem::TooFar:
    return "Too far: W flies closer";
  case TargetProblem::BesideNose:
    return "The nose points away";
  default:
    return {};
  }
}

bool IsMomentFor(Ability _ability, const BattleSnapshot& _state, std::uint8_t _targetIndex) noexcept
{
  const Contact* target = SeenTarget(_state, _targetIndex);
  if (target == nullptr || WaitSeconds(_state.ship, _ability) > SHARED_COOLDOWN_SECONDS)
  {
    return false;
  }
  return (_ability == Ability::Lance && _state.ship.abilities.aimPoints >= MAX_AIM_POINTS) ||
         (_ability == Ability::Jam && target->castFraction > 0.0F);
}

std::string_view LockedFightCallout(const BattleSnapshot& _state, std::uint8_t _targetIndex) noexcept
{
  constexpr float WARN_FROM_HEAT = 0.85F;
  // What a Ram is about to do is marked in space, and whoever steps aside is safe. A volley follows the ship.
  for (std::uint8_t i = 0; i < RAIDER_COUNT; ++i)
  {
    const Contact& contact = _state.contacts[i];
    if (contact.state == ContactState::Seen && contact.kind == RaiderKind::Lurker && contact.castFraction > 0.0F)
    {
      if (_state.ship.abilities.jamSeconds > 0.0F)
      {
        return "Suri: It takes aim! Behind a rock, or vent and go dark";
      }
      return i == _targetIndex ? "Suri: It takes aim! E jams it" : "Suri: The other one takes aim! Lock it and jam it";
    }
  }
  if (_state.ship.isOverheated || _state.ship.HeatFraction() > WARN_FROM_HEAT)
  {
    return "Engine room: Too hot! Vent it into the shield";
  }
  if (std::ranges::any_of(_state.contacts, &Contact::isOpen))
  {
    return "Suri: It is open. Hit it now!";
  }
  return {};
}

} // namespace Game
