#include "pch.h"

#include "Prediction.h"

#include "Abilities.h"

namespace Game
{

using DirectX::FXMVECTOR;
using DirectX::XMFLOAT2;
using DirectX::XMLoadFloat2;
using DirectX::XMStoreFloat2;
using DirectX::XMVECTOR;
using DirectX::XMVector2LengthSq;
using DirectX::XMVectorGetX;
using DirectX::XMVectorMultiplyAdd;
using DirectX::XMVectorReplicate;
using DirectX::XMVectorSubtract;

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

/// The guns or the action bar, as far as the ship itself is concerned.
void PlayGunsOn(BattleSnapshot& _state, const BattleCommand& _command, std::vector<FiredShot>& _fired)
{
  if (_state.scenario == Scenario::LockedFight || HasGunners(_state.scenario))
  {
    std::optional<AimTarget> target;
    if (_command.targetIndex < RAIDER_COUNT && _state.contacts[_command.targetIndex].state == ContactState::Seen)
    {
      const Contact& contact = _state.contacts[_command.targetIndex];
      target = {contact.position, contact.velocity};
    }
    if (HasGunners(_state.scenario))
    {
      StepShipGunners(_state.ship, _command, target, _fired);
      return;
    }
    // Whether the jam stopped anything is for the server to say.
    static_cast<void>(StepShipAbilities(_state.ship, _command, target, _fired));
    return;
  }
  std::vector<AimTarget> targets;
  for (const Contact& contact : _state.contacts)
  {
    if (contact.state == ContactState::Seen)
    {
      targets.push_back({contact.position, contact.velocity});
    }
  }
  StepShipGuns(_state.ship, _command, targets, _fired);
}

} // namespace

void PlayOn(BattleSnapshot& _state, std::span<const BattleCommand> _commands, std::span<const Rock> _rocks)
{
  std::vector<FiredShot> firedShots;
  for (const BattleCommand& command : _commands)
  {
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
    StepShipFlight(_state.ship, command, _rocks);
    if (_state.outcome == Outcome::Won)
    {
      PlayOthersOn(_state, _rocks);
      continue;
    }
    _state.elapsedSeconds += TICK_SECONDS;
    firedShots.clear();
    PlayGunsOn(_state, command, firedShots);
    for (const FiredShot& fired : firedShots)
    {
      _state.shots.push_back(fired.shot);
    }
    PlayOthersOn(_state, _rocks);
  }
}

} // namespace Game
