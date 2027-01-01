#include "pch.h"

#include "Helm.h"

#include "AbilityTexts.h"

namespace Game
{

  using DirectX::XMLoadFloat2;
  using DirectX::XMStoreFloat2;
  using DirectX::XMVectorMultiplyAdd;
  using DirectX::XMVectorReplicate;

  void Helm::Step(const BattleSnapshot& _state, const HelmInput& _input) noexcept
  {
    const bool isTargetGone = _input.targetIndex < RAIDER_COUNT && _state.contacts[_input.targetIndex].state == ContactState::Destroyed;
    const bool startsAttack = _input.switchesAttack || _input.usesWeapon;
    if (_input.switchesAttack && m_isAttacking && CanUse(Ability::Cannon, _state, _input.targetIndex))
    {
      m_isAttacking = false;
    }
    else if (startsAttack)
    {
      // Also when it is on already. Whoever presses it while the cannon is silent wants it to fire, and not to stop.
      m_isAttacking = true;
    }
    const bool hasNoTarget = _input.targetIndex >= RAIDER_COUNT && !startsAttack; // A press selects the nearest one, if there is any.
    if (isTargetGone || hasNoTarget || _state.outcome == Outcome::Lost || _state.ship.isPod)
    {
      m_isAttacking = false; // Or the cannon would open fire on whatever is selected next, only to look at it.
    }

    const ShipState& ship = _state.ship.flight;
    m_isSteering = _input.holdsRight;
    const bool isOtherShip = !m_wasFlying || _state.ship.isPod != m_wasPod;
    if (m_isSteering || isOtherShip) // A new ship points somewhere else than the lost one did.
    {
      m_headingRadians = ship.headingRadians;
    }
    m_wasFlying = _state.outcome == Outcome::Fighting || _state.outcome == Outcome::Won;
    m_wasPod = _state.ship.isPod;
    m_aimPosition = _input.mousePlace;
    const float side = (_input.keys.slideRight ? 1.0F : 0.0F) - (_input.keys.slideLeft ? 1.0F : 0.0F);
    float aheadRadians = 0.0F;
    if (!m_isSteering && side != 0.0F)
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
    input.reverse = _keys.brake;
    input.brake = false;
    // Before the first key nothing moves, and any key has to do as that one.
    const bool isSliding = _isBursting || !m_wasFlying;
    input.slideLeft = _keys.slideLeft && isSliding;
    input.slideRight = _keys.slideRight && isSliding;
    return input;
  }

} // namespace Game
