#include "pch.h"

#include "AbilityTexts.h"

#include "Obstacles.h"

namespace Game
{

  using DirectX::XMLoadFloat2;
  using DirectX::XMVectorSubtract;

  namespace
  {

    /// The selected Raider while it is in sight, or null.
    const Contact* SeenTarget(const BattleSnapshot& _state, std::uint8_t _targetIndex) noexcept
    {
      const bool isSeen = _targetIndex < RAIDER_COUNT && _state.contacts[_targetIndex].state == ContactState::Seen;
      return isSeen ? &_state.contacts[_targetIndex] : nullptr;
    }

    TargetProblem ProblemOf(const BattleSnapshot& _state, Ability _ability, std::uint8_t _targetIndex) noexcept
    {
      std::optional<AimTarget> target;
      if (const Contact* seen = SeenTarget(_state, _targetIndex))
      {
        target = {seen->position, seen->velocity};
      }
      return FindTargetProblem(_state.ship, _ability, target);
    }

  } // namespace

  const AbilityText& TextOf(Ability _ability) noexcept
  {
    static constexpr std::array<AbilityText, ABILITY_COUNT + 1> TEXTS{{
      {"", ""},
      {"1", "Attack"},
      {"2", "Lance"},
      {"3", "Burner"},
      {"4", "Vent"},
      {"E", "Jam"},
    }};
    return TEXTS[static_cast<std::size_t>(_ability)];
  }

  float TurnToContact(const BattleSnapshot& _state, std::uint8_t _targetIndex) noexcept
  {
    const ShipState& ship = _state.ship.flight;
    return TurnTowards(ship.headingRadians,
                       XMVectorSubtract(XMLoadFloat2(&_state.contacts[_targetIndex].position), XMLoadFloat2(&ship.position)));
  }

  Silence WhySilent(const BattleSnapshot& _state, std::uint8_t _targetIndex, bool _isAttacking, std::span<const Rock> _rocks) noexcept
  {
    if (_targetIndex >= RAIDER_COUNT)
    {
      return Silence::NothingSelected;
    }
    if (!_isAttacking)
    {
      return Silence::SwitchedOff;
    }
    switch (ProblemOf(_state, Ability::Cannon, _targetIndex))
    {
    case TargetProblem::NoTarget:
    {
      const Rock* rock =
        FindRockBetween(XMLoadFloat2(&_state.ship.flight.position), XMLoadFloat2(&_state.contacts[_targetIndex].position), _rocks);
      return rock != nullptr ? Silence::BehindRock : Silence::OutOfSight;
    }
    case TargetProblem::TooFar:
      return Silence::TooFar;
    case TargetProblem::BesideNose:
      return Silence::BesideNose;
    default:
      break;
    }
    if (_state.ship.cannonSeconds <= 0.0F)
    {
      return Silence::None;
    }
    return _state.ship.isOverheated ? Silence::Overheated : Silence::Reloading;
  }

  std::string_view AdviceFor(Silence _silence, const BattleSnapshot& _state, std::uint8_t _targetIndex) noexcept
  {
    switch (_silence)
    {
    case Silence::NothingSelected:
      return "Click a Raider, or press Tab";
    case Silence::SwitchedOff:
      return "1 to attack";
    case Silence::BehindRock:
      return "Behind a rock: fly around it";
    case Silence::OutOfSight:
      return "Out of sight: fly closer";
    case Silence::TooFar:
      return "Too far: fly closer";
    case Silence::BesideNose:
      return TurnToContact(_state, _targetIndex) < 0.0F ? "A: turn left to it" : "D: turn right to it";
    default:
      return {};
    }
  }

  bool CanUse(Ability _ability, const BattleSnapshot& _state, std::uint8_t _targetIndex) noexcept
  {
    const TargetProblem problem = ProblemOf(_state, _ability, _targetIndex);
    return _ability == Ability::Vent || problem == TargetProblem::None ||
           (_ability == Ability::Jam && problem == TargetProblem::BesideNose);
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

  std::string_view VolleyCallout(const BattleSnapshot& _state, std::uint8_t _targetIndex) noexcept
  {
    // What a Ram is about to do is marked in space, and whoever steps aside is safe. A volley follows the ship.
    for (std::uint8_t i = 0; i < RAIDER_COUNT; ++i)
    {
      const Contact& contact = _state.contacts[i];
      if (contact.state == ContactState::Seen && contact.kind == RaiderKind::Lurker && contact.castFraction > 0.0F)
      {
        if (_state.ship.abilities.jamSeconds > 0.0F)
        {
          return "Suri: It takes aim! Behind a rock, or 4 to go dark";
        }
        return i == _targetIndex ? "Suri: It takes aim! E jams it" : "Suri: The other one takes aim! Select it, then E";
      }
    }
    return {};
  }

} // namespace Game
