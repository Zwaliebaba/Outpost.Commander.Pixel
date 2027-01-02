#include "pch.h"

#include "Prediction.h"

#include "Abilities.h"

using namespace DirectX;

namespace Game
{

  namespace
  {

    void Move(XMFLOAT2& _position, const XMFLOAT2& _velocity) noexcept
    {
      XMStoreFloat2(&_position, XMVectorMultiplyAdd(XMLoadFloat2(&_velocity), XMVectorReplicate(TICK_SECONDS), XMLoadFloat2(&_position)));
    }

    bool AreCloserThan(const XMFLOAT2& _a, const XMFLOAT2& _b, float _units) noexcept
    {
      return XMVectorGetX(XMVector2LengthSq(XMVectorSubtract(XMLoadFloat2(&_a), XMLoadFloat2(&_b)))) < _units * _units;
    }

    /// Whether a shot ends here. It is only no longer drawn: what it hit, and how hard, is for the server to say.
    bool HasArrived(const Shot& _shot, const BattleSnapshot& _state, std::span<const Rock> _rocks) noexcept
    {
      constexpr float RAIDER_UNITS = 14.0F;
      if (std::ranges::any_of(_rocks, [&](const Rock& _rock) { return AreCloserThan(_shot.position, _rock.position, _rock.radiusUnits); }))
      {
        return true;
      }
      return _shot.kind != ShotKind::Raider && std::ranges::any_of(_state.contacts,
                                                                   [&](const Contact& _contact) {
                                                                     return _contact.state == ContactState::Seen &&
                                                                            AreCloserThan(_shot.position, _contact.position, RAIDER_UNITS);
                                                                   });
    }

    void PlayOthersOn(BattleSnapshot& _state, std::span<const Rock> _rocks)
    {
      for (Contact& contact : _state.contacts)
      {
        contact.sinceHitSeconds += TICK_SECONDS;
        if (contact.state == ContactState::Seen)
        {
          Move(contact.position, contact.velocity);
          contact.burnSeconds = std::max(0.0F, contact.burnSeconds - TICK_SECONDS);
          const float castSeconds = contact.kind == RaiderKind::Ram ? RAM_CAST_SECONDS : LURKER_CAST_SECONDS;
          contact.castFraction = contact.castFraction > 0.0F ? std::min(1.0F, contact.castFraction + TICK_SECONDS / castSeconds) : 0.0F;
        }
      }
      for (Friend& other : _state.friends)
      {
        Move(other.position, other.velocity);
      }
      for (DangerMark& mark : _state.marks)
      {
        mark.progress = std::min(1.0F, mark.progress + TICK_SECONDS / MARKED_SECONDS);
      }
      std::erase_if(_state.shots,
                    [&](Shot& _shot)
                    {
                      Move(_shot.position, _shot.velocity);
                      _shot.ageSeconds += TICK_SECONDS;
                      return HasArrived(_shot, _state, _rocks);
                    });
    }

    /// The ship has gone on in another sector, and what moves is told in the sector of the ship.
    void MoveOthersTo(BattleSnapshot& _state, const Sector& _before)
    {
      const auto move = [&](XMFLOAT2& _place) { _place = PlaceSeenFrom(_state.ship.sector, _before, _place); };
      for (Contact& contact : _state.contacts)
      {
        move(contact.position);
      }
      for (Friend& other : _state.friends)
      {
        move(other.position);
      }
      if (!IsInRegion(_state)) // Nothing follows it there.
      {
        _state.marks.clear();
        _state.shots.clear();
        _state.bursts.clear();
      }
    }

    /// What the ship cannot fly through and what does not stand still. Raiders are left to the server, which decides what it costs.
    void FindBodies(const BattleSnapshot& _state, std::vector<Body>& _bodies)
    {
      _bodies.clear();
      if (_state.ship.isPod || _state.isDocked)
      {
        return;
      }
      for (const Friend& other : _state.friends)
      {
        if (!other.isPod)
        {
          _bodies.push_back(BodyOf(other.position, other.isThrusting, HasSalvage(_state.scenario) && IsInRegion(_state)));
        }
      }
      if (HasSalvage(_state.scenario) && IsInRegion(_state) && _state.courier.state == CourierState::Adrift)
      {
        _bodies.push_back({.position = _state.courier.position, .radiusUnits = COURIER_RADIUS_UNITS});
      }
    }

    /// The guns and the action bar, as far as the ship itself is concerned.
    void PlayGunsOn(BattleSnapshot& _state, const BattleCommand& _command, std::vector<FiredShot>& _fired)
    {
      std::optional<AimTarget> target;
      if (_command.targetIndex < RAIDER_COUNT && _state.contacts[_command.targetIndex].state == ContactState::Seen)
      {
        const Contact& contact = _state.contacts[_command.targetIndex];
        target = {contact.position, contact.velocity};
      }
      // Whether the jam stopped anything is for the server to say.
      static_cast<void>(StepShipAbilities(_state.ship, _command, target, _fired));
    }

  } // namespace

  void PlayOn(BattleSnapshot& _state, std::span<const BattleCommand> _commands, std::span<const Rock> _rocks, std::span<const Rock> _solids)
  {
    std::vector<Body> bodies;
    std::vector<FiredShot> firedShots;
    for (const BattleCommand& given : _commands)
    {
      const BattleCommand command = _state.isDocked ? CommandInStation(given, _state.ship.flight) : given;
      for (Burst& burst : _state.bursts)
      {
        burst.ageSeconds += TICK_SECONDS;
      }
      if (_state.outcome == Outcome::Waiting && HasAnyKey(command))
      {
        _state.outcome = Outcome::Fighting;
      }
      if (_state.outcome != Outcome::Fighting && _state.outcome != Outcome::Won)
      {
        continue;
      }
      // In the order of the server.
      const Sector before = _state.ship.sector;
      FindBodies(_state, bodies);
      StepShipFlight(_state.ship, command, IsInRegion(_state) ? _solids : std::span<const Rock>{}, bodies);
      if (_state.ship.sector != before)
      {
        MoveOthersTo(_state, before);
      }
      const std::span<const Rock> rocks = IsInRegion(_state) ? _rocks : std::span<const Rock>{};
      if (!IsPlaying(_state))
      {
        PlayOthersOn(_state, rocks);
        continue;
      }
      _state.elapsedSeconds += TICK_SECONDS;
      firedShots.clear();
      PlayGunsOn(_state, command, firedShots);
      for (const FiredShot& fired : firedShots)
      {
        _state.shots.push_back(fired.shot);
      }
      PlayOthersOn(_state, rocks);
    }
  }

} // namespace Game
