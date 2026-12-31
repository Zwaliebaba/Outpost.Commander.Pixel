#include "pch.h"

#include "TargetLock.h"

namespace Game
{

using DirectX::XMFLOAT2;
using DirectX::XMLoadFloat2;
using DirectX::XMVector2Length;
using DirectX::XMVectorGetX;
using DirectX::XMVectorSubtract;

namespace
{

/// The Raider in sight that is nearest to a place, or NO_TARGET when none is within reach of it.
std::uint8_t NearestSeen(const BattleSnapshot& _state, const XMFLOAT2& _place, float _reachUnits) noexcept
{
  std::uint8_t best = NO_TARGET;
  float bestDistance = _reachUnits;
  for (std::uint8_t i = 0; i < RAIDER_COUNT; ++i)
  {
    const Contact& contact = _state.contacts[i];
    const float distance = XMVectorGetX(XMVector2Length(XMVectorSubtract(XMLoadFloat2(&contact.position), XMLoadFloat2(&_place))));
    if (contact.state == ContactState::Seen && distance < bestDistance)
    {
      best = i;
      bestDistance = distance;
    }
  }
  return best;
}

} // namespace

void TargetLock::Step(const BattleSnapshot& _state, const LockInput& _input) noexcept
{
  constexpr float CLICK_UNITS = 45.0F; // Generous, because a Raider moves while you click.
  if (m_index < RAIDER_COUNT)
  {
    const ContactState state = _state.contacts[m_index].state;
    m_index = state == ContactState::Destroyed || state == ContactState::Unknown ? NO_TARGET : m_index;
  }
  if (_input.clickPlace.has_value())
  {
    m_index = NearestSeen(_state, *_input.clickPlace, CLICK_UNITS);
  }
  if (_input.wantsNext)
  {
    const std::size_t start = m_index < RAIDER_COUNT ? m_index : RAIDER_COUNT - 1;
    for (std::size_t i = 1; i <= RAIDER_COUNT; ++i)
    {
      const std::size_t index = (start + i) % RAIDER_COUNT;
      if (_state.contacts[index].state == ContactState::Seen)
      {
        m_index = static_cast<std::uint8_t>(index);
        break;
      }
    }
  }
  if (_input.wantsAny && m_index == NO_TARGET)
  {
    m_index = NearestSeen(_state, _state.ship.flight.position, std::numeric_limits<float>::max());
  }
}

std::optional<XMFLOAT2> TargetLock::Place(const BattleSnapshot& _state) const noexcept
{
  return m_index < RAIDER_COUNT ? std::optional{_state.contacts[m_index].position} : std::nullopt;
}

} // namespace Game
