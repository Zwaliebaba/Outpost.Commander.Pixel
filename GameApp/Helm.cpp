#include "pch.h"

#include "Helm.h"

namespace Game
{

using DirectX::XMLoadFloat2;
using DirectX::XMStoreFloat2;
using DirectX::XMVectorMultiplyAdd;
using DirectX::XMVectorReplicate;

void Helm::Step(const BattleSnapshot& _state, const HelmInput& _input) noexcept
{
  if (!m_hasScenario || m_scenario != _state.scenario)
  {
    // Where there is only a fight, there is nothing to look at first.
    m_hasScenario = true;
    m_scenario = _state.scenario;
    m_hasGunners = HasGunners(_state.scenario);
    m_isCharging = false;
    m_areGunsLive = !m_hasGunners;
  }
  // In the fight with the mouse not while the right button is held: the lance is charging, and would go off with safe guns.
  if (_input.switchesGuns && (m_hasGunners || !_input.holdsRight))
  {
    m_areGunsLive = !m_areGunsLive;
  }

  if (m_hasGunners)
  {
    StepGunners(_state, _input);
  }

  const ShipState& ship = _state.ship.flight;
  m_isSteering = _input.holdsRight || !IsMouseFree();
  if (m_isSteering || !m_wasFlying) // A new ship points somewhere else than the lost one did.
  {
    m_headingRadians = ship.headingRadians;
  }
  m_wasFlying = _state.outcome == Outcome::Fighting || _state.outcome == Outcome::Won;
  m_aimPosition = _input.mousePlace;
  if (!m_isSteering)
  {
    constexpr float FAR_UNITS = 1000.0F;
    XMStoreFloat2(&m_aimPosition,
                  XMVectorMultiplyAdd(DirectionOf(m_headingRadians), XMVectorReplicate(FAR_UNITS), XMLoadFloat2(&ship.position)));
  }
}

void Helm::StepGunners(const BattleSnapshot& _state, const HelmInput& _input) noexcept
{
  const bool hasTarget = _input.targetIndex < RAIDER_COUNT;
  const Contact target = hasTarget ? _state.contacts[_input.targetIndex] : Contact{};
  if (target.state == ContactState::Destroyed || _state.outcome == Outcome::Lost)
  {
    m_areGunsLive = false; // Or the guns would open fire on whatever is selected next, only to look at it.
  }
  if (_input.wantsHeavyShot && hasTarget)
  {
    m_isCharging = !m_isCharging;
    m_areGunsLive = m_areGunsLive || m_isCharging;
  }
  const bool isReady = target.state == ContactState::Seen && BearingOf(_state.ship.flight, target.position) == GunBearing::Ready;
  const bool isOver = !m_areGunsLive || (isReady && _state.ship.LanceFraction() >= 1.0F);
  m_isCharging = m_isCharging && !isOver;
}

} // namespace Game
