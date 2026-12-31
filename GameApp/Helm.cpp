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
  const float side = (_input.keys.slideRight ? 1.0F : 0.0F) - (_input.keys.slideLeft ? 1.0F : 0.0F);
  float aheadRadians = 0.0F;
  if (m_hasGunners && !m_isSteering && side != 0.0F)
  {
    // Always so far beside the nose. That is about half as fast as with the mouse, or a tap would already be a quarter of a turn.
    constexpr float KEY_TURN_RADIANS = 0.27F;
    constexpr float RUN_OUT_SECONDS = 0.03F; // The turn does not stop at once. Without this the nose would swing back.
    aheadRadians = side * KEY_TURN_RADIANS;
    m_headingRadians = ship.headingRadians + ship.turnRateRadiansPerSecond * RUN_OUT_SECONDS;
  }
  if (!m_isSteering)
  {
    constexpr float FAR_UNITS = 1000.0F;
    XMStoreFloat2(&m_aimPosition,
                  XMVectorMultiplyAdd(DirectionOf(aheadRadians != 0.0F ? ship.headingRadians + aheadRadians : m_headingRadians),
                                      XMVectorReplicate(FAR_UNITS), XMLoadFloat2(&ship.position)));
  }
}

FlightInput Helm::InputFrom(const FlightInput& _keys, bool _isBursting) const noexcept
{
  FlightInput input = _keys;
  if (m_hasGunners)
  {
    input.reverse = _keys.brake;
    input.brake = false;
    // Before the first key nothing moves, and any key has to do as that one.
    const bool isSliding = _isBursting || !m_wasFlying;
    input.slideLeft = _keys.slideLeft && isSliding;
    input.slideRight = _keys.slideRight && isSliding;
  }
  return input;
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
