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
    m_areGunsLive = _state.scenario != Scenario::Salvage;
  }
  // Not while the right button is held. It means something else in the other mode, and the lance would go off with safe guns.
  if (_input.switchesGuns && !_input.holdsRight)
  {
    m_areGunsLive = !m_areGunsLive;
  }

  const ShipState& ship = _state.ship.flight;
  m_isSteering = m_areGunsLive || _input.holdsRight;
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

} // namespace Game
