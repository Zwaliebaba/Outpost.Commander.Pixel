#include "pch.h"

#include "AbilityTexts.h"

#include "GameTexts.h"
#include "Obstacles.h"

#include <format>

namespace Game
{

  using DirectX::XMLoadFloat2;
  using DirectX::XMVectorSubtract;
  using Neuron::FillText;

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

    Silence TargetBlockOf(const BattleSnapshot& _state, Ability _ability, std::uint8_t _targetIndex, std::span<const Rock> _rocks) noexcept
    {
      if (_ability == Ability::Vent)
      {
        return Silence::None;
      }
      if (_targetIndex >= RAIDER_COUNT)
      {
        return Silence::NothingSelected;
      }
      const Contact& contact = _state.contacts[_targetIndex];
      if (contact.state == ContactState::Unknown || contact.state == ContactState::Destroyed)
      {
        return Silence::NothingSelected; // No place is known at which to look for a rock.
      }
      switch (ProblemOf(_state, _ability, _targetIndex))
      {
      case TargetProblem::NoTarget:
      {
        const Rock* rock = IsInRegion(_state)
                             ? FindRockBetween(XMLoadFloat2(&_state.ship.flight.position), XMLoadFloat2(&contact.position), _rocks)
                             : nullptr;
        return rock != nullptr ? Silence::BehindRock : Silence::OutOfSight;
      }
      case TargetProblem::TooFar:
        return Silence::TooFar;
      case TargetProblem::BesideNose:
        return _ability == Ability::Jam ? Silence::None : Silence::BesideNose;
      default:
        return Silence::None;
      }
    }

    std::string_view BlockText(Silence _block) noexcept
    {
      switch (_block)
      {
      case Silence::NothingSelected:
        return TextOf(TextId::AbilityTargetSelect);
      case Silence::OutOfSight:
        return TextOf(TextId::AbilityOutOfSight);
      case Silence::BehindRock:
        return TextOf(TextId::AbilityBehindRock);
      case Silence::TooFar:
        return TextOf(TextId::AbilityOutOfRange);
      case Silence::BesideNose:
        return TextOf(TextId::AbilityOutOfArc);
      default:
        return {};
      }
    }

    std::string DelayText(const AbilityReadiness& _readiness)
    {
      if (_readiness.delay == AbilityDelay::None)
      {
        return {};
      }
      const TextId id = _readiness.delay == AbilityDelay::Reloading
                          ? TextId::AbilityReloading
                          : (_readiness.delay == AbilityDelay::Shared ? TextId::AbilitySharedCooldown : TextId::AbilityPersonalCooldown);
      return FillText(TextOf(id), {{"seconds", AbilitySecondsText(_readiness.waitSeconds)}});
    }

    std::string ReadyText(Ability _ability, const BattleSnapshot& _state, const AbilityReadiness& _readiness)
    {
      switch (_ability)
      {
      case Ability::Cannon:
        return std::string(TextOf(TextId::AbilityReadyCannon));
      case Ability::Lance:
        return FillText(TextOf(TextId::AbilityReadyLance),
                        {{"aim", std::to_string(_state.ship.abilities.aimPoints)}, {"max", std::to_string(MAX_AIM_POINTS)}});
      case Ability::Burner:
        return FillText(TextOf(TextId::AbilityReadyBurner), {{"seconds", std::format("{:.0f}", BURN_SECONDS)}});
      case Ability::Vent:
        return std::string(TextOf(_state.ship.FullShield() <= 0.0F
                                    ? TextId::AbilityReadyVentCooling
                                    : (_state.ship.isTowing ? TextId::AbilityReadyVentTowing : TextId::AbilityReadyVent)));
      default:
        return std::string(TextOf(_readiness.isMoment ? TextId::AbilityReadyJamNow : TextId::AbilityReadyJam));
      }
    }

  } // namespace

  const AbilityText& TextOf(Ability _ability) noexcept
  {
    return TextsInUse().abilities[static_cast<std::size_t>(_ability)];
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
    const Silence block = TargetBlockOf(_state, Ability::Cannon, _targetIndex, _rocks);
    if (block != Silence::None)
    {
      return block;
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
      return TextOf(TextId::AdviceSelect);
    case Silence::SwitchedOff:
      return TextOf(TextId::AdviceAttack);
    case Silence::BehindRock:
      return TextOf(TextId::AdviceBehindRock);
    case Silence::OutOfSight:
      return TextOf(TextId::AdviceOutOfSight);
    case Silence::TooFar:
      return TextOf(TextId::AdviceTooFar);
    case Silence::BesideNose:
      return TurnToContact(_state, _targetIndex) < 0.0F ? TextOf(TextId::AdviceTurnLeft) : TextOf(TextId::AdviceTurnRight);
    default:
      return {};
    }
  }

  AbilityReadiness ReadinessOf(Ability _ability, const BattleSnapshot& _state, std::uint8_t _targetIndex,
                               std::span<const Rock> _rocks) noexcept
  {
    const CombatShip& ship = _state.ship;
    const AbilityState& state = ship.abilities;
    AbilityReadiness readiness;
    readiness.targetBlock = TargetBlockOf(_state, _ability, _targetIndex, _rocks);
    readiness.waitSeconds = WaitSeconds(ship, _ability);
    readiness.isQueued = state.queuedSeconds > 0.0F && state.queued == _ability;
    readiness.isMoment = readiness.targetBlock == Silence::None && IsMomentFor(_ability, _state, _targetIndex);

    if (readiness.waitSeconds > 0.0F)
    {
      float fullSeconds = SharedCooldownSeconds(ship);
      readiness.delay = AbilityDelay::Shared;
      if (_ability == Ability::Cannon && readiness.waitSeconds > state.sharedSeconds)
      {
        readiness.delay = AbilityDelay::Reloading;
        fullSeconds = CannonSeconds(ship);
      }
      else if (_ability == Ability::Jam || (_ability == Ability::Vent && state.ventSeconds >= state.sharedSeconds))
      {
        readiness.delay = AbilityDelay::Personal;
        fullSeconds = _ability == Ability::Jam ? JAM_COOLDOWN_SECONDS : VENT_COOLDOWN_SECONDS;
      }
      // Vent can cool a ship that still has part of its longer shared second to wait.
      readiness.waitFraction = std::min(1.0F, readiness.waitSeconds / fullSeconds);
    }

    // Jam's own timer and Vent's own timer never get longer because of heat.
    readiness.isHeatSlowed =
      ship.isOverheated && (_ability != Ability::Jam && (_ability != Ability::Vent || readiness.delay == AbilityDelay::Shared));
    return readiness;
  }

  std::string_view AbilityName(Ability _ability, bool _isAttacking) noexcept
  {
    return _ability == Ability::Cannon ? TextOf(_isAttacking ? TextId::FightAttackOn : TextId::FightAttackOff) : TextOf(_ability).name;
  }

  std::string AbilitySecondsText(float _seconds)
  {
    return _seconds >= 10.0F ? std::format("{:.0f}", std::ceil(_seconds)) : std::format("{:.1f}", std::ceil(_seconds * 10.0F) / 10.0F);
  }

  std::string DescribeAbility(Ability _ability, const BattleSnapshot& _state, const AbilityReadiness& _readiness, bool _isAttacking)
  {
    std::string text;
    const auto add = [&](std::string_view _part)
    {
      if (!_part.empty())
      {
        text = text.empty() ? std::string(_part)
                            : FillText(TextOf(TextId::AbilityDetailJoin), {{"first", text}, {"second", std::string(_part)}});
      }
    };
    add(BlockText(_readiness.targetBlock));
    add(DelayText(_readiness));
    if (text.empty())
    {
      add(ReadyText(_ability, _state, _readiness));
    }
    if (_readiness.isHeatSlowed)
    {
      add(TextOf(TextId::AbilityHeatSlowed));
    }
    if (_readiness.isQueued)
    {
      add(TextOf(TextId::AbilityQueued));
    }
    return FillText(TextOf(TextId::AbilityDescription), {{"name", std::string(AbilityName(_ability, _isAttacking))}, {"state", text}});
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

  bool IsKnown(Ability _ability, const BattleSnapshot& _state) noexcept
  {
    if (!HasSalvage(_state.scenario))
    {
      return true; // Three Raiders at once, for whoever wants to practice.
    }
    const std::uint8_t destroyed = _state.story.raiderCount;
    switch (_ability)
    {
    case Ability::Lance:
      return destroyed >= 1;
    case Ability::Vent:
      return destroyed >= 2 || _state.ship.fitted.Has(FindKind::DeepShield); // Nothing else fills that shield.
    case Ability::Burner:
      return destroyed >= 3;
    default:
      return true;
    }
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
          return TextOf(TextId::CalloutVolleyHide);
        }
        return i == _targetIndex ? TextOf(TextId::CalloutVolleyJam) : TextOf(TextId::CalloutVolleyOther);
      }
    }
    return {};
  }

} // namespace Game
